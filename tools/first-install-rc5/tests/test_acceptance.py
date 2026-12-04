# Copyright 2026 Crystallwallet UG (haftungsbeschrÃ¤nkt) Â· TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
from dataclasses import replace
import unittest
from unittest.mock import patch

from first_install import Snapshot
from first_install.acceptance import _check, verify_protection
from first_install_workflow.core import ACTIVE, RESERVE
from update_helper.backend_core import PT_WORDS, UpdateError


def protected(floor):
    rows = {r: 0xa00 for r in range(0x48, 0x4b)}
    rows.update({r: 0xc03 for r in range(0x4b, 0x4e)})
    rows.update({r: 1 << (floor - 1) for r in range(0x4e, 0x51)})
    rows.update({0x51: 0, 0x52: 0, 0x53: 0, 0x55: 0, 0xf82: 0, 0xf83: 0x1c1c1c,
                 0xf84: 0, 0xf85: 0x1d1d1d})
    words = (11, 0x4f, 0, 1, 2, 7, 0, 0xc00, 0xffff02fe) + (0,) * 55
    return Snapshot('0000000200000001', words, PT_WORDS + (0,) * (64-len(PT_WORDS)),
                    tuple(sorted(rows.items())), bytes(2),
                    (bytes.fromhex(ACTIVE), bytes.fromhex(RESERVE), bytes(32), bytes(32)))


class PostBootTests(unittest.TestCase):
    def test_exact_device_phase_and_policy(self):
        for floor in (1, 11):
            s = protected(floor)
            self.assertEqual(_check(s, s.serial, floor), floor)
            for other, chip, expected in ((s, '0000000100000002', floor), (s, s.serial, 13-floor),
                                         (replace(s, key_hashes=s.key_hashes[::-1]), s.serial, floor),
                                         (replace(s, row55_ecc=b'xx'), s.serial, floor)):
                with self.assertRaises(UpdateError):
                    _check(other, chip, expected)

    def test_reads_must_match(self):
        a = protected(11)
        with patch('first_install.acceptance.WinUsbPicoboot') as usb, \
             patch('first_install.acceptance.read_snapshot', side_effect=[a, protected(1)]):
            with self.assertRaises(UpdateError):
                verify_protection(a.serial, 'first_boot')
            usb.return_value.close.assert_called_once()

    def test_bad_phase_does_not_open_usb(self):
        with patch('first_install.acceptance.WinUsbPicoboot') as usb:
            with self.assertRaises(UpdateError):
                verify_protection('0000000200000001', 'other')
            usb.assert_not_called()

    def test_first_boot_requires_e11_not_e10(self):
        for floor in (10, 11):
            state=protected(floor)
            with patch('first_install.acceptance.WinUsbPicoboot'), patch('first_install.acceptance.read_snapshot', return_value=state):
                if floor == 10:
                    with self.assertRaises(UpdateError): verify_protection(state.serial, 'first_boot')
                else:
                    self.assertEqual(verify_protection(state.serial, 'first_boot'), 11)
