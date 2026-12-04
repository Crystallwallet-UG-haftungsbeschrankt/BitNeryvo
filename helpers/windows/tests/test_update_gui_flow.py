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
        self.calls.append(("prepare", Path(directory)))
        if self.fail:
            raise ValueError("unapproved signed UF2")
        return SimpleNamespace(device_serial="12345678ABCDEF01", rollback_epoch=11,
                               flash_start=0x10002000, flash_end=0x10044000,
                               confirmation_text="UPDATE 12345678ABCDEF01 RC5 E11",
                               details="synthetic checks passed")

    def execute(self, preparation, confirmation, transport):
        self.calls.append(("execute", confirmation))
        return SimpleNamespace(status="VERIFIED_NO_RESET", device_serial=preparation.device_serial,
                               rollback_epoch=11, readback_sha256="a" * 64,
                               journal_path="synthetic-journal")


def all_widgets(root):
    stack = [root]
    while stack:
        widget = stack.pop()
        yield widget
        stack.extend(widget.winfo_children())


class GuiFlowTests(unittest.TestCase):
    def exercise(self, fail=False, selections=None, language="de", confirm=True):
        import tkinter as tk
        from tkinter import filedialog, messagebox, simpledialog, ttk

        backend = FakeBackend(fail)
        observed = []
        selections = selections or [str(Path("synthetic-release") / "C-PRODUCTION.signed.uf2")]
        notices = []
        def fake_notice(parent, component, language):
            self.assertEqual((component, language), ("firmware", "de"))
            notice = SimpleNamespace(frame=ttk.Frame(parent), set_language=mock.Mock(), start=mock.Mock())
            notices.append(notice)
            return notice

        def drive(root):
            try:
                root.update()
                buttons = {w.cget("text"): w for w in all_widgets(root)
                           if isinstance(w, ttk.Button)}
                choose = buttons["1 · Signierte Update-Datei wählen"]
                check = buttons["3 · Paket und Gerät prüfen"]
                transfer = buttons["4 · Übertragung bestätigen"]
                self.assertTrue(transfer.instate(["disabled"]))
                if language == "en":
                    next(w for w in all_widgets(root) if isinstance(w, ttk.Radiobutton)
                         and w.cget("text") == "English").invoke()
                    self.assertEqual(choose.cget("text"), "1 · Select signed update file")
                    self.assertEqual(check.cget("text"), "3 · Check package and device")
                    self.assertEqual(transfer.cget("text"), "4 · Confirm transfer")
                choose.invoke()
                if not selections[0] or Path(selections[0]).name != "C-PRODUCTION.signed.uf2":
                    self.assertTrue(check.instate(["disabled"]))
                    self.assertTrue(transfer.instate(["disabled"]))
                    self.assertEqual(backend.calls, [])
                    observed.append(True)
                    return
                check.invoke()
                deadline = time.monotonic() + 3
                while time.monotonic() < deadline:
                    root.update()
                    if not check.instate(["disabled"]):
                        break
                    time.sleep(.01)
                if fail:
                    self.assertTrue(transfer.instate(["disabled"]))
                    self.assertEqual(backend.calls, [("prepare", Path("synthetic-release"))])
                else:
                    self.assertFalse(transfer.instate(["disabled"]))
                    if len(selections) > 1:
                        choose.invoke()
                        self.assertTrue(transfer.instate(["disabled"]))
                        self.assertTrue(check.instate(["disabled"]))
                    else:
                        transfer.invoke()
                        while time.monotonic() < deadline and len(backend.calls) < (2 if confirm else 1):
                            root.update()
                            time.sleep(.01)
                        self.assertEqual(len(backend.calls), 2 if confirm else 1)
                observed.append(True)
            finally:
                for pending in root.tk.call("after", "info"):
                    root.after_cancel(pending)
                root.destroy()

        with mock.patch.object(filedialog, "askopenfilename", side_effect=selections) as dialog, \
             mock.patch.object(messagebox, "askyesno", return_value=confirm), \
             mock.patch.object(simpledialog, "askstring", return_value="UPDATE 12345678ABCDEF01 RC5 E11"), \
             mock.patch.dict(sys.modules, {"app.update_notices": SimpleNamespace(install_update_notice=fake_notice)}), \
             mock.patch.object(tk.Tk, "mainloop", drive):
            update_main.run_gui(backend=backend, transport_factory=object)
        self.assertEqual(observed, [True])
        self.assertEqual(dialog.call_count, min(len(selections), 2))
        self.assertEqual(len(notices), 1)
        notices[0].start.assert_called_once_with()
        notices[0].set_language.assert_any_call(language)

    def test_positive_mock_reaches_backend_after_confirmation(self):
        self.exercise(False)

    def test_negative_mock_never_enables_transfer(self):
        self.exercise(fail=True)

    def test_english_and_confirmation_cancel(self):
        self.exercise(language="en", confirm=False)

    def test_wrong_name_blocks_check(self):
        self.exercise(selections=["synthetic-release/other.uf2"])

    def test_dialog_cancel_blocks_check(self):
        self.exercise(selections=[""])

    def test_reselection_cancel_invalidates_precheck(self):
        self.exercise(selections=["synthetic-release/C-PRODUCTION.signed.uf2", ""])


if __name__ == "__main__":
    unittest.main()
