# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""BitNeryvo firmware update desktop entry point."""

from __future__ import annotations

import argparse
from pathlib import Path
import struct
import tempfile

from app.notice import show_notice
from app.window import configure_window
from .intake import TRUST_BLOCKERS, inspect


def self_test() -> None:
    """Offline and without device enumeration."""
    from . import backend_core, native_transport, signed_image
    assert backend_core.RELEASE == "1.2.3-RC5"
    assert len(signed_image.TRUSTED_KEY_FP) == 64
    assert len(native_transport.PINS) == 2
    native_dir = Path(native_transport.__file__).resolve().parent / "native"
    if native_dir.exists():
        native_transport.NativeTransport()  # Hash/path check only; no USB call.
    with tempfile.TemporaryDirectory(prefix="bitneryvo-update-selftest-") as temp:
        candidate = Path(temp) / "candidate.uf2"
        block = bytearray(512)
        struct.pack_into("<8I", block, 0, 0x0A324655, 0x9E5D5157, 0x2000,
                         0x10002000, 256, 0, 1, 0xE48BFF59)
        struct.pack_into("<I", block, 508, 0x0AB16F30)
        candidate.write_bytes(block)
        result = inspect(candidate)
        assert not result.installable and result.blockers == TRUST_BLOCKERS
        block[0] ^= 1
        candidate.write_bytes(block)
        try:
            inspect(candidate)
        except ValueError:
            pass
        else:
            raise RuntimeError("Invalid UF2 accepted")


