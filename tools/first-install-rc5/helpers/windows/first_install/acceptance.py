# Copyright 2026 Crystallwallet UG (haftungsbeschrÃ¤nkt) Â· TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Verify the provisioned board's public policy after the operator's reboot."""
from update_helper.backend_core import DeviceSnapshot, validate_target, need
from update_helper.public_rom_readonly import WinUsbPicoboot
from first_install_workflow.core import ACTIVE, RESERVE
from . import read_snapshot


def _check(snapshot, approved_chip, target_floor):
    need(snapshot.serial == approved_chip, 'A different board is connected')
    need(snapshot.row55_ecc == bytes(2), 'Unexpected rollback policy')
    keys = tuple(item.hex() for item in snapshot.key_hashes)
    need(keys == (ACTIVE, RESERVE, '00' * 32, '00' * 32),
         'Boot-key slots differ from the first-install profile')
    floor = dict(snapshot.rows)[0x4e].bit_length()
    validate_target(DeviceSnapshot(snapshot.serial, snapshot.system, snapshot.partitions,
                                   snapshot.rows, keys, floor))
    need(floor == target_floor, 'Device rollback level differs from the selected phase')
    return floor


def verify_protection(approved_chip: str, phase: str) -> int:
    """Read twice in BOOTSEL. Do not boot firmware or modify flash/OTP."""
    need(phase in ('enrolled', 'first_boot'), 'Unknown verification phase')
    target_floor = 1 if phase == 'enrolled' else 11
    usb = WinUsbPicoboot()
    try:
        usb.exclusive_access(True)
        first = read_snapshot(usb)
        second = read_snapshot(usb)
        need(first == second, 'Public device status changed between reads')
        floor = _check(first, approved_chip, target_floor)
        usb.exclusive_access(False)
        return floor
    finally:
        usb.close()
