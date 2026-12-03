# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline boundary tests for the separate firmware update intake."""

from pathlib import Path
import struct
import sys
import tempfile
from unittest import mock
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from update_helper.intake import inspect
from update_helper.main import self_test
from update_helper import main as update_main


def uf2(*, address=0x10002000, family=0xE48BFF59, number=0, count=1):
    block = bytearray(512)
    struct.pack_into("<8I", block, 0, 0x0A324655, 0x9E5D5157, 0x2000,
                     address, 256, number, count, family)
    struct.pack_into("<I", block, 508, 0x0AB16F30)
    return bytes(block)


class IntakeTests(unittest.TestCase):
    def test_valid_shape_still_cannot_install(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "candidate.uf2"
            path.write_bytes(uf2())
            result = inspect(path)
            self.assertFalse(result.installable)
            self.assertEqual(len(result.sha256), 64)
            self.assertEqual(len(result.blockers), 3)
            self.assertIn("signature unverified", result.format)

    def test_invalid_firmware_and_self_declared_manifest_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "candidate.uf2"
            for data in (b"", b"signed=true", uf2(family=0), uf2(address=0x10000000),
                         uf2(count=2), uf2(number=1), uf2()[:-1]):
                path.write_bytes(data)
                with self.assertRaises(ValueError):
                    inspect(path)
            manifest = Path(temp) / "manifest.json"
            manifest.write_text('{"signed":true,"sha256":"self-declared"}')
            with self.assertRaises(ValueError):
                inspect(manifest)

    def test_elf_header_is_only_informational(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "candidate.elf"
            path.write_bytes(b"\x7fELF\x01\x01\x01" + bytes(45))
            result = inspect(path)
            self.assertFalse(result.installable)
            self.assertIn("unverified", result.format)

    def test_frozen_self_test_has_no_device_dependency(self):
        self_test()

    def test_gui_has_disabled_install_action(self):
        import tkinter as tk
        from tkinter import ttk
        import sys
        from types import SimpleNamespace

        observed = []

        def inspect_window(root):
            buttons = []
            stack = [root]
            while stack:
                widget = stack.pop()
                stack.extend(widget.winfo_children())
                if isinstance(widget, ttk.Button):
                    buttons.append(widget)
            install = next(button for button in buttons if button.cget("text") == "4 · Übertragung bestätigen")
            self.assertTrue(install.instate(["disabled"]))
            self.assertIn("Firmware-Update", root.title())
            observed.append(root.winfo_geometry())
            root.destroy()

        def fake_notice(parent, component, language):
            self.assertEqual((component, language), ("firmware", "de"))
            return SimpleNamespace(frame=ttk.Frame(parent), set_language=lambda _lang: None,
                                   start=lambda: None)

        with mock.patch.dict(sys.modules, {"app.update_notices": SimpleNamespace(install_update_notice=fake_notice)}), \
             mock.patch.object(tk.Tk, "mainloop", inspect_window):
            update_main.run_gui(backend=object(), transport_factory=lambda: object())
        self.assertEqual(len(observed), 1)


if __name__ == "__main__":
    unittest.main()
