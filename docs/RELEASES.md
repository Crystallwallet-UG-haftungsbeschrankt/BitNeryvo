# Releases and verification

## Current status

**[BitNeryvo 1.2.3-RC4 DIY firmware sources](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source)** contains the published sources, licence notices and portable tests. We publish the SHA-256 digest alongside the archive. Our [build guide](BUILD.md) describes the device-build inputs. Device results are listed by firmware version in our [test report](TESTING.md).

**Windows apps 0.1.0-rc2** packages our Sparrow Export and PSBT Signer desktop apps. The [download guide](USER_NOTICE.md) covers extraction, checksum verification and using each app. We publish the [Windows build recipe](../helpers/windows/packaging/BUILD.md) with the source.

Our [Windows firmware updater](../helpers/windows/packaging/UPDATE-CHECK.md) checks signed RC4/E10 images, verifies the connected wallet and confirms the transfer by reading back the complete firmware area.

## Download verification

Use the [official project repository](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo) and its listed releases. Check the firmware version, profile, hardware revision and rollback target before installation. Verify its signature with the release's trusted public verification information, then compare the supplied manifest and SHA-256 checksums.

## What verification evidence means

| Evidence | What it establishes | What it does not establish |
| --- | --- | --- |
| Firmware signature | The signed image matches the signing key used | That the key is trusted, the profile is suitable, or the image is safe for every device |
| Git commit or tag signature | A Git object was signed by a particular key | Firmware-image authenticity or binary equivalence |
| SHA-256 checksum | A file matches the published digest | Publisher identity when the digest source is untrusted |
| Build provenance | Information about a build's source and inputs | A clean or reproducible build unless that result has been demonstrated |
| Windows code signature | The signed Windows artifact and its signing identity | Firmware authenticity or trust in the complete product |

We have not demonstrated a reproducible build from a complete public firmware package. See our [device tests](TESTING.md) and [installation requirements](INSTALLATION.md).
