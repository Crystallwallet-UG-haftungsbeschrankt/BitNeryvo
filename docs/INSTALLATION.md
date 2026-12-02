# Installation und Wiederherstellung

Stand: 02.12.2026. Es gibt derzeit **keinen freigegebenen universellen DIY-Erstinstaller für fabrikneue RP2350-Platinen**. Der dokumentierte RC3-Updateweg betrifft ein bereits eingerichtetes signiertes Referenzgerät mit passendem Hersteller-Prüfschlüssel und Legacy-PT0-Profil. Ein öffentliches Firmware-Downloadangebot folgt nicht allein aus dieser Beschreibung.

## Vier getrennte Vorgänge

| Vorgang | Wirkung und Grenze |
| --- | --- |
| RAM-Test | Flüchtiger Test auf dem ausdrücklich identifizierten Testboard; kein Nachweis produktiver Secure-Boot-Erzwingung |
| Flashupdate | Schreibt einen geprüften, zum Gerät passenden Firmwarebereich; vollständiges Rücklesen erforderlich |
| Provisionierung | Richtet Vertrauen und Gerätekonfiguration ein; gesondert geplant und freigegeben |
| OTP-/Rollbackänderung | Dauerhaft, gegebenenfalls bereits beim ersten normalen Boot durch den ROM-Mechanismus; nicht zurücksetzbar |

Ein Firmwareproduktname, eine Versionsnummer und der Rollbackzähler sind verschiedene Angaben. RC3 bezeichnet hier `1.2.3-RC3`; E9 ist sein Rollbackziel. Das separate R5-A/B-/Recoveryprofil ist im RC3-Legacy-Build nicht aktiv.

## Ablauf für einen später freigegebenen Updateweg

1. Hardware, Gerätekonfiguration, bisherigen Firmwarestand und Recovery-/Backupvoraussetzungen feststellen. Seeds, PINs und Sicherungen nicht einsenden oder in öffentliche Logs kopieren.
2. Offizielles Release und zugehörige öffentliche Verifikationsinformationen beziehen; Signatur, Manifest, Hash und Profil prüfen. Eine alleinige SHA-256-Prüfsumme bestätigt nicht die Herkunft.
3. Vor dem Schreiben exakt festlegen, welche Bereiche geändert werden. Ein generisches Kopieren irgendeiner UF2-Datei auf BOOTSEL ersetzt diese Prüfung nicht.
4. Update ausführen und den vorgesehenen Firmwarebereich vollständig gegen das erwartete Artefakt zurücklesen. Vault-/OTP-Dumps gehören nicht in öffentliche Berichte.
5. Normalen Start separat behandeln. Wenn der Start den OTP-Rollbackstand erhöhen kann, müssen Folgen und ausdrückliche Freigabe vorliegen. Keine routinemäßige OTP-Erhöhung bei Labortests.
6. Laufzeitfunktionen prüfen und den öffentlichen Rollbackstand anschließend verifizieren; Ergebnis und verbleibende Grenzen dokumentieren.

Diese Liste ist der Freigabeablauf, keine bereits fertiggestellte Endkunden-Installationsanwendung. Herstellerwerkzeuge enthalten lokale Bindungen und sind nicht unverändert öffentlich geeignet.

## Konkreter RC3-Nachweis und Recoverygrenze

Das vorhandene RC3-UF2 wurde signiert und übertragen; der Firmware-Readback über 1.040.384 Byte wurde als passend dokumentiert. Danach erfolgte der vom Nutzer freigegebene manuelle Neustart. Der Nutzer bestätigte normale Bedienung und passende QR-Adressen für Indizes 0–4. Dies ist eine Nutzerbestätigung, keine unabhängige vollständige Laufzeitabnahme.

Der zuletzt gelesene Rollbackstand war **E8 vor diesem Start**. E9 ist bislang nicht zurückgelesen; der aktuelle Stand darf nicht als bestätigt E9 bezeichnet werden. Bei einem erhöhten Floor kann ein älteres, ansonsten korrekt signiertes Image unzulässig werden.

BOOTSEL und ein zuvor gesichertes Firmwareartefakt garantieren bei Secure Boot, Debug-Sperre und Anti-Rollback keine beliebige Rückkehr auf alte Firmware. Eine allgemein freigegebene Wiederherstellung für neue DIY-Geräte bleibt offen. Walletwiederherstellung aus einem sicheren persönlichen Backup ist getrennt von Firmware-Recovery zu betrachten. Vor Nutzung mit Guthaben müssen Backup, Wiederherstellbarkeit und korrekte Passphrasenbehandlung ohne Offenlegung der Geheimnisse geprüft werden.

Siehe [Prüfstand](TESTING.md), [Sicherheitsarchitektur](SECURITY_ARCHITECTURE.md) und [Sicherheitsmeldungen](../SECURITY.md).
