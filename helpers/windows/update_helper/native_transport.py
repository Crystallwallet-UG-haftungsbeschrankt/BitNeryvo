# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Fixed, hash-pinned native adapter. No user-supplied executable or shell.

No device is opened by construction. The two native dependencies must be bundled
with the application under native/, with their redistribution notices. A release
package cannot supply, replace or select these tools. Missing tools fail closed.
"""
from __future__ import annotations

import contextlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from .backend_core import (DeviceSnapshot,UpdateError,VerifiedPackage,need,regular_bytes,sha,
                          START,END,verify_package,validate_target)
from .public_rom_readonly import WinUsbPicoboot

PINS={
    'picotool-reader.exe':'cc6024ab4b75279c2079f74cab2a351df75659ecf7e605cc136f0ec14351ca19',
    'picotool-protected-writer.exe':'875c9407e2b2cdddd77573fcc85bb6f5996fecf238fcf377bb4a98df942d33f5',
}


class NativeTransport:
    def __init__(self):
        need(os.name=='nt','The native updater requires Windows')
        self.native=Path(__file__).resolve().parent/'native'
        self._active=False
        self._serial=None
        for name in PINS:self._tool(name)

    def _tool(self,name):
        need(name in PINS,'Unknown native capability')
        path=self.native/name
        try:
            need(sha(regular_bytes(path,16*1024*1024))==PINS[name], 'Native tool hash mismatch: '+name)
        except OSError as e:
            raise UpdateError('Required reviewed native component is not installed: '+name) from e
        return path

    def journal_root(self):
        base=os.environ.get('LOCALAPPDATA')
        need(bool(base),'Windows user data directory unavailable')
        return Path(base)/'BitNeryvo'/'FirmwareUpdater'

    @contextlib.contextmanager
    def session(self):
        import msvcrt
        need(not self._active,'Updater session is already active')
        root=self.journal_root()
        root.mkdir(parents=True,exist_ok=True)
        for p in (root,*root.parents):
            need(not p.is_symlink() and not getattr(p.lstat(),'st_file_attributes',0)&0x400,
                 'Unsafe updater directory')
        lock=root/'updater.lock'
        if lock.exists():regular_bytes(lock,1)
        with lock.open('a+b') as stream:
            if stream.tell()==0:stream.write(b'0');stream.flush()
            stream.seek(0)
            try:msvcrt.locking(stream.fileno(),msvcrt.LK_NBLCK,1)
            except OSError as e:raise UpdateError('Another updater owns this session') from e
            self._active=True
            try:yield
            finally:
                self._active=False
                self._serial=None
                stream.seek(0);msvcrt.locking(stream.fileno(),msvcrt.LK_UNLCK,1)

    def snapshot(self):
        need(self._active,'A locked updater session is required')
        usb=WinUsbPicoboot()
        try:
            usb.exclusive_access(True)
            w=usb.get_info(1,0x4f)
            pt=usb.get_info(2,0x31)
            rows={}
            for row,count in ((0x48,12),(0x55,1),(0xf82,4)):
                raw=usb._command(0x8c,struct.pack('<HHB',row,count,0),read_len=count*4)
                rows.update(zip(range(row,row+count),struct.unpack('<'+'I'*count,raw)))
            ecc=usb._command(0x8c,struct.pack('<HHB',0x55,1,1),read_len=2)
            need(ecc==b'\0\0','Unsupported ECC rollback/key-revocation policy')
            # Public boot-key HASHES only. If permanent policy prevents these
            # reads, refuse; never unlock, infer, or provision a missing key.
            keys=tuple(usb._command(0x8c,struct.pack('<HHB',0x80+16*i,16,1),
                                  read_len=32).hex() for i in range(4))
            first=[rows[r] for r in range(0x4e,0x51)]
            floor=((first[0]&first[1])|(first[1]&first[2])|(first[2]&first[0])).bit_length()
            serial=f'{w[4]:08X}{w[3]:08X}'
            if self._serial is not None:need(serial==self._serial,'Device switched during session')
            self._serial=serial
            usb.exclusive_access(False)
            return DeviceSnapshot(serial,w,pt,tuple(sorted(rows.items())),keys,floor)
        finally:
            usb.close()  # Never reset/release on failure.

    def _run(self,name,args):
        need(self._active,'No native operation outside locked transaction')
        path=self._tool(name)
        result=subprocess.run([str(path),*args],stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE,stderr=subprocess.PIPE,
                              timeout=120,check=False,creationflags=0x08000000,
                              cwd=str(self.native))
        need(result.returncode==0,'Native operation failed; do not retry or restart')

    def read_wallet(self,serial):
        need(self._active and serial==self._serial,'Unbound native read')
        with tempfile.TemporaryDirectory(prefix='read-',dir=self.journal_root()) as tmp:
            path=Path(tmp)/'wallet.bin'
            self._run('picotool-reader.exe',['save','-r',f'{START:08x}',f'{END:08x}',
                                          str(path),'-t','bin','--ser',serial])
            data=regular_bytes(path,END-START)
            need(len(data)==END-START,'Incomplete wallet readback')
            return data

    def write_verified_package(self,package,serial):
        need(self._active and serial==self._serial,'Unbound native write')
        need(type(package) is VerifiedPackage and verify_package(package.directory)==package,
             'Native writer requires the complete authenticated release package')
        need(validate_target(self.snapshot()).serial==serial,'Target changed at native gate')
        data=package.uf2
        # Called only by the authenticated core after its repeated state checks.
        # The writer is the exact reviewed protected-range loader, not a generic
        # executable provided by the release author or the user.
        with tempfile.TemporaryDirectory(prefix='write-',dir=self.journal_root()) as tmp:
            path=Path(tmp)/'firmware.signed.uf2'
            with path.open('xb') as f:f.write(data);f.flush();os.fsync(f.fileno())
            need(regular_bytes(path,4*1024*1024)==data,'Write snapshot changed')
            self._run('picotool-protected-writer.exe',['load','-v',str(path),'-t','uf2','--ser',serial])
