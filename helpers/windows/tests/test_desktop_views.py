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
from app.controller import Cancelled, error_text
from app.desktop_text import COPY, STATUS_EN


class DesktopViewTests(unittest.TestCase):
    def test_both_languages_cover_actions_and_sanitized_errors(self):
        self.assertEqual(COPY["de"].keys(), COPY["en"].keys())
        for error in (Cancelled, TimeoutError, PermissionError, FileExistsError,
                      ValueError, RuntimeError, OSError, Exception):
            with self.subTest(error=error):
                message = error_text(error("private detail"))
                self.assertNotIn("private detail", STATUS_EN[message])
                self.assertNotEqual(message, STATUS_EN[message])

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
                    page = root.nametowidget(notebook.select())
                    refresh = next(call.args[1] for call in scheduled.call_args_list
                                   if call.args[0] == 300)
                    if mode == "sign":
                        instructions = " ".join(str(widget.cget("text"))
                                                for widget in page.winfo_children()
                                                if isinstance(widget, ttk.Label))
                        self.assertIn("TRANSAKTION LADEN", instructions)
                        self.assertNotIn("PSBT EMPFANGEN", instructions)
                    else:
                        button, = (w for w in page.winfo_children()
                                   if isinstance(w, ttk.Button) and w.cget("text") == "Exportordner öffnen")
                        self.assertTrue(button.instate(["disabled"]))
                        folder = Path(output) / "Exporte" / "export-1"
                        with mock.patch.object(main, "_open_folder") as opened, mock.patch.object(
                                main.Controller, "poll", side_effect=[
                                    [("export_folder", str(folder))], [("clear_export", "")]]):
                            refresh()
                            button.invoke()
                            opened.assert_called_once_with(folder)
                            refresh()
                            self.assertTrue(button.instate(["disabled"]))
                            button.invoke()
                            opened.assert_called_once_with(folder)

                    header = next(panel for panel in notebook.master.winfo_children()
                                  if any(isinstance(w, ttk.Radiobutton) for w in panel.winfo_children()))
                    languages = {w.cget("text"): w for w in header.winfo_children()
                                 if isinstance(w, ttk.Radiobutton)}
                    status = ("Kein neuer Export verfügbar. Gerät abziehen und erneut verbinden."
                              if mode == "export" else "PSBT-Datei nicht gefunden.")
                    with mock.patch.object(main.Controller, "poll", return_value=[(mode, status)]):
                        refresh()

                    def visible_text():
                        return " ".join(str(w.cget("text")) for w in page.winfo_children()
                                        if isinstance(w, (ttk.Label, ttk.Button)))

                    self.assertIn(status, visible_text())
                    languages["English"].invoke()
                    self.assertEqual(notebook.tab(page, "text"), COPY["en"][mode + "_tab"])
                    self.assertIn(STATUS_EN[status], visible_text())
                    if mode == "export":
                        self.assertIn("Open export folder", visible_text())
                        self.assertTrue(button.instate(["disabled"]))
                    else:
                        self.assertIn("LOAD TRANSACTION", visible_text())
                    languages["Deutsch"].invoke()
                    self.assertIn(status, visible_text())
                    self.assertEqual(notebook.tab(page, "text"), tab_text)

                try:
                    with mock.patch.object(tk, "Tk", return_value=root), mock.patch.object(
                            root, "after") as scheduled, mock.patch.object(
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
