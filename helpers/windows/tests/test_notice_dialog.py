# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Hidden, local Tk regression checks for the per-launch helper notice."""

from __future__ import annotations

from pathlib import Path
import sys
import tkinter as tk
from tkinter import ttk
import unittest
from unittest import mock


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from app import notice


def descendants(widget):
    for child in widget.winfo_children():
        yield child
        yield from descendants(child)


class NoticeDialogTests(unittest.TestCase):
    def exercise(self, action, expected):
        real_tk = tk.Tk
        observed = []
        errors = []

        def create_hidden_root(*args, **kwargs):
            root = real_tk(*args, **kwargs)
            root.withdraw()

            def perform():
                try:
                    widgets = list(descendants(root))
                    checkbox = next(w for w in widgets if isinstance(w, ttk.Checkbutton))
                    continue_button = next(w for w in widgets if isinstance(w, ttk.Button)
                                           and w.cget("text") == "Weiter / Continue")
                    exit_button = next(w for w in widgets if isinstance(w, ttk.Button)
                                       and w.cget("text") == "Beenden / Exit")
                    action(root, checkbox, continue_button, exit_button)
                    observed.append(True)
                except Exception as exc:
                    errors.append(exc)
                    root.destroy()

            root.after(0, perform)
            root.after(2000, lambda: root.destroy() if root.winfo_exists() else None)
            return root

        with mock.patch.object(tk, "Tk", side_effect=create_hidden_root):
            result = notice.show_notice()
        if errors:
            raise errors[0]
        self.assertEqual(observed, [True], "dialog callback did not run")
        self.assertIs(result, expected)

    def test_initially_unselected_continue_is_disabled(self):
        def action(root, checkbox, continue_button, exit_button):
            self.assertFalse(checkbox.instate(["selected"]))
            self.assertTrue(continue_button.instate(["disabled"]))
            continue_button.invoke()
            self.assertTrue(root.winfo_exists())
            exit_button.invoke()

        self.exercise(action, False)

    def test_checkbox_then_continue_accepts(self):
        def action(root, checkbox, continue_button, exit_button):
            checkbox.invoke()
            self.assertTrue(checkbox.instate(["selected"]))
            self.assertFalse(continue_button.instate(["disabled"]))
            continue_button.invoke()

        self.exercise(action, True)

    def test_unchecking_disables_continue_again(self):
        def action(root, checkbox, continue_button, exit_button):
            checkbox.invoke()
            checkbox.invoke()
            self.assertFalse(checkbox.instate(["selected"]))
            self.assertTrue(continue_button.instate(["disabled"]))
            continue_button.invoke()
            self.assertTrue(root.winfo_exists())
            exit_button.invoke()

        self.exercise(action, False)

    def test_exit_after_selecting_still_declines(self):
        def action(root, checkbox, continue_button, exit_button):
            checkbox.invoke()
            exit_button.invoke()

        self.exercise(action, False)

    def test_window_close_after_selecting_still_declines(self):
        def action(root, checkbox, continue_button, exit_button):
            checkbox.invoke()
            root.tk.call(root.protocol("WM_DELETE_WINDOW"))

        self.exercise(action, False)


if __name__ == "__main__":
    unittest.main()
