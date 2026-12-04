# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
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



def snapshot(fp):
    serial='1234567890ABCDEF'
    w=(11,0x4f,0,0x90abcdef,0x12345678,7,0,0xc00,0xff0200,0,0,0)+(0,)*52
    rows={**{r:0xa00 for r in range(0x48,0x4b)},**{r:0xc03 for r in range(0x4b,0x4e)},
          **{r:507 for r in range(0x4e,0x51)},**{r:0 for r in range(0x51,0x54)},
          0x55:0,0xf82:0,0xf83:0x1c1c1c,0xf84:0,0xf85:0x1d1d1d}
    return b.DeviceSnapshot(serial,w,b.PT_WORDS+(0,)*(64-len(b.PT_WORDS)),
                            tuple(sorted(rows.items())),(fp,'0'*64,'0'*64,'0'*64),9)


class MemoryTransport:
    def __init__(self,root,state):
        self.root=root;self.state=state;self.wallet=bytes([0xa5])*(b.END-b.START)
        self.writes=0;self.reads=0;self.samples=0;self.fail_write=False;self.bad_readback=False
    @contextlib.contextmanager
    def session(self):yield
    def journal_root(self):return self.root/'journal'
    def snapshot(self):self.samples+=1;return self.state
    def read_wallet(self,serial):
        self.reads+=1
        return (b'X'+self.wallet[1:]) if self.bad_readback and self.writes else self.wallet
    def write_verified_package(self,package,serial):
        self.writes+=1
        if self.fail_write:raise IOError('synthetic interrupted write')
        self.wallet=b.expected_wallet(self.wallet,package.pages)


class BackendTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name)
        self.key=ec.generate_private_key(ec.SECP256K1())
        self.fp=make_package(self.root,self.key)
        self.pin=patch.object(image,'TRUSTED_KEY_FP',self.fp);self.pin.start()
        self.allow=patch.object(b,'APPROVED_IMAGE_DIGESTS',frozenset({image.verify_uf2((self.root/b.FIRMWARE_NAME).read_bytes())['independent_image_digest']}));self.allow.start()
        self.t=MemoryTransport(self.root,snapshot(self.fp))
    def tearDown(self):self.allow.stop();self.pin.stop();self.tmp.cleanup()
    def test_real_signatures_and_positive_transaction(self):
        p=b.prepare(self.root,self.t)
        self.assertEqual(self.t.writes,0)
        result=b.execute(p,p.confirmation_text,self.t)
        self.assertEqual(result.status,'VERIFIED_NO_RESET')
        self.assertEqual(self.t.writes,1)
        self.assertGreaterEqual(self.t.samples,8)
        self.assertEqual(self.t.wallet[-4096:],bytes([0xa5])*4096)
    def test_wrong_trust_anchor_rejected_before_usb(self):
        with patch.object(image,'TRUSTED_KEY_FP','0'*64), self.assertRaises(b.UpdateError):b.prepare(self.root,self.t)
        self.assertEqual(self.t.samples,0)
    def test_unapproved_exact_build_no_usb(self):
        with patch.object(b,'APPROVED_IMAGE_DIGESTS',frozenset()), self.assertRaises(b.UpdateError):
            b.prepare(self.root,self.t)
        self.assertEqual(self.t.samples,0)
    def test_uf2_tamper_rejected_even_with_permissive_test_catalogue(self):
        path=self.root/b.FIRMWARE_NAME;data=bytearray(path.read_bytes());data[100]^=1;path.write_bytes(data)
        with patch.object(b,'APPROVED_IMAGE_DIGESTS',frozenset({b.sha(data)})), self.assertRaises(b.UpdateError):
            b.prepare(self.root,self.t)
        self.assertEqual(self.t.samples,0)
    def test_secureboot_and_key_and_layout_rejected(self):
        s=self.t.state
        w=list(s.sys_words);w[5]=6
        for bad in (replace(s,sys_words=tuple(w)),replace(s,key_hashes=('0'*64,)*4),
                    replace(s,partition_words=(0,)*64),replace(s,rollback_floor=12)):
            self.t.state=bad
            with self.assertRaises(b.UpdateError):b.prepare(self.root,self.t)
        self.assertEqual(self.t.writes,0)
    def test_wrong_confirmation_and_changed_target(self):
        p=b.prepare(self.root,self.t)
        with self.assertRaises(b.UpdateError):b.execute(p,'yes',self.t)
        self.t.state=replace(self.t.state,serial='1234567890ABCDE0')
        with self.assertRaises(b.UpdateError):b.execute(p,p.confirmation_text,self.t)
        self.assertEqual(self.t.writes,0)
    def test_changed_files_after_prepare(self):
        p=b.prepare(self.root,self.t);(self.root/b.FIRMWARE_NAME).write_bytes(b'changed')
        with self.assertRaises(b.UpdateError):b.execute(p,p.confirmation_text,self.t)
        self.assertEqual(self.t.writes,0)
    def test_interrupted_write_stays_unknown_and_blocks_retry(self):
        p=b.prepare(self.root,self.t);self.t.fail_write=True
        with self.assertRaises(b.UpdateError) as caught:b.execute(p,p.confirmation_text,self.t)
        self.assertTrue(caught.exception.write_may_have_started)
        self.assertEqual(caught.exception.status,'UNKNOWN_STOP_NO_RETRY_NO_RESET')
        self.t.fail_write=False
        with self.assertRaises(b.UpdateError):b.execute(p,p.confirmation_text,self.t)
        self.assertEqual(self.t.writes,1)
    def test_previous_epoch_pending_blocks_new_update(self):
        p=b.prepare(self.root,self.t)
        self.t.journal_root().mkdir(parents=True,exist_ok=True)
        (self.t.journal_root()/(self.t.state.serial+'-E10.pending')).write_text('interrupted')
        with self.assertRaises(b.UpdateError):b.execute(p,p.confirmation_text,self.t)
        self.assertEqual(self.t.writes,0)
    def test_bad_readback_never_success(self):
        p=b.prepare(self.root,self.t);self.t.bad_readback=True
        with self.assertRaises(b.UpdateError) as caught:b.execute(p,p.confirmation_text,self.t)
        self.assertTrue(caught.exception.write_may_have_started)
    def test_uf2_extra_unsigned_page_rejected(self):
        p=b.verify_package(self.root)
        uf=bytearray(p.uf2);block=bytearray(uf[:512]);struct.pack_into('<I',block,12,b.END-256)
        uf+=block
        count=len(uf)//512
        for n in range(count):struct.pack_into('<2I',uf,n*512+20,n,count)
        with self.assertRaises(ValueError):image.verify_uf2(bytes(uf))


if __name__=='__main__':unittest.main()
