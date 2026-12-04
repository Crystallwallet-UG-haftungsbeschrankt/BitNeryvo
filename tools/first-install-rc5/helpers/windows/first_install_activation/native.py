"""Narrow RP2350 OTP transport; internal qualification candidate only.

Wire format: pico-sdk boot/picoboot.h PC_OTP_READ/WRITE, picoboot_otp_cmd.
No arbitrary address, payload, force, repair, resume, or reboot API is added.
"""
import ctypes as C
import struct
from first_install_staging.native import BoundedReader
from first_install_workflow.core import PUBLIC_ROWS, otp_operations
from update_helper.public_rom_readonly import MAGIC, need


class _ActivationTransport(BoundedReader):
    def _otp(self, row, encoded=False, operation=None):
        need(self.exclusive and self.handle is not None and self.connection.value)
        need(type(row) is int and row in PUBLIC_ROWS)
        need(not encoded or 0x80 <= row < 0xc0)
        if operation is not None:
            need(operation in otp_operations() and operation.row == row and
                 operation.encoded == encoded)
        size = 2 if encoded else 4
        opcode = 0x8c if operation is None else 0x0d
        args = struct.pack('<HHB', row, 1, int(encoded))
        self.token += 1
        self._pipe('out', struct.pack('<IIBBHI', MAGIC, self.token, opcode, 5, 0, size)
                   + args.ljust(16, b'\0'))
        if operation is None:
            result = self._pipe('in', size)
        else:
            self._pipe('out', operation.value.to_bytes(size, 'little'))
            result = b''
        buf, moved = (C.c_ubyte * 1)(), C.c_uint32()
        fn = self.usb.WinUsb_WritePipe if operation is None else self.usb.WinUsb_ReadPipe
        endpoint = self.endpoints['out' if operation is None else 'in']
        need(fn(self.connection, endpoint, buf, 1, C.byref(moved), None))
        need(moved.value in (0, 1) and (moved.value == 0 or buf[0] == 0))
        return int.from_bytes(result, 'little') if operation is None else None

    def public_rows(self):
        return {r: self._otp(r) for r in PUBLIC_ROWS}

    def key_ecc(self):
        # Actual independent ROM ECC reads; not a host truncation of RAW22.
        return {r: self._otp(r, True) for r in range(0x80, 0xc0)}

    def _apply_fixed_operation(self, operation):
        need(operation in otp_operations())
        return self._otp(operation.row, operation.encoded, operation)
