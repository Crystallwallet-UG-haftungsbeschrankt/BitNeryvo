# Build Status and Prerequisites

As of 2 December 2026. **The following documents a local build that was performed. It is not yet a fully executable build guide from a public checkout.** The public source/tooling scope must be completed before firmware is released; prepared documentation is not presented as an already available public source package.

## Environment Used

Windows, Python, CMake/Ninja, Arm GNU Toolchain 13.2.Rel1 (compiler reports 13.2.1), Pico SDK 2.3.1, and picotool 2.3.1 were used for the local RC3 build. CMake requires at least 3.25. Exact package/commit bindings for all tools, SDK dependencies, and Python test modules still need to be included in a portable public manifest. Linux and macOS are not claimed as tested.

The local build includes Trezor crypto components, custom cryptographic modules, Nayuki qrcodegen, Pico SDK/USB dependencies, generated UI/font assets, and the adjacent `sd-export` directory, including FatFs. Origins and license texts: [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## Procedure Actually Used

The profiles were built from the local project root using the existing script:

```powershell
python tmp/bitneryvo-receive-qr/validation/build_candidate.py --profile production
python tmp/bitneryvo-receive-qr/validation/build_candidate.py --profile ram-test
```

These commands are historical local invocations, not installation commands for a fresh public checkout. The script inherits options from previous CMake caches and expects locally supplied tools. Both associated reports state `PASS_LOCAL_BUILD`. No build was repeated as part of this documentation work.

The production profile enables `BWT_BOOT_POLICY_MODE=PRODUCTION`, persistent vault, native USB communication, PSBT signing, and custom SHA2/KDF backends. `BWT_R5_AB=OFF`. The target name `bitneryvo_wallet_ram_candidate` and `no_flash` describe execution from SRAM; they do not make the subsequently signed and flash-installed product a harmless RAM test.

Key inputs:

- `source`: complete RC3 source state, including board/linker scripts and assets.
- `sd-export` alongside it: required by the CMake production path.
- Matching Nonsecure USB inputs: binary and generated C/header files; RC3 has a local copy and hash comparison with the source state. Full documentation of generation and portable provisioning is still missing for a public rebuild.
- Previous profile caches: still required by the build script, so this is not a self-contained public rebuild.

The compiler/linker output includes `bitneryvo_wallet_ram_candidate.raw.elf`; further packaging produces a final ELF. The signed ELF and UF2 are created only by the separate offline signing process. Ordinary builds and external pull requests do not trigger this process.

## Checks and Packaging Still Open

Existing local check entry points are `validation/check_candidate.py`, `check_qr_previews.py`, `check_qr_linked.py`, and the targeted tests under `source/tests`. Their documented scope and limits are in [TESTING.md](TESTING.md). Before release, runtime modules, required test files, and concrete invocations must be checked together with the public package. Unknown dependencies are not replaced with invented installation commands.

Still required: complete sanitized source tree including `sd-export`, Nonsecure generation, asset generators, and required public input data; pinned dependencies; removal of old local caches as a prerequisite; then a clean rebuild from exactly that package. Bit-for-bit reproducibility has not yet been demonstrated for this public package. See [Release process](RELEASES.md).
