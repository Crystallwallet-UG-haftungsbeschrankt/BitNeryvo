# Hardware und Gehäuse

Stand: 02.12.2026. BitNeryvo verwendet ein zugekauftes Waveshare-Modul. Das Modul und seine Herstellerunterlagen sind keine eigene Entwicklung von BitNeryvo.

## Nachgewiesene Zielhardware

Der Boardheader `board/bitneryvo_touch_lab.h` benennt ausdrücklich **Waveshare RP2350-Touch-LCD-3.5**, setzt RP2350B (`PICO_RP2350A=0`) und 16 MiB Flash. Die lokale Hardwaredokumentation nennt auch die Bezeichnung „/-C“. Eine konkrete PCB-Revision und die Gleichwertigkeit aller Handelsvarianten sind damit nicht nachgewiesen. Vor einem Nachbau müssen Produktaufdruck, Revision, Bestückung und Pinzuordnung abgeglichen werden. Eine allgemeine Freigabe sämtlicher Revisionen besteht nicht.

Herstellerreferenz: [Waveshare RP2350-Touch-LCD-3.5](https://www.waveshare.com/wiki/RP2350-Touch-LCD-3.5). Verlinkung ersetzt weder eine Rechteübertragung noch eine nachgeprüfte Kompatibilität künftiger Revisionen.

## Stücklistenstand

| Bestandteil | Stand |
| --- | --- |
| Waveshare RP2350-Touch-LCD-3.5 mit Touchdisplay | Zielmodul; konkrete Revision vor Beschaffung bestätigen |
| USB-C-Datenkabel | Für den dokumentierten USB-Aufbau erforderlich; reine Ladekabel ungeeignet |
| Rahmen und Rückdeckel | Eigene Gehäusebestände vorhanden; öffentliche CAD-Auswahl und Rechtezuordnung noch offen |
| Vier Verschraubungspositionen | Im Gehäusemodell vorhanden; Schraubentyp, Gewinde, Länge und Einsätze nicht ausreichend belegt |
| Druckmaterial | Dateinamen nennen PETG; tatsächliches Material und Druckparameter nicht physisch bestätigt |
| microSD | Öffentlicher Dateiexport im Produktionsbuild vorhanden; kein Nachweis eines SD-Firmwareupdatewegs |
| Akku | Nicht als Bestandteil des bestätigten DIY-Aufbaus festgelegt |

Keine unbestätigten Schraubenlängen, elektrischen Anschlüsse oder Akkuempfehlungen verwenden.

## CAD und Montage

Lokale Originalstände sind Rahmen R5 und Rückdeckel R3; deren Passung wurde vom Nutzer bestätigt. Die neueren R6/R4-Dateien sind **Passprobenentwürfe**, noch ohne bestätigten Druck und physischen Einbau. Vorhandene SCAD-Dateien importieren Ausgangs-STLs; STL ist ein abgeleitetes Netz, keine vollständige parametrisierte Konstruktion. 3MF-Dateien enthalten zusätzlich Slicerinformationen und teils lokale Metadaten und dürfen nicht ungeprüft als neutrales Downloadpaket veröffentlicht werden.

Die Modulreferenz stammt aus einem Community-Modell von Matrix Mole / Lapenas Solutions (OTP Gadget, CC BY-SA 4.0), nicht aus offiziellem Waveshare-CAD. Herkunft und Rechte der jeweiligen Geometrie müssen im Downloadpaket getrennt ausgewiesen werden; siehe [Dritthinweise](../THIRD_PARTY_NOTICES.md).

Für die Veröffentlichungsprüfung wurde ein lokales Minimalpaket mit zwei unveränderten R5/R3-STLs, zwei ausdrücklich ungeprüften R6/R4-Passproben und ihren Apache-2.0-Ergänzungsskripten vorbereitet. Die vier kopierten Meshdateien sind bytegleich; Ausgangshashes, STL-Struktur und relative SCAD-Importe wurden geprüft. Originale Creality-Projekte, Druckerprofile und Community-Modulmodelle sind nicht enthalten. Die Geometrien bleiben bis zur konkreten Rechte-/Lizenzbestätigung unveröffentlicht. Das ist keine neue physische Passprobe; Einzelheiten unter [CAD-Prüfung](CAD_REVIEW.md).

Eine belastbare Montageanleitung ist noch nicht freigegeben. Für die spätere Passprobe werden ein geeigneter 3D-Drucker/Slicer, Messmittel und zum bestätigten Schraubentyp passendes Werkzeug benötigt. Erst stromlos und ohne Kraft einsetzen; Displayglas, Anschlüsse und Tasten dürfen nicht verspannt werden. Vor endgültiger Montage sind Einbauhöhen, Schrauben, USB-/SD-Zugang und Schließung am konkreten Modul zu prüfen. Aus den vorhandenen Daten folgt kein zusätzlicher Löt- oder Verdrahtungsauftrag.

Fertig-Kriterium für eine baureife Revision: geklärte Dateirechte, bereinigte Downloads, konkrete Stückliste, dokumentierte Druckparameter und erfolgreiche physische Passprobe. Firmwareinstallation ist ein gesonderter Schritt: [INSTALLATION.md](INSTALLATION.md).
