# BitNeryvo · DIY Bitcoin signing device

[English](#english) · [Deutsch](#deutsch)

**1.2.3-RC5 · `FW1.2.3-RC5-FlashCompat-E11`**

[Signed firmware and Windows updater / Signierte Firmware und Windows-Updater](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) · [Source / Quellcode](firmware/README.md) · [SHA-256](docs/RELEASES.md)

[![Front, left and rear views of BitNeryvo in its transparent orange case](artwork/gallery/bitneryvo-rc4.png)](artwork/gallery/bitneryvo-rc4.png)

The photos show the RC4 interface in our R6 frame and R4 cover. / Die Bilder zeigen die RC4-Oberfläche in unserem Rahmen R6 mit Rückdeckel R4. [Image credits / Bildnachweise](artwork/gallery/CREDITS.md)

## English

We develop BitNeryvo at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**. It is a Bitcoin signing device built around the Waveshare RP2350-Touch-LCD-3.5. Sparrow prepares transactions on your computer. You check the receiving address, amount and network fee and approve the signature on the wallet.

### Choose your setup

| What you have | Where to start |
| --- | --- |
| New Waveshare reference module, including a board that starts a demo | Initial setup installs a partition table and establishes which signing key the chip trusts. Our [first-installer source and offline tests](tools/first-install-rc5/README.md) are available for review. The end-to-end hardware test is still open. The RC5 update ZIP below requires an already configured wallet. [First-install availability and compatible hardware](docs/INSTALLATION.md#factory-new-reference-module) |
| Configured BitNeryvo wallet | Install the signed RC5 update over USB using our Windows x64 helper. The first normal start can permanently set the minimum firmware level to **E11**. Firmware below E11 will then stop booting. [Device requirements and recovery](docs/INSTALLATION.md) |
| Working wallet you want to use with Sparrow | Export a watch-only account over USB or microSD. Use our PSBT Signer helper to send a transaction to the device for review. [Sparrow Export and PSBT Signer downloads and instructions](docs/USER_NOTICE.md) |

**Update an existing wallet**

1. Check your offline recovery backup privately. From the [official RC5 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5), download the signed firmware ZIP, the Windows x64 updater ZIP and `SHA256SUMS.txt`. Compare both ZIP checksums, then extract each ZIP into its own folder. [Exact filenames and hashes](docs/RELEASES.md)
2. Connect only the intended wallet. Hold **BOOT**, press and release **RESET**, then release **BOOT**. In `BitNeryvo-Firmware-Update.exe`, select the extracted **`C-PRODUCTION.signed.uf2`** file. Check the package, device ID and target E11 before confirming the transfer.
3. Keep USB connected until the helper confirms the full firmware comparison. After a successful comparison, unplug and reconnect USB without pressing a button. Unlock privately and check the firmware version and your known first receive address on the device. If the helper reports an incomplete write or a mismatch, save its message and follow the [recovery instructions](docs/INSTALLATION.md#first-boot-and-recovery).

### Optional AI setup guide

Copy the prompt for your starting point. Use the AI for guidance while you operate the helper and the wallet. Keep recovery words, PINs, passwords, private keys and backups out of the chat.

**New module**

```text
Guide me through first setup of a Waveshare RP2350-Touch-LCD-3.5 for BitNeryvo 1.2.3-RC5. Use only https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo and its official releases. First check whether there is a published first installer for this board. Tell me the exact asset name and where its checksum is published. If only an updater for configured wallets is available, stop there. If a first installer is available, explain one step at a time. Tell me what an existing demo means, what an erase would remove, and which security settings become permanent. Leave each device action and confirmation to me.
```

**Existing wallet**

```text
Help me update my already configured BitNeryvo wallet to FW1.2.3-RC5-FlashCompat-E11 on Windows. Read https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5 and the installation guide in that repository. Give me the two ZIP filenames and show me how to compare their SHA-256 hashes locally. Explain how I identify the intended wallet in BOOTSEL, what the helper checks, and what E11 means before my first normal boot. Wait for my result at each step. If a hash or device check fails, stop and explain the message. I will confirm transfers and enter credentials privately.
```

### Use and build

- **Receive:** Open **Addresses** and select an address. The QR code encodes the address printed beside it.
- **Test:** Open **Entropy & Crypto** for the generator health checks and crypto self-tests. We have not established 256 bits of physical min-entropy. [Test results](docs/TESTING.md)
- **Build:** We physically fit-tested the R5/R6 frames and R3/R4 covers. Four **M2 × 6 mm** screws secure the cover and module. [Module and order links](docs/HARDWARE.md#supported-reference-module) · [Case files and screws](hardware/case/README.md) · [Firmware build and tests](docs/BUILD.md)
- **Adapt the interface:** Our startup graphic, TEDDYSOLUTIONS portrait and emblem are available under CC BY 4.0. [Artwork, attribution and Sparrow icon terms](artwork/interface/README.md)

We encrypt stored wallet secrets and designed the device for use while you control physical access. Resistance to physical key extraction remains unverified. [Security architecture and physical access](docs/SECURITY_ARCHITECTURE.md#physical-access)

### Verify the firmware or review the design

[RC5 security test report, 7 December 2026](docs/RC5_SECURITY_REPORT.md)

Our [threat model](docs/THREAT_MODEL.md) describes what happens when the computer, removable media or the device itself is outside your control. Our [build and comparison guide](docs/BUILD.md) explains how to select the reviewed PR revision or eventual merge commit by its full SHA. A local rebuild at the corrected PR revision matched the unchanged signed RC5 image's complete load content, signing metadata and padding. The historical RC5 tag is a different source tree. This software result does not replace a device test or create a release attestation. We publish the [results for each tested revision](docs/TESTING.md). An independent whole-device audit is still open. [Independent review and reporting](SECURITY.md#independent-review) · [Community Q&A](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/discussions/categories/q-a)

## Deutsch

Wir entwickeln BitNeryvo bei der **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS** als Bitcoin-Signiergerät zum Selbstbau. Die Firmware läuft auf dem Waveshare RP2350-Touch-LCD-3.5. Sparrow bereitet die Transaktion am Computer vor. Empfängeradresse, Betrag und Netzwerkgebühr prüfst du auf dem Wallet und gibst die Signatur dort frei.

### Der richtige Einstieg

| Was du hast | Was du brauchst |
| --- | --- |
| Neues Waveshare-Referenzmodul, auch mit vorinstallierter Demo | Die Ersteinrichtung installiert die Partitionstabelle und hinterlegt den vertrauenswürdigen Signierschlüssel im Chip. Unser [Erstinstaller mit Quellcode und Offline-Tests](tools/first-install-rc5/README.md) ist zur Durchsicht verfügbar. Der vollständige Gerätetest steht noch aus. Das RC5-Update-ZIP setzt ein eingerichtetes Wallet voraus. [Stand der Erstinstallation und unterstützte Hardware](docs/INSTALLATION.md#ersteinrichtung-eines-neuen-moduls) |
| Bereits eingerichtetes BitNeryvo-Wallet | Das signierte RC5-Update wird per USB mit unserem Windows-x64-Helfer übertragen. Der erste normale Start kann die Mindeststufe dauerhaft auf **E11** anheben. Firmware unter E11 startet danach nicht mehr. [Geräteanforderungen und Wiederherstellung](docs/INSTALLATION.md) |
| Laufendes Wallet für Sparrow | Exportiere die öffentlichen Kontodaten per USB oder microSD. Der PSBT-Signierhelfer übergibt eine Transaktion zur Prüfung an das Gerät. [Helfer und Anleitung für Sparrow](docs/USER_NOTICE.md) |

**Ein bestehendes Wallet aktualisieren**

1. Prüfe deine Offline-Sicherung privat. Lade aus dem [offiziellen RC5-Release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) das signierte Firmware-ZIP, den Windows-x64-Updater und `SHA256SUMS.txt`. Vergleiche beide ZIP-Prüfsummen und entpacke die ZIPs in getrennte Ordner. [Dateinamen und Prüfsummen](docs/RELEASES.md)
2. Schließe nur das gewünschte Wallet an. Halte **BOOT**, drücke kurz **RESET** und lasse anschließend **BOOT** los. Öffne `BitNeryvo-Firmware-Update.exe` und wähle die entpackte Datei **`C-PRODUCTION.signed.uf2`**. Prüfe Paket, Gerätekennung und Zielstufe E11, bevor du die Übertragung bestätigst.
3. Lass USB angeschlossen, bis der Helfer den vollständigen Firmwarevergleich bestätigt. Ziehe danach USB kurz ab und stecke es ohne Tastendruck wieder ein. Entsperre privat und vergleiche die Firmwareversion und deine bisherige erste Empfangsadresse am Gerät. Meldet der Helfer einen Abbruch oder eine Abweichung, sichere die Meldung und folge der [Anleitung zur Wiederherstellung](docs/INSTALLATION.md#first-boot-and-recovery).

### Optionale KI-Anleitung

Kopiere den Prompt für deinen Ausgangspunkt. Die KI erklärt die Schritte. Den Helfer und das Gerät bedienst du selbst. Recovery-Wörter, PIN, Passwörter, private Schlüssel und Sicherungen bleiben außerhalb des Chats.

**Neues Modul**

```text
Begleite mich bei der Ersteinrichtung eines Waveshare RP2350-Touch-LCD-3.5 für BitNeryvo 1.2.3-RC5. Nutze nur https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo und die offiziellen Releases dieses Repositorys. Prüfe zuerst, ob ein Erstinstaller für dieses Modul veröffentlicht ist. Nenne den exakten Dateinamen und die Quelle der Prüfsumme. Wenn nur ein Updater für eingerichtete Wallets verfügbar ist, halte hier an. Gibt es einen Erstinstaller, erkläre mir immer nur den nächsten Schritt. Erkläre mir, was eine vorhandene Demo bedeutet, was beim Löschen verloren geht und welche Sicherheitseinstellungen dauerhaft sind. Alle Geräteaktionen und Bestätigungen übernehme ich selbst.
```

**Bestehendes Wallet**

```text
Hilf mir, mein bereits eingerichtetes BitNeryvo-Wallet unter Windows auf FW1.2.3-RC5-FlashCompat-E11 zu aktualisieren. Lies https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5 und die Installationsanleitung im selben Repository. Nenne beide ZIP-Dateien und zeige mir, wie ich ihre SHA-256-Prüfsummen lokal vergleiche. Erkläre, wie ich mein Gerät in BOOTSEL erkenne, was der Helfer prüft und was E11 beim ersten normalen Start bedeutet. Warte nach jedem Schritt auf mein Ergebnis. Bei einer falschen Prüfsumme oder Gerätekennung halte an und erkläre die Meldung. Die Übertragung bestätige ich selbst, Zugangsdaten gebe ich privat ein.
```

### Bedienung und Nachbau

- **Empfangen:** Öffne **Adressen** und wähle eine Empfangsadresse. Ihr QR-Code enthält den daneben angezeigten Text.
- **Prüfen:** Unter **Entropie & Krypto** laufen die Zustandsprüfungen des Zufallsgenerators und die Krypto-Selbsttests. Der physikalische Nachweis von 256 Bit Min-Entropie steht aus. [Testergebnisse](docs/TESTING.md)
- **Nachbauen:** Wir haben die Rahmen R5/R6 und die Rückdeckel R3/R4 auf Passung geprüft. Vier Schrauben **M2 × 6 mm** befestigen Deckel und Modul. [Modul und Bestelllinks](docs/HARDWARE.md#supported-reference-module) · [Gehäusedateien und Schrauben](hardware/case/README.md) · [Firmware bauen und testen](docs/BUILD.md)
- **Oberfläche anpassen:** Unsere Startgrafik, unser TEDDYSOLUTIONS-Porträt und unser Emblem stehen unter CC BY 4.0. [Grafiken, Namensnennung und Sparrow-Symbol](artwork/interface/README.md)

Wir verschlüsseln die gespeicherten Wallet-Geheimnisse und setzen voraus, dass du den physischen Zugriff auf das Gerät kontrollierst. Die Widerstandsfähigkeit gegen das physische Auslesen von Schlüsseln ist ungeprüft. [Sicherheitsarchitektur und physischer Zugriff](docs/SECURITY_ARCHITECTURE.md#physischer-zugriff)

### Firmware und Sicherheitskonzept prüfen

[RC5-Sicherheitsbericht vom 7. Dezember 2026](docs/RC5_SECURITY_REPORT.de.md)

**Quellen und Prüfnachweise:** Baue den festen öffentlichen [Prüfcommit `eeefdc5e6da8bfbc2fc559783e67f92917e54906`](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/pull/23) nach. Er enthält die korrigierten Firmware-Quellen und die aktuellen Prüfwerkzeuge. Die [Bauanleitung](docs/BUILD.md#select-the-source-revision) zeigt die eindeutige Auswahl. Ein lokaler Nachbau der korrigierten Quellen stimmt mit allen geladenen Bytes, Signaturmetadaten und Füllbytes der unveränderten signierten RC5-Datei überein. Der historische Tag `v1.2.3-rc5` (`ef7ef520264bb83610248c48216cc40173db89a5`) enthält einen abweichenden Quellstand und ergab beim vollständigen Vergleich keine Übereinstimmung. Für die damaligen RC5/RC4-Downloads ist keine GitHub-Attestierung nachgewiesen. Ein erfolgreicher Dateivergleich ersetzt keinen Gerätetest.

Unser [Bedrohungsmodell](docs/THREAT_MODEL.md) beschreibt die Risiken eines manipulierten Computers oder Datenträgers und des physischen Zugriffs auf das Gerät. Wir dokumentieren die [Testergebnisse je Version](docs/TESTING.md). Ein unabhängiges Audit des gesamten Geräts steht noch aus. [Unabhängige Prüfung und Meldestelle](SECURITY.md#independent-review) · [Fragen aus der Community](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/discussions/categories/q-a)

## Project links / Projektlinks

[BitNeryvo website](https://crystallwalletug.com/bitneryvo/) · [Changelog](CHANGELOG.md) · [Release status](docs/READINESS.md) · [Report a vulnerability](SECURITY.md) · [Licences](docs/LICENSING.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [CAD rights](docs/CAD_REVIEW.md) · [Contributing](CONTRIBUTING.md) · [Governance](GOVERNANCE.md) · [Donations / Spenden](SPENDEN.md) · [Risk information](DISCLAIMER.md) · [Provider information](IMPRESSUM.md) · [Legal information](docs/COMPLIANCE.md)

## Support BitNeryvo / Freiwillig spenden

Our firmware is free. If you would like to thank us for BitNeryvo, you can send any amount to **Crystallwallet UG (haftungsbeschränkt)**. Contributions are voluntary and carry no reward. Choose one Bitcoin Mainnet address below and check the scanned address before sending. Sending bitcoin may incur a network fee.

Unsere Firmware ist kostenlos. Wenn du dich für BitNeryvo und unsere Arbeit bedanken möchtest, kannst du einen Betrag deiner Wahl an die **Crystallwallet UG (haftungsbeschränkt)** senden. Jede Spende ist freiwillig und ohne Gegenleistung. Wähle eine der drei Bitcoin-Mainnet-Adressen und vergleiche die gescannte Adresse vor dem Senden. Für die Transaktion können Bitcoin-Netzwerkgebühren anfallen.

[Contribution terms / Hinweise zu Spenden](SPENDEN.md)

### Address / Adresse 1

```text
bc1qpxhvfcplw4zgph9xplev63yuy7ltax73l72a5x
```

![QR 1 · Bitcoin Mainnet · Crystallwallet UG](artwork/donations/address-1.svg)

### Address / Adresse 2

```text
bc1qvdusfsxhyqvvurs0vgmltnf8p3gxr22r2vegva
```

![QR 2 · Bitcoin Mainnet · Crystallwallet UG](artwork/donations/address-2.svg)

### Address / Adresse 3

```text
bc1qm6lufpx3wa8ac6vgpjk4lry93dyn5stv0wfn7h
```

![QR 3 · Bitcoin Mainnet · Crystallwallet UG](artwork/donations/address-3.svg)
