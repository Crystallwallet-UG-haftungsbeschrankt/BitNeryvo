# BitNeryvo · DIY-Bitcoin-Signiergerät

Ein Projekt von **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**.
BitNeryvo verbindet eine eigene Touch-Oberfläche mit lokaler Bitcoin-Transaktionsfreigabe und öffentlichen Wallet-Exporten für Sparrow. Die Hardwarebasis ist das zugekaufte **Waveshare RP2350-Touch-LCD-3.5**. Das Modul ist eine Entwicklung des Herstellers.

## Veröffentlichungsstand

**Dieses Repository enthält Projektdokumentation, Beitragsregeln und öffentliche Unterstützungsadressen.** Der intern überprüfte Kandidat ist **1.2.3-RC3**. Firmwarequellen, ausführbare Firmware, Windows-Programme und Gehäusedateien sind in diesem Dokumentationsstand noch nicht veröffentlicht. Dieser PR enthält kein produktives Firmware-Release.

Ziel ist ein nachvollziehbar nachbaubares DIY-Projekt. Ein vollständiges Open-Source-Gesamtpaket wird erst als solches bezeichnet, wenn Quellen, Buildweg und die Rechte aller Bestandteile geklärt sind. Eine fabrikneue Platine benötigt einen geprüften Erstinstallations- und Sicherheitseinrichtungsablauf; das bestehende Updatepaket ersetzt ihn nicht.

## Funktionen und Grenzen

| Bereich | Aktueller interner Stand |
| --- | --- |
| Bedienung | Deutsch/Englisch, App-Kacheln, lokales Bestätigen, sichtbare Eingabe als umschaltbare Option |
| Empfang | Abgeleitete Bitcoin-Adressen mit passendem QR-Code; Scans der Indizes 0–4 vom Nutzer als identisch bestätigt |
| Signieren | Prüfung von Empfänger, Betrag und Gebühr am Gerät; lokaler Freigabeschritt |
| Öffentlicher Export | USB mit Helfer oder microSD; Watch-only-Daten, keine Freigabe zur Signierung |
| Aktualisierung | Signierte USB-Updates für das eingerichtete Produktionsprofil; **kein microSD-Firmware-Updater** |
| Geräteschutz | Secure Boot, Debug-Sperre und weitere Schutzprüfungen im überprüften Geräteprofil; keine automatische Zusicherung für jeden Nachbau |
| Entropie/Krypto | Funktions- und Gesundheitsprüfungen; kein abgeschlossener physikalischer 256-Bit-Entropienachweis |

Es liegt kein unabhängiger Gesamtaudit vor. Softwareprüfungen, Flash-Rücklesen und erfolgreiche Bedienung sind begrenzte Nachweise. Sie ersetzen weder eine physische Sicherheitsprüfung noch eine Kundenfreigabe.

## Orientierung

- [Hardware und Gehäuse](docs/HARDWARE.md) · [Buildstand](docs/BUILD.md) · [Installation](docs/INSTALLATION.md)
- [Sicherheitsarchitektur](docs/SECURITY_ARCHITECTURE.md) · [Tests](docs/TESTING.md)
- [Risiken](DISCLAIMER.md) · [Sicherheitsprobleme privat melden](SECURITY.md) · [Windows-Hinweise](docs/USER_NOTICE.md)
- [Lizenzzuordnung](docs/LICENSING.md) · [Drittanbieterhinweise](THIRD_PARTY_NOTICES.md) · [Apache-2.0](LICENSE)
- [Beiträge](CONTRIBUTING.md) · [Zuständigkeiten](GOVERNANCE.md) · [Releases](docs/RELEASES.md) · [Änderungen](CHANGELOG.md)
- [Anbieterkennzeichnung](IMPRESSUM.md) · [Rechtliche Einordnung](docs/COMPLIANCE.md) · [Offene Freigabepunkte](docs/READINESS.md)
- [Freiwillige Unterstützung](SPENDEN.md) · [Website](https://crystallwalletug.com/)

Künftig freigegebene Downloads werden im [Releasebereich dieses Organisations-Repositories](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases) referenziert. Ohne passendes Release einschließlich Profil und Prüfinformationen ist kein öffentlicher Produktionsdownload freigegeben.

## English summary

BitNeryvo is a DIY Bitcoin signing-device project offered by Crystallwallet UG (haftungsbeschränkt), using a separately purchased Waveshare module. This repository publishes documentation and contribution information, **not firmware, source/build packages or enclosure files**. Internal candidate: 1.2.3-RC3. There is no independent whole-product security audit or completed physical 256-bit entropy qualification. Report vulnerabilities privately via [SECURITY.md](SECURITY.md). Voluntary support is not a device purchase or preorder.
