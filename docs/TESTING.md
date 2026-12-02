# Prüfungen und Grenzen

Stand: 02.12.2026. Diese Übersicht verwendet bestehende, an Artefakte gebundene RC3-Berichte. Sie behauptet keine erneute Testausführung durch die Dokumentationsänderung.

## Artefaktbindung

Kandidat: `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`.

| Artefakt | SHA-256 |
| --- | --- |
| Raw-ELF | `f691e3c5286d0df58866875285133674738c5421f5817a04c2eaca0a3647f1f2` |
| Finales ELF vor Signierung | `31261273f3f31a2c869076ca848b430ab3bdfa2c2f2e47ee48182df34ed51ef1` |
| Signiertes UF2 | `7fa1099c5b92aecddf27a4b52bc8f980157cd1bf2cf23aac397aa8beac7acbaf` |
| Paketmanifest | `2bcb8e7996eb3efc5f751912ed436f734177f619d91d0a4f72c5b4454fca60fa` |

Diese Prüfsummen identifizieren die untersuchten Dateien; sie sind keine Downloadfreigabe oder unabhängige Herkunftsgarantie.

## Dokumentierte Ergebnisse

| Prüfung | Dokumentierter Stand | Aussagegrenze |
| --- | --- | --- |
| Produktions- und RAM-Test-Build | Erfolgreiche lokale Builds | Kein sauberer öffentlicher Neubuild; keine Hardwareabnahme |
| UI-Varianten | 180 bestanden | Vorschau-/Softwareprüfung |
| QR aus UI-Vorschauen | 14 decodiert | Kein Ersatz für Kamera-/Displaytests |
| Tatsächlich gelinkter ARM-QR-Code | 35 decodiert, 6 ungültige Fälle abgewiesen | Emulierte Ausführung |
| Linked-ARM-Guard/MMIO | 916 Fälle bestanden | TrustZone-TT-Ergebnis simuliert; kein physischer Angriffstest |
| Signier-Negativprüfung | 18 Fälle abgewiesen | Konkrete Paket-/Verifierprüfung |
| Separater interner, agentengestützter Review | Paket-/Quell-/Hashbindung geprüft | Kein externer Gesamtaudit |
| Installierter Firmwarebereich | Vollständiger Readback über 1.040.384 Byte dokumentiert | Belegt geschriebenen Inhalt, nicht anschließenden sicheren Betrieb |
| Normaler Start und Empfangs-QR 0–4 | Vom Nutzer am 02.12.2026 bestätigt; exakte Übereinstimmung mit Text | Nicht unabhängig vom Host beobachtet |
| Rollbackstand nach Neustart | Offen | Letztes Rücklesen E8; Ziel E9 |

Der Linked-ARM-Bericht bestätigt unveränderte Sicherheits-, Krypto- und SD-Quellen gegenüber seiner Prüfbasis; damit werden passende frühere Prüfungen weiterverwendet, nicht als neue RC3-Testläufe gezählt. Der Linker weist 8.784 Byte Secure-Reserve und 16.384 Byte reservierten Secure-Stack aus. Dies ist kein vollständiger Laufzeitnachweis des maximalen Stackbedarfs.

## Vor der nächsten Freigabe

- Nach geänderten Eingaben betroffene Parser-, Kryptografie-, Vault-, USB-, Guard- und Signierprüfungen gezielt ausführen; bestehende Erfolge nur bei identischer Artefakt-/Quellbindung übernehmen.
- Änderungen zuerst auf dem gesondert identifizierten unsignierten Testboard entwickeln und abnehmen. Für die vorhandene RC3-Übertragung wurde wegen fehlenden Testboards eine ausdrückliche Ausnahme dokumentiert; dies ändert die Regel für zukünftige Arbeiten nicht.
- Physische Bedienung, Touch/Display, Neustart, Unterbrechungen beim Schreiben, Backup-/Wiederherstellungsablauf und relevante USB-Fälle am vorgesehenen Profil abnehmen.
- Den aktuellen öffentlichen Rollbackstand bei einem gesondert veranlassten Geräteschritt zurücklesen. Diese Dokumentationsarbeit löst keinen solchen Schritt aus.
- Eine veröffentlichbare Testumgebung aus dem bereinigten Quellenpaket prüfen. Testvektoren müssen eindeutig öffentlich/synthetisch sein und dürfen niemals echte Guthaben sichern.

Testnet/Regtest sind für geeignete Testabläufe vorzuziehen; der aktuelle begrenzte Mainnet-Signierpfad wird dadurch nicht automatisch zu einem unterstützten Testnet-Produkt. Keine echten Gelder für die Repositoryprüfung bewegen.

Nicht nachgewiesen sind ein externer Gesamtaudit, physische Seitenkanal-/Glitchresistenz, vollständige Entropiequalifikation und vollständige Hardwareabnahme. [Sicherheitsarchitektur](SECURITY_ARCHITECTURE.md).
