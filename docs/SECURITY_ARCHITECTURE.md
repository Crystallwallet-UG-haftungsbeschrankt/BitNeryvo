# Sicherheitsarchitektur

Stand: 02.12.2026. Beschrieben wird der lokale Kandidat `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`, nicht eine allgemeine Sicherheitsfreigabe. Quellcode und Firmware sind mit dieser Dokumentation noch nicht als öffentliches Release bereitgestellt. Siehe [Prüfstand](TESTING.md), [Installation](INSTALLATION.md) und [Risiken](../DISCLAIMER.md).

## Vertrauensgrenzen und Geheimnisse

Der ARM-Secure-Bereich verarbeitet Walletzustand und Signaturen. Der separate Nonsecure-USB-Code kommuniziert über begrenzte Schnittstellen mit ihm (`src/ns_usb/secure_usb.c`, `tz_usb.c`, `ns_usb_abi.h`). Diese Trennung setzt die passende Hardwarekonfiguration und intakte Secure-Firmware voraus. TrustZone ist kein separates Secure Element und ersetzt keinen physischen Angriffstest.

`wallet_entropy_rp2350.c` liest den RP2350-TRNG, prüft Konfiguration, Zeitgrenzen und Fehlerzustände. `wallet_entropy.c` verwirft konstante und wiederholte Blöcke und konditioniert akzeptierte Daten mit SHA-256 auf 32 Byte. **256 Bit Ausgabe sind kein Nachweis von 256 Bit physischer Entropie.** Eine vollständige Qualifikation der physikalischen Quelle, etwa nach SP 800-90B, ist nicht nachgewiesen. Fehler dürfen nicht durch einen unkontrollierten Ersatzgenerator übergangen werden.

BIP39/BIP32 und secp256k1-basierte Ableitung und Signierung sind vorhanden (`wallet_bip39.c`, `wallet_hd.c`, `wallet_signing.c` und eingebundene Kryptomodule). Das konkrete Produktionsprofil aktiviert eigene SHA2-, HMAC-, PBKDF2- und DRBG-Implementierungen; weitere Trezor-Anteile bleiben enthalten. Hersteller- oder Bibliotheksprüfungen gelten nicht automatisch für deren Integration.

Der persistente Vault verwendet PBKDF2-HMAC-SHA256 mit 100.000 Iterationen und ChaCha20/Poly1305. Die Vault-Passphrase ist von der Bedien-PIN und der optionalen BIP39-Passphrase zu unterscheiden. `wallet_vault.h` verlangt für die Vault-Passphrase 20 bis 128 Zeichen; Länge allein belegt keine Stärke. Eine PIN allein wird nicht als Schutz ruhender Daten zugesichert. Das V2-Format kann nach ausdrücklicher Auswahl auch die BIP39-Passphrase im authentifizierten verschlüsselten Datensatz speichern. Dies ist bei der Backup- und Verlustbewertung zu berücksichtigen.

Zwei Flashslots mit Commit-/Rückleseschritten begrenzen unvollständige Schreibvorgänge; beschädigte Zustände werden nicht still durch ein altes Wallet ersetzt. Temporäre Schlüssel und Puffer werden an vorgesehenen Stellen überschrieben. Löschen im Programm beweist weder das Entfernen jeder externen Sicherung noch Widerstand gegen physische Speicheranalyse.

## Boot, Updates und Kommunikation

Das RC3-Profil ist `PRODUCTION`, Legacy PT0, E9, mit persistentem Vault und USB-PSBT-Signierung; R5-A/B ist deaktiviert. Boot-/Debug-Prüfungen befinden sich in `boot_policy*.c` und `glitch_guard*.c`. Das bereits eingerichtete Referenzgerät ist von einer fabrikneuen DIY-Platine zu unterscheiden. Die dokumentierte Secure-Boot-/Debug-Sperrkonfiguration ist keine automatische Eigenschaft eines heruntergeladenen Quellbaums.

Signierung, Flashübertragung, vollständiges Rücklesen und normaler Start sind getrennte Nachweise. Beim ersten Start kann der ROM-Rollbackmechanismus OTP dauerhaft erhöhen. E9 ist das Ziel des RC3-Artefakts; der zuletzt gelesene Gerätestand vor dem manuellen Start war E8. E9 wurde danach noch nicht zurückgelesen.

Der Windows-Helfer empfängt öffentliche Kontodaten und transportiert PSBTs über USB. Er erhält dadurch keine Berechtigung, eine Transaktion ohne lokale Gerätefreigabe zu genehmigen. `wallet_psbt_review.c`, `wallet_sign_transport.c` und `wallet_signing.c` begrenzen akzeptierte Eingaben und verbinden Prüfung mit der Geräteanzeige. Nutzer müssen Empfänger, Betrag und Gebühren am Gerät prüfen. Der unterstützte Pfad ist ein begrenzter BIP84/Mainnet-Entwicklungspfad; allgemeine Unterstützung beliebiger PSBTs, Scripts oder Netzwerke wird nicht behauptet. Empfangs-QR und angezeigter Text werden aus derselben öffentlichen Adresse erzeugt.

