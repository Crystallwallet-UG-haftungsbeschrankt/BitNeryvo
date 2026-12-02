# Buildstand und Voraussetzungen

Stand: 02.12.2026. **Die nachfolgende Beschreibung dokumentiert einen ausgeführten lokalen Build. Sie ist noch keine aus einem öffentlichen Checkout vollständig ausführbare Buildanleitung.** Der öffentliche Quell-/Werkzeugumfang muss vor einer Firmwareveröffentlichung ergänzt werden; keine vorbereitete Dokumentation wird als bereits öffentlich verfügbares Quellpaket ausgegeben.

## Nachgewiesene Umgebung

Windows, Python, CMake/Ninja, Arm GNU Toolchain 13.2.Rel1 (Compiler meldet 13.2.1), Pico SDK 2.3.1 und picotool 2.3.1 wurden im lokalen RC3-Build verwendet. CMake verlangt mindestens 3.25. Exakte Paket-/Commitbindungen aller Werkzeuge, SDK-Unterabhängigkeiten und Python-Testmodule müssen noch in ein transportables öffentliches Manifest übernommen werden. Linux und macOS sind damit nicht als geprüft zugesagt.

Der lokale Build enthält Trezor-Crypto-Anteile, eigene Kryptomodule, Nayuki qrcodegen, Pico-SDK/USB-Abhängigkeiten, generierte UI-/Schriftassets und den benachbarten Ordner `sd-export` einschließlich FatFs. Herkunft und Lizenztexte: [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## Tatsächlich verwendeter Ablauf

Aus dem lokalen Projektstamm wurden die Profile durch das vorhandene Skript gebaut:

```powershell
python tmp/bitneryvo-receive-qr/validation/build_candidate.py --profile production
python tmp/bitneryvo-receive-qr/validation/build_candidate.py --profile ram-test
```

Diese Befehle sind historische lokale Aufrufe, keine Installationsbefehle für einen frischen öffentlichen Checkout. Das Skript übernimmt Optionen aus früheren CMake-Caches und erwartet lokal bereitgestellte Werkzeuge. Beide zugehörigen Berichte melden `PASS_LOCAL_BUILD`. Im Rahmen dieser Dokumentationsarbeit wurde kein Build wiederholt.

Das Produktionsprofil aktiviert `BWT_BOOT_POLICY_MODE=PRODUCTION`, persistenten Vault, native USB-Kommunikation, PSBT-Signierung sowie eigene SHA2/KDF-Backends. `BWT_R5_AB=OFF`. Der Targetname `bitneryvo_wallet_ram_candidate` und `no_flash` beschreiben die Ausführung aus SRAM; sie machen das später signierte und im Flash installierte Produkt nicht zu einem gefahrlosen RAM-Test.

Wesentliche Eingänge:

- `source`: vollständiger RC3-Quellstand einschließlich Board-/Linkerskripten und Assets.
- `sd-export` unmittelbar daneben: vom CMake-Produktionspfad zwingend eingebunden.
- Passende Nonsecure-USB-Eingänge: Binärdatei und generierte C-/Headerdateien; RC3 führt eine lokale Kopie und Hashvergleich mit dem Ausgangsstand. Für einen öffentlichen Neubuild fehlen weiterhin die vollständig dokumentierte Generierung und übertragbare Bereitstellung.
- Vorherige Profil-Caches: derzeit noch Voraussetzung des Buildskripts, deshalb kein eigenständiger öffentlicher Neubuild.

Ausgabe des Compiler-/Linkerschritts ist unter anderem `bitneryvo_wallet_ram_candidate.raw.elf`; weitere Paketierung erzeugt ein finales ELF. Signiertes ELF und UF2 entstehen erst im gesonderten Offline-Signierprozess. Dieser Prozess wird nicht durch gewöhnliche Builds oder fremde Pull Requests ausgelöst.

## Prüfungen und offene Paketierung

Vorhandene lokale Prüfeinstiege sind `validation/check_candidate.py`, `check_qr_previews.py`, `check_qr_linked.py` und die gezielten Tests unter `source/tests`. Ihr belegter Umfang und ihre Grenzen stehen in [TESTING.md](TESTING.md). Vor Veröffentlichung müssen Laufzeitmodule, benötigte Testdateien und konkrete Aufrufe mit dem öffentlichen Paket zusammen geprüft werden. Unbekannte Abhängigkeiten werden nicht durch erfundene Installationsbefehle ersetzt.

Noch erforderlich: vollständiger bereinigter Quellbaum samt `sd-export`, Nonsecure-Erzeugung, Assetgeneratoren und erforderlichen öffentlichen Eingabedaten; fixe Abhängigkeiten; Ablösung der alten lokalen Caches; anschließend ein sauberer Neubuild aus genau diesem Paket. Bitidentische Reproduzierbarkeit wurde für dieses öffentliche Paket noch nicht nachgewiesen. [Releaseverfahren](RELEASES.md).
