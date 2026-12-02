# Releases and verification

## Current status

Our current candidate is **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`). We publish the [Windows helper source](USER_NOTICE.md), [case files](../hardware/case/README.md) and documentation. A complete firmware source package and firmware binaries are currently unavailable.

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
