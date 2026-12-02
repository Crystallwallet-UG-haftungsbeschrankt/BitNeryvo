# Drittbestandteile und Herkunft

Stand: **02.12.2026**. Vorbereitendes Inventar für spätere Quell- und Binärveröffentlichungen, keine vollständige Releasefreigabe. Dieses Dokumentationsrepository liefert die nachstehenden Software-/CAD-Komponenten nicht aus. Die Aufstellung ersetzt nicht die Originaltexte, die bei deren späterer Weitergabe beizufügen sind. Projektlizenz: siehe [LICENSING.md](docs/LICENSING.md).

Versionsangaben stammen, soweit nicht anders angegeben, aus dem vorhandenen lokalen Drittmanifest. Dessen Aussagen zu einem älteren Build sind kein Nachweis für jedes Objekt des aktuellen Empfangs-QR-Builds.

| Bestandteil / Herkunft | Erfasster Stand | Lizenz und erforderliche Behandlung |
| --- | --- | --- |
| [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk/tree/079c6f39023649b154152db30f1d781e884879bc) | 2.3.1, `079c6f39023649b154152db30f1d781e884879bc` laut Manifest | BSD-3-Clause für den SDK-Haupttext; separate Unterkomponenten beachten. Original Copyright, Bedingungen und Haftungshinweise erhalten. |
| CMSIS Core stub im Pico SDK | SDK-Stand wie oben | Apache-2.0; Originaltext und einschlägige Hinweise mitführen. Tatsächlich eingebundene Teile ermitteln. |
| pico_printf im Pico SDK | SDK-Stand wie oben | MIT; Originaltext und Copyright erhalten. |
| [TinyUSB](https://github.com/hathach/tinyusb/tree/86ad6e56c1700e85f1c5678607a762cfe3aa2f47) | 0.18.0, `86ad6e56c1700e85f1c5678607a762cfe3aa2f47` laut Manifest | MIT; auch bearbeitete Treiber behalten Herkunft und Lizenz. Nonsecure-USB-Build konkret zuordnen. |
| [Trezor Crypto](https://github.com/trezor/trezor-crypto) | Upstream-Revision im vorhandenen Inventar nicht festgehalten | Gemischte dateibezogene Bedingungen, unter anderem MIT und separate Komponentenhinweise. Vollständigen vorhandenen LICENSE-Inhalt erhalten. Nicht pauschal Apache-2.0; nicht vollständig durch eigene Kryptoroutinen ersetzt. |
| Trezor ChaCha20/Poly1305 | Revision offen | Lokaler MIT-Text für Will-Glozer-Anteile plus Hinweise des übergeordneten Mischinventars; konkrete Dateien zuordnen. |
| [Waveshare RP2350-Touch-LCD-3.5](https://github.com/waveshareteam/RP2350-Touch-LCD-3.5/tree/c82c14715b03e32ed1ccc57703ce079ba88e9b59) | `c82c14715b03e32ed1ccc57703ce079ba88e9b59` laut Manifest | Repository Apache-2.0; lokale Herkunftsnotiz enthält zusätzliche MIT-Hinweise für bearbeitete DEV_Config-/FT6336U-Anteile. Beide Ebenen erhalten; keine eigene Lizenz auf das Moduldesign behaupten. |
| [Noto Fonts](https://github.com/notofonts/noto-fonts/tree/ffebf8c1ee449e544955a7e813c54f9b73848eac) / Noto Sans Mono | `ffebf8c1ee449e544955a7e813c54f9b73848eac` laut Manifest | SIL OFL 1.1; Originaltext, Copyright und Herkunft für Schriftquellen und erzeugte Bitmap-Glyphen mitführen. |
| [FatFs / ChaN](https://elm-chan.org/fsw/ff/) | Lokaler Dateikopf `R0.15 w/patch1`, Copyright 2022 ChaN | Eigener permissiver FatFs-Lizenztext im Dateikopf. Originalbedingungen unverändert erhalten; nicht durch Apache-2.0 ersetzen. |
| [BIP380 Descriptor-Checksum](https://github.com/bitcoin/bips/blob/master/bip-0380.mediawiki) | Lokale Übersetzung des Referenzalgorithmus; exakter Upstream-Commit offen | BSD-2-Clause nach vorhandener Rechteprüfung; ursprünglichen Hinweis und Änderungen der Übersetzung dokumentieren. |
| [Nayuki QR Code generator, C](https://github.com/nayuki/QR-Code-generator/tree/9a217d443937f60cc56c1458c39a211d7f2d3af5) | `9a217d443937f60cc56c1458c39a211d7f2d3af5`; lokale `qrcodegen.c` und `.h` | MIT, Copyright Project Nayuki. Vollständige Hinweise stehen in beiden Dateiköpfen. Lokales README dokumentiert unveränderte Kopien. Die verwendete QR-Version 3 bezeichnet das QR-Format, keine Bibliotheks-Releaseversion. |
| [Sparrow](https://github.com/sparrowwallet/sparrow) / UI-Icon | Asset-Revision offen | Lokaler Apache-2.0-Text und Nutzerangabe zur Erlaubnis der UI-Verwendung. Öffentliche Asset-/Firmwareweitergabe sowie Bild-/Markenrechte gesondert dokumentieren. Keine Zertifizierung ableiten. |
| GNU ARM Toolchain / GCC / Newlib | Arm GNU Toolchain 13.2.Rel1, GCC 13.2.1 laut vorhandenem Manifest | Compiler, eingebundene Runtime und gegebenenfalls weiterverteilte Werkzeuge unterscheiden. Für konkrete Archivmember GPL-Bedingungen mit GCC Runtime Library Exception sowie dateibezogene Newlib-Lizenzen prüfen. Vollständige Text-/Memberzuordnung offen. |
| Community-Modulreferenz OTP Gadget / Matrix Mole / Lapenas Solutions | Herkunft laut RC2-Rechteprüfung; konkrete öffentliche Quelldatei vor CAD-Release zu binden | CC BY-SA 4.0; Attributionskette, Quelle, Lizenz, Änderungen und Share-Alike bei Ableitungen beachten. Keine offizielle Waveshare-CAD-Datei. |

## Noch zu vervollständigen

Vor einem Softwarepaket müssen exakte Quelldateien, Hashes/Revisionen, generierte Assets, Änderungen und die tatsächlich eingebundenen Objekte mit den Originaltexten zusammengeführt werden. Manifesteinträge allein belegen nicht, dass die bezeichneten Textdateien im konkreten Paket bereits vorhanden sind. Insbesondere Trezor, GCC/Newlib und der separate USB-Baustein bleiben offene Zuordnungen. Vor Werkzeugweitergabe sind deren eigene Laufzeit- und Paketabhängigkeiten zusätzlich zu inventarisieren.

Die Herkunftslinks sind Referenzen, keine Aussage, dass jede verlinkte Datei am 02.12.2026 neu verglichen wurde. Lokal gelesen wurden das vorhandene Drittmanifest, die RC2-Rechteprüfung, der Pico-SDK-Lizenzkopf, der FatFs-Kopf und die aktuellen Nayuki-Dateien. Der gegenwärtige Auftrag verändert keine nativen Lizenztexte und veröffentlicht keine dieser Komponenten.
