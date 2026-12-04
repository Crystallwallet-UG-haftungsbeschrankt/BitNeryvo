"""Fail-closed, simulation-only factory enrollment state machine.

Not an installation tool or authorization to program a real device. The backend
contract deliberately has no CLI/process/USB adapter or arbitrary OTP interface.
"""
from dataclasses import dataclass
from pathlib import Path
import json
import os
import secrets

ACTIVE = '9b9ac1b7aad3c2dc41cca580b55eef78d4ff5cc62bbefe77ea98358712a03b65'
RESERVE = 'c6a8ea98ec70680810b21238018c63046bbade70541f0c0adaadfed1d39472f7'
PUBLIC_ROWS = tuple(range(0x38, 0x54)) + tuple(range(0x80, 0xc0)) + tuple(range(0xf80, 0x1000))


class Stop(RuntimeError):
    pass


def need(condition, reason):
    if not condition:
        raise Stop(reason)


def initial_rows():
    rows = dict.fromkeys(PUBLIC_ROWS, 0)
    rows.update({0xf80: 0x3f3f3f, 0xf81: 0x151515, 0xf83: 0x040404,
                 0xf85: 0x040404, 0xffd: 0x040404, 0xfff: 0x141414})
    return rows


def ecc(data):
    parity = [(data & mask).bit_count() & 1 for mask in (0xad5b, 0x366d, 0xc78e, 0x07f0, 0xf800)]
    parity.append((data.bit_count() + sum(parity)) & 1)
    return data | sum(bit << (16 + i) for i, bit in enumerate(parity))


@dataclass(frozen=True)
class Operation:
    phase: str
    row: int
    value: int
    raw: int
    encoded: bool = False


def otp_operations():
    """Fixed historical policy: floor 1 now; E11 is a separate first-boot commit."""
    result = []
    for slot, digest in enumerate((ACTIVE, RESERVE)):
        data = bytes.fromhex(digest)
        for i in range(16):
            value = int.from_bytes(data[2*i:2*i+2], 'little')
            result.append(Operation('KEYS', 0x80 + slot*16 + i, value, ecc(value), True))
    for phase, first, count, value in (('FLAGS1', 0x4b, 3, 0xc03),
                                     ('COUNTER', 0x4e, 3, 1), ('FLAGS0', 0x48, 3, 0xa00)):
        result.extend(Operation(phase, row, value, value) for row in range(first, first+count))
    result.extend(Operation('LOCKS', 0xf81 + 2*page,
                            0x1d1d1d if page == 2 else 0x3c3c3c,
                            0x1d1d1d if page == 2 else 0x3c3c3c) for page in range(2, 63))
    result.extend(Operation('CRIT1', row, 7, 7) for row in range(0x40, 0x48))
    result.append(Operation('PAGE1_LAST', 0xf83, 0x1c1c1c, 0x1c1c1c))
    return tuple(result)


@dataclass(frozen=True)
class Consent:
    action: str
    session: str
    chip_id: str
    fingerprint: str


def confirmation(action, chip_id, fingerprint):
    need(action in ('enroll', 'first_boot'), 'UNKNOWN_CONSENT_ACTION')
    effect = 'OTP FLOOR 1 AND PERMANENT LOCKS' if action == 'enroll' else 'FIRST BOOT MAY BURN FLOOR E11'
    return f'SIMULATION {effect} {chip_id} {fingerprint}'


