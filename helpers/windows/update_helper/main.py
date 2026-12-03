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
    assert backend_core.RELEASE == "1.2.3-RC4"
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
    from .workflow import Workflow

    if backend is None:
        from . import backend_core as backend
    if transport_factory is None:
        from .native_transport import NativeTransport
        transport_factory = NativeTransport

    root = tk.Tk()
    root.title("BitNeryvo – Firmware-Update / Firmware update")
    wrap = configure_window(root)
    flow = Workflow(backend, transport_factory)
    results: queue.Queue[tuple[str, object]] = queue.Queue()
    busy = False
    terminal_unknown = False
    outer = ttk.Frame(root, padding=18)
    outer.pack(fill="both", expand=True)
    ttk.Label(outer, text="BitNeryvo Firmware-Update / Firmware update",
              font=("Segoe UI", 21, "bold")).pack(anchor="w", pady=(0, 12))
    ttk.Label(outer, text=(
        "Nur für ein bereits provisioniertes, kompatibles Gerät mit aktivem Secure Boot. "
        "Wählen Sie den Ordner mit C-PRODUCTION.signed.uf2 aus dem freigegebenen "
        "RC4-Release. Die App startet "
        "BOOTSEL nicht selbst. Prüfen Sie Ihr Offline-Backup; der erste Neustart "
        "kann den Rollback-Zähler dauerhaft erhöhen.\n\n"
        "Only for a compatible, already provisioned device with active Secure Boot. "
        "Choose the folder containing C-PRODUCTION.signed.uf2 from the approved "
        "RC4 release. This app never starts "
        "BOOTSEL. Check your offline backup; the first restart may permanently "
        "advance the rollback counter."), wraplength=wrap, justify="left").pack(anchor="w")
    selected = tk.StringVar(value="Kein Releasepaket gewählt / No release package selected")
    status = tk.StringVar(value="Bereit zur Paketwahl / Ready to select a package")
    ttk.Label(outer, textvariable=selected, wraplength=wrap).pack(anchor="w", pady=(16, 8))
    ttk.Label(outer, textvariable=status, font=("Segoe UI", 14, "bold"),
              wraplength=wrap).pack(anchor="w", pady=(8, 8))
    detail = tk.Text(outer, height=12, wrap="word", padx=10, pady=8)
    detail.pack(fill="both", expand=True, pady=(0, 10))
    detail.configure(state="disabled")

    def show_detail(value: str) -> None:
        detail.configure(state="normal")
        detail.delete("1.0", "end")
        detail.insert("end", value)
        detail.configure(state="disabled")

    controls = ttk.Frame(outer)
    controls.pack(fill="x")

    def start_worker(kind: str, action) -> None:
        nonlocal busy
        if busy:
            return
        busy = True
        choose_button.configure(state="disabled")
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
        chosen = filedialog.askdirectory(parent=root, title="Ordner mit C-PRODUCTION.signed.uf2 / Signed RC4 UF2 folder")
        if chosen:
            flow.select_release(Path(chosen))
            selected.set(chosen)
            status.set("Paket gewählt; Gerät noch nicht geprüft / Package selected; device not checked")
            show_detail("Manifest und Dateinamen allein beweisen keine Signatur.\n"
                        "A manifest and file names alone do not prove a signature.")
            check_button.configure(state="normal")
            transfer_button.configure(state="disabled")

    def check() -> None:
        if busy or terminal_unknown or flow.release_dir is None:
            return
        status.set("Prüfe signiertes Paket und Gerät / Checking signed package and device")
        show_detail("Gerät nur lesen; kein Flash-Schreiben. / Read-only device checks; no flash write.")
        start_worker("prepared", flow.prepare)

    def transfer() -> None:
        if busy or terminal_unknown or flow.preparation is None:
            return
        prepared = flow.preparation
        if not messagebox.askyesno(
            "Zielgerät bestätigen / Confirm target device",
            f"Gerätekennung / Device ID: {prepared.device_serial}\n"
            f"Rollback-Epoche / Rollback epoch: {prepared.rollback_epoch}\n\n"
            "Ich habe das physische Zielgerät und mein Offline-Backup geprüft.\n"
            "I checked the physical target device and my offline backup.\n\n"
            "Die Übertragung startet erst nach Eingabe der Bestätigung. / "
            "Transfer begins only after typing the confirmation.", parent=root):
            return
        typed = simpledialog.askstring(
            "Lokale Bestätigung / Local confirmation",
            "Geben Sie exakt ein / Type exactly:\n" + prepared.confirmation_text,
            parent=root)
        if typed is None:
            return
        if typed != prepared.confirmation_text:
            status.set("Bestätigung stimmt nicht / Confirmation mismatch")
            transfer_button.configure(state="disabled")
            flow.preparation = None
            flow.transport = None
            return
        status.set("Übertragung und vollständiger Readback laufen / Transfer and full readback running")
        start_worker("transferred", lambda: flow.execute(typed))

    choose_button = ttk.Button(controls, text="Releasepaket wählen / Select release", command=choose)
    choose_button.pack(side="left", padx=(0, 8))
    check_button = ttk.Button(controls, text="Paket und Gerät prüfen / Check package and device",
                              command=check, state="disabled")
    check_button.pack(side="left", padx=(0, 8))
    transfer_button = ttk.Button(controls, text="Übertragung bestätigen / Confirm transfer",
                                 command=transfer, state="disabled")
    transfer_button.pack(side="left")
    ttk.Label(outer, text=("Keine Provisionierung; kein automatischer Neustart oder Wiederholungsversuch. / "
                           "No provisioning, automatic reboot or automatic retry."),
              wraplength=wrap).pack(anchor="w", pady=(12, 0))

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
            status.set("Paket und Gerät geprüft / Package and device checked")
            show_detail(f"Device ID: {prepared.device_serial}\n"
                        f"Rollback epoch: {prepared.rollback_epoch}\n"
                        f"Flash: {prepared.flash_start:#x}–{prepared.flash_end:#x}\n\n"
                        + str(prepared.details))
            transfer_button.configure(state="normal")
        elif kind == "transferred":
            if getattr(value, "status", None) != "VERIFIED_NO_RESET":
                terminal_unknown = True
                status.set("Ergebnis unklar; keine Wiederholung / Outcome unknown; no retry")
            else:
                status.set("Übertragung und Readback geprüft; kein Neustart / Transfer and readback verified; no reboot")
                show_detail(f"Device ID: {value.device_serial}\n"
                            f"Rollback epoch: {value.rollback_epoch}\n"
                            f"Readback SHA-256: {value.readback_sha256}\n"
                            f"Journal: {value.journal_path}\n\n"
                            "Erster Start und Runtime-Abnahme sind getrennt. / "
                            "First boot and runtime acceptance are separate.")
        else:
            error = value
            may_have_written = bool(getattr(error, "write_may_have_started", False))
            terminal_unknown = may_have_written or getattr(error, "status", "") == "UNKNOWN_STOP_NO_RETRY_NO_RESET"
            status.set(("Schreibstatus unklar; stoppen / Write status unknown; stop" if terminal_unknown
                        else "Prüfung gesperrt / Check blocked"))
            show_detail(f"{type(error).__name__}: {error}\n"
                        f"Status: {getattr(error, 'status', 'BLOCKED')}\n"
                        "Keine automatische Wiederholung. / No automatic retry.")
        if not terminal_unknown:
            choose_button.configure(state="normal")
            if flow.release_dir is not None:
                check_button.configure(state="normal")
        root.after(100, poll)

    def close() -> None:
        if busy:
            messagebox.showwarning("BitNeryvo", "Vorgang läuft. Bitte Ergebnis abwarten. / Operation running; wait for its result.", parent=root)
            return
        root.destroy()

    root.protocol("WM_DELETE_WINDOW", close)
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
