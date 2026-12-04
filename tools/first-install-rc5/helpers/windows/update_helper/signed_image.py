# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline, deliberately narrow release FW1.2.3-RC5-Legacy-E11 PRODUCTION SRAM-package gate.

Parses PICOBIN and UF2 independently of picotool; no device commands or writes.
This is a candidate gate, not evidence that OTP enforces the signature.
Derived from secure_boot_dev/verify_package.py without changing that Offset-0
gate. Only the fixed 0x10002000, no-squash, version-1.2, default-rows
ROLLBACK_REQUIRED candidate is accepted. Host validation is not OTP approval.
Format references: pinned SDK boot/picobin.h, RP2350 DS sections 5.9.2/5.9.3,
and picotool 2.3.1 metadata.h / bintool.cpp. No private key is required.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.asymmetric import ec, utils

START, END = 0xffffded3, 0xab123579
RAM_START, RAM_END = 0x20000000, 0x20082000
FAMILY = 0xe48bff59
FLASH_START = 0x10002000
FLASH_END = 0x10100000
TRUSTED_KEY_FP = '9b9ac1b7aad3c2dc41cca580b55eef78d4ff5cc62bbefe77ea98358712a03b65'


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Image:
    def __init__(self, regions):
        self.regions = sorted(regions)
        need(self.regions, 'Empty image')
        for address, data in self.regions:
            need(data and 0 <= address < address + len(data) <= 0x100000000,
                 'Invalid region')
        for (a, d), (b, _) in zip(self.regions, self.regions[1:]):
            need(a + len(d) <= b, 'Overlapping file regions')

    def read(self, address, count):
        need(0 <= count <= 0x100000, 'Invalid read length')
        result = bytearray()
        for base, data in self.regions:
            if base <= address < base + len(data):
                n = min(count - len(result), base + len(data) - address)
                result.extend(data[address-base:address-base+n])
                address += n
                if len(result) == count:
                    return bytes(result)
        raise ValueError('Unbacked image range')

    def word(self, address):
        return struct.unpack('<I', self.read(address, 4))[0]


def elf(data):
    need(len(data) >= 52 and data[:7] == b'\x7fELF\x01\x01\x01', 'ELF32 LE required')
    h = struct.unpack_from('<HHIIIIIHHHHHH', data, 16)
    need(h[:3] == (2, 40, 1) and h[8] == 32 and 0 < h[9] <= 32,
         'Unsupported ELF headers')
    need(h[4] + h[8]*h[9] <= len(data), 'Truncated ELF headers')
    segments = []
    for i in range(h[9]):
        typ, off, va, pa, fs, ms, flags, align = struct.unpack_from('<8I', data, h[4]+32*i)
        if typ != 1:
            continue
        need(fs <= ms and off+fs <= len(data), 'Truncated ELF segment')
        need(va+ms <= 0x100000000 and pa+fs <= 0x100000000, 'ELF overflow')
        segments.append({'va':va, 'pa':pa, 'data':data[off:off+fs], 'mem':ms, 'flags':flags})
    return Image([(s['pa'],s['data']) for s in segments if s['data']]), h[3], segments


def uf2(data):
    need(data and len(data) % 512 == 0 and len(data) <= 0x200000, 'UF2 size')
    regions, numbers = [], set()
    total = len(data)//512
    for i in range(total):
        block = data[512*i:512*(i+1)]
        m0,m1,flags,address,size,num,count,family = struct.unpack_from('<8I',block)
        need((m0,m1) == (0x0a324655,0x9e5d5157) and
             struct.unpack_from('<I',block,508)[0] == 0x0ab16f30, 'UF2 magic')
        need(flags == 0x2000 and family == FAMILY, 'Unsupported UF2 flags/family')
        need(size == 256 and count == total and num < total and num not in numbers,
             'UF2 payload/number/count')
        need(address % 256 == 0 and FLASH_START <= address and address+size <= FLASH_END,
             'UF2 outside reserved candidate firmware range')
        need(not any(block[32+size:508]), 'Unexpected UF2 extension/padding')
        numbers.add(num)
        regions.append((address,block[32:32+size]))
    return Image(regions)


