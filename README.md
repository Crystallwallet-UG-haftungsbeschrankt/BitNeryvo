# BitNeryvo · DIY Bitcoin signing device

[English](#english) · [Deutsch](#deutsch) · [Diagramme / Diagrams](#windows)

**1.2.3-RC5 · `FW1.2.3-RC5-FlashCompat-E11`**

[Signed firmware and Windows updater / Signierte Firmware und Windows-Updater](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) · [Source / Quellcode](firmware/README.md) · [SHA-256](docs/RELEASES.md)

[![Front, left and rear views of BitNeryvo in its transparent orange case](artwork/gallery/bitneryvo-rc4.png)](artwork/gallery/bitneryvo-rc4.png)

The photos show the RC4 interface in our R6 frame and R4 cover. / Die Bilder zeigen die RC4-Oberfläche in unserem Rahmen R6 mit Rückdeckel R4. [Image credits / Bildnachweise](artwork/gallery/CREDITS.md)

## English

We develop BitNeryvo at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS** as a DIY Bitcoin signing device for the Waveshare RP2350-Touch-LCD-3.5. Sparrow prepares the transaction. I check the addresses, amounts and network fee on the wallet before I approve a signature.

<a name="choose-your-setup"></a>

### My starting point

| My starting point | Where I start |
| --- | --- |
| New module, even with a demo | I leave the board as supplied. Our [first installer](tools/first-install-rc5/README.md) is available as source for review. The full hardware test is pending. [First-install status](docs/INSTALLATION.md#factory-new-reference-module) |
| Configured wallet | I use the [RC5/E11 update guide](docs/INSTALLATION.md#rc5-update-on-an-already-provisioned-wallet). The first normal start can permanently exclude firmware below E11. [What the updater result means](docs/INSTALLATION.md#first-boot-and-recovery) |
| Sparrow watch-only account | I export over USB or microSD and compare the same receive address on both screens. [USB export and address check](docs/USER_NOTICE.md#sparrow-export) |
| Transaction ready in Sparrow | I send the unsigned PSBT to the device for review. I decide separately whether to broadcast in Sparrow. [PSBT Signer workflow](docs/USER_NOTICE.md#psbt-signer) |

[Windows x64 apps and checksums](docs/USER_NOTICE.md#downloads) · [Three illustrated workflows](#windows)

### Optional AI setup guide

<details>
<summary>My setup prompts for a new module or a configured wallet</summary>

I keep recovery words, PINs, passwords, private keys and backups out of the chat.

**New module**

```text
Guide me through first setup of a Waveshare RP2350-Touch-LCD-3.5 for BitNeryvo 1.2.3-RC5. Use only https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo and its official releases. First check whether there is a published first installer for this board. Tell me the exact asset name and where its checksum is published. If only an updater for configured wallets is available, stop there. If a first installer is available, explain one step at a time. Tell me what an existing demo means, what an erase would remove, and which security settings become permanent. Leave each device action and confirmation to me.
```

**Existing wallet**

```text
Help me update my already configured BitNeryvo wallet to FW1.2.3-RC5-FlashCompat-E11 on Windows. Read https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5 and the installation guide in that repository. Give me the two ZIP filenames and show me how to compare their SHA-256 hashes locally. Explain how I identify the intended wallet in BOOTSEL, what the helper checks, and what E11 means before my first normal boot. Wait for my result at each step. If a hash or device check fails, stop and explain the message. I will confirm transfers and enter credentials privately.
```

</details>

### Use and build

- **Receive** · I select an address under **Addresses**. The QR code encodes the address beside it.
- **Test** · **Entropy & Crypto** runs generator health checks and crypto self-tests. We have not established 256 bits of physical min-entropy. [Test results](docs/TESTING.md)
- **Build** · I use the R9 frame and R4 rear cover with four **M2 × 6 mm** screws. [Module and order links](docs/HARDWARE.md#supported-reference-module) · [Case files and screws](hardware/case/README.md) · [Firmware build and tests](docs/BUILD.md)
- **Interface** · We publish our startup graphic, TEDDYSOLUTIONS portrait and emblem under CC BY 4.0. [Artwork, attribution and Sparrow icon terms](artwork/interface/README.md)

We encrypt stored wallet secrets. Our design assumes that I control physical access to my device. Resistance to physical key extraction remains unverified. [Security architecture and physical access](docs/SECURITY_ARCHITECTURE.md#physical-access)

### Verify the firmware or review the design

[RC5 security test report, 7 December 2026](docs/RC5_SECURITY_REPORT.md)

I rebuild the [reviewed source revision `eeefdc5e6da8bfbc2fc559783e67f92917e54906`](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/eeefdc5e6da8bfbc2fc559783e67f92917e54906) following our [build guide](docs/BUILD.md#select-the-source-revision). Our local rebuild matched the loaded bytes, signing metadata and padding of the signed RC5 image. The historical tag `v1.2.3-rc5` (`ef7ef520264bb83610248c48216cc40173db89a5`) points to different sources and failed the full comparison. We found no evidence of GitHub attestations for the original RC5 or RC4 downloads. A file comparison cannot replace a device test.

Our [threat model](docs/THREAT_MODEL.md) covers risks from a compromised computer, removable media or physical access. We publish the [results for each tested revision](docs/TESTING.md). An independent whole-device audit is still open. [Independent review and reporting](SECURITY.md#independent-review) · [Community Q&A](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/discussions/categories/q-a)

## Deutsch

Wir entwickeln BitNeryvo bei der **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS** als Bitcoin-Signiergerät zum Selbstbau auf Basis des Waveshare RP2350-Touch-LCD-3.5. Sparrow bereitet die Transaktion vor. Empfängeradressen, Beträge und Netzwerkgebühr prüfe ich auf dem Wallet, bevor ich die Signatur freigebe.

### Der richtige Einstieg

| Mein Ausgangspunkt | Mein nächster Schritt |
| --- | --- |
| Neues Modul, auch mit vorinstallierter Demo | Ich lasse das Modul im Auslieferungszustand. Unser [Erstinstaller](tools/first-install-rc5/README.md) liegt als Quellcode zur Prüfung vor. Der vollständige Gerätetest steht aus. [Stand der Erstinstallation](docs/INSTALLATION.md#ersteinrichtung-eines-neuen-moduls) |
| Eingerichtetes Wallet | Ich nutze die [Updateanleitung für RC5/E11](docs/INSTALLATION.md#rc5-update-on-an-already-provisioned-wallet). Der erste normale Start kann ältere Firmware unter E11 dauerhaft ausschließen. [Was die Meldung des Updaters bedeutet](docs/INSTALLATION.md#first-boot-and-recovery) |
| Konto in Sparrow beobachten | Ich exportiere die Kontodaten per USB oder microSD und vergleiche die Empfangsadresse auf beiden Bildschirmen. [USB-Export und Adressvergleich](docs/USER_NOTICE.md#sparrow-export) |
| Transaktion in Sparrow vorbereitet | Ich übertrage die unsignierte PSBT zur Prüfung ans Wallet. Über das Senden entscheide ich separat in Sparrow. [Ablauf mit PSBT Signer](docs/USER_NOTICE.md#psbt-signer) |

[Helfer für Windows x64 und Prüfsummen](docs/USER_NOTICE.md#downloads) · [Alle drei Abläufe im Bild](#windows)

### Optionale KI-Anleitung

<details>
<summary>Meine Vorlagen für ein neues Modul oder ein eingerichtetes Wallet</summary>

Recovery-Wörter, PIN, Passwörter, private Schlüssel und Sicherungen halte ich aus dem Chat heraus.

**Neues Modul**

```text
Begleite mich bei der Ersteinrichtung eines Waveshare RP2350-Touch-LCD-3.5 für BitNeryvo 1.2.3-RC5. Nutze nur https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo und die offiziellen Releases dieses Repositorys. Prüfe zuerst, ob ein Erstinstaller für dieses Modul veröffentlicht ist. Nenne den exakten Dateinamen und die Quelle der Prüfsumme. Wenn nur ein Updater für eingerichtete Wallets verfügbar ist, halte hier an. Gibt es einen Erstinstaller, erkläre mir immer nur den nächsten Schritt. Erkläre mir, was eine vorhandene Demo bedeutet, was beim Löschen verloren geht und welche Sicherheitseinstellungen dauerhaft sind. Alle Geräteaktionen und Bestätigungen übernehme ich selbst.
```

**Bestehendes Wallet**

```text
Hilf mir, mein bereits eingerichtetes BitNeryvo-Wallet unter Windows auf FW1.2.3-RC5-FlashCompat-E11 zu aktualisieren. Lies https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5 und die Installationsanleitung im selben Repository. Nenne beide ZIP-Dateien und zeige mir, wie ich ihre SHA-256-Prüfsummen lokal vergleiche. Erkläre, wie ich mein Gerät in BOOTSEL erkenne, was der Helfer prüft und was E11 beim ersten normalen Start bedeutet. Warte nach jedem Schritt auf mein Ergebnis. Bei einer falschen Prüfsumme oder Gerätekennung halte an und erkläre die Meldung. Die Übertragung bestätige ich selbst, Zugangsdaten gebe ich privat ein.
```

</details>

### Bedienung und Nachbau

- **Empfangen** · Unter **Adressen** wähle ich eine Empfangsadresse. Der QR-Code enthält die daneben angezeigte Adresse.
- **Prüfen** · Unter **Entropie & Krypto** laufen die Zustandsprüfungen des Zufallsgenerators und die Krypto-Selbsttests. Der physikalische Nachweis von 256 Bit Min-Entropie steht aus. [Testergebnisse](docs/TESTING.md)
- **Nachbauen** · Für Rahmen R9 und Rückdeckel R4 verwende ich vier Schrauben **M2 × 6 mm**. [Modul und Bestelllinks](docs/HARDWARE.md#supported-reference-module) · [Gehäusedateien und Schrauben](hardware/case/README.md) · [Firmware bauen und testen](docs/BUILD.md)
- **Oberfläche** · Wir veröffentlichen Startgrafik, TEDDYSOLUTIONS-Porträt und Emblem unter CC BY 4.0. [Grafiken, Namensnennung und Sparrow-Symbol](artwork/interface/README.md)

Wir verschlüsseln die gespeicherten Wallet-Geheimnisse. Unser Konzept setzt voraus, dass ich den physischen Zugriff auf mein Gerät kontrolliere. Die Widerstandsfähigkeit gegen das physische Auslesen von Schlüsseln ist ungeprüft. [Sicherheitsarchitektur und physischer Zugriff](docs/SECURITY_ARCHITECTURE.md#physischer-zugriff)

### Firmware und Sicherheitskonzept prüfen

[RC5-Sicherheitsbericht vom 7. Dezember 2026](docs/RC5_SECURITY_REPORT.de.md)

Für den Nachbau verwende ich den festen öffentlichen [Prüfcommit `eeefdc5e6da8bfbc2fc559783e67f92917e54906`](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/eeefdc5e6da8bfbc2fc559783e67f92917e54906). Er enthält die korrigierten Firmware-Quellen und die aktuellen Prüfwerkzeuge. Die [Bauanleitung](docs/BUILD.md#select-the-source-revision) zeigt die eindeutige Auswahl. Ein lokaler Nachbau der korrigierten Quellen stimmt mit allen geladenen Bytes, Signaturmetadaten und Füllbytes der unveränderten signierten RC5-Datei überein. Der historische Tag `v1.2.3-rc5` (`ef7ef520264bb83610248c48216cc40173db89a5`) enthält einen abweichenden Quellstand und ergab beim vollständigen Vergleich keine Übereinstimmung. Für die damaligen RC5/RC4-Downloads ist keine GitHub-Attestierung nachgewiesen. Ein erfolgreicher Dateivergleich ersetzt keinen Gerätetest.

Unser [Bedrohungsmodell](docs/THREAT_MODEL.md) beschreibt die Risiken eines manipulierten Computers oder Datenträgers und des physischen Zugriffs auf das Gerät. Wir dokumentieren die [Testergebnisse je Version](docs/TESTING.md). Ein unabhängiges Audit des gesamten Geräts steht noch aus. [Unabhängige Prüfung und Meldestelle](SECURITY.md#independent-review) · [Fragen aus der Community](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/discussions/categories/q-a)

## Windows

### Sparrow Export

[![Ich vergleiche die vollständige Empfangsadresse am selben Index. I compare the full receive address at the same index on both screens.](docs/diagrams/export.svg)](docs/USER_NOTICE.md#sparrow-export)

[Kontodaten importieren und Adresse prüfen / Import the account and check the address](docs/USER_NOTICE.md#sparrow-export)

### PSBT Signer

[![Ich prüfe und signiere am Wallet. Über das Senden entscheide ich in Sparrow. I review and sign on the wallet, then decide separately whether to broadcast in Sparrow.](docs/diagrams/sign.svg)](docs/USER_NOTICE.md#psbt-signer)

[Transaktion prüfen und signierte Datei öffnen / Review the transaction and open the signed file](docs/USER_NOTICE.md#psbt-signer)

### Firmware Update

[![Bei unklarem Schreibstatus starte ich weder das Gerät noch die Übertragung neu. If the write status is unknown I neither reboot nor retry.](docs/diagrams/update.svg)](docs/INSTALLATION.md#first-boot-and-recovery)

[RC5-Update und Wiederherstellung / RC5 update and recovery](docs/INSTALLATION.md#first-boot-and-recovery)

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
