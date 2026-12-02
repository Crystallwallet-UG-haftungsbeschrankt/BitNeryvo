# BitNeryvo · DIY Bitcoin signing device

A project by **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**.
BitNeryvo combines a custom touch interface, local Bitcoin transaction approval, and public wallet exports for Sparrow. Its hardware platform is the separately purchased **Waveshare RP2350-Touch-LCD-3.5**. The module is the manufacturer's design.

## Publication status

**This publication contains project documentation, contribution rules, public support addresses, and the [BitNeryvo Case files](hardware/case/README.md).** The internally reviewed firmware candidate is **1.2.3-RC3**. Firmware sources, executable firmware and Windows applications are not included. This is not a production firmware release.

The case geometry is licensed under **CC BY 4.0**, including commercial reuse with attribution. Existing case-extension scripts remain **Apache-2.0**. R5/R3 are the existing case revisions whose fit the user confirmed; R6/R4 are clearly separated, physically unverified trial-fit changes. See the [case licence mapping](hardware/case/LICENSING.md) and [CAD review](docs/CAD_REVIEW.md).

The goal is a transparently documented DIY project. It will only be described as a complete open-source package once the sources, build process and rights for all components have been established. A factory-new board requires a tested initial installation and security provisioning procedure; the existing production update does not replace that procedure.

## Functions and boundaries

| Area | Current internal status |
| --- | --- |
| Interface | German/English, app tiles, local approval, optional visible text entry |
| Receive | Derived Bitcoin addresses with matching QR codes; user confirmed identical text for scans of indices 0–4 |
| Sign | Recipient, amount and fee review on the device; local approval required |
| Public export | USB with a helper or microSD; watch-only data, no authority to sign |
| Update | Signed USB updates for the provisioned production profile; **no microSD firmware updater** |
| Device protection | Secure Boot, debug restrictions and additional checks in the verified device profile; not a blanket claim for every DIY build |
| Entropy/crypto | Functional and health checks; no completed physical 256-bit entropy-source qualification |

No independent whole-product security audit has been completed. Software tests, flash readback and successful user operation provide limited evidence. They do not replace physical security assessment or customer-release acceptance.

## Start here

- [Case files and revision status](hardware/case/README.md) · [Hardware](docs/HARDWARE.md) · [Build status](docs/BUILD.md) · [Installation](docs/INSTALLATION.md)
- [Security architecture](docs/SECURITY_ARCHITECTURE.md) · [Testing](docs/TESTING.md)
- [Risks](DISCLAIMER.md) · [Report a vulnerability privately](SECURITY.md) · [Windows helper notice](docs/USER_NOTICE.md)
- [Licence mapping](docs/LICENSING.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Apache-2.0](LICENSE) · [CC BY 4.0](LICENSES/CC-BY-4.0.txt)
- [Contributing](CONTRIBUTING.md) · [Governance](GOVERNANCE.md) · [Releases](docs/RELEASES.md) · [Changelog](CHANGELOG.md)
- [Provider information](IMPRESSUM.md) · [Legal/compliance review](docs/COMPLIANCE.md) · [Open release gates](docs/READINESS.md)
- [Voluntary support](SPENDEN.md) · [Website](https://crystallwalletug.com/)

Future approved production downloads will be listed in this organisation repository's [Releases](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases), with their profile and verification information. Case files in this branch are downloadable development material, not a released firmware installer. Voluntary support is not a device purchase or preorder.
