# Lizenzzuordnung und Rechte

Stand: **02.12.2026**. Diese Zuordnung bewahrt die bestehende Apache-2.0-Entscheidung. Sie erteilt keine neue Lizenz für bisher ungeklärte CAD-, Bild- oder Fremdanteile und behauptet keine vollständige Rechteübertragung an die UG.

Die aktuelle Repository-Veröffentlichung umfasst Dokumentation. Firmwarequellen, Bootloader, Windows-Programme, Binärdateien und CAD werden durch diese Dokumentation weder mitveröffentlicht noch als vollständig freigegeben bezeichnet. Der bestehende zentrale Lizenztext bleibt unverändert. Die ältere lokale Entscheidung `firmware/bitneryvo-rp2350-touch/LICENSING.txt` vom 12.11.2026 erfasst eigene Softwarebeiträge in ihrem bezeichneten Verzeichnis; sie ist keine pauschale Lizenz für jede Datei des Arbeitsbereichs.

| Bestandteil | Zuordnung und Grenze |
| --- | --- |
| Eigene Firmware und eigene Bibliotheken | Apache-2.0 gemäß bestehender Entscheidung; vorhandene Copyright-, NOTICE- und `.license`-Vermerke erhalten. Drittanteile bleiben separat. |
| Bootloader, Start- und Updatecode | Eigene ausdrücklich erfasste Beiträge entsprechend Apache-2.0; ROM, SDK-Bootcode und fremde Komponenten behalten eigene Rechte. Vor Quell-/Binärrelease konkrete Dateizuordnung nachweisen. |
| Windows-Helfer | Nicht pauschal durch eine auf das Firmwareverzeichnis begrenzte Erklärung erfasst. Öffentlichen Prüfer, Updatehelfer und interne Herstellerwerkzeuge trennen; Herkunft, Abhängigkeiten und vorhandene Lizenzvermerke dateibezogen freigeben. |
| SDKs und Fremdbibliotheken | Siehe [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). Mischlizenzen bleiben erhalten. |
| Dokumentation | Bestehende Repository-Lizenz und konkrete Vermerke beachten. Fremde Abbildungen, eingebundene Texte und Herstellerunterlagen sind nicht automatisch eigene Dokumentation. |
| Gehäusegeometrie und Druckdateien | Ausdrückliche CAD-Lizenzentscheidung und Berechtigung zur öffentlichen Lizenzierung der ursprünglichen R5/R3-Meshes sowie R6/R4 noch offen. Keine stillschweigende Apache-2.0-Zuordnung. Siehe [CAD-Prüfung](CAD_REVIEW.md). |
| SCAD-Ergänzungs- und Gehäuse-Hilfsskripte | Vorhandene Apache-2.0-Dateiköpfe gelten für den Skripttext. Die importierten ursprünglichen STL-Meshes werden dadurch nicht automatisch Apache-lizenziert. |
| Community-Modulreferenz | OTP Gadget / Matrix Mole / Lapenas Solutions, nach vorhandener Rechteprüfung CC BY-SA 4.0; bei Weitergabe Herkunft, Änderungen und Share-Alike prüfen. Keine offizielle Waveshare-CAD-Datei. |
| Schriften und generierte Glyphen | Noto unter SIL OFL 1.1; Lizenz und Herkunft auch für daraus erzeugte Assets erhalten. |
| Bilder, Icons und Porträt | Einzelrechte und Weitergabebefugnis gesondert nachweisen. Eigene Softwarelizenz ersetzt keine Bild- oder Persönlichkeitsrechte. |
| Sparrow-Icon | Die vom Nutzer mitgeteilte Erlaubnis für Verwendung im Firmware-UI ist berücksichtigt. Öffentliche Weitergabe der Assetdatei und Firmware sowie Bedingungen noch dokumentieren; keine private Korrespondenz veröffentlichen. Keine behauptete Zertifizierung oder Partnerschaft. |
| BitNeryvo-Name und Logo | Marken- und Kennzeichenrechte bleiben gesondert. Apache-2.0 erteilt keine allgemeine Markenlizenz. |
| Waveshare-Modul und Herstellerdesign | Zugekauftes Fremdprodukt. Weder als eigene Entwicklung noch als durch die eigene Projektlizenz freigegeben darstellen. |

