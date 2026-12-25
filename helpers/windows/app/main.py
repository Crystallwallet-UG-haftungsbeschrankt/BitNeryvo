# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Deutsche lokale GUI für öffentlichen XPub-Export und PSBT-Signierung."""

from __future__ import annotations

import argparse
import base64
import os
from pathlib import Path
import sys


# Synthetic PSBTv0: fixed public generator point, invented 100000-sat previous
# output, 99000-sat output and valid SIGHASH_ALL signature. No user export, seed,
# runtime private key, blockchain UTXO or network request is involved.
_SELFTEST_UNSIGNED = (
    "cHNidP8BAFICAAAAAT2ICpggi/CsBFobGI1zSWI1fyOZnuzaVyqSBDthNCkkAAAAAAD9////AbiCAQAAAAAAFgAUdR526BmRltRUlBxF0bOjI/FDO9YAAAAAAAEAVAIAAAABEREREREREREREREREREREREREREREREREREREREREREAAAAAAgEB/////wGghgEAAAAAABYAFHUedugZkZbUVJQcRdGzoyPxQzvWAAAAAAEBH6CGAQAAAAAAFgAUdR526BmRltRUlBxF0bOjI/FDO9YBAwQBAAAAIgYCeb5mfvncu6xVoGKVzocLBwKb/NstzijZWfKBWxb4F5gYEjRWeFQAAIAAAACAAAAAgAAAAAAAAAAAAAA="
)
_SELFTEST_SIGNED = (
    "cHNidP8BAFICAAAAAT2ICpggi/CsBFobGI1zSWI1fyOZnuzaVyqSBDthNCkkAAAAAAD9////AbiCAQAAAAAAFgAUdR526BmRltRUlBxF0bOjI/FDO9YAAAAAAAEAVAIAAAABEREREREREREREREREREREREREREREREREREREREREREAAAAAAgEB/////wGghgEAAAAAABYAFHUedugZkZbUVJQcRdGzoyPxQzvWAAAAAAEBH6CGAQAAAAAAFgAUdR526BmRltRUlBxF0bOjI/FDO9YiAgJ5vmZ++dy7rFWgYpXOhwsHApv82y3OKNlZ8oFbFvgXmEcwRAIgK9WTs34k/3zuyBGxekSZhPvtBbVzL/GzKQnpVCpu2DgCIEq5Atx8ARS5XNV65KfsbZ/+6afCVTeeXcm1hzFl07I9AQEDBAEAAAAiBgJ5vmZ++dy7rFWgYpXOhwsHApv82y3OKNlZ8oFbFvgXmBgSNFZ4VAAAgAAAAIAAAACAAAAAAAAAAAAAAA=="
)

if __package__:
    from . import backend
    from .controller import Controller
    from .instance import AlreadyRunning, single_instance
    from .notice import show_notice
    from .update_notices import install_update_notice
    from .settings import load_output_root, save_output_root
    from .window import configure_window
else:  # PyInstaller can use this file directly as its entry script.
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
    from app import backend
    from app.controller import Controller
    from app.instance import AlreadyRunning, single_instance
    from app.notice import show_notice
    from app.update_notices import install_update_notice
    from app.settings import load_output_root, save_output_root
    from app.window import configure_window


def _open_folder(path: Path) -> None:
    if path.is_dir():
        os.startfile(str(path))


def self_test() -> None:
    """Exercise bundled runtimes with a fixed public test vector, no device I/O."""
    import tkinter as tk
    import serial.tools.list_ports  # noqa: F401 - import only, never enumerate
    from embit import ec, script

    if not tk.Tcl().eval("info patchlevel"):
        raise RuntimeError("Tcl runtime unavailable")
    public = ec.PublicKey.parse(bytes.fromhex(
        "0279be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798"))
    digest = bytes.fromhex("a25ce6afc526000e20041fe043765c3e1c3db6dc93b31ca5da08d89dda3de87f")
    signature = ec.Signature.parse(bytes.fromhex(
        "30440220289c7b4d93a929a080274fc453157dc9d026bffcb75b1bb71ded49e8dc47e046"
        "022066a839201117053a8ba184c78c2368d8b7631fa210c0d64ff0daddfc4a3d2a24"))
    if not public.verify(signature, digest) or not script.p2wpkh(public).data.startswith(b"\0\x14"):
        raise RuntimeError("public signature runtime check failed")
    backend.export_backend()
    signer = backend.sign_backend()
    unsigned = base64.b64decode(_SELFTEST_UNSIGNED, validate=True)
    signed = base64.b64decode(_SELFTEST_SIGNED, validate=True)
    signer.verify_signed_psbt(unsigned, signed)
    der_at = signed.find(b"\x30\x44\x02\x20")
    if der_at < 0:
        raise RuntimeError("synthetic PSBT signature missing")
    altered = bytearray(signed)
    altered[der_at + 10] ^= 1
    try:
        signer.verify_signed_psbt(unsigned, bytes(altered))
    except ValueError:
        pass
    else:
        raise RuntimeError("altered PSBT signature accepted")


