# Releases and Verification

As of 2 December 2026. The repository describes a development state. A locally signed RC artifact does not become a public stable release through this documentation. The current technical reference is `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`; see [CHANGELOG](../CHANGELOG.md) and [Testing status](TESTING.md).

## Release Process

1. Maintainers determine the version, source commit, and corresponding immutable release tag. Community builds must be clearly identified as such.
2. Assemble the complete sanitized source scope, dependency versions, license texts, assets, and portable build information. Close the outstanding items in [BUILD.md](BUILD.md) first.
3. Run relevant checks on the exact artifact to be released, or reuse demonstrably unchanged results. State the tested module/revision, profile, known issues, and open limits.
4. Create a manifest listing filenames, sizes, and SHA-256 values. Secure public verification information and its origin separately. Source, build, package, and signing artifacts must be traceably related.
5. Production signing is performed only through the separate offline process with authorized approval. Private production signing keys remain outside public files and unprotected CI; external PRs must not trigger signing.
6. Recheck the signed result and record the required installation/runtime evidence separately. Explicitly state OTP consequences.
7. Publish the release after deliberate maintainer approval, with appropriate sources, checksums, profile information, known limitations, security fixes, and concrete user actions.

For RC3, public source/binary package release and complete DIY first-time installation remain open. No production firmware is published or newly signed in this task.

## Case-file publication

The [BitNeryvo Case directory](../hardware/case/README.md) is a separate, bounded publication of enclosure development files. Its R5/R3 and R6/R4 revision labels are not firmware versions or rollback epochs. Geometry is CC BY 4.0; extension scripts remain Apache-2.0. R6/R4 are unverified trial-fit designs. The case manifest and complete checksum list identify the selected files; this does not change the RC3 firmware-release boundary above.

## What Different Evidence Shows

| Evidence | Meaning |
| --- | --- |
| Firmware signature | Binds the image to a key; acceptance also depends on the device profile and rollback level |
| Git commit/tag signature | Proves a signature over Git contents; it replaces neither firmware signature nor binary verification |
| Windows code signing | Applies to the relevant Windows artifact and certificate issuer; it is not established for a future public helper solely by firmware signing |
| Build provenance | Describes origin, inputs, and build process; automatically verifiable provenance is not generally claimed here |
| SHA-256 | Checks file equality against the stated value; without a trusted source it is not a complete origin check |

Use “reproducible build” only once the corresponding rebuild from published inputs has been demonstrably checked. A successful local build is not sufficient.

## Verify Downloads

Obtain official releases only through the [project repository](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo) and releases listed there. First read the version/profile, tested hardware, known issues, and signature information; then use the checksums and verification tools actually provided. If that information is missing or the device profile does not match, the package is not approved for installation. A checksum mentioned here is not a hidden download link.

Updates may be insufficient if wallet keys are compromised. Specific security notices and private reporting channels are in [SECURITY.md](../SECURITY.md); no transactions involving user funds are initiated here.
