# BitNeryvo · DIY Bitcoin signing device

We develop BitNeryvo at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**. Our firmware runs on the Waveshare RP2350-Touch-LCD-3.5 touch module. We keep transaction approval on the device and use Sparrow on the host computer.

[Order the reference module from Waveshare or Amazon.de](docs/HARDWARE.md#supported-reference-module)

## Device views

[![BitNeryvo from the front, from the left and from the rear. The board is visible through the closed orange cover, with one screw in each corner.](artwork/gallery/bitneryvo-rc4.png)](artwork/gallery/bitneryvo-rc4.png)

Our 1.2.3-RC4 home screen and More menu are shown on the left and in the middle. Four M2 × 6 mm screws secure the transparent R4 cover to the module inside our R6 frame. [Case files and mounting screws](hardware/case/README.md#mounting-screws) · [Image credits and licences](artwork/gallery/CREDITS.md)

## RC5 source status

This checkout contains **1.2.3-RC5** firmware source with capability-based flash checks and portable tests. Start with the [RC5 build guide](docs/BUILD.md) and [supported flash profile](firmware/FLASH-PROFILE.md). Signed firmware and its updater belong to the [RC5/E11 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5); see [exact assets, hashes and publication status](docs/RELEASES.md). Existing RC4 downloads below are historical. Full factory-new installation acceptance remains outstanding; no first-installer download is offered.

**Deutsch:** Dieser Quellstand enthält RC5 mit Flash-Eigenschaftsprüfung. Die bisherigen RC4-Downloads bleiben historische Artefakte. Das [RC5/E11-Release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) enthält das signierte Update für eingerichtete Geräte. Der Erstinstaller ist nicht freigegeben; die vollständige Abnahme auf einem neuen Modul bleibt separat erforderlich.

## Start here

**Physical security.** We designed BitNeryvo for use while you control physical access to the device. The wallet encrypts its stored secrets. We have not demonstrated resistance to physical key extraction. [External flash, side channels and fault injection](docs/SECURITY_ARCHITECTURE.md#physical-access)

| Your starting point | Next step |
| --- | --- |
| Factory-new reference module | A new board needs our flash layout and must be set up to trust our firmware signing key. **The signed firmware download updates configured wallets.** See [first installation on a new module](docs/INSTALLATION.md#factory-new-reference-module) for installer availability. |
| Already provisioned BitNeryvo wallet | Check the [device requirements and rollback warning](docs/INSTALLATION.md), then use the [signed RC5/E11 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) and its RC5 Windows updater. Compare the exact downloads with [the published hashes](docs/RELEASES.md) before updating. |
| Wallet running the supported firmware | Use the [Windows app guide](docs/USER_NOTICE.md) for Sparrow export or PSBT signing. App version checks are optional; downloads and firmware transfers require your action and confirmation. |

The [build-source ZIP](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip) is the historical snapshot of the RC4 firmware sources, original Crystallwallet artwork, build tools and case files. Start with the [build guide](docs/BUILD.md) for the external dependencies and the separately supplied Sparrow icon.

## Using BitNeryvo

| Task | On the device |
| --- | --- |
| Receive bitcoin | Open **Addresses** and select a receiving address. The QR code encodes the address shown alongside it. |
| Sign a transaction | Review the recipient address, amount and network fee on the touchscreen, then approve locally. |
| Use Sparrow | Export the public wallet data over USB with the helper or to microSD. Sparrow can use the export to monitor addresses. Signing requires approval on BitNeryvo. |
| Run diagnostics | Open **Entropy & Crypto** to run the functional and health checks. Physical qualification of the entropy source for 256 bits remains open. |

Choose English or German on the device. Passphrase fields have an option to show the characters as you type.

For your own interface, you can reuse, adapt or replace our [startup graphic, TEDDYSOLUTIONS portrait and emblem](artwork/interface/README.md). We publish the three PNG files under CC BY 4.0.

## Firmware and hardware

Our **1.2.3-RC5 DIY source profile** reads the public chip identifier from each supported RP2350B. You can use the same firmware source for different boards. The protected wallet profile requires Secure Boot, locked debug access and the matching flash layout. See [installation and hardware requirements](docs/INSTALLATION.md).

[**RC5/E11 signed release**](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) · [Asset names and verification](docs/RELEASES.md) · [RC5 build guide](docs/BUILD.md)

The source archive includes our portable tests. We installed signed RC4 on our provisioned reference wallet and checked that it started normally. First boot can permanently raise the rollback floor to E10. Our [device test results](docs/TESTING.md) identify the signed reference build used for the five receive-QR scans. We also provide [Windows downloads and source](docs/USER_NOTICE.md) for Firmware Update, Sparrow Export and PSBT Signer.

## Print the enclosure

We physically fit-tested both frames (R5 and R6) and both rear covers (R3 and R4). Use the [case guide and STL files](hardware/case/README.md) to choose a revision. The meshes are available under CC BY 4.0, including commercial reuse with attribution. The OpenSCAD extension scripts use Apache-2.0. See the [case licence terms](hardware/case/LICENSING.md) and [module and assembly details](docs/HARDWARE.md).

## Project resources

- [Changelog](CHANGELOG.md) · [Release status](docs/READINESS.md)
- [Risk information](DISCLAIMER.md) · [Report a vulnerability](SECURITY.md)
- [Licence guide](docs/LICENSING.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [CAD rights](docs/CAD_REVIEW.md)
- [Contributing](CONTRIBUTING.md) · [Governance](GOVERNANCE.md) · [Voluntary support](SPENDEN.md)
- [Provider information](IMPRESSUM.md) · [Legal information](docs/COMPLIANCE.md)

## Deutsch

Wir entwickeln BitNeryvo als Bitcoin-Signiergerät zum Selbstbau. **1.2.3-RC5 DIY** liest die individuelle Chipkennung kompatibler RP2350B-Module aus.

**Physischer Schutz.** Wir setzen voraus, dass du den physischen Zugriff auf dein Gerät kontrollierst. Die Wallet verschlüsselt ihre gespeicherten Geheimnisse. Die Widerstandsfähigkeit gegen das physische Auslesen von Schlüsseln ist ungeprüft. [Externer Flash, Seitenkanäle und Fehlereinspeisung](docs/SECURITY_ARCHITECTURE.md#physischer-zugriff)

| Dein Ausgangspunkt | Nächster Schritt |
| --- | --- |
| Fabrikneues Referenzmodul | Ein neues Modul braucht unsere Speicheraufteilung und muss unserem Firmware-Signierschlüssel vertrauen. **Unser signierter RC4-Download ist derzeit für Updates auf bereits eingerichteten Wallets freigegeben.** Den Stand des Erstinstallers erklären wir unter [Ersteinrichtung eines neuen Moduls](docs/INSTALLATION.md#ersteinrichtung-eines-neuen-moduls). |
| Bereits eingerichtetes BitNeryvo-Wallet | Prüfe [Geräteanforderungen und Rollback-Hinweis](docs/INSTALLATION.md). Lade danach [signierte RC4-Firmware und Windows-Updater](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) aus dem offiziellen Release und vergleiche die SHA-256-Prüfsumme mit `SHA256SUMS.txt`. Beim ersten normalen Start kann die Mindeststufe dauerhaft auf E10 steigen. |
| Wallet mit unterstützter Firmware | Die [Windows-Anleitung](docs/USER_NOTICE.md) erklärt Sparrow-Export und PSBT-Signierung. Versionsprüfungen sind optional; Download und Firmwareübertragung erfolgen nur nach deiner Aktion und Bestätigung. |

Das [RC4-Quellpaket für den Nachbau](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip) enthält Firmwarequellen, Build-Werkzeuge und Gehäusedateien. Die [Bauanleitung](docs/BUILD.md) nennt die benötigten Werkzeuge und verlinkt das separat erhältliche Originalsymbol von Sparrow. Die [Gerätetests](docs/TESTING.md) beziehen sich auf die dort genannten Firmwarestände.

Für deine eigene Oberfläche kannst du unsere [Startgrafik, unser TEDDYSOLUTIONS-Porträt und unser Emblem](artwork/interface/README.md) übernehmen, bearbeiten oder durch eigene Bilder ersetzen. Die drei PNG-Dateien stehen unter CC BY 4.0.

## Related website

[BitNeryvo project website](https://crystallwalletug.com/bitneryvo/)