class FactoryWorkflow:
    """All mutation requires one durable exclusive journal and fresh checks.

    The exclusive session file intentionally remains after success or failure.
    A new process cannot resume/retry a device session. No lock cleanup API exists.
    Backend changes and I/O errors poison the current instance permanently.
    """
    def __init__(self, directory, journal, backend, verify_plan=None):
        # Exact class disallows accidentally plugging a hardware driver into this
        # unaccepted candidate. A real adapter needs separately reviewed code.
        from .simulation import SimulatedDevice
        need(type(backend) is SimulatedDevice, 'SIMULATION_BACKEND_REQUIRED')
        if verify_plan is None:
            from first_install_package import verify_set
            verify_plan = verify_set
        self.directory = Path(directory)
        self.verify_plan = verify_plan
        self.plan = verify_plan(self.directory)
        self.backend = backend
        self.state = 'NEW'
        self.session = secrets.token_hex(16)
        self.expected = initial_rows()
        self.chip_id = None
        self.journal = Path(journal)
        self._file = None

    def _record(self, event, **fields):
        need(self._file is not None, 'JOURNAL_NOT_OPEN')
        self._file.write(json.dumps(dict(event=event, session=self.session,
                                        fingerprint=self.plan.fingerprint, **fields), sort_keys=True) + '\n')
        self._file.flush()
        os.fsync(self._file.fileno())

    def _fresh_plan(self):
        need(self.verify_plan(self.directory) == self.plan, 'ARTIFACT_CHANGED')

    def _public(self):
        need(self.backend.owner == self.session, 'DEVICE_SESSION_OWNERSHIP')
        status = self.backend.public_status()
        need(status['chip_id'] == self.chip_id, 'DEVICE_CHANGED')
        need(status['model'] == 'RP2350-Touch-LCD-3.5' and status['chip_revision'] == 3
             and status['rom_revision'] == 4 and status['package'] == 0
             and status['flash_size'] == 0x1000000 and status['mode'] == 'bootsel', 'DEVICE_PROFILE')
        need(status['connection_generation'] == self.connection_generation, 'RECONNECT_OR_POWER_LOSS')
        need(self.backend.read_public_rows() == self.expected, 'PUBLIC_OTP_MISMATCH')
        expected_ecc = {row: value & 0xffff for row, value in self.expected.items() if 0x80 <= row < 0xc0}
        need(self.backend.read_key_ecc() == expected_ecc, 'KEY_ECC_MISMATCH')

    def _flash(self):
        for address, data in self.plan.sectors:
            need(self.backend.read_sector(address) == data, 'FLASH_READBACK_MISMATCH')

    def _run(self, required, operation):
        need(self.state == required, 'INVALID_OR_POISONED_STATE')
        try:
            self._fresh_plan()
            operation()
        except BaseException:
            self.state = 'STOP_MANUAL_REVIEW'
            # Never mask the original exception with an unavailable journal.
            try:
                self._record('STOP_MANUAL_REVIEW')
            except BaseException:
                pass
            raise

    def preflight(self):
        def action():
            need(not self.journal.exists() and not self.journal.is_symlink(), 'SESSION_ALREADY_EXISTS')
            self._file = self.journal.open('x', encoding='utf-8')
            self._record('START_SIMULATION_ONLY')
            self.backend.claim(self.session)
            status = self.backend.public_status()
            self.chip_id = status['chip_id']
            need(isinstance(self.chip_id, str) and len(self.chip_id) == 16
                 and all(c in '0123456789abcdef' for c in self.chip_id)
                 and self.chip_id not in ('0'*16, 'f'*16), 'CHIP_ID')
            self.connection_generation = status['connection_generation']
            self._public()
            need(self.backend.is_completely_erased(), 'NOT_A_BLANK_DEVICE')
            self._record('PRISTINE_SIMULATION_CHECKED', chip_id=self.chip_id)
            self.state = 'PREFLIGHT'
        self._run('NEW', action)

    def stage(self):
        def action():
            self._public()
            need(self.backend.is_completely_erased(), 'DEVICE_NO_LONGER_BLANK')
            # Immutable verifier plan defines all sectors; no caller addresses.
            for address, data in self.plan.sectors:
                self._public()
                self._record('FLASH_WRITE_UNKNOWN', address=address)
                self.backend.write_sector(address, data)
                need(self.backend.read_sector(address) == data, 'FLASH_READBACK_MISMATCH')
                self._record('FLASH_SECTOR_VERIFIED', address=address)
            self._flash()
            self._record('SIMULATED_FLASH_VERIFIED_NO_RESET')
            self.state = 'STAGED'
        self._run('PREFLIGHT', action)

    def consent(self, action, typed_confirmation):
        need(self.state == ('STAGED' if action == 'enroll' else 'ENROLLED'), 'CONSENT_STAGE')
        need(typed_confirmation == confirmation(action, self.chip_id, self.plan.fingerprint), 'CONSENT_TEXT')
        return Consent(action, self.session, self.chip_id, self.plan.fingerprint)

    def _consent(self, value, action):
        need(value == Consent(action, self.session, self.chip_id, self.plan.fingerprint), 'CONSENT_BINDING')

    def enroll(self, consent):
        def action():
            self._consent(consent, 'enroll')
            self._public()
            self._flash()
            for operation in otp_operations():
                self._public()
                if operation.phase in ('FLAGS1', 'CRIT1', 'PAGE1_LAST'):
                    self._flash()
                self._record('OTP_WRITE_UNKNOWN', phase=operation.phase, row=operation.row)
                self.backend.apply_operation(operation)
                self.expected[operation.row] = operation.raw
                self._public()
                self._record('OTP_ROW_VERIFIED', row=operation.row)
            self._record('SIMULATED_OTP_READBACK_RESET_PENDING')
            self.state = 'ENROLLED'
        self._run('STAGED', action)

    def first_boot(self, consent):
        def action():
            self._consent(consent, 'first_boot')
            self._public()
            self._flash()
            self._record('FIRST_BOOT_UNKNOWN_E11_MAY_BURN')
            self.backend.first_boot()
            self._record('SIMULATED_BOOT_REQUESTED_NO_HARDWARE_ACCEPTANCE')
            self.state = 'SIMULATED_BOOT_REQUESTED'
        self._run('ENROLLED', action)

    def close(self):
        if self._file is not None:
            self._file.close()
            self._file = None
