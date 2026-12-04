"""Artifact-bound internal transaction. Public entry point is offline only.

The internal executor requires a lab-qualified, still-open session. It does NOT
establish that qualification and is deliberately not exposed by the UI/CLI.
"""
import json
import os
from pathlib import Path
from first_install_package import verify_set
from first_install_workflow.core import initial_rows, otp_operations, need


def inspect_candidate(directory):
    plan = verify_set(directory)
    return dict(status='LOCAL_CANDIDATE_NOT_DEVICE_QUALIFIED',
                fingerprint=plan.fingerprint, operations=len(otp_operations()),
                hardware_accessed=False, activation_allowed=False)


def _confirmation(serial, fingerprint):
    return f'ACTIVATE SECURE BOOT OTP FLOOR 1 PERMANENT LOCKS {serial} {fingerprint}'


class _Journal:
    def __init__(self, directory, serial, fingerprint):
        directory = Path(directory)
        need(directory.is_dir(), 'JOURNAL_DIRECTORY_REQUIRED')
        # One durable per-device lock, retained on success AND any interruption.
        # There is deliberately no force/delete/retry/resume option.
        self.file = (directory / (serial + '.activation.lock')).open('x', encoding='ascii')
        try:
            self.record('CLAIMED', fingerprint=fingerprint)
        except BaseException:
            self.file.close()
            raise

    def record(self, phase, **fields):
        self.file.write(json.dumps(dict(schema='rc5-activation-v1', phase=phase, **fields))+'\n')
        self.file.flush()
        os.fsync(self.file.fileno())


def _check_rows(device, expected):
    need(device.public_rows() == expected, 'PUBLIC_RAW_STATE_MISMATCH')
    need(device.key_ecc() == {r: expected[r] & 0xffff for r in range(0x80, 0xc0)},
         'ROM_ECC_STATE_MISMATCH')


def _execute_qualified_session(device, directory, journal_directory, confirm):
    """INTERNAL: qualification must precede entry; no caller JSON accepted.

    All public boot/partition data and handle identity must remain identical.
    Public state is a continuity check, never a proof of product authenticity.
    Independent complete flash reread is mandatory; no staging receipt trusted.
    """
    plan = verify_set(directory)
    identity = device.identity()
    system = identity[2]
    need(len(system) == 64 and system[:3] == (11, 0x4f, 0) and system[5] == 0 and
         system[6] == 0 and system[7] != 0 and (system[8] >> 8) & 255 == 2 and
         (system[8] >> 16) & 255 == 255 and not any(system[12:]), 'BOOTSEL_PUBLIC_STATE')
    serial = f'{system[4]:08X}{system[3]:08X}'
    need(serial not in ('0000000000000000', 'FFFFFFFFFFFFFFFF'), 'CHIP_ID')
    journal = _Journal(journal_directory, serial, plan.fingerprint)
    started = False
    try:
        expected = initial_rows()  # Includes old factory lock exceptions.
        _check_rows(device, expected)
        for address, contents in plan.sectors:
            need(device.read_sector(address) == contents, 'COMPLETE_STAGED_IMAGE_MISMATCH')
        need(device.identity() == identity, 'DEVICE_CHANGED')
        phrase = _confirmation(serial, plan.fingerprint)
        need(confirm(serial, phrase) == (serial, phrase), 'SEPARATE_TYPED_DEVICE_AND_ACTION_REQUIRED')
        need(verify_set(directory) == plan, 'SIGNED_PACKAGE_CHANGED')
        need(device.identity() == identity, 'DEVICE_CHANGED_AFTER_CONSENT')
        # Confirmation is not a trusted readback or an authorization to reboot.
        for address, contents in plan.sectors:
            need(device.read_sector(address) == contents, 'STAGED_IMAGE_CHANGED')
        previous = None
        for op in otp_operations():
            need(device.identity() == identity, 'DEVICE_CHANGED_DURING_ACTIVATION')
            if op.phase != previous:
                _check_rows(device, expected)
                previous = op.phase
            need(device.public_rows() == expected and expected[op.row] != op.raw and
                 expected[op.row] & ~op.raw == 0, 'EXACT_OLD_OTP_REQUIRED')
            journal.record('PENDING_ROW', row=op.row, operation_phase=op.phase)
            started = True
            device._apply_fixed_operation(op)
            expected[op.row] = op.raw
            _check_rows(device, expected)
            journal.record('VERIFIED_ROW', row=op.row)
        need(device.identity() == identity, 'DEVICE_CHANGED_AT_COMPLETION')
        _check_rows(device, expected)
        journal.record('OTP_VERIFIED_NO_RESET', effective_protection_verified=False)
        return 'OTP_VERIFIED_NO_RESET'
    except BaseException:
        journal.record('UNKNOWN_STOP_NO_RETRY_NO_RESET' if started else 'PRECHECK_FAILED_NO_WRITE')
        raise
    finally:
        journal.file.close()
