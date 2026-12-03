# BitNeryvo · DIY Bitcoin signing device

We develop BitNeryvo at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**. Our firmware runs on the Waveshare RP2350-Touch-LCD-3.5 touch module. We keep transaction approval on the device and use Sparrow on the host computer.

[Order the reference module from Waveshare or Amazon.de](docs/HARDWARE.md#supported-reference-module)

## Using BitNeryvo

| Task | On the device |
| --- | --- |
| Receive bitcoin | Open **Addresses** and select a receiving address. The QR code encodes the address shown alongside it. |
| Sign a transaction | Review the recipient address, amount and network fee on the touchscreen, then approve locally. |
| Use Sparrow | Export the public wallet data over USB with the helper or to microSD. Sparrow can use the export to monitor addresses. Signing requires approval on BitNeryvo. |
| Run diagnostics | Open **Entropy & Crypto** to run the functional and health checks. Physical qualification of the entropy source for 256 bits remains open. |

Choose English or German on the device. Passphrase fields have an option to show the characters as you type.

## Firmware and hardware

Our current firmware candidate is **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`). On our provisioned wallet we use signed USB firmware updates, Secure Boot and restricted debug access. Our [device tests](docs/TESTING.md) cover QR scans of receiving addresses 0 through 4. See the [security architecture](docs/SECURITY_ARCHITECTURE.md) for the signing and storage design.

We provide [Windows downloads and source](docs/USER_NOTICE.md) for Sparrow Export and PSBT Signer alongside the enclosure files and documentation. A complete firmware source package, firmware binary and installer for factory-new boards are currently unavailable. See [build status](docs/BUILD.md), [installation](docs/INSTALLATION.md) and [release availability](docs/RELEASES.md).

## Print the enclosure

We physically fit-tested both frames (R5 and R6) and both rear covers (R3 and R4). Use the [case guide and STL files](hardware/case/README.md) to choose a revision. The meshes are available under CC BY 4.0, including commercial reuse with attribution. The OpenSCAD extension scripts use Apache-2.0. See the [case licence terms](hardware/case/LICENSING.md) and [module and assembly details](docs/HARDWARE.md).

## Project resources

- [Changelog](CHANGELOG.md) · [Release status](docs/READINESS.md)
- [Risk information](DISCLAIMER.md) · [Report a vulnerability](SECURITY.md)
- [Licence guide](docs/LICENSING.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [CAD rights](docs/CAD_REVIEW.md)
- [Contributing](CONTRIBUTING.md) · [Governance](GOVERNANCE.md) · [Voluntary support](SPENDEN.md)
- [Provider information](IMPRESSUM.md) · [Legal information](docs/COMPLIANCE.md)

## Related website

[BitNeryvo project website](https://crystallwalletug.com/bitneryvo/)
