# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Per-launch notice shown before the Windows helper can be used."""

from __future__ import annotations


NOTICE_DE = (
    "Wir entwickeln BitNeryvo als DIY-Bitcoin-Wallet. Hardware, Firmware und "
    "Helfer können Fehler und Sicherheitslücken enthalten. Ein unabhängiger "
    "Sicherheitsaudit des Gesamtsystems steht aus. Vollständige Sicherheit "
    "können wir nicht garantieren. Bei einem Fehler können Sie Bitcoin verlieren.\n\n"
    "Prüfen Sie Bauteile, Montage und Firmware vor der Nutzung. Verwenden Sie "
    "Updates aus dem offiziellen Projekt-Repository. Testen Sie die Wiederherstellung "
    "mit Ihrem Offline-Backup, bevor Sie Guthaben empfangen. Vergleichen Sie beim "
    "Signieren Empfängeradresse, Betrag und Gebühr auf dem Wallet.\n\n"
    "Diese Kenntnisnahme ändert Ihre gesetzlichen Rechte nicht."
)

NOTICE_EN = (
    "We develop BitNeryvo as a DIY Bitcoin wallet. The hardware, firmware and helper "
    "may contain bugs and security vulnerabilities. An independent security audit "
    "of the complete system is still outstanding. We cannot guarantee complete "
    "security. A failure can result in loss of Bitcoin.\n\n"
    "Check the parts, assembly and firmware before use. Obtain updates from the "
    "official project repository. Test recovery with your offline backup before "
    "receiving funds. When signing, check the recipient address, amount and fee "
    "on the wallet.\n\n"
    "Acknowledging this notice does not waive your legal rights."
)


def show_notice() -> bool:
    """Return True only after an explicit checkbox and Continue in this process."""
    import tkinter as tk
    from tkinter import ttk

    root = tk.Tk()
    root.title("BitNeryvo – Hinweise / Notice")
    root.geometry("800x680")
    root.minsize(650, 540)
    accepted = False
    acknowledged = tk.BooleanVar(master=root, value=False)

    outer = ttk.Frame(root, padding=16)
    outer.pack(fill="both", expand=True)
    ttk.Label(outer, text="Hinweise vor der Nutzung / Notice before use",
              font=("Segoe UI", 15, "bold")).pack(anchor="w", pady=(0, 10))

    body = ttk.Frame(outer)
    body.pack(fill="both", expand=True)
    text = tk.Text(body, wrap="word", padx=12, pady=10, font=("Segoe UI", 10))
    scrollbar = ttk.Scrollbar(body, orient="vertical", command=text.yview)
    text.configure(yscrollcommand=scrollbar.set)
    text.pack(side="left", fill="both", expand=True)
    scrollbar.pack(side="right", fill="y")
    text.insert("end", "DEUTSCH\n\n" + NOTICE_DE + "\n\nENGLISH\n\n" + NOTICE_EN)
    text.configure(state="disabled")

    checkbox = ttk.Checkbutton(
        outer,
        text="Ich habe die Hinweise zur Kenntnis genommen. / I acknowledge the notice.",
        variable=acknowledged,
    )
    checkbox.pack(anchor="w", pady=(12, 8))
    buttons = ttk.Frame(outer)
    buttons.pack(anchor="e")

    def exit_notice() -> None:
        root.destroy()

    def continue_to_helper() -> None:
        nonlocal accepted
        if acknowledged.get():
            accepted = True
            root.destroy()

    continue_button = ttk.Button(buttons, text="Weiter / Continue",
                                 command=continue_to_helper, state="disabled")
    ttk.Button(buttons, text="Beenden / Exit", command=exit_notice).pack(side="right", padx=(8, 0))
    continue_button.pack(side="right")
    checkbox.configure(command=lambda: continue_button.configure(
        state="normal" if acknowledged.get() else "disabled"))
    root.protocol("WM_DELETE_WINDOW", exit_notice)
    root.mainloop()
    return accepted
