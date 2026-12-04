"""Native WinUSB read-only first-MiB extension of the reviewed public reader.

PICOBOOT READ=0x84, address+size command follows picotool 2.3.1
picoboot_connection.c/picoboot.h. The public reader has no write capability.
"""
import ctypes as C
import struct
from update_helper.public_rom_readonly import WinUsbPicoboot, MAGIC, need

BASE, END, SECTOR = 0x10000000, 0x10100000, 4096


class BoundedReader(WinUsbPicoboot):
    def __enter__(self):
        try:
            self.exclusive_access(True)
            self._read_mode = False
            return self
        except BaseException:
            self.close()
            raise

    def __exit__(self, kind, value, traceback):
        try:
            if kind is None:
                self.exclusive_access(False)
        finally:
            # Failure: no retry, interface-reset or reboot to recover the pipe.
            self.close()

    def identity(self):
        need(self.handle is not None and self.connection.value and self.exclusive)
        # Entire public SYS_INFO and resident PT_INFO snapshots, on this handle.
        # This checks continuity only, not product authentication.
        return (self.handle, self.connection.value,
                self.get_info(1, 0x4f), self.get_info(2, 0x31))

    def read_sector(self, address):
        need(type(address) is int and BASE <= address <= END-SECTOR and
             address % SECTOR == 0 and self.exclusive and
             self.handle is not None and self.connection.value)
        if not getattr(self, '_read_mode', False):
            self.token += 1
            self._pipe('out', struct.pack('<IIBBHI', MAGIC, self.token, 0x07, 0, 0, 0) + b'\0' * 16)
            buf = (C.c_ubyte * 1)()
            moved = C.c_uint32()
            need(self.usb.WinUsb_ReadPipe(self.connection, self.endpoints['in'],
                                         buf, 1, C.byref(moved), None))
            need(moved.value in (0, 1) and (moved.value == 0 or buf[0] == 0))
            self._read_mode = True
        self.token += 1
        packet = struct.pack('<IIBBHI', MAGIC, self.token, 0x84, 8, 0, SECTOR)
        packet += struct.pack('<II', address, SECTOR) + b'\0' * 8
        self._pipe('out', packet)
        data = self._pipe('in', SECTOR)
        # Read-command ACK is the zero-length OUT transfer used by public reader.
        buf = (C.c_ubyte * 1)()
        moved = C.c_uint32()
        need(self.usb.WinUsb_WritePipe(self.connection, self.endpoints['out'],
                                      buf, 1, C.byref(moved), None))
        need(moved.value in (0, 1) and (moved.value == 0 or buf[0] == 0))
        need(len(data) == SECTOR)
        return data


class _QualifiedStager(BoundedReader):
    """Internal native command sender; no public constructor/export/CLI wiring.

    Only the package-derived fixed command compiler is used by the internal
    transaction. Public stage() remains blocked pending live prerequisite code.
    """
    def _send_staging_command(self, command):
        from .protocol import Command
        need(type(command) is Command and self.exclusive and self.handle is not None
             and self.connection.value)
        if command.opcode in (0x06, 0x07):
            need(command.args == b'' and command.payload == b'')
        else:
            need(command.opcode in (0x03, 0x05) and len(command.args) == 8)
            address, count = struct.unpack('<II', command.args)
            alignment = SECTOR if command.opcode == 0x03 else 256
            need(BASE <= address <= END-alignment and address % alignment == 0
                 and count == alignment and len(command.payload) == (256 if command.opcode == 0x05 else 0))
        self.token += 1
        self._pipe('out', command.packet(self.token))
        if command.payload:
            self._pipe('out', command.payload)
        buf = (C.c_ubyte * 1)()
        moved = C.c_uint32()
        need(self.usb.WinUsb_ReadPipe(self.connection, self.endpoints['in'],
                                     buf, 1, C.byref(moved), None))
        need(moved.value in (0, 1) and (moved.value == 0 or buf[0] == 0))
        self._read_mode = command.opcode == 0x07