def parse_block(image, address):
    need(address % 4 == 0 and image.word(address) == START, 'PICOBIN start')
    pos = address+4
    items = []
    for _ in range(160):
        header = image.word(pos)
        typ = header & 255
        size = (header >> 8) & (65535 if typ & 128 else 255)
        if typ == 255:
            need(size == (pos-address-4)//4 and image.word(pos+8) == END, 'PICOBIN tail')
            return {'address':address, 'items':items, 'next':(address+image.word(pos+4)) & 0xffffffff,
                    'tail':pos, 'end':pos+12}
        need(size > 0 and pos+size*4-address <= 0x280, 'PICOBIN item size')
        items.append({'type':typ, 'address':pos, 'header':header,
                      'data':image.read(pos,size*4)})
        pos += size*4
    raise ValueError('Excessive PICOBIN block')


def chain(image):
    base = image.regions[0][0]
    first = None
    for addr in range(base, base+4096, 4):
        try:
            if image.word(addr) == START:
                first = parse_block(image,addr)
                break
        except ValueError:
            continue
    need(first is not None, 'No first PICOBIN block')
    blocks, seen = [], set()
    block = first
    while block['address'] not in seen:
        need(len(blocks) < 8, 'Excessive metadata chain')
        blocks.append(block)
        seen.add(block['address'])
        block = parse_block(image,block['next'])
    need(block['address'] == first['address'], 'Metadata loop not closed at first block')
    return blocks


def one(block, typ):
    values = [i for i in block['items'] if i['type'] == typ]
    need(len(values) == 1, 'Missing/duplicate metadata item '+hex(typ))
    return values[0]


def signature(image, fingerprint):
    blocks = chain(image)
    signed = [b for b in blocks if any(i['type']==9 for i in b['items'])]
    need(len(signed) == 1 and signed[0] is blocks[-1], 'One final signed image required')
    b = signed[0]
    types = [i['type'] for i in b['items']]
    need(len(types) == len(set(types)) and set(types) <= {0x42,0x44,3,0x48,6,0x47,9,0x4b},
         'Unsupported signed metadata')
    image_type = one(b,0x42)
    need(len(image_type['data']) == 4 and image_type['header'] >> 16 == 0x1821,
         'RP2350 Secure ARM extra-security image required; no TBYB')
    lm, hd, sig, hv = [one(b,t) for t in (6,0x47,9,0x4b)]
    need(len(hd['data']) == 8 and hd['header'] >> 24 == 1, 'SHA256 definition')
    words = struct.unpack_from('<I',hd['data'],4)[0]
    need(words*4 == hd['address']+8-b['address'], 'Hash must cover complete preceding metadata')
    need(types[-3:] == [0x47,9,0x4b], 'Unsigned metadata after hash definition')
    need(len(sig['data']) == 132 and sig['header'] >> 24 == 1 and len(hv['data']) == 36,
         'Signature/hash size')
    count = (lm['header'] >> 24) & 127
    need(count > 0 and len(lm['data']) == 4+12*count, 'Load-map count')
    digest = hashlib.sha256()
    entries = []
    for i in range(count):
        source,target,size = struct.unpack_from('<3I',lm['data'],4+12*i)
        if source:
            if lm['header'] & 0x80000000:
                need(size >= target, 'Load-map absolute size underflow')
                size -= target
            else:
                source = (source+lm['address']) & 0xffffffff
            need(size > 0, 'Empty load entry')
            digest.update(image.read(source,size))
        else:
            digest.update(struct.pack('<I',size))
        need((source | target | size) % 4 == 0 and target+size <= 0x100000000,
             'Load-map alignment/overflow')
        entries.append((source,target,size))
    digest.update(image.read(b['address'],words*4))
    computed = digest.digest()
    need(computed == hv['data'][4:], 'Independently computed image hash mismatch')
    public, signature_bytes = sig['data'][4:68], sig['data'][68:]
    need(sha(public) == fingerprint.lower(), 'Unexpected signing key')
    key = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256K1(),b'\x04'+public)
    r,s = int.from_bytes(signature_bytes[:32],'big'),int.from_bytes(signature_bytes[32:],'big')
    key.verify(utils.encode_dss_signature(r,s),computed,ec.ECDSA(utils.Prehashed(hashes.SHA256())))
    return b,entries,computed.hex()


