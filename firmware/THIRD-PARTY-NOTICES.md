# Firmware licences

We license our original firmware and microSD export code under Apache-2.0. The source files and third-party notices below identify their respective authors. [Project licence](source/LICENSE.txt) · [microSD export terms](sd-export/LICENSING.md)

| Component | Attribution and terms |
| --- | --- |
| Trezor Crypto | Our Bitcoin profile uses selected Trezor Crypto sources. The [licence inventory](source/vendor/trezor-crypto/LICENSE) lists individual authors and terms, including Pieter Wuille's SegWit implementation and the RIPEMD-160 and ChaCha20/Poly1305 notices. Our Bitcoin-only hasher and compact BIP39 implementation retain upstream attribution in their source files. |
| Descriptor checksums | We adapted the calculation from BIP 380 by Pieter Wuille and Ava Chow under [BSD-2-Clause](licenses/BIP-380-BSD-2-Clause.txt). |
| QR encoder | Project Nayuki, MIT. [Pinned revision and original notices](source/vendor/nayuki-qrcodegen/README.md) |
| Filesystem | FatFs R0.15 w/patch1 by ChaN. [Redistribution terms](licenses/FatFs-header-license.txt) |
| Touch controller and display | We adapted board initialisation from Waveshare's RP2350-Touch-LCD-3.5 sources. [Licence and attribution](source/vendor/waveshare/NOTICE.md) |
| Fonts | Our bitmap glyphs derive from Noto fonts, under [SIL Open Font License 1.1](source/assets/fonts/OFL.txt). |
| Pico SDK and linker scripts | The SDK and SDK-derived linker code retain [Raspberry Pi's BSD terms](licenses/Pico-SDK-LICENSE.TXT). The CMSIS headers have [Apache-2.0 terms](licenses/CMSIS-Apache-2.0.txt). |
| USB | TinyUSB is an external dependency. [MIT licence](licenses/TinyUSB-MIT.txt) and [file-level notices](licenses/TinyUSB-NS-FILE-NOTICES.txt) apply to the components used by our Nonsecure USB service. |

The RC5 SFDP parser, bounded adapter and regression fixtures are original Apache-2.0 project code. Format references and narrowly scoped manufacturer timing data are documented in [the flash profile](FLASH-PROFILE.md). The compact glyph-metric transformation preserves the Noto-derived font data and its existing OFL terms.

Sparrow permits us to use its icon on our Sparrow Export screen and to show that screen in product photos, on our website and in documentation. Our [startup graphic, TEDDYSOLUTIONS portrait and emblem](../artwork/interface/README.md) are available separately under CC BY 4.0.
