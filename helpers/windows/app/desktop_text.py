# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""German and English text for the Sparrow Export and PSBT Signer windows."""

COPY = {
    "de": {
        "title": "BitNeryvo PC-Helfer",
        "combined": "Öffentliche Kontodaten empfangen oder eine PSBT am Wallet signieren.",
        "export": "Öffentliche Kontodaten über USB empfangen und in Sparrow importieren.",
        "sign": "Eine Transaktion aus Sparrow am Wallet prüfen und zur Signierung freigeben.",
        "folder": "Ausgabeort",
        "change": "Ändern …",
        "busy": "Bitte den laufenden Vorgang zuerst beenden.",
        "choose_folder": "BitNeryvo-Ausgabeort wählen",
        "save_error": "Der Ausgabeort konnte nicht gespeichert werden.",
        "export_tab": "XPub empfangen",
        "sign_tab": "PSBT signieren",
        "export_steps": (
            "1. Ich wähle „XPub-Empfang starten“.\n"
            "2. Am Wallet öffne ich „Sparrow Export“ und gebe den USB-Export frei.\n"
            "3. Über „Exportordner öffnen“ finde ich sparrow-descriptor.txt für den Import in Sparrow.\n"
            "4. Vor einem weiteren Export trenne ich das Gerät und verbinde es erneut."
        ),
        "start_export": "XPub-Empfang starten",
        "stop_export": "Empfang stoppen",
        "open_export": "Exportordner öffnen",
        "last_export": "Letzter erfolgreicher Export",
        "sign_steps": (
            "1. Ich speichere in Sparrow eine unsignierte PSBTv0 als Binärdatei und wähle sie hier aus.\n"
            "2. Ich wähle „Signierung starten“ und öffne am Wallet „Signieren“ (TRANSAKTION LADEN).\n"
            "3. Am Wallet prüfe ich alle Adressen, Beträge und die Netzwerkgebühr vor der Freigabe.\n"
            "4. Der Helfer prüft die Signatur und speichert SIGNED-VERIFIED.psbt. "
            "Über den Versand entscheide ich separat in Sparrow.\n"
            "Breche ich nach der Übertragung am PC ab, breche ich auch eine offene Freigabe am Wallet ab."
        ),
        "choose_psbt": "Unsignierte PSBT-Datei wählen",
        "psbt_files": "PSBT-Dateien",
        "all_files": "Alle Dateien",
        "select_psbt": "PSBT-Datei auswählen",
        "start_sign": "Signierung starten",
        "cancel": "Abbrechen",
        "open_sign": "Ergebnisordner öffnen",
        "footer": ("PIN und Seed gebe ich nur am Wallet ein. Freigabe und Versand erfolgen manuell. "
                   "Online-Prüfung nur, wenn eingeschaltet."),
    },
    "en": {
        "title": "BitNeryvo PC Helper",
        "combined": "Receive public account data or sign a PSBT on the wallet.",
        "export": "Receive public account data over USB for import into Sparrow.",
        "sign": "Review and approve a transaction from Sparrow on the wallet.",
        "folder": "Output folder",
        "change": "Change …",
        "busy": "An operation is still in progress.",
        "choose_folder": "Choose the BitNeryvo output folder",
        "save_error": "Could not save the output folder setting.",
        "export_tab": "Receive XPub",
        "sign_tab": "Sign PSBT",
        "export_steps": (
            "1. I select “Start XPub reception”.\n"
            "2. On the wallet, I open “Sparrow Export” and approve the USB export.\n"
            "3. I select “Open export folder” to find sparrow-descriptor.txt for import into Sparrow.\n"
            "4. Before another export, I disconnect and reconnect the device."
        ),
        "start_export": "Start XPub reception",
        "stop_export": "Stop reception",
        "open_export": "Open export folder",
        "last_export": "Last successful export",
        "sign_steps": (
            "1. I save an unsigned binary PSBTv0 in Sparrow and select the file here.\n"
            "2. I select “Start signing”, then open “Sign” on the wallet (LOAD TRANSACTION).\n"
            "3. I check every address, amount and the network fee on the wallet before I approve.\n"
            "4. The helper verifies the signature and saves SIGNED-VERIFIED.psbt. "
            "I decide separately in Sparrow whether to broadcast.\n"
            "If I cancel on the PC after transfer, I also cancel any pending approval on the wallet."
        ),
        "choose_psbt": "Choose an unsigned PSBT file",
        "psbt_files": "PSBT files",
        "all_files": "All files",
        "select_psbt": "Select PSBT file",
        "start_sign": "Start signing",
        "cancel": "Cancel",
        "open_sign": "Open result folder",
        "footer": ("I enter my PIN and seed only on the wallet. Approval and broadcast are manual. "
                   "Online checks run only if enabled."),
    },
}

# Translate only the fixed, sanitized status messages. Paths, timestamps and
# file contents never go through the translation table.
STATUS_EN = {
    "Empfang aus. Keine Geräteverbindung aktiv.": "Reception is off. No active device connection.",
    "Ein anderer Vorgang läuft bereits in diesem Fenster.": "Another operation is running in this window.",
    "Keine Signierung aktiv.": "No signing operation in progress.",
    "Bitte zuerst eine unsignierte PSBT-Datei auswählen.": "An unsigned PSBT file is required.",
    "Signierung konnte nicht gestartet werden.": "Could not start signing.",
    "Vorgang abgebrochen.": "Operation cancelled.",
    "Zeitlimit erreicht. Gerät und lokale Freigabe prüfen.": "Timed out. Check the device and its approval screen.",
    "Zugriff verweigert. Ausgabeordner und Gerät prüfen.": "Access denied. Check the output folder and device.",
    "Die Ergebnisdatei existiert bereits. Es wurde nichts überschrieben.":
        "The result file already exists. Nothing was overwritten.",
    "Datei oder Gerätedaten ungültig; kein verifiziertes Ergebnis gespeichert.":
        "Invalid file or device data. No verified result was saved.",
    "Gerät nicht eindeutig verfügbar oder bereits anderweitig verwendet.":
        "The device is in use or could not be uniquely identified.",
    "Gerät oder Datei nicht verfügbar. Verbindung und Ordner prüfen.":
        "Device or file unavailable. Check the connection and folder.",
    "Vorgang fehlgeschlagen.": "Operation failed.",
    "Empfang wird gestartet …": "Starting reception …",
    "Empfang gestoppt.": "Reception stopped.",
    "Warte auf lokale XPub-Freigabe am Gerät.": "Waiting for XPub approval on the wallet.",
    "Gerät erkannt; COM-Port wird bereitgestellt.": "Device detected. Waiting for the COM port.",
    "Öffentliche Kontodaten werden empfangen.": "Receiving public account data.",
    "Export gespeichert. Vor dem nächsten Export das Gerät neu verbinden.":
        "Export saved. Disconnect and reconnect the device before another export.",
    "Mehrere passende Geräte: Empfang pausiert.": "Multiple matching devices detected. Reception paused.",
    "Kein neuer Export verfügbar. Gerät abziehen und erneut verbinden.":
        "No new export available. Disconnect and reconnect the device.",
    "PSBT-Datei nicht gefunden.": "PSBT file not found.",
    "Warte auf Signiergerät; lokale Prüfung folgt am Gerät …":
        "Waiting for the signing device. Review takes place on the wallet …",
    "PC-Vorgang beendet. Gegebenenfalls am Gerät abbrechen.":
        "PC operation stopped. Cancel any pending approval on the wallet too.",
    "Signatur unabhängig geprüft und lokal gespeichert.": "Signature independently verified and saved locally.",
}
