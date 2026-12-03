# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Mock the GUI boundary through both precheck success and failure."""

from pathlib import Path
import sys
import time
from types import SimpleNamespace
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from update_helper import main as update_main


class FakeBackend:
    def __init__(self, fail=False):
        self.fail = fail
        self.calls = []

    def prepare(self, directory, transport):
        self.calls.append("prepare")
        if self.fail:
            raise ValueError("unapproved signed UF2")
        return SimpleNamespace(device_serial="12345678ABCDEF01", rollback_epoch=10,
                               flash_start=0x10002000, flash_end=0x10044000,
                               confirmation_text="UPDATE 12345678ABCDEF01 RC4 E10",
                               details="synthetic checks passed")

    def execute(self, preparation, confirmation, transport):
        self.calls.append("execute")
        return SimpleNamespace(status="VERIFIED_NO_RESET", device_serial=preparation.device_serial,
                               rollback_epoch=10, readback_sha256="a" * 64,
                               journal_path="synthetic-journal")


def all_widgets(root):
    stack = [root]
    while stack:
        widget = stack.pop()
        yield widget
        stack.extend(widget.winfo_children())


class GuiFlowTests(unittest.TestCase):
    def exercise(self, fail):
        import tkinter as tk
        from tkinter import filedialog, messagebox, simpledialog, ttk

        backend = FakeBackend(fail)
        observed = []

        def drive(root):
            try:
                buttons = {w.cget("text"): w for w in all_widgets(root)
                           if isinstance(w, ttk.Button)}
                choose = buttons["Releasepaket wählen / Select release"]
                check = buttons["Paket und Gerät prüfen / Check package and device"]
                transfer = buttons["Übertragung bestätigen / Confirm transfer"]
                self.assertTrue(transfer.instate(["disabled"]))
                choose.invoke()
                check.invoke()
                deadline = time.monotonic() + 3
                while time.monotonic() < deadline:
                    root.update()
                    if not check.instate(["disabled"]):
                        break
                    time.sleep(.01)
                if fail:
                    self.assertTrue(transfer.instate(["disabled"]))
                    self.assertEqual(backend.calls, ["prepare"])
                else:
                    self.assertFalse(transfer.instate(["disabled"]))
                    transfer.invoke()
                    while time.monotonic() < deadline and backend.calls != ["prepare", "execute"]:
                        root.update()
                        time.sleep(.01)
                    self.assertEqual(backend.calls, ["prepare", "execute"])
                observed.append(True)
            finally:
                for pending in root.tk.call("after", "info"):
                    root.after_cancel(pending)
                root.destroy()

        with mock.patch.object(filedialog, "askdirectory", return_value=str(Path("synthetic-release"))), \
             mock.patch.object(messagebox, "askyesno", return_value=True), \
             mock.patch.object(simpledialog, "askstring", return_value="UPDATE 12345678ABCDEF01 RC4 E10"), \
             mock.patch.object(tk.Tk, "mainloop", drive):
            update_main.run_gui(backend=backend, transport_factory=object)
        self.assertEqual(observed, [True])

    def test_positive_mock_reaches_backend_after_confirmation(self):
        self.exercise(False)

    def test_negative_mock_never_enables_transfer(self):
        self.exercise(True)


if __name__ == "__main__":
    unittest.main()
