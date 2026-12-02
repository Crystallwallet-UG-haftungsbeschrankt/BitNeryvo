# Building the firmware

We built the production and RAM-test profiles of **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`) on Windows. The build uses CMake 3.25 or later, Ninja, Python, Arm GNU Toolchain 13.2.Rel1 (GCC 13.2.1), Pico SDK 2.3.1 and picotool 2.3.1.

## Inputs and profiles

Our build uses the board and linker files, Trezor and our own cryptographic components, Nayuki qrcodegen, generated interface and font assets, and the adjacent `sd-export` sources with FatFs. The Nonsecure USB layer requires a binary and generated C/header files. See [component licences](../THIRD_PARTY_NOTICES.md).

In the production profile we enable `BWT_BOOT_POLICY_MODE=PRODUCTION`, the persistent vault, native USB, PSBT signing and our SHA2/KDF backends. We set `BWT_R5_AB=OFF`. The target name `bitneryvo_wallet_ram_candidate` and the `no_flash` setting describe execution from SRAM. We package the production image for flash and sign it offline.

## Public build status

The build currently depends on existing CMake caches and locally generated inputs. The complete sources, pinned dependencies and generation steps are unavailable as a standalone public package. We have not verified a clean build from a public checkout or builds on Linux or macOS. Our [test results](TESTING.md) identify the firmware artifacts by SHA-256.