def check_ram(b, entries):
    need(entries[0] == (0,RAM_START,RAM_END-RAM_START), 'Full SRAM clear must be first')
    loads = entries[1:]
    need(loads and all(s and n and RAM_START <= t < t+n <= RAM_END for s,t,n in loads),
         'All code and data must load to SRAM')
    ordered = sorted((t,t+n) for _,t,n in loads)
    need(all(a[1] <= c[0] for a,c in zip(ordered,ordered[1:])), 'Overlapping RAM loads')
    ep = one(b,0x44)['data']
    vt = one(b,3)['data']
    need(len(ep) == 12 and len(vt) == 8, 'Entry/vector metadata shape')
    entry,sp = struct.unpack_from('<2I',ep,4)
    vector = struct.unpack_from('<I',vt,4)[0]
    need(entry & 1 and sp == 0x20040000 and vector == RAM_START, 'Entry/SP/vector policy')
    need(any(t <= (entry&~1) < t+n for _,t,n in loads), 'Entry not covered by load map')
    version = one(b,0x48)
    need(version['data'] == struct.pack('<4I', 0x02000448, 0x00010002,
                                         0x004e000b, 0x00000051),
         'Production version 1.2, rollback 11 and default rows 0x04e/0x051 required')
    return entry,loads


def verify_uf2(data):
    """Verify native picotool sealed UF2 directly; no debug/raw ELF is needed.

    Every flash page must be necessary for a signed load or the final signed
    metadata block. Uncovered bytes may only be canonical zero page padding.
    This prevents attaching arbitrary flash writes to an otherwise valid image.
    Exact RC5 build admission is additionally enforced by backend_core's local
    approved authenticated image digests, never a hash supplied next to the download.
    """
    packed=uf2(data)
    need(packed.regions[0][0]==FLASH_START,'Wallet partition base required')
    block,entries,digest=signature(packed,TRUSTED_KEY_FP)
    entry,loads=check_ram(block,entries)
    need(all(s==t-RAM_START+FLASH_START for s,t,n in loads),
         'Unexpected RC5 load-source mapping')
    sp,reset=struct.unpack('<2I',packed.read(FLASH_START,8))
    need(sp==0x20040000 and reset==entry,'Initial vector differs from signed entry policy')
    covered=[(s,s+n) for s,t,n in loads]+[(block['address'],block['end'])]
    for previous in chain(packed):
        need(any(a<=previous['address'] and previous['end']<=z for a,z in covered),
             'Metadata outside authenticated content')
    required_pages=set()
    for first,last in covered:
        need(FLASH_START<=first<last<=FLASH_END,'Authenticated span outside wallet')
        required_pages.update(range(first&~255,(last+255)&~255,256))
    need({a for a,_ in packed.regions}==required_pages,'Unexpected or missing flash pages')
    for address,payload in packed.regions:
        for offset,value in enumerate(payload):
            at=address+offset
            need(not value or any(a<=at<z for a,z in covered),'Nonzero unsigned padding')
    return {'uf2_sha256':sha(data),'independent_image_digest':digest,
            'entry':entry,'rollback_epoch':11,'pages':tuple(packed.regions)}