## Bedingungen für spätere Pakete

Für jede veröffentlichte Datei müssen Herkunft, anwendbarer Text und notwendige Hinweise feststehen. Eine Liste von Lizenznamen ersetzt die mitzuliefernden Originaltexte nicht. Änderungen sind nach den jeweiligen Bedingungen zu kennzeichnen. Bei einem Binärpaket sind die tatsächlich enthaltenen Komponenten, Assets und Laufzeitanteile anhand des konkreten Builds zuzuordnen. Das ältere Drittmanifest allein bestätigt diese Zuordnung für den neuen Empfangs-QR-Stand nicht.

MIT-, BSD- und Apache-Anteile lassen sich grundsätzlich unter Wahrung ihrer jeweiligen Bedingungen gemeinsam ausliefern; OFL-Schriften und weitere Mischanteile sind gesondert zu behandeln. Dies ist keine abschließende Kompatibilitätsprüfung des gesamten noch nicht zusammengestellten Quell- oder Binärpakets. Kommerzielle Nutzung wird nicht zusätzlich verboten. Das gesamte Projekt wird bis zur vollständigen Rechtezuordnung nicht als vollständig Open Source bezeichnet.

## GPLv3 und Installation Information

Im hier ausgewerteten Firmwareinventar wurde kein konkreter GPLv3-Firmwarebestandteil festgestellt. Die Toolchain enthält jedoch gesondert zu prüfende GCC-Laufzeitbedingungen; daraus folgt ohne Prüfung der Runtime Library Exception keine pauschale GPLv3-Zuordnung der Firmware.

Falls ein künftiges Paket tatsächlich GPLv3-Code umfasst, sind bei Weitergabe eines betroffenen User Product die Voraussetzungen und Pflichten nach GPLv3 Abschnitt 6 einschließlich Installation Information konkret zu prüfen. Dies betrifft den tatsächlichen Vertriebsweg, die beteiligten Komponenten und die Möglichkeit, geänderte Software zu installieren. Denkbare Lösungen sind eine rechtlich geeignete getrennte Komponente, ein anderer zulässig lizenzierter Bestandteil oder ein geeignetes Installationsverfahren; eine Entscheidung erfordert den konkreten Befund. Produktionssignierschlüssel werden dafür nicht veröffentlicht und Sicherheitsfunktionen nicht eigenmächtig abgeschaltet.

## Freigabepunkte

1. **Vor Quell-/Binärrelease:** vollständiges versionsgebundenes Drittinventar, Originaltexte, Buildzuordnung und Hinweise herstellen; offene Trezor-Revision sowie GCC/Newlib-Anteile klären.
2. **Vor Assetweitergabe:** Sparrow-Weitergabeumfang sowie Bild-, Porträt- und Logo-Nutzungsrechte dokumentieren.
3. **Vor CAD-Release:** eigene CAD-Lizenz ausdrücklich entscheiden und Referenz-/Ableitungsrechte nachweisen.
4. **Vor Windows-Release:** öffentliche Dateien und Abhängigkeiten auswählen und deren Lizenzzuordnung bestätigen.

## Quellen und Nachweisgrenze

Am 02.12.2026 ausgewertet: lokale `LICENSING.txt`, `third-party-notices/manifest.json`, RC2-Veröffentlichungsprüfung vom 01.12.2026 sowie Nayuki-Dateiköpfe und README des aktuellen Empfangs-QR-Quellstands. Native Lizenztexte wurden nicht verändert.

- [Apache License 2.0, insbesondere Abschnitte 4 und 6](https://www.apache.org/licenses/LICENSE-2.0), abgerufen 02.12.2026.
- [GPLv3, Abschnitt 6](https://www.gnu.org/licenses/gpl-3.0.html) und [GCC Runtime Library Exception 3.1](https://www.gnu.org/licenses/gcc-exception-3.1.html): maßgebliche Texte für die bedingte Einzelfallprüfung; kein neuer GPLv3-Konflikt damit festgestellt.
- [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/): Lizenz der in der vorhandenen Rechteprüfung bezeichneten Community-Referenz.