## Nachweistabelle

| Behauptung | Implementierung oder Konfiguration | Nachweis | Prüfungsumfang | Offene Grenze |
| --- | --- | --- | --- | --- |
| USB und Wallet sind getrennt | Secure/Nonsecure-USB-ABI, ARM-Secure-Profil | RC3-Produktionsbuild und Linked-ARM-Bericht | Tatsächlich gelinkter Guardadapter, 916 Fälle | TrustZone-TT-Ergebnisse im Test simuliert; keine physische Isolation vermessen |
| Fehlerzustände werden verriegelt abgewiesen | Boot-/Glitch-Guards | Linked-ARM-Bericht | MMIO-Grenzen, Einbitfehler und verriegelte Ablehnung | Kein physischer Glitch-/Seitenkanalnachweis |
| Vaultdaten werden verschlüsselt | PBKDF2 und ChaCha20/Poly1305, Flashadapter | Quellprüfung; unveränderte sicherheitsrelevante Quellen gegenüber Prüfbasis | Vorhandene Tests werden nur bei identischen Eingaben weiterverwendet | Kein Gesamtaudit, keine Zusicherung gegen Offline-Passwortraten |
| Zufallsausgabe wird geprüft und konditioniert | TRNG-Adapter, Health Checks, SHA-256 | Quellprüfung und vorhandene Testimplementierungen | Softwarepfade vorhanden | Keine belastbare physische Entropiemessung für den Gesamtaufbau |
| Firmware stammt aus dem Signierprozess | Produktionssignatur, gebundenes Manifest | RC3-Signierprüfung, 18 negative Fälle; vollständiger Flash-Readback | Konkretes RC3-Artefakt | Private Schlüssel und Signierrechner bleiben Vertrauensannahmen |
| Secure Boot und Debug-Sperre werden verlangt | Produktionspolicy; eingerichtetes Referenzgerät | Bestehende Konfigurations-/Installationsnachweise | Das untersuchte Gerät und Profil | Kein Beleg für fabrikneue oder fremde Geräte; aktuelles E9-Rücklesen offen |
| Empfangs-QR entspricht dem Text | Gemeinsame Adresse als Eingabe | 35 Linked-ARM-Decodierungen, 14 Vorschau-Decodierungen | Zusätzlich Nutzerbestätigung für Indizes 0–4 | Nutzerbericht, keine unabhängige vollständige Hardwareabnahme |

Die lokalen Dateien heißen unter anderem `production-build.json`, `LINKED-ARM-REPORT.json`, `linked-qr.json` und `USER-QR-ACCEPTANCE.json`. Ihre bereinigte Zusammenfassung steht in [TESTING.md](TESTING.md). Unbereinigte Geräteprotokolle sind keine öffentlichen Anhänge.

## Kompaktes Bedrohungsmodell

| Bedrohung | Vorhandene Gegenmaßnahme | Verbleibende Annahme oder Grenze |
| --- | --- | --- |
| Kompromittierter Rechner | Lokale Transaktionsprüfung, USB-Grenzen, Signaturprüfung im Helfer | Nutzer prüft Geräteanzeige; Host kann Daten unterschlagen und Privatsphäre verletzen |
| Bösartige USB-/PSBT-Daten | Begrenzte Parser, Zustandsmaschinen, Ablehnung nicht unterstützter Fälle | Unentdeckte Implementierungsfehler möglich |
| Manipulierte Firmware | Signaturprüfung, passendes Secure-Boot-Profil, Rollbackpolicy | Vertrauenswürdige Provisionierung und geschützter Signierschlüssel erforderlich |
| Physischer Zugriff | Debug-Sperrpolicy, Software-Guards, verschlüsselter Vault | Keine bestätigte Resistenz gegen invasive Angriffe, Seitenkanäle oder Fault Injection |
| Fehlerhafte Entropie/Schlüsselverarbeitung | Health Checks, Konditionierung, Fehlerablehnung, Testvektoren | Softwaretests ersetzen weder Quellenqualifikation noch externen Kryptografieaudit |
| Lieferkette und Backups | Versions-/Hashbindung und getrennte Backups | SDK, Compiler, Modul, Host und Aufbewahrung bleiben relevant |

Es liegt kein unabhängiger externer Gesamtaudit und keine bestätigte physische Sicherheitsabnahme vor. Der vorhandene separate interne, agentengestützte Paket-/Quellreview ist davon ausdrücklich zu unterscheiden. Sicherheitsprobleme bitte über [SECURITY.md](../SECURITY.md) melden.