def run_gui(mode: str, output_root: Path, *, watch: bool = False, standalone: bool = False) -> None:
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    root = tk.Tk()
    title = "BitNeryvo PC-Helfer"
    description = "Öffentliche Kontodaten empfangen oder eine PSBT am Wallet signieren."
    if standalone:
        if mode == "export":
            title = "BitNeryvo – Sparrow Export"
            description = "Öffentliche Kontodaten über USB empfangen und in Sparrow importieren."
        else:
            title = "BitNeryvo – PSBT Signer"
            description = "Eine Transaktion aus Sparrow am Wallet prüfen und zur Signierung freigeben."
    root.title(title)
    wrap_width = configure_window(root)
    controller = Controller(output_root)
    export_folder = None
    sign_folder = None

    outer = ttk.Frame(root, padding=16)
    outer.pack(fill="both", expand=True)
    ttk.Label(outer, text=title, font=("Segoe UI", 21, "bold")).pack(anchor="w")
    ttk.Label(outer, text=description, wraplength=wrap_width).pack(anchor="w", pady=(3, 12))
    update_notice = install_update_notice(outer, "export" if mode == "export" else "psbt")
    update_notice.frame.pack(fill="x", pady=(0, 10))

    folder_row = ttk.Frame(outer)
    folder_row.pack(fill="x", pady=(0, 10))
    ttk.Label(folder_row, text="Ausgabeort:").pack(side="left")
    folder_var = tk.StringVar(value=str(controller.output_root))
    ttk.Label(folder_row, textvariable=folder_var).pack(side="left", padx=8)

    def choose_output():
        nonlocal sign_folder
        if controller.exporting or controller.signing:
            messagebox.showinfo("BitNeryvo", "Bitte den laufenden Vorgang zuerst beenden.")
            return
        chosen = filedialog.askdirectory(title="BitNeryvo-Ausgabeort wählen",
                                         initialdir=str(controller.output_root))
        if chosen:
            try:
                save_output_root(Path(chosen).resolve())
                controller.output_root = Path(chosen).resolve()
                folder_var.set(str(controller.output_root))
                clear_export()
                sign_folder = None
            except OSError:
                messagebox.showerror("BitNeryvo", "Der Ausgabeort konnte nicht gespeichert werden.")

    ttk.Button(folder_row, text="Ändern …", command=choose_output).pack(side="right")

    tabs = ttk.Notebook(outer)
    tabs.pack(fill="both", expand=True)
    export_tab, sign_tab = ttk.Frame(tabs, padding=15), ttk.Frame(tabs, padding=15)
    if not standalone or mode == "export":
        tabs.add(export_tab, text="XPub empfangen")
    if not standalone or mode == "sign":
        tabs.add(sign_tab, text="PSBT signieren")
    tabs.select(sign_tab if mode == "sign" else export_tab)

    ttk.Label(export_tab, text="1. XPub-Empfang starten.\n"
              "2. Am BitNeryvo-Gerät die Wallet öffnen und SPARROW EXPORT lokal freigeben.\n"
              "3. Nach dem Empfang den angezeigten Ordner öffnen. Dort liegen die "
              "Sparrow-Datei und die öffentlichen Einfügewerte.\n"
              "4. Gerät vor einem weiteren Export abziehen und neu verbinden.",
              justify="left", wraplength=wrap_width).pack(anchor="w", pady=(0, 15))
    export_status = tk.StringVar(value="Empfang aus. Keine Geräteverbindung aktiv.")
    ttk.Label(export_tab, textvariable=export_status, wraplength=wrap_width).pack(anchor="w", pady=8)
    last_export_var = tk.StringVar()
    ttk.Label(export_tab, textvariable=last_export_var).pack(anchor="w", pady=3)
    export_buttons = ttk.Frame(export_tab)
    export_buttons.pack(anchor="w", pady=8)

    def start_export():
        if controller.start_export():
            clear_export()
        else:
            export_status.set("Ein anderer Vorgang läuft bereits in diesem Fenster.")

    ttk.Button(export_buttons, text="XPub-Empfang starten", command=start_export).pack(side="left")
    ttk.Button(export_buttons, text="Empfang stoppen", command=controller.stop_export).pack(
        side="left", padx=8)

    def open_export():
        if export_folder:
            _open_folder(Path(export_folder))

    open_export_button = ttk.Button(export_tab, text="Exportordner öffnen",
                                    command=open_export, state="disabled")
    open_export_button.pack(anchor="w", pady=10)

    def clear_export():
        nonlocal export_folder
        export_folder = None
        last_export_var.set("")
        open_export_button.state(["disabled"])

    ttk.Label(sign_tab, text="1. In Sparrow eine unsignierte PSBT-Datei speichern und hier auswählen.\n"
              "2. „Signierung starten“ wählen, dann am Gerät „Signieren“ öffnen (TRANSAKTION LADEN).\n"
              "3. Am Gerät jeden Betrag, jede Adresse und die Gebühr prüfen. "
              "Nur am Gerät kann SIGNIEREN freigegeben werden.\n"
              "4. Auf das Ergebnis warten. Die Datei wird erst nach unabhängiger "
              "Signaturprüfung gespeichert. Sie wird nicht automatisch gesendet.\n"
              "PC-Abbruch nach der Übertragung beendet die Prüfung am Gerät nicht: "
              "gegebenenfalls dort ebenfalls abbrechen.",
              justify="left", wraplength=wrap_width).pack(anchor="w", pady=(0, 13))
    source_var = tk.StringVar()
    file_row = ttk.Frame(sign_tab)
    file_row.pack(fill="x", pady=5)
    ttk.Entry(file_row, textvariable=source_var, state="readonly").pack(side="left", fill="x",
                                                                        expand=True)

    def choose_psbt():
        chosen = filedialog.askopenfilename(title="Unsignierte PSBT-Datei wählen",
                                            filetypes=[("PSBT-Dateien", "*.psbt"),
                                                       ("Alle Dateien", "*.*")])
        if chosen:
            source_var.set(chosen)

    ttk.Button(file_row, text="PSBT-Datei auswählen", command=choose_psbt).pack(side="left", padx=8)
    sign_status = tk.StringVar(value="Keine Signierung aktiv.")
    ttk.Label(sign_tab, textvariable=sign_status, wraplength=wrap_width).pack(anchor="w", pady=8)
    sign_buttons = ttk.Frame(sign_tab)
    sign_buttons.pack(anchor="w", pady=8)

    def start_sign():
        if not source_var.get():
            sign_status.set("Bitte zuerst eine unsignierte PSBT-Datei auswählen.")
        elif not controller.start_sign(Path(source_var.get())):
            sign_status.set("Signierung konnte nicht gestartet werden.")

    ttk.Button(sign_buttons, text="Signierung starten", command=start_sign).pack(side="left")
    ttk.Button(sign_buttons, text="Abbrechen", command=controller.cancel_sign).pack(
        side="left", padx=8)

    def open_sign():
        _open_folder(Path(sign_folder) if sign_folder else controller.sign_dir)

    ttk.Button(sign_tab, text="Ergebnisordner öffnen", command=open_sign).pack(anchor="w", pady=10)

    ttk.Label(outer, text="Keine PIN- oder Seed-Eingabe. Keine automatische Freigabe "
              "oder Bitcoin-Übertragung. Online-Prüfung nur, wenn eingeschaltet.", wraplength=wrap_width).pack(
        anchor="w", pady=(10, 0))

    def refresh():
        nonlocal export_folder, sign_folder
        for kind, value in controller.poll():
            if kind == "export":
                export_status.set(value)
            elif kind == "clear_export":
                clear_export()
            elif kind == "export_folder":
                export_folder = value
                open_export_button.state(["!disabled"])
            elif kind == "last_export":
                last_export_var.set("Letzter erfolgreicher Export: " + value + " UTC")
            elif kind == "sign":
                sign_status.set(value)
            elif kind == "sign_folder":
                sign_folder = value
        root.after(300, refresh)

    closing = False

    def finish_close():
        if controller.exporting or controller.signing:
            root.after(100, finish_close)
        else:
            root.destroy()

    def close():
        nonlocal closing
        if closing:
            return
        closing = True
        controller.shutdown()
        finish_close()

    root.protocol("WM_DELETE_WINDOW", close)
    refresh()
    root.after(0, update_notice.start)
    if watch:
        root.after(0, start_export)
    root.mainloop()


