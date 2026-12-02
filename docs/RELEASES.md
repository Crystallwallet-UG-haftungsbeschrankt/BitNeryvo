# Releases und Verifikation

Stand: 02.12.2026. Das Repository beschreibt einen Entwicklungsstand. Ein lokal signiertes RC-Artefakt wird durch diese Dokumentation nicht zum öffentlichen stabilen Release. Der aktuelle technische Bezug ist `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`; siehe [CHANGELOG](../CHANGELOG.md) und [Prüfstand](TESTING.md).

## Freigabeablauf

1. Verantwortliche Maintainer bestimmen Version, Quellcommit und zugehörigen unveränderlichen Release-Tag. Community-Builds sind klar als solche zu kennzeichnen.
2. Vollständigen, bereinigten Quellenumfang, Abhängigkeitsversionen, Lizenztexte, Assets und übertragbare Buildinformationen zusammenstellen. Offene Punkte aus [BUILD.md](BUILD.md) zuerst schließen.
3. Relevante Prüfungen am exakt freizugebenden Artefakt ausführen oder belegbar unveränderte Prüfergebnisse übernehmen. Getestetes Modul/Revision, Profil, bekannte Probleme und offene Grenzen nennen.
4. Manifest mit Dateinamen, Größen und SHA-256 bilden. Öffentliche Verifikationsinformationen und ihre Herkunft separat absichern. Quell-, Build-, Paket- und Signierartefakte müssen nachvollziehbar zusammengehören.
5. Produktive Signierung nur im getrennten Offlineverfahren mit berechtigter Freigabe. Private Produktionssignierschlüssel bleiben außerhalb öffentlicher Dateien und ungeschützter CI; fremde PRs dürfen keine Signierung auslösen.
6. Signiertes Ergebnis erneut prüfen und die dafür erforderlichen Installation-/Laufzeitnachweise getrennt erfassen. OTP-Folgen ausdrücklich nennen.
7. Release nach bewusster Maintainerfreigabe veröffentlichen, mit passenden Quellen, Prüfsummen, Profilangaben, bekannten Einschränkungen, Sicherheitskorrekturen und konkreten Nutzermaßnahmen.

Für RC3 sind öffentliche Quell-/Binärpaketfreigabe und vollständige DIY-Erstinstallation noch offen. Es wird in diesem Auftrag keine produktive Firmware veröffentlicht oder neu signiert.

## Was die verschiedenen Nachweise aussagen

| Nachweis | Bedeutung |
| --- | --- |
| Firmware-Signatur | Bindet das Image an einen Schlüssel; Akzeptanz hängt zusätzlich vom Geräteprofil und Rollbackstand ab |
| Git-Commit-/Tag-Signatur | Belegt eine Signatur über Git-Inhalte; ersetzt weder Firmware-Signatur noch Binärprüfung |
| Windows-Codesignierung | Bezieht sich auf das betreffende Windows-Artefakt und den Zertifikatsaussteller; ist für einen zukünftigen öffentlichen Helfer nicht allein durch Firmware-Signierung nachgewiesen |
| Build-Provenance | Beschreibt Herkunft, Eingänge und Buildprozess; eine automatisch verifizierbare Provenance ist hier nicht pauschal zugesagt |
| SHA-256 | Prüft Dateigleichheit mit dem angegebenen Wert; ohne vertrauenswürdige Quelle kein vollständiger Herkunftsnachweis |

„Reproduzierbarer Build“ wird erst verwendet, wenn die entsprechende Wiederholung aus den veröffentlichten Eingängen nachweislich geprüft ist. Ein lokaler erfolgreicher Build genügt dafür nicht.

## Downloads prüfen

Offizielle Veröffentlichungen nur über das [Projekt-Repository](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo) und dort ausgewiesene Releases beziehen. Zuerst Versions-/Profilangabe, getestete Hardware, bekannte Probleme und Signaturhinweise lesen; anschließend die tatsächlich angebotenen Prüfsummen und Verifikationswerkzeuge verwenden. Fehlen diese Angaben oder passt das Geräteprofil nicht, ist das Paket nicht zur Installation freigegeben. Eine hier genannte Prüfsumme ist kein versteckter Downloadlink.

Updates bei kompromittierten Walletschlüsseln reichen unter Umständen nicht aus. Konkrete Sicherheitsmitteilungen und private Meldewege stehen in [SECURITY.md](../SECURITY.md); hier werden keine Transaktionen mit Nutzergeldern veranlasst.
