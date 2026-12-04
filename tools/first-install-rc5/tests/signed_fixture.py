# Copyright 2026 Crystallwallet UG (haftungsbeschrÃ¤nkt) Â· TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Synthetic keys, ARM images and memory-only target. Never enumerates USB."""
import contextlib
from dataclasses import replace
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from update_helper import backend_core as b, signed_image as image
from cryptography.hazmat.primitives import hashes,serialization
from cryptography.hazmat.primitives.asymmetric import ec,utils


def elf(regions, symbols=False):
    n=len(regions);data=bytearray(52+32*n)
    ident=b'\x7fELF\x01\x01\x01'+bytes(9)
    headers=[]
    for addr,payload in regions:
        off=len(data);data+=payload
        headers.append(struct.pack('<8I',1,off,addr,addr,len(payload),len(payload),5,4))
    shoff=0;shnum=0
    if symbols:
        strings=b'\0__ram_text_start__\0__bw_ram_ro_end\0__bw_ns_code_start\0'
        st_off=len(data);data+=strings
        syms=b''.join(struct.pack('<IIIBBH',strings.index(name),value,0,0,0,0)
                      for name,value in ((b'__ram_text_start__',image.RAM_START),
                                         (b'__bw_ram_ro_end',image.RAM_START+128),
                                         (b'__bw_ns_code_start',0x20040000)))
        sy_off=len(data);data+=syms;shoff=len(data);shnum=3
        data+=bytes(40)
        data+=struct.pack('<10I',0,3,0,0,st_off,len(strings),0,0,1,0)
        data+=struct.pack('<10I',0,2,0,0,sy_off,len(syms),1,0,4,16)
    data[:52]=ident+struct.pack('<HHIIIIIHHHHHH',2,40,1,image.RAM_START+129,52,shoff,0,52,32,n,40,shnum,0)
    data[52:52+32*n]=b''.join(headers)
    return bytes(data)


def make_package(directory,key):
    ram=image.RAM_START; block=ram+32; signed_at=ram+256
    initial=bytearray(256)
    struct.pack_into('<2I',initial,0,0x20040000,ram+129)
    struct.pack_into('<5I',initial,32,image.START,0x18210142,0x000001ff,0,image.END)
    ns=bytes(4096)
    raw=elf([(ram,bytes(initial)),(0x20040000,ns)],True)
    patched=bytearray(initial);patched[36]=0x7f
    struct.pack_into('<I',patched,44,signed_at-block)
    meta=bytearray(struct.pack('<I',image.START))
    meta+=struct.pack('<I',0x18210142)
    meta+=struct.pack('<3I',0x344,ram+129,0x20040000)
    meta+=struct.pack('<2I',0x203,ram)
    meta+=struct.pack('<4I',0x02000448,0x00010002,0x004e000b,0x51)
    lm=signed_at+len(meta)
    meta+=struct.pack('<I',0x03000a06)
    meta+=struct.pack('<3I',0,ram,image.RAM_END-ram)
    meta+=struct.pack('<3I',(ram-lm)&0xffffffff,ram,256)
    meta+=struct.pack('<3I',(0x20040000-lm)&0xffffffff,0x20040000,4096)
    meta+=struct.pack('<2I',0x01000247,(len(meta)+8)//4)
    digest=hashlib.sha256(struct.pack("<I",image.RAM_END-ram)+bytes(patched)+ns+meta).digest()
    sig=key.sign(digest,ec.ECDSA(utils.Prehashed(hashes.SHA256())))
    r,s=utils.decode_dss_signature(sig)
    pub=key.public_key().public_bytes(serialization.Encoding.X962,serialization.PublicFormat.UncompressedPoint)[1:]
    meta+=struct.pack('<I',0x01002109)+pub+r.to_bytes(32,'big')+s.to_bytes(32,'big')
    meta+=struct.pack('<I',0x94b)+digest
    meta+=struct.pack('<3I',((len(meta)-4)//4)<<8|255,(block-signed_at)&0xffffffff,image.END)
    regions=[(ram,bytes(patched)),(signed_at,bytes(meta)),(0x20040000,ns)]
    signed=elf(regions)
    pages={}
    for address,data in regions:
        for i,value in enumerate(data):
            a=address-ram+b.START+i;p=a&~255
            pages.setdefault(p,bytearray(256))[a-p]=value
    uf2=bytearray();count=len(pages)
    for num,(address,payload) in enumerate(sorted(pages.items())):
        row=bytearray(512)
        struct.pack_into('<8I',row,0,0x0a324655,0x9e5d5157,0x2000,address,256,num,count,image.FAMILY)
        row[32:288]=payload;struct.pack_into('<I',row,508,0x0ab16f30);uf2+=row
    (directory/b.FIRMWARE_NAME).write_bytes(bytes(uf2))
    return b.sha(pub)


