# BitNeryvo DIY firmware source · 1.2.3-RC5

We read the individual chip identifier from each compatible RP2350B in our DIY production profile. The public identifier is for device identification. Our vault key uses the storage passphrase and a random salt.

| Module | What you can inspect |
| --- | --- |
| [DIY chip identification](source/src/wallet_device_policy.h) | How we validate the ROM response, the board's identifier and the expected partition layout. |
| [Encrypted wallet storage](source/src/wallet_vault.c) | How we derive the storage key, authenticate encrypted records and commit a new record. |
| [Transaction review](source/src/wallet_psbt_review.c) and [signing](source/src/wallet_signing.c) | Which transactions we accept and which outputs we display for local approval. |
| [Receive QR](source/src/wallet_address_qr.c) | How we turn the displayed Bitcoin receiving address into a QR matrix using [Project Nayuki's C encoder](source/vendor/nayuki-qrcodegen/README.md). |
| [Public export protocol](source/src/wallet_protocol.c) | How we handle local approval, sessions and transfer of the public Sparrow export. |
| [Display framebuffer](source/board/bw_framebuffer.c) | How we update changed display rows and clear retired frame data. |

Our [RC5 flash profile](FLASH-PROFILE.md) checks the capabilities of the installed flash. See [installation and device requirements](../docs/INSTALLATION.md) for first setup and updates.

## Run the portable tests

From this directory, run `python source/tests/run_tests.py`. Use Python 3 and a C11 compiler (GCC, Clang or Visual Studio C tools). These tests run on your computer.

The [RC5 DIY build guide](../docs/BUILD.md) explains how to select the reviewed PR revision (or eventual merge commit) and build the `FW1.2.3-RC5-FlashCompat-E11` source profile. The historical `v1.2.3-rc5` tag contains an earlier, differing source tree. The build combines the Secure wallet, its Nonsecure USB service, microSD export and display data. Our [three original interface images](../artwork/interface/README.md) are included. The build uses a separate copy of the Sparrow icon from the upstream project. The corrected PR revision has a local full-content match against the unchanged signed RC5 image; see the [scope and limits](../docs/BUILD.md#compare-the-complete-signed-image-offline).

Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS licenses our original code, including our microSD export implementation, under Apache-2.0. The Trezor components, FatFs, QR encoder, font data and board driver retain their respective notices. See the [component licences](THIRD-PARTY-NOTICES.md).
