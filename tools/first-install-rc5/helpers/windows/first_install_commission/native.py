"""One exclusive native session; exact staging/OTP capabilities reused."""
import ctypes as C
import struct
from first_install_activation.native import _ActivationTransport
from first_install_staging.native import _QualifiedStager
from first_install_staging.protocol import classify_factory_sectors
from first_install_staging.protocol import Command
from update_helper.public_rom_readonly import MAGIC, TransportError, need


def _phase_error(phase, address, cause):
    location = f'0x{address:08X}' if address is not None else 'none'
    error = TransportError(f'{phase} address={location}: {type(cause).__name__}: {cause}')
    error.phase, error.address = phase, address
    code = getattr(C, 'get_last_error', lambda: 0)()
    error.winerror = code if code else None
    return error


class CommissionDevice(_ActivationTransport, _QualifiedStager):
    def _retained_handle(self):
        # A Windows handle cannot silently rebind to another USB device. Do
        # not issue GET_INFO while XIP is exited: Picotool's erase/write path
        # sends only the bounded flash commands until command-XIP is restored.
        need(self.exclusive and self.handle is not None and self.connection.value and
             (self.handle, self.connection.value) == self.commission_identity[:2])

    def factory_scan(self, plan=None):
        # Fixed complete scan, in-memory only. No public arbitrary read API.
        self.read_sector(0x10000000)  # Enter command-XIP via existing adapter.
        def sectors():
            for address in range(0x10000000, 0x11000000, 4096):
                need(self.exclusive and self.handle is not None and self.connection.value)
                self.token += 1
                self._pipe('out', struct.pack('<IIBBHI',MAGIC,self.token,0x84,8,0,4096)
                           +struct.pack('<II',address,4096)+b'\0'*8)
                data = self._pipe('in',4096)
                buf,moved=(C.c_ubyte*1)(),C.c_uint32()
                need(self.usb.WinUsb_WritePipe(self.connection,self.endpoints['out'],buf,1,C.byref(moved),None))
                need(moved.value in (0,1) and (moved.value==0 or buf[0]==0))
                yield data
        return classify_factory_sectors(sectors(), plan)

    def erase_factory_16mib(self):
        """Erase exactly 4096 sectors on the retained exclusive handle.

        Caller owns the separate consent, durable mutation lock and journal.
        No public address or payload parameter is accepted.
        """
        phase, address = 'PRE_EXIT_IDENTITY', None
        try:
            need(self.identity() == self.commission_identity)
            phase = 'EXIT_XIP'
            self._send_staging_command(Command(0x06, b''))
            for address in range(0x10000000, 0x11000000, 4096):
                phase = 'ERASE_SECTOR'
                self._retained_handle()
                self.token += 1
                command = Command(0x03, struct.pack('<II', address, 4096))
                self._pipe('out', command.packet(self.token))
                buf, moved = (C.c_ubyte * 1)(), C.c_uint32()
                need(self.usb.WinUsb_ReadPipe(self.connection, self.endpoints['in'],
                                             buf, 1, C.byref(moved), None))
                need(moved.value in (0, 1) and (moved.value == 0 or buf[0] == 0))
                self._read_mode = False
            phase, address = 'ENTER_CMD_XIP', None
            self._send_staging_command(Command(0x07, b''))
        except BaseException as exc:
            if hasattr(exc, 'phase'):
                raise
            raise _phase_error(phase, address, exc) from exc

    def _send_staging_command(self, command):
        # Same exclusive OS handle for every command; no GET_INFO while XIP is
        # exited. Core verifies public identity/policy before and after writes.
        phase = {3:'STAGE_ERASE', 5:'STAGE_PROGRAM', 6:'EXIT_XIP',
                 7:'ENTER_CMD_XIP'}.get(command.opcode, 'STAGE_COMMAND')
        address = struct.unpack('<I', command.args[:4])[0] if command.opcode in (3,5) else None
        try:
            self._retained_handle()
            return super()._send_staging_command(command)
        except BaseException as exc:
            raise _phase_error(phase, address, exc) from exc
