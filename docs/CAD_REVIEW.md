# Prüfung vor einem Gehäuse-Download

Stand und Quellenabruf: **02.12.2026**. Ergänzung zur [rechtlichen Übersicht](COMPLIANCE.md) und [Lizenzzuordnung](LICENSING.md). Dieser Stand veröffentlicht keine Gehäusedateien und vergibt keine neue Geometrielizenz.

## Konkretes Paket und Herkunft

Vorbereitet sind die unveränderten Rahmen-R5- und Rückdeckel-R3-Meshes aus den vom Nutzer bereitgestellten Creality-Projekten. Der Nutzer bestätigte die Passung seines vorhandenen Aufbaus. R6 und R4 ergänzen eine kurze Displayauflage beziehungsweise vier Schraubenstützen; sie bleiben getrennt als bislang physisch ungeprüfte Passproben. Zwei SCAD-Skripte beschreiben die Ergänzungen und importieren die Ausgangs-STLs. Ein vollständiger parametrischer Ursprungscode von R5/R3 ist nicht Teil dieses Pakets.

Die lokale Paketprüfung bestätigte unveränderte Meshkopien, bekannte Ausgangshashes, erwartete STL-Strukturen/Dreieckszahlen, endliche Koordinaten und auflösbare relative SCAD-Importe. Kein neuer Slicerlauf, kein neuer Druck-/Montagetest. Originale 3MF-Druckerprofile, absolute Quellpfade, Firmware, Bilder, Referenzmodule und Vergleichsszenen werden nicht übernommen.

Die Konstruktionsnotiz dokumentiert die Verwendung der Ausgangsmeshes und neu konstruierter Auflagen, ohne Übernahme von OTP-Gehäusegeometrie. Für den Maß-/Einbauvergleich wurde eine Community-Referenz verwendet: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step). Die [Upstream-Dokumentation](https://www.matrixmole.com/otp-gadget/docs/case) nennt CC BY-SA 4.0. Abgeleitete Modulmodelle und Vergleichsszenen enthalten fremde Geometrie und gehören nicht in das Minimalpaket. Es handelt sich nicht um offizielles Waveshare-CAD.

Eine getrennte Passungsreferenz überträgt Share-Alike nicht automatisch auf unabhängig erstellte Gehäuseteile. Die tatsächliche Übernahme geschützter Gestaltung wäre anders zu beurteilen. Die vorliegende Verarbeitungskette ist dokumentiert; ein unabhängiger vollständiger Entstehungsnachweis der angelieferten Originalmeshes liegt damit nicht vor.

## Lizenzreichweite und offene Entscheidung

Die SCAD-Ergänzungs- und Hilfsskripte tragen bereits **Apache-2.0**. Diese Lizenz gilt für ihren Skripttext; sie lizenziert importierte Eingabemodelle und gesamte STL-Ausgaben nicht automatisch neu. Die ausdrückliche Auswahl einer Lizenz für die vollständigen Gehäusegeometrien steht noch aus.

- **Empfehlung zur Entscheidung: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/legalcode.de).** Erlaubt auch kommerzielle Nutzung und Änderungen unter den Lizenzbedingungen. Namensnennung, Lizenz- und Änderungshinweise sind erforderlich; bei Weitergabe von Bearbeitungen gilt die Share-Alike-Bedingung.
- **Alternative: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/legalcode.de).** Ebenfalls Namensnennung, Lizenz- und Änderungshinweise; keine entsprechende Share-Alike-Pflicht für Bearbeitungen.

Es wurde keine der beiden Lizenzen ausgewählt oder angebracht. Die Rechteinhaber müssen die öffentliche Lizenzierung der konkret benannten Original- und abgeleiteten Geometrien autorisieren. Bereits vorhandene Apache-Hinweise bleiben erhalten. Die Standardtexte werden unverändert verwendet. Keine zusätzliche Non-Commercial-Beschränkung bei gleichzeitiger Open-Source-Behauptung. Patent- und Kennzeichenrechte werden durch diese CC-Lizenzen nicht mitlizenziert. Die Lizenzgeber können nur Rechte gewähren, über die sie tatsächlich verfügen; die offene Lizenz ist grundsätzlich unwiderruflich.