def desktop_main(mode: str, argv: list[str] | None = None) -> int:
    """Open one desktop app with its dedicated device workflow."""
    if mode not in ("export", "sign"):
        raise ValueError("unknown desktop app")
    return main(argv, desktop_mode=mode)


def main(argv: list[str] | None = None, *, desktop_mode: str | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    if desktop_mode is None:
        parser.add_argument("--mode", choices=("export", "sign"), default="export")
        parser.add_argument("--watch", action="store_true",
                            help="start BNV1 receiving after opening the export GUI")
    else:
        parser.set_defaults(mode=desktop_mode, watch=False)
    parser.add_argument("--self-test", action="store_true",
                        help="check bundled imports without GUI or hardware")
    parser.add_argument("--out-root", type=Path, help="override saved output location")
    args = parser.parse_args(argv)
    if args.watch and args.mode != "export":
        parser.error("--watch requires --mode export")
    if args.self_test:
        try:
            self_test()
        except Exception as exc:
            if sys.stderr is not None:
                print("BitNeryvo PC-Helfer SELF-TEST FAILED: " + type(exc).__name__,
                      file=sys.stderr)
            return 2
        if sys.stdout is not None:
            print("BitNeryvo PC-Helfer SELF-TEST OK")
        return 0
    try:
        with single_instance():
            if not show_notice():
                return 1
            run_gui(args.mode, args.out_root or load_output_root(), watch=args.watch,
                    standalone=desktop_mode is not None)
    except AlreadyRunning:
        import tkinter as tk
        from tkinter import messagebox
        dialog = tk.Tk()
        dialog.withdraw()
        messagebox.showinfo("BitNeryvo", "Ein BitNeryvo-Helfer ist bereits geöffnet. "
                            "Bitte dieses Fenster zuerst schließen, um den anderen Helfer zu öffnen.")
        dialog.destroy()
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
