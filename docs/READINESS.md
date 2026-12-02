# Veröffentlichungsbereitschaft

Stand: 02.12.2026. Dieser Änderungsstand ist für einen **Dokumentations-PR**, nicht für die Veröffentlichung einer Produktionsfirmware vorbereitet. Der PR wird nicht automatisch zusammengeführt.

## Jetzt vorbereitet

Projektbeschreibung, Anbieterkennzeichnung, Risikoaufklärung, Lizenzzuordnung, Sicherheitsarchitektur, Build-/Installationsgrenzen, Releaseprozess, Beitragsregeln, Vorlagen und einfache CI. Bestehende Apache-2.0-Lizenz und öffentliche Unterstützungsadressen bleiben erhalten.

Die Dokumentation enthält keine privaten Schlüssel, echten Seeds, Wallet-Backups oder Geräteabbilder. Der Kontrolllauf prüft den ausgewählten Arbeitsbaum und sämtliche erreichbaren historischen Git-Blobs auf verbotene Dateitypen und bekannte sensible Muster. Ergänzend wurden die Dokumente inhaltlich geprüft. Das ist keine Garantie gegen alle Arten von Geheimnissen; insbesondere können frei formulierte Passphrasen oder semantisch sensible Texte nicht vollständig automatisch erkannt werden. Secret Scanning ergänzt diese Prüfung. Bereits eingecheckte Daten werden durch .gitignore nicht entfernt.

## Konkrete Freigabepunkte

| Priorität | Bereich | Was fehlt / warum | Nächster Schritt |
| --- | --- | --- | --- |
| P1 vor öffentlicher Firmware | Quell-/Buildpaket | Bisher lokale Caches, generierte Nonsecure-Eingänge und nicht vollständig veröffentlichte Abhängigkeiten | Eigenständigen bereinigten Quellbaum samt fixierten Abhängigkeiten herstellen; Neubuild aus diesem Paket prüfen |
| P1 vor DIY-Erstinstallation | Geräteprofil | Produktionsupdate setzt eingerichtete Sicherheit voraus | Universellen Erstinstallationsablauf für unterstützte Modulrevisionen entwickeln und separat prüfen; keine OTP-Aktion in diesem Auftrag |
| P1 vor Quell-/Binär-/Assetweitergabe | Lizenzen und Rechte | Versionsgebundene Drittinventur, Toolchain-Runtime und Asset-Weitergabeumfang unvollständig | LICENSING und THIRD_PARTY_NOTICES konkret vervollständigen; keine bestehende Lizenz still ändern |
| P1 vor CAD-Release | CAD-Rechte | Noch keine bestätigte Lizenz für eigene Gehäuseteile | Rechteinhaber entscheidet CAD-Lizenz; Referenzgeometrie separat zuordnen |
| P1 vor Montageempfehlung | Mechanik | Schrauben, Revision und physische Passprobe der Änderungen offen | Hardwaredaten und reale Passprobe dokumentieren |
| P1 vor Helfer-Release | Windows | Kundenpaket/Herkunftsprüfung und Hinweisdialog fehlen | Herstellerwerkzeuge trennen; vorbereiteten Hinweis vor Geräteaktionen integrieren und testen |
| P1 vor Software-/Produktfreigabe | Rechtliche Einordnung | Konkreter Angebotsumfang, CRA-Rolle und Firmenbelege benötigen Abschluss | COMPLIANCE-Freigabepunkte mit UG und qualifizierter Rechtsprüfung klären; endgültiges BGBl wurde abgeglichen |
| P2 vor Merge | Beitragsprozess | DCO vorbereitet, keine erfundenen Erklärungen | Einführung und Ausnahmen durch Maintainer bestätigen; bisherigen Commit nicht stellvertretend sign-offen |
| P2 für Gerätestatus | Rollback | E9 im Paket, nach Nutzer-Kaltstart noch nicht zurückgelesen | Bei nächstem passenden Gerätetermin öffentlichen Zähler lesen; kein erfolgreicher Readback behauptet |
| Separate Sicherheitsabnahme | Entropie/Physik | Kein vollständiger 256-Bit-Entropiequellennachweis, kein physischer Gesamtaudit | Mess-/Qualifikationsplan und unabhängige Prüfung durchführen; bis dahin keine entsprechende Marketingzusage |

## Bereits geprüft und nicht gleichbedeutend

Bestehende RC3-Build-/Signier-/UI-/Guardnachweise werden in [TESTING](TESTING.md) zusammengefasst. Sie sind keine Abnahme jedes denkbaren Nachbaus. Eine fertig dokumentierte Prüfgrenze ist kein bestandener fehlender Test.

Repository-Einstellungen werden getrennt unter [GITHUB_SETTINGS](GITHUB_SETTINGS.md) nachgehalten. Ein CODEOWNERS-Eintrag ersetzt keine eingeschaltete Schutzregel. Website-Anpassungen kennzeichnen beide Projekte als DIY; sie dürfen daraus keinen bereits vorhandenen vollständigen Firmwaredownload ableiten.
