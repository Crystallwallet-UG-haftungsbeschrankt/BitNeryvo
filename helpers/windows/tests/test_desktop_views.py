# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Verify the window and visible workflow of each desktop launcher."""

from pathlib import Path
import tempfile
import tkinter as tk
from tkinter import ttk
import unittest
from unittest import mock

from app import main


class DesktopViewTests(unittest.TestCase):
    def test_each_app_opens_its_own_workflow_before_device_io(self):
        for mode, title, tab_text in (
            ("export", "BitNeryvo – Sparrow Export", "XPub empfangen"),
            ("sign", "BitNeryvo – PSBT Signer", "PSBT signieren"),
        ):
            with self.subTest(mode=mode), tempfile.TemporaryDirectory() as output:
                root = tk.Tk()
                root.withdraw()
                observed = []

                def inspect():
                    notebook, = (widget for panel in root.winfo_children()
                                 for widget in panel.winfo_children()
                                 if isinstance(widget, ttk.Notebook))
                    observed.append((root.title(), [notebook.tab(t, "text")
                                                    for t in notebook.tabs()]))

                try:
                    with mock.patch.object(tk, "Tk", return_value=root), mock.patch.object(
                            root, "mainloop", side_effect=inspect), mock.patch.object(
                            main.Controller, "start_export", autospec=True) as start_export, mock.patch.object(
                            main.Controller, "start_sign", autospec=True) as start_sign:
                        main.run_gui(mode, Path(output), standalone=True)
                        start_export.assert_not_called()
                        start_sign.assert_not_called()
                        self.assertEqual(observed, [(title, [tab_text])])
                finally:
                    for callback in root.tk.splitlist(root.tk.call("after", "info")):
                        root.after_cancel(callback)
                    root.destroy()
