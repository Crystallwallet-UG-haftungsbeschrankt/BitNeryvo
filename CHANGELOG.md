# Changelog

## DIY firmware · 1.2.3-RC5 / E11

The vault now validates bounded SFDP capabilities instead of accepting only one flash manufacturer ID. Unsupported geometry, timings and address modes fail closed. Losslessly packed glyph metrics preserve the display within the existing memory budget. The repository includes portable profile regressions and retains existing public-source build inputs. [Signed RC5/E11 firmware and updater](docs/RELEASES.md) are available for provisioned devices. RC4 downloads remain historical; a first installer is not released. See [build and evidence scope](docs/BUILD.md).

## DIY firmware · 1.2.3-RC4

We read the individual chip identifier from the RP2350 ROM. The DIY profile accepts valid identifiers on compatible, provisioned boards. It checks the board, flash layout and security settings before opening the persistent vault. [Signed RC4/E10 firmware](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) · [Historical RC4 source and tests](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source)

## Windows apps · 0.1.0-rc3

Our three portable helpers show optional version and security notices with a link to the official GitHub release. The firmware updater guides you through selecting the signed UF2, checking the connected board and confirming the transfer. [Downloads and instructions](docs/USER_NOTICE.md)

## Windows apps · 0.1.0-rc2

We provide Sparrow Export and PSBT Signer as two portable Windows x64 downloads. Each opens directly to its task after the startup notice. The notice and app windows open larger and adjust to the available screen space. [Downloads and instructions](docs/USER_NOTICE.md)

## Reference firmware · 1.2.3-RC3

Our build `FW1.2.3-RC3-ReceiveQR-Single-USB-E9` displays a QR code for each derived receiving address. On 2 December 2026 we scanned addresses 0 through 4 on the signed wallet. All five scans matched the displayed address text. The image targets rollback epoch E9. See [firmware test results](docs/TESTING.md).

## Case files and documentation

### 8 December 2026

We replaced the earlier frame downloads with R9. The frame has reinforced outer walls and two opposing ledges for the display glass. It pairs with the existing R4 cover. [Case files](hardware/case/README.md)

### 2 December 2026

We published STL files for frames R5 and R6 and rear covers R3 and R4 under CC BY 4.0. We physically fit-tested all four parts. The OpenSCAD extensions for the R6 display support and R4 screw supports use Apache-2.0. See the [case guide](hardware/case/README.md).

Our English project guides cover the hardware, firmware, installation requirements and test results. Our [contribution guide](CONTRIBUTING.md) and [security policy](SECURITY.md) describe how to contribute or report a vulnerability.

## Initial public documentation

We published the project description, the Apache-2.0 licence and NOTICE, and our public Bitcoin support addresses.
