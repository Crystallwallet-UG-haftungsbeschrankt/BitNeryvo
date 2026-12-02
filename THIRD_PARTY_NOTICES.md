# Third-party notices

Our current firmware candidate is **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`). Our component inventory includes references from our 1 December 2026 RC2 licence review. The exact Trezor revision, linked runtime objects and full component mapping for the RC3 binary remain unresolved.

| Component / source | Recorded version or revision | Licence and attribution |
| --- | --- | --- |
| [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk/tree/079c6f39023649b154152db30f1d781e884879bc) | 2.3.1, `079c6f39023649b154152db30f1d781e884879bc` | BSD 3-Clause for the main SDK; subcomponents have separate terms. |
| CMSIS Core stub in Pico SDK | SDK revision above | Apache-2.0. |
| pico_printf in Pico SDK | SDK revision above | MIT. |
| [TinyUSB](https://github.com/hathach/tinyusb/tree/86ad6e56c1700e85f1c5678607a762cfe3aa2f47) | 0.18.0, `86ad6e56c1700e85f1c5678607a762cfe3aa2f47` | MIT. Modified drivers may include additional notices. |
| [Trezor Crypto](https://github.com/trezor/trezor-crypto) | Upstream revision not recorded here | Mixed file-level terms, including MIT and component-specific notices. |
| Trezor ChaCha20/Poly1305 components | Revision not recorded here | Local MIT text for Will Glozer components; retain applicable parent-project notices. |
| [Waveshare RP2350-Touch-LCD-3.5](https://github.com/waveshareteam/RP2350-Touch-LCD-3.5/tree/c82c14715b03e32ed1ccc57703ce079ba88e9b59) | `c82c14715b03e32ed1ccc57703ce079ba88e9b59` | Upstream Apache-2.0; local provenance records MIT notices for modified DEV_Config/FT6336U material. The module design remains third-party. |
| [Noto Fonts](https://github.com/notofonts/noto-fonts/tree/ffebf8c1ee449e544955a7e813c54f9b73848eac), including Noto Sans Mono | `ffebf8c1ee449e544955a7e813c54f9b73848eac` | [SIL Open Font License 1.1](https://openfontlicense.org/). Retain font notices and attribution for derived glyph assets. |
| [FatFs / ChaN](https://elm-chan.org/fsw/ff/) | R0.15 w/patch1, Copyright 2022 ChaN | FatFs terms appear in the source header; preserve them. |
| [BIP 380 descriptor checksum](https://github.com/bitcoin/bips/blob/ef01e3fa98f1458137752aae9f7715bd7431defc/bip-0380.mediawiki) | Reference specification for our checksum translation | Pieter Wuille and Ava Chow. We adapted the reference calculation for descriptor creation and validation. [BSD 2-Clause](LICENSES/BSD-2-Clause.txt). |
| [Nayuki QR Code generator, C](https://github.com/nayuki/QR-Code-generator/tree/9a217d443937f60cc56c1458c39a211d7f2d3af5) | `9a217d443937f60cc56c1458c39a211d7f2d3af5` | MIT, Copyright Project Nayuki. Full notices are in the local `qrcodegen.c` and `qrcodegen.h` headers. QR version 3 refers to the QR format. |
| [Sparrow](https://github.com/sparrowwallet/sparrow) UI icon | Asset revision not recorded here | We have permission to use the icon in our firmware UI. The recorded software licence is Apache-2.0. Public redistribution rights for the asset remain unconfirmed. |
| GNU Arm Embedded Toolchain / GCC / Newlib | Arm GNU Toolchain 13.2.Rel1; GCC 13.2.1 | Toolchain, linked runtime and redistributed tools have distinct terms. GCC Runtime Library Exception and file-specific Newlib terms may apply. |
| OTP Gadget / Matrix Mole / Lapenas Solutions community case reference | [Case.step at commit `0e7c8e4f19b510553d02a1a7efe6943357558441`](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step) | [Creative Commons Attribution-ShareAlike 4.0 International](https://creativecommons.org/licenses/by-sa/4.0/). This reference is not official Waveshare CAD and is not included in our case package. Applicable derivatives retain its attribution, licence, and change notices. |

The Windows helper installs two runtime packages separately. We use [embit 0.8.0](https://pypi.org/project/embit/0.8.0/) for PSBT and signature verification ([MIT, Stepan Snigirev](https://github.com/diybitcoinhardware/embit/blob/v0.8.0/LICENSE)) and [pySerial 3.5](https://pypi.org/project/pyserial/3.5/) for USB serial communication ([BSD 3-Clause, Chris Liechti](https://github.com/pyserial/pyserial/blob/v3.5/LICENSE.txt)). Their distributions carry the applicable notices for bundled components.

For our original project material and case files, see [LICENSING.md](docs/LICENSING.md) and [NOTICE](NOTICE).
