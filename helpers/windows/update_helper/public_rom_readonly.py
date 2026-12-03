# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Read-only public ROM/OTP adapter derived from the audited WinUSB transport.

Packets follow pico-sdk boot/picoboot.h and picotool 2.3.1 connection.c.
The ROM remains the authority for NSBOOT partition permissions.
"""
from __future__ import annotations

import ctypes as C
import os
import struct
import subprocess
import xml.etree.ElementTree as ET


GUID = '{BC7398C1-73CD-4CB7-98B8-913A8FCA7BF6}'
MAGIC = 0x431fd10b
SECTOR = 4096
PAGE = 256


class TransportError(RuntimeError):
    pass


def need(ok):
    if not ok:
        raise TransportError('PICOBOOT transport or device state differs')


class Interface(C.Structure):
    _fields_ = [('length', C.c_ubyte), ('descriptor_type', C.c_ubyte),
                ('number', C.c_ubyte), ('alternate', C.c_ubyte),
                ('endpoints', C.c_ubyte), ('class_code', C.c_ubyte),
                ('subclass', C.c_ubyte), ('protocol', C.c_ubyte), ('string', C.c_ubyte)]


class Pipe(C.Structure):
    _fields_ = [('type', C.c_int), ('id', C.c_ubyte),
                ('packet_size', C.c_ushort), ('interval', C.c_ubyte)]


def interface_path() -> str:
    proc = subprocess.run([str(__import__('pathlib').Path(os.environ['SystemRoot'])/'System32/pnputil.exe'), '/enum-interfaces', '/enabled', '/format', 'xml'],
                          capture_output=True, timeout=15, check=False,
                           creationflags=subprocess.CREATE_NO_WINDOW)
    need(proc.returncode == 0 and proc.stdout.startswith(b'<?xml '))
    kernel = C.WinDLL('kernel32', use_last_error=True, winmode=0x800)
    kernel.GetACP.restype = C.c_uint32
    codepage = kernel.GetACP()
    need(codepage in (1252, 65001))
    tree = ET.fromstring(proc.stdout.decode('cp' + str(codepage), 'strict'))
    instances, paths = set(), []
    for node in tree.findall('Interface'):
        instance = (node.findtext('DeviceInstanceId') or '').upper()
        path = node.get('Path', '')
        guid = (node.findtext('ClassGuid') or node.get('ClassGuid') or '').upper()
        if (instance.isascii() and path.isascii()
                and instance.startswith('USB\\VID_2E8A&PID_000F&MI_01\\')
                and 'VID_2E8A&PID_000F&MI_01' in path.upper()):
            instances.add(instance)
            if guid == GUID:
                paths.append(path)
    need(len(instances) == len(paths) == 1)
    return paths[0]


class WinUsbPicoboot:
    def __init__(self):
        need(os.name == 'nt')
        self.kernel = C.WinDLL('kernel32', use_last_error=True, winmode=0x800)
        self.usb = C.WinDLL('winusb', use_last_error=True, winmode=0x800)
        k, u = self.kernel, self.usb
        k.CreateFileW.argtypes = [C.c_wchar_p, C.c_uint32, C.c_uint32, C.c_void_p,
                                  C.c_uint32, C.c_uint32, C.c_void_p]
        k.CreateFileW.restype = C.c_void_p
        k.CloseHandle.argtypes = [C.c_void_p]
        u.WinUsb_Initialize.argtypes = [C.c_void_p, C.POINTER(C.c_void_p)]
        u.WinUsb_Free.argtypes = [C.c_void_p]
        u.WinUsb_QueryInterfaceSettings.argtypes = [C.c_void_p, C.c_ubyte, C.POINTER(Interface)]
        u.WinUsb_QueryPipe.argtypes = [C.c_void_p, C.c_ubyte, C.c_ubyte, C.POINTER(Pipe)]
        u.WinUsb_SetPipePolicy.argtypes = [C.c_void_p, C.c_ubyte, C.c_uint32, C.c_uint32, C.c_void_p]
        u.WinUsb_WritePipe.argtypes = [C.c_void_p, C.c_ubyte, C.c_void_p, C.c_uint32, C.POINTER(C.c_uint32), C.c_void_p]
        u.WinUsb_ReadPipe.argtypes = [C.c_void_p, C.c_ubyte, C.c_void_p, C.c_uint32, C.POINTER(C.c_uint32), C.c_void_p]
        self.handle = k.CreateFileW(interface_path(), 0xC0000000, 0, None, 3, 0x40000000, None)
        need(self.handle not in (None, C.c_void_p(-1).value))
        self.connection = C.c_void_p()
        try:
            need(u.WinUsb_Initialize(self.handle, C.byref(self.connection)))
            descriptor = Interface()
            need(u.WinUsb_QueryInterfaceSettings(self.connection, 0, C.byref(descriptor)))
            need((descriptor.length, descriptor.descriptor_type, descriptor.number,
                  descriptor.alternate, descriptor.endpoints, descriptor.class_code,
                  descriptor.subclass, descriptor.protocol) == (9, 4, 1, 0, 2, 0xff, 0, 0))
            endpoints = {}
            for index in range(2):
                pipe = Pipe()
                need(u.WinUsb_QueryPipe(self.connection, 0, index, C.byref(pipe)))
                need(pipe.type == 2 and pipe.packet_size == 64)
                direction = 'in' if pipe.id & 0x80 else 'out'
                need(direction not in endpoints)
                endpoints[direction] = pipe.id
            need(endpoints == {'out': 0x03, 'in': 0x84})
            self.endpoints = endpoints
            timeout = C.c_uint32(10000)
            for endpoint in endpoints.values():
                need(u.WinUsb_SetPipePolicy(self.connection, endpoint, 3, 4, C.byref(timeout)))
            self.token = 0
            self.exclusive = False
        except BaseException:
            self.close()
            raise

    def close(self):
        if getattr(self, 'connection', C.c_void_p()).value:
            self.usb.WinUsb_Free(self.connection)
            self.connection = C.c_void_p()
        if getattr(self, 'handle', None) not in (None, C.c_void_p(-1).value):
            self.kernel.CloseHandle(self.handle)
            self.handle = None

    def _pipe(self, direction: str, data: bytes | int) -> bytes:
        length = data if isinstance(data, int) else len(data)
        buf = (C.c_ubyte * max(1, length))()
        if isinstance(data, bytes):
            C.memmove(buf, data, length)
        moved = C.c_uint32()
        fn = self.usb.WinUsb_ReadPipe if direction == 'in' else self.usb.WinUsb_WritePipe
        need(fn(self.connection, self.endpoints[direction], buf, length, C.byref(moved), None))
        need(moved.value == length)
        return bytes(buf[:length]) if direction == 'in' else b''

    def _command(self, opcode: int, args: bytes = b'', payload: bytes = b'', read_len: int = 0) -> bytes:
        allowed = (
            (opcode == 0x01 and args in (b'\x00', b'\x01') and read_len == 0) or
            (opcode == 0x8b and read_len == 256 and args in
             tuple(struct.pack('<BBHIII', kind, 0, 0, mask, 0, 0)
                   for kind, mask in ((1, 0x4f), (2, 0x31)))) or
            (opcode == 0x8c and (args, read_len) in
             tuple((struct.pack('<HHB', row, count, ecc), count*(2 if ecc else 4))
                   for row, count, ecc in ((0x48,12,0),(0x55,1,0),(0xf82,4,0),(0x55,1,1), (0x80,16,1),(0x90,16,1),(0xa0,16,1),(0xb0,16,1))))
        )
        need(allowed and not payload)
        self.token += 1
        packet = struct.pack('<IIBBHI', MAGIC, self.token, opcode, len(args), 0,
                             len(payload) or read_len) + args.ljust(16, b'\0')
        need(len(packet) == 32)
        self._pipe('out', packet)
        result = self._pipe('in', read_len) if read_len else b''
        if payload:
            self._pipe('out', payload)
        # PICOBOOT uses a zero-length ACK on the opposite endpoint. WinUSB
        # requests one byte and reports an actual transfer length of zero.
        direction = 'out' if opcode & 0x80 else 'in'
        buf = (C.c_ubyte * 1)()
        moved = C.c_uint32()
        fn = self.usb.WinUsb_WritePipe if direction == 'out' else self.usb.WinUsb_ReadPipe
        need(fn(self.connection, self.endpoints[direction], buf, 1, C.byref(moved), None))
        # WinUSB may report the requested one-byte handshake rather than the
        # zero-length USB packet seen by libusb (as in the existing reader).
        need(moved.value in (0, 1) and (moved.value == 0 or buf[0] == 0))
        return result

    def exclusive_access(self, enabled: bool):
        self._command(0x01, bytes([1 if enabled else 0]))
        self.exclusive = enabled

    def get_info(self, kind: int, mask: int) -> tuple[int, ...]:
        need(kind in (1, 2) and mask in (0x4f, 0x31))
        data = self._command(0x8b, struct.pack('<BBHIII', kind, 0, 0, mask, 0, 0), read_len=256)
        return struct.unpack('<64I', data)
