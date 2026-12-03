# Building the firmware

Our current DIY profile is **1.2.3-RC4** (`FW1.2.3-RC4-ReceiveQR-DIY-Single-USB-DEV`). We use CMake 3.25 or later, Ninja, Python, Arm GNU Toolchain 13.2.Rel1 (GCC 13.2.1), Pico SDK 2.3.1 and picotool 2.3.1.

## Inputs and profiles

Our build uses the board and linker files, Trezor and our own cryptographic components, Nayuki qrcodegen, generated interface and font assets, and the adjacent `sd-export` sources with FatFs. The Nonsecure USB layer requires a binary and generated C/header files. See [component licences](../THIRD_PARTY_NOTICES.md).

For RC4 DIY we enable `BWT_DIY_CHIPID_PRODUCTION=ON`, `BWT_BOOT_POLICY_MODE=PRODUCTION`, the persistent vault, native USB, PSBT signing and our SHA2/KDF backends. We use Legacy PT0 with `BWT_R5_AB=OFF`. The target name `bitneryvo_wallet_ram_candidate` refers to execution from SRAM.

## Public build status

The [source archive](../firmware/README.md) includes portable host tests. Our [three original interface images](../artwork/interface/README.md) are available separately as PNGs. The tagged RC4 source archive still lacks generated display inputs and platform startup files required for a full device build. See our [version-specific test results](TESTING.md).
