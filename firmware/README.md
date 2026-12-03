# BitNeryvo DIY firmware source · 1.2.3-RC4

We read the individual chip identifier from each compatible RP2350B in our DIY production profile. The public identifier is for device identification. Our vault key uses the storage passphrase and a random salt.

| Module | What you can inspect |
| --- | --- |
| [DIY chip identification](source/src/wallet_device_policy.h) | How we validate the ROM response, the board's identifier and the expected partition layout. |
| [Encrypted wallet storage](source/src/wallet_vault.c) | How we derive the storage key, authenticate encrypted records and commit a new record. |
| [Transaction review](source/src/wallet_psbt_review.c) and [signing](source/src/wallet_signing.c) | Which transactions we accept and which outputs we display for local approval. |
| [Receive QR](source/src/wallet_address_qr.c) | How we turn the displayed Bitcoin receiving address into a QR matrix using [Project Nayuki's C encoder](source/vendor/nayuki-qrcodegen/README.md). |
| [Public export protocol](source/src/wallet_protocol.c) | How we handle local approval, sessions and transfer of the public Sparrow export. |
| [Display framebuffer](source/board/bw_framebuffer.c) | How we update changed display rows and clear retired frame data. |

## Run the portable tests

From this directory, run `python source/tests/run_tests.py`. Use Python 3 and a C11 compiler (GCC, Clang or Visual Studio C tools). These tests run on your computer.

We built `FW1.2.3-RC4-ReceiveQR-DIY-Single-USB-DEV` for the RP2350. This source package includes our wallet logic, device profile, USB and microSD code, and portable tests. The tagged RC4 source archive supports code review and host testing. A full device build also requires generated display assets and platform startup files absent from that archive. Our [three original interface images](../artwork/interface/README.md) are available separately as PNGs.

Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS licenses our original code, including our microSD export implementation, under Apache-2.0. The Trezor components, FatFs, QR encoder, font data and board driver retain their respective notices. See the [component licences](THIRD-PARTY-NOTICES.md).