def run_gui(*, backend=None, transport_factory=None) -> None:
    import queue
    import threading
    import tkinter as tk
    from tkinter import filedialog, messagebox, simpledialog, ttk
    from app.update_notices import install_update_notice
    from .workflow import Workflow

    if backend is None:
        from . import backend_core as backend
    if transport_factory is None:
        from .native_transport import NativeTransport
        transport_factory = NativeTransport

    root = tk.Tk()
    configure_window(root)
    flow = Workflow(backend, transport_factory)
    results: queue.Queue[tuple[str, object]] = queue.Queue()
    busy = False
    terminal_unknown = False
    language = tk.StringVar(value="de")
    copy = {
        "de": {
            "title": "BitNeryvo – Firmware-Update", "heading": "Firmware-Update · RC5 / E11",
            "intro": "Nur für ein kompatibles, bereits provisioniertes Gerät mit aktivem Secure Boot. Das Programm startet BOOTSEL nicht selbst.",
            "backup": "Vorher: Offline-Backup prüfen, einschließlich der zusätzlichen BIP39-Passphrase, falls Sie eine verwenden. Keine Wiederherstellungswörter oder Passphrase hier eingeben.",
            "select": "1 · Signierte Update-Datei wählen", "none": "Keine Datei gewählt.",
            "usb": "2 · Gerät anschließen: USB BOOT gedrückt halten, RESET kurz drücken, dann USB BOOT loslassen. Gerät per USB verbunden lassen.",
            "check": "3 · Paket und Gerät prüfen", "confirm": "4 · Übertragung bestätigen",
            "wait": "Während der Übertragung angeschlossen lassen. Der Helfer liest die Firmware anschließend vollständig zurück und vergleicht sie. Bis zum Ergebnis nicht zurücksetzen oder abziehen.",
            "after": "Nach erfolgreichem Zurücklesen und Vergleichen: Kein automatischer Neustart. Der erste normale Start kann den Rollback-Zähler dauerhaft auf E11 erhöhen; die Funktionsprüfung ist separat.",
            "ready": "Bereit: Datei wählen.", "chosen": "Datei gewählt; Prüfung erforderlich.",
            "cancelled": "Dateiauswahl abgebrochen. Datei erneut wählen und neu prüfen.",
            "wrong": "Falscher Dateiname. Exakt C-PRODUCTION.signed.uf2 wählen und neu prüfen.",
            "checking": "Signiertes Paket und Gerät werden geprüft …", "checked": "Prüfung bestanden. Zielgerät vor der Übertragung bestätigen.",
            "transferring": "Übertragung, vollständiges Zurücklesen und Vergleichen laufen … Gerät angeschlossen lassen.",
            "success": "Übertragung, vollständiges Zurücklesen und Vergleichen geprüft. Kein Neustart ausgelöst.",
            "blocked": "Prüfung gesperrt. Ursache unten lesen, beheben und dann Datei und Gerät erneut prüfen.",
            "unknown": "Schreibstatus unklar: Gerät nicht neu starten. Keine Wiederholung; fachlich geprüfte Wiederherstellung veranlassen.",
            "mismatch": "Bestätigung stimmt nicht. Ziel und Datei erneut prüfen.",
            "details": "Technische Details", "select_title": "C-PRODUCTION.signed.uf2 auswählen",
            "confirm_title": "Zielgerät bestätigen", "confirm_question": "Gerätekennung: {serial}\nRollback-Epoche: E{epoch}\n\nIch habe das physische Zielgerät und mein Offline-Backup geprüft. Übertragung fortsetzen?",
            "type_title": "Bestätigung eingeben", "type_prompt": "Exakt eingeben:\n{confirmation}",
            "busy": "Vorgang läuft. Gerät angeschlossen lassen und Ergebnis abwarten.",
            "safe": "Kein Flash-Schreiben bei dieser Prüfung. Manifest und Dateiname allein beweisen keine Signatur.",
            "retry": "Kein automatischer Wiederholungsversuch. Bei Abbruch vor dem Schreiben: Ursache beheben und neu prüfen. Nach möglichem Schreibbeginn: nicht neu starten und keine erneute Übertragung starten.",
        },
        "en": {
            "title": "BitNeryvo – Firmware update", "heading": "Firmware update · RC5 / E11",
            "intro": "Only for a compatible, already provisioned device with active Secure Boot. This app does not enter BOOTSEL itself.",
            "backup": "Before starting: check your secure wallet backup. If you use BIP39, check recovery offline. Never enter recovery words here.",
            "select": "1 · Select signed update file", "none": "No file selected.",
            "usb": "2 · Connect device: hold USB BOOT, briefly press RESET, then release USB BOOT. Keep the USB cable connected.",
            "check": "3 · Check package and device", "confirm": "4 · Confirm transfer",
            "wait": "Keep the device connected throughout transfer and complete readback. Do not reset or disconnect it.",
            "after": "After successful readback: No automatic reboot. The first normal boot may permanently advance the rollback counter to E11; runtime acceptance is separate.",
            "ready": "Ready: select a file.", "chosen": "File selected; check required.",
            "cancelled": "File selection cancelled. Select a file and run the checks again.",
            "wrong": "Wrong file name. Select exactly C-PRODUCTION.signed.uf2 and check again.",
            "checking": "Checking signed package and device …", "checked": "Checks passed. Confirm the physical target before transfer.",
            "transferring": "Transfer and full readback in progress … Keep device connected.",
            "success": "Transfer and full readback verified. No reboot requested.",
            "blocked": "Check blocked. Read the cause below, resolve it, then check file and device again.",
            "unknown": "Write status unknown: do not reboot. Do not retry; arrange reviewed recovery.",
            "mismatch": "Confirmation does not match. Check target and file again.",
            "details": "Technical details", "select_title": "Select C-PRODUCTION.signed.uf2",
            "confirm_title": "Confirm target device", "confirm_question": "Device ID: {serial}\nRollback epoch: E{epoch}\n\nI checked the physical target and my offline backup. Continue with transfer?",
            "type_title": "Enter confirmation", "type_prompt": "Type exactly:\n{confirmation}",
            "busy": "Operation in progress. Keep device connected and wait for the result.",
            "safe": "This check does not write flash. A manifest and file name alone do not prove a signature.",
            "retry": "No automatic retry. If stopped before writing, resolve the cause and check again. After writing may have started, do not reboot or start another transfer.",
        },
    }
    def tr(key: str) -> str:
        return copy[language.get()][key]

    root.title(tr("title"))
    canvas = tk.Canvas(root, highlightthickness=0)
    scrollbar = ttk.Scrollbar(root, orient="vertical", command=canvas.yview)
    canvas.configure(yscrollcommand=scrollbar.set)
    scrollbar.pack(side="right", fill="y")
    canvas.pack(side="left", fill="both", expand=True)
    outer = ttk.Frame(canvas, padding=18)
    window_id = canvas.create_window((0, 0), window=outer, anchor="nw")
    outer.bind("<Configure>", lambda _e: canvas.configure(scrollregion=canvas.bbox("all")))
    def resize(event):
        canvas.itemconfigure(window_id, width=event.width)
        for label in wrapped_labels:
            label.configure(wraplength=max(200, event.width - 55))
    canvas.bind("<Configure>", resize)
    wrapped_labels = []
    def label(key, *, font=None, pady=(0, 10)):
        widget = ttk.Label(outer, text=tr(key), justify="left", font=font)
        widget.pack(fill="x", anchor="w", pady=pady)
        wrapped_labels.append(widget)
        return widget
    heading = label("heading", font=("Segoe UI", 21, "bold"))
    intro = label("intro")
    lang_frame = ttk.Frame(outer)
    lang_frame.pack(fill="x", pady=(0, 12))
    ttk.Radiobutton(lang_frame, text="Deutsch", variable=language, value="de").pack(side="left", padx=(0, 24))
    ttk.Radiobutton(lang_frame, text="English", variable=language, value="en").pack(side="left")
    update_notice = install_update_notice(outer, "firmware", language="de")
    update_notice.frame.pack(fill="x", pady=(0, 12))
    backup = label("backup")
    select_button = ttk.Button(outer, command=lambda: choose())
    select_button.pack(fill="x", pady=(0, 8), ipady=8)
    selected = tk.StringVar(value=tr("none"))
    selected_label = ttk.Label(outer, textvariable=selected, justify="left")
    selected_label.pack(fill="x", pady=(0, 12))
    wrapped_labels.append(selected_label)
    usb = label("usb")
    check_button = ttk.Button(outer, command=lambda: check(), state="disabled")
    check_button.pack(fill="x", pady=(0, 12), ipady=8)
    status_key = "ready"
    status = tk.StringVar(value=tr(status_key))
    status_label = ttk.Label(outer, textvariable=status, font=("Segoe UI", 14, "bold"), justify="left")
    status_label.pack(fill="x", pady=(0, 8))
    wrapped_labels.append(status_label)
    transfer_button = ttk.Button(outer, command=lambda: transfer(), state="disabled")
    transfer_button.pack(fill="x", pady=(0, 12), ipady=8)
    waiting = label("wait")
    after = label("after")
    retry = label("retry")
    detail_heading = label("details", font=("Segoe UI", 12, "bold"), pady=(8, 2))
    detail = tk.Text(outer, height=6, wrap="word", padx=10, pady=8)
    detail.pack(fill="x")
    detail.configure(state="disabled")

    def set_status(key: str) -> None:
        nonlocal status_key
        status_key = key
        status.set(tr(key))

    def change_language(*_args) -> None:
        root.title(tr("title"))
        update_notice.set_language(language.get())
        for widget, key in ((heading, "heading"), (intro, "intro"), (backup, "backup"),
                            (usb, "usb"), (waiting, "wait"), (after, "after"),
                            (retry, "retry"), (detail_heading, "details")):
            widget.configure(text=tr(key))
        select_button.configure(text=tr("select"))
        check_button.configure(text=tr("check"))
        transfer_button.configure(text=tr("confirm"))
        status.set(tr(status_key))
        selected.set(str(flow.release_dir / "C-PRODUCTION.signed.uf2") if flow.release_dir else tr("none"))
    language.trace_add("write", change_language)
    change_language()

    def show_detail(value: str) -> None:
        detail.configure(state="normal")
        detail.delete("1.0", "end")
        detail.insert("end", value)
        detail.configure(state="disabled")

    def start_worker(kind: str, action) -> None:
        nonlocal busy
        if busy:
            return
        busy = True
        select_button.configure(state="disabled")
        check_button.configure(state="disabled")
        transfer_button.configure(state="disabled")
        def worker() -> None:
            try:
                results.put((kind, action()))
            except Exception as exc:
                results.put(("error", exc))
        threading.Thread(target=worker, daemon=True).start()

    def choose() -> None:
        if busy or terminal_unknown:
            return
        # Any new selection attempt invalidates a prior device-bound precheck.
        flow.preparation = None
        flow.transport = None
        flow.release_dir = None
        check_button.configure(state="disabled")
        transfer_button.configure(state="disabled")
        selected.set(tr("none"))
        chosen = filedialog.askopenfilename(parent=root, title=tr("select_title"),
                                            filetypes=[("UF2", "*.uf2"), ("All files", "*.*")])
        if not chosen:
            set_status("cancelled")
            show_detail("")
            return
        path = Path(chosen)
        if path.name != "C-PRODUCTION.signed.uf2":
            set_status("wrong")
            show_detail(str(path))
            return
        flow.select_release(path.parent)
        selected.set(str(path))
        set_status("chosen")
        show_detail(tr("safe"))
        check_button.configure(state="normal")

    def check() -> None:
        if busy or terminal_unknown or flow.release_dir is None:
            return
        set_status("checking")
        show_detail(tr("safe"))
        start_worker("prepared", flow.prepare)

    def transfer() -> None:
        if busy or terminal_unknown or flow.preparation is None:
            return
        prepared = flow.preparation
        if not messagebox.askyesno(
            tr("confirm_title"),
            tr("confirm_question").format(serial=prepared.device_serial,
                                           epoch=prepared.rollback_epoch), parent=root):
            return
        typed = simpledialog.askstring(
            tr("type_title"),
            tr("type_prompt").format(confirmation=prepared.confirmation_text),
            parent=root)
        if typed is None:
            return
        if typed != prepared.confirmation_text:
            set_status("mismatch")
            transfer_button.configure(state="disabled")
            flow.preparation = None
            flow.transport = None
            return
        set_status("transferring")
        start_worker("transferred", lambda: flow.execute(typed))

    def poll() -> None:
        nonlocal busy, terminal_unknown
        try:
            kind, value = results.get_nowait()
        except queue.Empty:
            root.after(100, poll)
            return
        busy = False
        if kind == "prepared":
            prepared = value
            set_status("checked")
            show_detail(f"Device ID: {prepared.device_serial}\n"
                        f"Rollback epoch: {prepared.rollback_epoch}\n"
                        f"Flash: {prepared.flash_start:#x}–{prepared.flash_end:#x}\n\n"
                        + str(prepared.details))
            transfer_button.configure(state="normal")
        elif kind == "transferred":
            if getattr(value, "status", None) != "VERIFIED_NO_RESET":
                terminal_unknown = True
                set_status("unknown")
            else:
                set_status("success")
                show_detail(f"Device ID: {value.device_serial}\n"
                            f"Rollback epoch: {value.rollback_epoch}\n"
                            f"Readback SHA-256: {value.readback_sha256}\n"
                            f"Journal: {value.journal_path}\n\n"
                            + tr("after"))
        else:
            error = value
            may_have_written = bool(getattr(error, "write_may_have_started", False))
            terminal_unknown = may_have_written or getattr(error, "status", "") == "UNKNOWN_STOP_NO_RETRY_NO_RESET"
            set_status("unknown" if terminal_unknown else "blocked")
            show_detail(f"{type(error).__name__}: {error}\n"
                        f"Status: {getattr(error, 'status', 'BLOCKED')}\n"
                        + tr("retry"))
        if not terminal_unknown:
            select_button.configure(state="normal")
            if flow.release_dir is not None:
                check_button.configure(state="normal")
        root.after(100, poll)

    def close() -> None:
        if busy:
            messagebox.showwarning("BitNeryvo", tr("busy"), parent=root)
            return
        root.destroy()

    root.protocol("WM_DELETE_WINDOW", close)
    root.after(0, update_notice.start)
    root.after(100, poll)
    root.mainloop()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", help="offline intake check without GUI")
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        print("Firmware update intake SELF-TEST OK")
        return 0
    if not show_notice():
        return 1
    run_gui()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
