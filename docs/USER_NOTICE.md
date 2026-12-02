# Nutzungshinweis für den Windows-Helfer

Stand: 02.12.2026. Der folgende Hinweis ist für einen sichtbaren Dialog vorbereitet; durch dieses Dokument wurde noch kein Dialog eingebaut und keine Nutzerbestätigung erhoben.

## Hinweistext

BitNeryvo ist ein DIY-Projekt im Entwicklungsstand. Firmware, Hardware, Gehäuse und Windows-Helfer sind nicht als unabhängig geprüftes Gesamtsystem freigegeben. Vorhandene Softwaretests und einzelne bestätigte Gerätefunktionen ersetzen keinen vollständigen Sicherheitsnachweis.

Fehler in Komponenten, Zufallszahlenerzeugung, Schlüsselverarbeitung, Firmware, Hilfssoftware oder Bedienung können Bitcoin gefährden oder zum Verlust führen. Nachbau und Änderungen können das Sicherheitsverhalten verändern. Ein kompromittierter Rechner, manipulierte Downloads oder physischer Zugriff sind weitere Risiken. Sicherheitsmaßnahmen reduzieren Risiken, garantieren jedoch keine Fehlerfreiheit.

Verwenden Sie nur die dokumentierte, zum Firmwareprofil passende Hardware. Prüfen Sie Herkunft, Version, Signaturinformationen und Prüfsummen eines Downloads. Die derzeit dokumentierte RC3-Firmware ist kein universeller Erstinstaller für fabrikneue Platinen. Provisionierung und erster Start können irreversible OTP-/Rollbackfolgen haben und benötigen einen ausdrücklich passenden Ablauf.

Bewahren Sie Wiederherstellungsinformationen sicher, getrennt und vollständig auf. Prüfen Sie den vorgesehenen Backup- und Wiederherstellungsablauf, bevor Sie Guthaben anvertrauen. Seeds, private Schlüssel, PINs und persönliche Walletsicherungen gehören weder in den Helfer noch in Supportmeldungen. Öffentlich bekannte Test-Mnemonics sind niemals für echte Guthaben geeignet. Nutzen Sie für geeignete Tests Testnet/Regtest; daraus folgt keine Unterstützung dieser Netzwerke durch jede Firmwarefunktion.

Der Helfer empfängt öffentliche Kontodaten und überträgt PSBT-Dateien zur lokalen Signierung. Prüfen Sie Empfänger, Betrag und Gebühren auf dem Gerät vor der Freigabe. Der Helfer sendet selbst keine Transaktion ins Bitcoin-Netz. Öffentliche Kontodaten und Transaktionsdateien können dennoch sensible Informationen über Ihr Vermögen und Ihre Aktivitäten enthalten.

Aktuelle Sicherheitsinformationen und Meldemöglichkeiten finden Sie in [SECURITY.md](../SECURITY.md), Versions- und Updateinformationen in [RELEASES.md](RELEASES.md). Weitere Grenzen stehen in [DISCLAIMER.md](../DISCLAIMER.md) und [TESTING.md](TESTING.md). Die Kenntnisnahme dieser Hinweise ist weder eine Sicherheitsgarantie noch ein vollständiger Verzicht auf gesetzliche Rechte. Zwingende gesetzliche Rechte bleiben unberührt.

**Vorgesehene Bestätigung:** „Ich habe die Hinweise zum Entwicklungsstand, zu den Risiken und zum Umgang mit Backups zur Kenntnis genommen.“

Vorgesehene Auswahl: „Weiter“ oder „Beenden“. Der bloße Download gilt nicht als dokumentierte Bestätigung. Es wird keine Erklärung verlangt, den gesamten Quellcode geprüft zu haben.

## Konkrete Integrationsstelle

Der vorhandene lokale GUI-Helfer liegt in `integrations/bitneryvo-pc-helpers/app/main.py`; Einstieg ist `run_gui()`. Er zeigt bereits Hinweise zum lokalen XPub-/PSBT-Ablauf, aber keinen vollständigen obigen Risikodialog. Vorgesehene Einbindung: nach Erzeugung des Hauptfensters und vor aktivierbaren Geräteaktionen; insbesondere muss der automatische `--watch`-Start (`root.after(0, start_export)`) bis zur Kenntnisnahme warten. „Beenden“ darf keine Geräteverbindung starten. Der Dialog ist auch später über einen sichtbaren Hilfeeintrag zugänglich zu machen.

Diese Änderung ist vorbereitet, nicht umgesetzt oder getestet. Sie erfordert keine Änderung von Kryptografie, Gerätesicherheit oder Signierfreigaben. Der lokale Hersteller-USB-Installer und Offline-Signierhelfer sind hiervon getrennte Werkzeuge und keine unverändert freigegebene allgemeine Kundenanwendung.

## Datenverarbeitung im geprüften Helfercode

`app/controller.py` organisiert lokalen seriellen Empfang und Signierung. Ausgaben liegen im gewählten Ordner, standardmäßig unter Downloads/BitNeryvo, in `Exporte` und `Signaturen`. Der Empfang verwendet eine lokale Statusdatei `.bitneryvo-watch-status.json`; Status kann Zeitangaben und lokale Ausgabepfade enthalten. `app/settings.py` speichert den gewählten Ausgabeordner lokal in `settings.json`. Fehler werden im GUI auf feste Fehlerklassen reduziert, nicht als vollständiger serieller Inhalt ausgegeben.

Die geprüften GUI-/Controllerpfade enthalten keinen Telemetrieversand oder zentralen Bestätigungsdienst. Das ist kein Audit sämtlicher Windows- oder Drittprogramme. XPub-/Descriptorexporte und signierte PSBTs sind datenschutzrelevant; veröffentlichen Sie diese Dateien und Statusprotokolle nicht ungeprüft. Es wird durch diese Vorbereitung keine neue Telemetrie, keine zentrale Sammlung von Bestätigungen und keine automatische Übermittlung eingeführt.
