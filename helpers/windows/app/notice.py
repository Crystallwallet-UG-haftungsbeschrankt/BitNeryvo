# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Per-launch notice shown before the Windows helper can be used."""

from __future__ import annotations

import sys

from .window import configure_window
from .update_notices import load_online_enabled, save_online_enabled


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
    wrap_width = configure_window(root)
    accepted = False
    acknowledged = tk.BooleanVar(master=root, value=False)
    saved_online = load_online_enabled()
    online = tk.BooleanVar(master=root, value=saved_online)

    outer = ttk.Frame(root, padding=16)
    outer.pack(fill="both", expand=True)
    ttk.Label(outer, text="Hinweise vor der Nutzung / Notice before use",
              font=("Segoe UI", 19, "bold")).pack(anchor="w", pady=(0, 10))

    body = ttk.Frame(outer)
    body.pack(fill="both", expand=True)
    text = tk.Text(body, wrap="word", padx=12, pady=10, font="TkDefaultFont")
    scrollbar = ttk.Scrollbar(body, orient="vertical", command=text.yview)
    text.configure(yscrollcommand=scrollbar.set)
    text.pack(side="left", fill="both", expand=True)
    scrollbar.pack(side="right", fill="y")
    de, en = NOTICE_DE, NOTICE_EN
    label = "Ich habe die Hinweise zur Kenntnis genommen. / I acknowledge the notice."
    if getattr(sys, "frozen", False):
        de += ("\n\nMicrosoft-Laufzeit. Für die mitgelieferten Microsoft-Komponenten gelten "
               "die Windows-Bedingungen im Ordner licenses. Belassen Sie alle Schutzvermerke, "
               "verwenden Sie Microsoft-Marken weder im Programmnamen noch in einer Weise, "
               "die eine Empfehlung durch Microsoft nahelegt, und geben Sie "
               "die Komponenten nur für Microsoft-Plattformen weiter. Verwenden Sie sie nicht "
               "in schädlicher, täuschender oder rechtswidriger Software. Verpflichten Sie bei "
               "Weitergabe Ihre Empfänger auf dieselben Schutzbedingungen.")
        en += ("\n\nMicrosoft runtime. The Windows terms in the licenses folder apply to the "
               "bundled Microsoft components. Retain all proprietary notices, avoid using "
               "Microsoft marks in program names or implying endorsement, and distribute the "
               "components only for Microsoft platforms. Do not include them in malicious, "
               "deceptive or unlawful software. Require recipients to agree to the same "
               "protections if you redistribute them.")
        label = ("Risiken zur Kenntnis genommen. Microsoft-Laufzeitbedingungen akzeptiert.\n"
                 "I acknowledge the risks and accept the Microsoft runtime terms.")
    text.insert("end", "DEUTSCH\n\n" + de + "\n\nENGLISH\n\n" + en)
    text.configure(state="disabled")

    checkbox = ttk.Checkbutton(
        outer,
        text=label,
        variable=acknowledged,
    )
    checkbox.pack(anchor="w", pady=(12, 8))
    ttk.Label(outer, text=(
        "Optional: Der Helfer kann einen festen öffentlichen Versionsfeed bei GitHub abrufen. "
        "GitHub erhält dabei die technische Verbindungsadresse, aber keine Wallet- oder USB-Daten. "
        "Es wird keine App-Datei heruntergeladen oder installiert. Jederzeit abschaltbar.\n"
        "Optional: the helper can check a fixed public version feed at GitHub. GitHub receives "
        "the connection address, but no wallet or USB data. No app file is downloaded or installed. "
        "You can turn this off anytime."), wraplength=wrap_width).pack(anchor="w", pady=(0, 5))
    ttk.Checkbutton(outer, text="Online-Prüfung erlauben / Allow online checks",
                    variable=online).pack(anchor="w", pady=(0, 8))
    buttons = ttk.Frame(outer)
    buttons.pack(anchor="e")

    def exit_notice() -> None:
        root.destroy()

    def continue_to_helper() -> None:
        nonlocal accepted
        if acknowledged.get():
            if online.get() != saved_online:
                try:
                    save_online_enabled(online.get())
                except OSError:
                    # The app still opens in the previously saved mode.
                    online.set(saved_online)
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
