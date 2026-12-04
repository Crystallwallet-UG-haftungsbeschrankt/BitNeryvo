"""No OTP, reset, executable upload, arbitrary payload or flash write capability.

Inspection keeps one WinUSB handle, verifies the signed set twice, and compares
the entire fixed first MiB in RAM. Blank staging bytes do NOT prove a factory
blank board: other flash regions and provisioning state remain unclassified.
"""
from dataclasses import dataclass
from pathlib import Path
import re

BASE, SIZE, SECTOR = 0x10000000, 0x100000, 4096


class StagingBlocked(RuntimeError):
    status = 'PRECHECK_FAILED_NO_WRITE'
    write_may_have_started = False


def need(condition, message):
    if not condition:
        raise StagingBlocked(message)


def verified_plan(directory):
    # No verifier injection or alternate trust root in the public API.
    from first_install_package import verify_set
    plan = verify_set(Path(directory))
    for name in ('fingerprint', 'firmware_sha256', 'partition_sha256'):
        need(isinstance(getattr(plan, name, None), str) and
             re.fullmatch('[0-9a-f]{64}', getattr(plan, name)), 'Invalid authenticated plan digest')
    need(type(plan.sectors) is tuple and len(plan.sectors) == SIZE // SECTOR,
         'Exactly 256 immutable sectors required')
    for index, item in enumerate(plan.sectors):
        need(type(item) is tuple and len(item) == 2, 'Invalid sector entry')
        address, data = item
        need(type(address) is int and address == BASE + index * SECTOR and
             type(data) is bytes and len(data) == SECTOR, 'Invalid fixed staging range')
    return plan


def signature(plan):
    return (plan.fingerprint, plan.firmware_sha256, plan.partition_sha256, plan.sectors)


@dataclass(frozen=True)
class Inspection:
    fingerprint: str
    firmware_sha256: str
    partition_sha256: str
    compared_bytes: int
    equals_candidate: bool
    staging_region_blank: bool
    board_authenticated: bool = False
    factory_state_authenticated: bool = False
    write_enabled: bool = False


def inspect_candidate(directory):
    """Explicit one-shot native read; never persist flash bytes or reopen USB.

    Must only be called for a user-authorized read-only inspection. Neither
    equality nor FF bytes qualify the device for installation.
    """
    from .native import BoundedReader
    before = verified_plan(directory)
    with BoundedReader() as reader:
        identity = reader.identity()
        same, blank = True, True
        for address, expected in before.sectors:
            actual = reader.read_sector(address)
            need(type(actual) is bytes and len(actual) == SECTOR, 'Short native flash read')
            same = same and actual == expected
            blank = blank and actual == b'\xff' * SECTOR
        after = verified_plan(directory)
        need(signature(before) == signature(after), 'Signed set changed during inspection')
        need(identity == reader.identity(), 'Device identity or resident policy changed')
    return Inspection(before.fingerprint, before.firmware_sha256,
                      before.partition_sha256, SIZE, same, blank)


def blocking_requirements():
    return (
        'Operator confirmation of Waveshare RP2350-Touch-LCD-3.5 / SKU33894 from markings and connectors, bound to the displayed live chip identity.',
        'Measured RP2350B package selector 0, silicon revision 3, ROM revision 4, flash JEDEC 0x204018 and 16MiB; SYS_INFO flash-size configuration alone is not a JEDEC measurement.',
        'Full 16MiB in-memory FF scan or exact approved factory/demo SHA256, plus unprovisioned public OTP checks; unknown firmware must not be overwritten.',
        'Independent review and test-board validation of bounded erase/program transport with measured resident NSBOOT permissions; retain the same exclusive handle and compare full first-MiB readback.',
        'Explicit user confirmation bound to package fingerprint, board identity and the precise one-MiB erase/program scope immediately before writes.',
    )


def stage(directory):
    """Fail before USB enumeration: no bypass/force flag and no write backend.

    The package is still verified so missing/invalid signed artifacts cannot be
    presented as a ready-to-install package. Confirmation cannot waive gates.
    """
    verified_plan(directory)
    raise StagingBlocked('Native staging is disabled: ' + ' '.join(blocking_requirements()))