## Deutsches Recht: geprüfte Abgrenzungen

[§ 2 UrhG](https://www.gesetze-im-internet.de/urhg/__2.html) erfasst unter anderem angewandte Kunst und technische Darstellungen unter dem Vorbehalt einer persönlichen geistigen Schöpfung. Es wird weder jede technische Abmessung pauschal als geschützt noch das gesamte Gehäuse pauschal als schutzfrei eingeordnet.

[§ 29 UrhG](https://www.gesetze-im-internet.de/urhg/__29.html) unterscheidet das grundsätzlich nicht übertragbare Urheberrecht von einräumbaren Nutzungsrechten. [§ 31 UrhG](https://www.gesetze-im-internet.de/urhg/__31.html) und gegebenenfalls [§ 35 UrhG](https://www.gesetze-im-internet.de/urhg/__35.html) sind für die konkrete Rechtekette maßgeblich. Dateibesitz, eine Druckerlaubnis oder bestätigte Passung allein beweisen keine Befugnis zur weitreichenden öffentlichen Lizenzierung. Eine vollständige Übertragung des Urheberrechts auf die UG wird nicht behauptet.

[§ 32 Abs. 3 UrhG](https://www.gesetze-im-internet.de/urhg/__32.html) ermöglicht unentgeltliche einfache Nutzungsrechte für jedermann. Gesonderte Vertrags- und Vergütungsfragen anderer Beteiligter bleiben unberührt. Für diese aktuellen Dateien wird kein Ablauf der Schutzdauer nach [§ 64 UrhG](https://www.gesetze-im-internet.de/urhg/__64.html) behauptet.

## Angebotsumfang und europäischer Rahmen

Das endgültige neue Produkthaftungsrecht nennt digitale Konstruktionsunterlagen, die funktionale Informationen zur automatischen Herstellung enthalten: [BGBl. 2026 I Nr. 321](https://www.recht.bund.de/bgbl/1/2026/321/VO.html). Die in COMPLIANCE dokumentierten Übergangsvorschriften bleiben maßgeblich. Ein druckbarer Gehäusedatensatz wird deshalb nicht pauschal als rechtlich folgenlose Dokumentation behandelt. Die FOSS-Ausnahme für Software wird nicht automatisch auf CAD-Fertigungsunterlagen übertragen. Eine Veröffentlichung vor einem Stichtag ist keine pauschale Absicherung späterer Fassungen.

Die bereits geprüften CRA-Fristen und Rollen sind für passive Gehäusegeometrie, ausführbare Firmware und elektrische Kits getrennt einzuordnen. Das reine Gehäuse-Dateipaket wird nicht als CRA-zertifiziert dargestellt. Bei Erweiterung um Software, Elektronik oder Verkauf muss der konkrete Angebotsumfang erneut geprüft werden. Weder eine allgemeine CE-Pflicht für jeden CAD-Download noch eine allgemeine Befreiung durch „DIY“, Kostenfreiheit oder Spenden wird behauptet.

## Nachweisgrenze

Amtliche UrhG-Texte und offizielle CC-Texte wurden am angegebenen Datum geprüft; die allgemeine aktuelle deutsche/EU-Prüfung aus COMPLIANCE wird wiederverwendet. Es wurden keine Verträge, Rechteübertragungsurkunden oder Patent-/Designregister umfassend untersucht. Dies ist eine nachvollziehbare Prüfung mit konkreten offenen Punkten, keine anwaltliche Gesamtfreigabe. Bis zur Rechte- und Lizenzentscheidung bleibt das Geometriepaket lokal.
