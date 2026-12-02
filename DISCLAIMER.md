# Risiken und Grenzen

BitNeryvo ist ein DIY-Projekt für ein Bitcoin-Signiergerät. Dieser Veröffentlichungsstand enthält Dokumentation zur Vorbereitung weiterer Veröffentlichungen; er ist keine Freigabe einer produktiven Firmware, eines Kits oder eines fertigen Geräts.

Fehler in Firmware, Hardware, Windows-Helfern oder Bedienung können private Schlüssel offenlegen, Transaktionen verfälschen und zum unwiederbringlichen Verlust von Bitcoin führen. Fehlerhafte Zufallszahlenerzeugung oder Schlüsselableitung kann Schlüssel auch dann unsicher machen, wenn die Oberfläche normal funktioniert.

Manipulierte Downloads, kompromittierte Rechner und unzureichend geprüfte Updates sind weitere Risiken. Physischer Zugriff, Veränderungen am Gerät, Seitenkanäle und Fehlereinspeisung gehören zum Bedrohungsmodell. Komponentenwahl, Nachbau und eigene Änderungen können das Sicherheitsverhalten verändern. Die Verwendung eines Waveshare-Moduls überträgt dessen Prüfungen oder Herstellerangaben nicht automatisch auf das gesamte BitNeryvo-Gerät.

Öffentlicher Quellcode, eine Signatur und bestandene Einzeltests sind kein Nachweis allgemeiner Fehlerfreiheit. Eine Signatur kann Herkunft und Unverändertheit eines Artefakts belegen; sie beweist keine Fehlerfreiheit. Ein unabhängiger Gesamtaudit ist in diesem Dokumentationsstand nicht belegt. Den tatsächlichen Umfang und offene Grenzen beschreibt [SECURITY_ARCHITECTURE.md](docs/SECURITY_ARCHITECTURE.md).

## Sorgfältige Verwendung

- Erproben Sie den vorgesehenen Ablauf zuerst mit Regtest oder Testnet und ausschließlich mit eindeutig gekennzeichneten Testwerten. Öffentlich bekannte Test-Mnemonics dürfen niemals echte Guthaben sichern.
- Prüfen Sie Downloadquelle, Prüfsummen, Signatur und das passende Geräteprofil anhand der jeweiligen Releaseunterlagen. Eine Prüfsumme allein bestätigt keine vertrauenswürdige Herkunft.
- Prüfen Sie Empfänger, Betrag und Gebühren auf der vertrauenswürdigen Geräteanzeige. Ein kompromittierter Rechner kann andere Daten anzeigen oder übertragen.
- Erstellen und prüfen Sie sichere Backups nach der dafür dokumentierten Anleitung. Bewahren Sie Seed und gegebenenfalls Passphrase getrennt von ungeschützten Rechnern auf; geben Sie diese niemals an den Support weiter.
- Melden Sie Sicherheitsprobleme über [SECURITY.md](SECURITY.md). Senden Sie keine Seeds, privaten Schlüssel, PINs oder produktiven Wallet-Sicherungen. Ein Update allein macht bereits offengelegte Schlüssel nicht wieder geheim.

Diese Maßnahmen reduzieren Risiken, schließen Fehlfunktionen aber nicht aus. Nutzer müssen weder eine Prüfung des gesamten Quellcodes behaupten noch bestätigen, alle Fehler selbst erkennen zu können.

## Gesetzliche Rechte und Lizenzen

Dieser Hinweis erläutert Risiken und enthält keinen pauschalen Haftungsverzicht. Durch Download, Nachbau, Unterstützung oder Bestätigung dieses Hinweises werden zwingende gesetzliche Rechte nicht ausgeschlossen. Kostenfreiheit, Open Source und freiwillige Unterstützung begründen keine allgemeine Befreiung von Anbieter- oder Produktpflichten.

Die unveränderten Lizenztexte gelten für ihre jeweiligen Bestandteile. Diese Risikoaufklärung ändert sie nicht. Zusätzliche vertragliche Haftungsbegrenzungen sind hier nicht vereinbart; sie müssten gesondert anhand des konkreten Angebots geprüft werden. Die Grenzen ergeben sich insbesondere aus [§ 276 Abs. 3 BGB](https://www.gesetze-im-internet.de/bgb/__276.html), [§ 307 BGB](https://www.gesetze-im-internet.de/bgb/__307.html) und [§ 309 Nr. 7 BGB](https://www.gesetze-im-internet.de/bgb/__309.html). Quellenprüfung: 02.12.2026. Weitere Einordnung: [COMPLIANCE.md](docs/COMPLIANCE.md).
