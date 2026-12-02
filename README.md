# BitNeryvo · DIY Bitcoin signing device

We develop BitNeryvo at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**. Our firmware runs on the Waveshare RP2350-Touch-LCD-3.5 touch module. You can receive bitcoin using an address or its QR code, review a transaction on the device before signing, and export a watch-only wallet for Sparrow.

## Using BitNeryvo

| Task | On the device |
| --- | --- |
| Receive bitcoin | Open **Addresses** and select a receiving address. The QR code encodes the address shown alongside it. |
| Sign a transaction | Review the recipient address, amount and network fee on the touchscreen, then approve locally. |
| Use Sparrow | Export the public wallet data over USB with the helper or to microSD. Sparrow can use the export to monitor addresses. Signing requires approval on BitNeryvo. |
| Run diagnostics | Open **Entropy & Crypto** to run the functional and health checks. Physical qualification of the entropy source for 256 bits remains open. |

Our interface supports English and German, with app tiles and an option to show text while typing.

## Firmware and hardware

Our current firmware candidate is **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`). On our provisioned wallet we use signed USB firmware updates, Secure Boot and restricted debug access. We scanned the receive QR codes at address indices 0 through 4 on the signed device. Each decoded address matched its displayed text exactly. See our [test results](docs/TESTING.md) and [security architecture](docs/SECURITY_ARCHITECTURE.md).

We publish enclosure files and documentation here. The firmware source package, executable firmware and Windows helper are currently unavailable for download. Initial installation on a factory-new board requires a separate provisioning procedure. See [build status](docs/BUILD.md), [installation](docs/INSTALLATION.md) and [release availability](docs/RELEASES.md).

## Print the enclosure

We physically fit-tested both frames (R5 and R6) and both rear covers (R3 and R4). Use the [case guide and STL files](hardware/case/README.md) to choose a revision. The meshes are available under CC BY 4.0, including commercial reuse with attribution. The OpenSCAD extension scripts use Apache-2.0. See the [case licence terms](hardware/case/LICENSING.md) and [module and assembly details](docs/HARDWARE.md).

## Project resources

- [Changelog](CHANGELOG.md) · [Release status](docs/READINESS.md) · [Windows helper notice](docs/USER_NOTICE.md)
- [Risk information](DISCLAIMER.md) · [Report a vulnerability](SECURITY.md)
- [Licence guide](docs/LICENSING.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [CAD rights](docs/CAD_REVIEW.md)
- [Contributing](CONTRIBUTING.md) · [Governance](GOVERNANCE.md) · [Voluntary support](SPENDEN.md)
- [Provider information](IMPRESSUM.md) · [Legal information](docs/COMPLIANCE.md)

## Related website

[BitNeryvo project website](https://crystallwalletug.com/bitneryvo/)
