# Releases and verification

## RC5 / E11

Release destination: [BitNeryvo 1.2.3-RC5](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5). These links become available when the matching assets are published; this source preparation does not itself publish them.

| Asset | Purpose | SHA-256 |
| --- | --- | --- |
| `BitNeryvo-FW1.2.3-RC5-FlashCompat-E11-DEV-download.zip` | Production-signed RC5 firmware for compatible, provisioned Legacy PT0 devices | `2ca666ca61b114cc2c312c27c95396c475a6f6375fabfd646e5d0205fc7ff702` |
| `BitNeryvo-Firmware-Update-RC5-E11-Windows-x64.zip` | Windows x64 updater bound to RC5/E11 | `4cc10d53e8f47916ca67f94ebaef3a6ce62f17ce6d0da11604aea0138bce66a8` |
| `SHA256SUMS.txt` | Release asset checksums | Compare the exact downloaded filename |

The `DEV` filename is the established profile name; `C-PRODUCTION.signed.uf2` inside this package is production-signed, SHA-256 `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04`. Its canonical authenticated image digest is `a7fec38967df1ab733a92140123b48cbfdf4593dca0616e114126cbd9d1f4038`.

Read [installation and rollback instructions](INSTALLATION.md) before use. The [RC5 sources and tests](../firmware/README.md) are in this checkout. The first installer is separate and is **not offered as a download**. RC5 targets E11; RC4 targets E10. Never use an RC4 updater or checksum to qualify RC5.

## Existing RC4 downloads (historical version)

**[Signed BitNeryvo 1.2.3-RC4 DIY (E10)](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4)** updates compatible, provisioned Waveshare modules over USB. Extract the firmware ZIP. Open the Windows updater and select `C-PRODUCTION.signed.uf2`. A first normal start can permanently raise the minimum rollback level to E10.

**[RC4 DIY build sources (.zip)](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip)** include the firmware sources, build tools, case geometry and component licences. Compare the ZIP with its [SHA-256 checksum](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip.sha256). Follow the [build guide](BUILD.md) to compile the device ELF. The earlier portable-test archive is available in the [same source release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source).

**[Windows apps 0.1.0-rc3](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4)** include Firmware Update, Sparrow Export and PSBT Signer for Windows x64. With online checks enabled, each app shows available updates and links to our GitHub release. Download and extract the ZIP for the app you use. Our [Windows guide](USER_NOTICE.md) covers each app and checksum verification. The [firmware updater](../helpers/windows/packaging/UPDATE-CHECK.md) verifies the signed RC4/E10 image and compares the complete firmware area after transfer. Its ZIP includes the corresponding sources and relinking materials for the native USB tools.

## Publishing Windows version notices

Publish the app ZIP and its checksum on our GitHub release before changing `releases/windows-updates.json` on `main`. Each entry refers to one Windows application. Use `firmware` for Firmware Update, `export` for Sparrow Export and `psbt` for PSBT Signer. Set `latest` to the app version and `release_tag` to the GitHub tag that contains its ZIP. Increase `minimum_safe` only when a security fix requires older installations to update. The initial value `0.0.0` means no mandatory minimum has been declared. Each app builds the release link from our repository name and the tag.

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

Our [build guide](BUILD.md) records the scope of the source-build check. The [device tests](TESTING.md) identify the signed firmware used on hardware. See [installation requirements](INSTALLATION.md) for factory-new and provisioned devices.
