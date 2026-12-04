"""Fixed packet compiler, shared by offline tests and gated native execution.

No generic write(address, bytes) method. Inputs originate only in verify_set.
Source: pico-sdk 2.1.1 boot/picoboot.h; picotool 2.3.1 connection.c.
"""
from dataclasses import dataclass
import hashlib
import struct
from .core import BASE, SIZE, SECTOR, need, verified_plan, signature, StagingBlocked

FACTORY_SIZE = 16 * 1024 * 1024
FACTORY_SHA256 = '05a99f68a4999d356654e78d44dfeadd31c27119597c624f6722ed635b908a06'


@dataclass(frozen=True)
class Command:
    opcode: int
    args: bytes
    payload: bytes = b''

    def packet(self, token):
        need(type(token) is int and 0 < token <= 0xffffffff, 'Invalid command token')
        return (struct.pack('<IIBBHI', 0x431fd10b, token, self.opcode,
                            len(self.args), 0, len(self.payload)) + self.args.ljust(16, b'\0'))


def _commands(plan):
    # Explicit sector writes use the exact authenticated plan, including filler.
    # Keep B's first sector until last, but never refresh resident PT or reboot.
    for index in (*range(1, SIZE // SECTOR), 0):
        address, data = plan.sectors[index]
        yield Command(0x06, b'')  # EXIT_XIP before erase/program
        yield Command(0x03, struct.pack('<II', address, SECTOR))
        # 256-byte programming avoids depending on multi-page ROM buffering.
        for offset in range(0, SECTOR, 256):
            yield Command(0x05, struct.pack('<II', address + offset, 256), data[offset:offset+256])
    yield Command(0x07, b'')  # ENTER_CMD_XIP for bounded readback


def compile_candidate(directory):
    """Offline only: return authenticated fixed plan and immutable command list."""
    plan = verified_plan(directory)
    return plan, tuple(_commands(plan))


def classify_factory_sectors(sectors, plan=None):
    """Streaming 16MiB classification; no device access or file output.

    A matching digest identifies only flash contents, never OTP state or board
    hardware. Caller must independently qualify those before installation.
    """
    digest, blank, recognizable, count = hashlib.sha256(), True, False, 0
    for sector in sectors:
        need(type(sector) is bytes and len(sector) == SECTOR, 'Invalid factory scan sector')
        index = count // SECTOR
        count += len(sector)
        need(count <= FACTORY_SIZE, 'Factory scan exceeds 16MiB')
        digest.update(sector)
        blank = blank and sector == b'\xff' * SECTOR
        # A recognizable BitNeryvo image or partially staged release must not
        # be treated as an ordinary vendor demo. This is a conservative block,
        # not proof that any other image is wallet-free.
        if b'bitneryvo' in sector.lower():
            recognizable = True
        if plan is not None and index < len(plan.sectors):
            address, expected = plan.sectors[index]
            need(address == 0x10000000 + index * SECTOR and len(expected) == SECTOR,
                 'Invalid authenticated release plan')
            recognizable |= any(
                expected[offset:offset+256] not in (b'\xff'*256, b'\0'*256) and
                sector[offset:offset+256] == expected[offset:offset+256]
                for offset in range(0, SECTOR, 256))
    need(count == FACTORY_SIZE, 'A complete 16MiB factory scan is required')
    value = digest.hexdigest()
    return ('blank' if blank else 'recognizable-bitneryvo' if recognizable else
            'known-factory-demo' if value == FACTORY_SHA256 else 'unknown', value)


def _execute_qualified_session(reader, directory, first_plan, identity, confirm):
    """Internal transaction for a future qualified native entry point.

    Caller must already hold exclusive access and finish every documented live
    gate. Not exported; current public stage() cannot call this until missing
    hardware measurements are implemented and independently reviewed.
    """
    second = verified_plan(directory)
    need(signature(first_plan) == signature(second), 'Signed set changed before write')
    need(reader.identity() == identity, 'Device changed before confirmation')
    need(confirm(second.fingerprint, identity, BASE, SIZE) is True, 'Explicit confirmation required')
    # Confirmation can take time: reverify inputs and identity immediately after.
    third = verified_plan(directory)
    need(signature(second) == signature(third), 'Signed set changed during confirmation')
    need(reader.identity() == identity, 'Device changed during confirmation')
    started = False
    try:
        for command in _commands(third):
            if command.opcode in (0x03, 0x05):
                started = True  # USB failure can leave unknown write outcome.
            reader._send_staging_command(command)
        for address, expected in third.sectors:
            need(reader.read_sector(address) == expected, 'Full first-MiB readback mismatch')
        need(reader.identity() == identity, 'Device changed during staging')
    except BaseException as exc:
        if started:
            error = StagingBlocked('Staging outcome unknown; stop without retry, reset or OTP')
            error.status = 'UNKNOWN_STOP_NO_RETRY_NO_RESET'
            error.write_may_have_started = True
            raise error from exc
        raise
    return third.fingerprint
