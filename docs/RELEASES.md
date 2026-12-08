# Releases and verification

## RC5 / E11

Download [BitNeryvo 1.2.3-RC5](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5). Use the matching firmware and updater below.

| Asset | Purpose | SHA-256 |
| --- | --- | --- |
| `BitNeryvo-FW1.2.3-RC5-FlashCompat-E11-DEV-download.zip` | Production-signed RC5 firmware for compatible, provisioned Legacy PT0 devices | `2ca666ca61b114cc2c312c27c95396c475a6f6375fabfd646e5d0205fc7ff702` |
| `BitNeryvo-Firmware-Update-RC5-E11-Windows-x64.zip` | Windows x64 updater bound to RC5/E11 | `4cc10d53e8f47916ca67f94ebaef3a6ce62f17ce6d0da11604aea0138bce66a8` |
| `SHA256SUMS.txt` | Release asset checksums | Compare the exact downloaded filename |

The `DEV` filename is the established profile name; `C-PRODUCTION.signed.uf2` inside this package is production-signed, SHA-256 `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04`. Its canonical authenticated image digest is `a7fec38967df1ab733a92140123b48cbfdf4593dca0616e114126cbd9d1f4038`.

Read [installation and rollback instructions](INSTALLATION.md) before use. The [RC5 sources and tests](../firmware/README.md) are in this checkout. The first installer is separate and is **not offered as a download**. RC5 targets E11; RC4 targets E10. Never use an RC4 updater or checksum to qualify RC5.

The 2026 RC5 and RC4 downloads predate the release-verification workflow described below. In our 8 December audit, we measured all 15 assets across four historical releases and checked all ten ZIPs against the checksum files published with those releases. Both archived signed UF2 files passed their tag-specific host signature verifiers: RC4 targets E10 and RC5 targets E11. The public attestation endpoint returned 404 for those ten ZIPs and two UF2 files; we have no attestation evidence for them. A later local rebuild of the corrected [PR #23 source](BUILD.md#select-the-source-revision) matched the unchanged signed RC5 image's complete load content, metadata and padding. The earlier, differing `v1.2.3-rc5` source tree still has a failed [historical comparison](BUILD.md#historical-component-comparison-5-december-2026). Neither local result retroactively creates a GitHub attestation or device acceptance.

## Enclosure downloads

For the current self-build, download the [R9 frame and R4 rear cover](../hardware/case/README.md).

## Existing RC4 downloads (historical version)

**[Signed BitNeryvo 1.2.3-RC4 DIY (E10)](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4)** updates compatible, provisioned Waveshare modules over USB. Extract the firmware ZIP. Open the Windows updater and select `C-PRODUCTION.signed.uf2`. A first normal start can permanently raise the minimum rollback level to E10.

**[RC4 DIY build sources (.zip)](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip)** include the firmware sources, build tools, case geometry from the RC4 release and component licences. Compare the ZIP with its [SHA-256 checksum](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip.sha256). Use the build instructions inside that RC4 archive; the current repository build guide targets RC5. The earlier portable-test archive is available in the [same source release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source).

**[Windows apps 0.1.0-rc3](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4)** include Firmware Update, Sparrow Export and PSBT Signer for Windows x64. With online checks enabled, each app shows available updates and links to our GitHub release. Download and extract the ZIP for the app you use. Our [Windows guide](USER_NOTICE.md) covers each app and checksum verification. The updater included in that historical RC4 ZIP verifies the signed RC4/E10 image and compares the complete firmware area after transfer. Its ZIP includes the corresponding sources and relinking materials for the native USB tools.

## Publishing Windows version notices

Publish the app ZIP and its checksum on our GitHub release before changing `releases/windows-updates.json` on `main`. Each entry refers to one Windows application. Use `firmware` for Firmware Update, `export` for Sparrow Export and `psbt` for PSBT Signer. Set `latest` to the app version and `release_tag` to the GitHub tag that contains its ZIP. Increase `minimum_safe` only when a security fix requires older installations to update. The initial value `0.0.0` means no mandatory minimum has been declared. Each app builds the release link from our repository name and the tag.

## Download verification

Use the [official project repository](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo) and its listed releases. Check the firmware version, profile, hardware revision and rollback target before installation. Verify its signature with the release's trusted public verification information, then compare the supplied manifest and SHA-256 checksums.

## Evidence for a future firmware release

We first build the candidate from the reviewed public commit and record the SHA-256 of its raw ELF and Nonsecure binary. The **same raw ELF** must be the input to the separate offline-signing handoff. The signing key stays offline; the handoff returns a signed firmware ZIP. We compare that ZIP's SHA-256 with the digest confirmed outside GitHub, verify the ZIP's internal checksums and signed UF2, and compare the complete authenticated image with the public build. Changing the ELF, source commit, signing profile or ZIP after this handoff requires a new comparison. The [build guide](BUILD.md#compare-the-complete-signed-image-offline) explains the independent local RC5 check.

For a candidate with a reviewed approval policy and supported signature format, the local check can run without a GitHub draft or asset inventory:

```text
python tools/release_evidence.py candidate --build BUILD_DIR --package FIRMWARE_ZIP --sha256 EXTERNALLY_CONFIRMED_ZIP_SHA256 --tag VERSION_TAG --dest NEW_EMPTY_DIR
```

This writes local candidate evidence only. It does not assert that the draft assets match, create a GitHub attestation, sign firmware or approve a device. We still require the release's relevant firmware, updater and device checks, including installation readback and controlled first boot where applicable, plus human review and approval before any publication. A successful software or Actions run does not replace those gates.

For a future release, we prepare a draft GitHub release for the exact tag and run the [firmware verification workflow](../.github/workflows/firmware-verification.yml) on that tag in `qualify` mode. The operator supplies the exact firmware ZIP filename and a separately confirmed SHA-256 of that ZIP, using the `firmware_zip` and `firmware_sha256` inputs. The workflow requires the official repository, a tagged commit on `main`, and a draft with exactly one asset of that name. It compares independent pinned Windows public builds and requires the pinned native Linux build to match their entry point and all seven `PT_LOAD` segments, including segment bytes; the Nonsecure binary must also match. It then requires repository checks, authenticates the signed UF2 inside the supplied ZIP and requires a complete signed-image content match before it can create an attestation. A failed or unverified comparison produces no qualified firmware release evidence. The workflow does not publish the draft release. The [build guide](BUILD.md#earlier-pr-windows-and-linux-measurement-8-december-2026) retains the older cross-host measurement by commit; check runs for the exact commit for hosted results.

With GitHub CLI, the operator can start that run using the actual tag, filename and externally confirmed ZIP digest:

```text
gh workflow run firmware-verification.yml --repo Crystallwallet-UG-haftungsbeschrankt/BitNeryvo --ref TAG -f mode=qualify -f firmware_zip=FIRMWARE_ZIP_FILENAME -f firmware_sha256=ZIP_SHA256
```

On PR builds and in `rebuild` mode, the workflow also uploads `rc5-published-content-check.json` as the `rc5-published-content-check` artifact: an offline comparison with the unchanged published RC5 UF2. Forks can run `rebuild` with the same check. This mode creates no release attestation, does not require a draft and does not approve hardware. [Linux and fork instructions](BUILD.md#run-the-windows-reference-path-from-linux) explain it. The historical RC5 tag does not contain this newer workflow; these instructions do not retroactively qualify it.

After a successful `qualify` run, the Actions artifact `firmware-evidence` contains `firmware-verification.json`, `firmware-SHA256SUMS.txt` and `release-SHA256SUMS.txt`. The firmware checksum file lists exactly the firmware ZIP, its contained `C-PRODUCTION.signed.uf2` and the JSON report by filename and SHA-256; these are the three attested subjects. The release checksum file lists all allowed draft downloads using the digests reported by GitHub, plus the two evidence files. It can include Windows helper ZIPs, but their presence in that inventory does **not** attest that they were rebuilt, security tested or signed with the firmware. We review the report, both checksum files, all draft assets, tag and source commit together, then offer the three evidence files with the firmware release. They are separate from an older release's `SHA256SUMS.txt`. A JSON report or checksum file alone is not a signed attestation.

To check a future release, download its ZIP, extract the signed UF2, and place the ZIP, UF2, `firmware-verification.json` and `firmware-SHA256SUMS.txt` in one directory. On Linux, run `sha256sum -c firmware-SHA256SUMS.txt` there. On Windows, run `Get-FileHash -Algorithm SHA256` on each of the three named files and compare each result with the matching line in `firmware-SHA256SUMS.txt`. Use `release-SHA256SUMS.txt` separately to compare every listed draft download and evidence file that you actually downloaded. Also use the [offline signed-image checker](BUILD.md#compare-the-complete-signed-image-offline) with a fresh local build. Its JSON result states precisely whether the authenticated load content matched; it does not establish hardware acceptance.

If the release includes GitHub attestations, verify **each** of the ZIP, extracted UF2 and JSON report against the expected repository, workflow, full tagged source commit and custom predicate type. The command is the same in PowerShell and a Linux shell; substitute each actual filename and the full commit hash:

```text
gh attestation verify "FILE" --repo Crystallwallet-UG-haftungsbeschrankt/BitNeryvo --signer-workflow Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/.github/workflows/firmware-verification.yml --source-digest "FULL_TAGGED_COMMIT_SHA" --predicate-type https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/attestations/firmware-verification/v1
```

Use the [GitHub CLI attestation verifier](https://cli.github.com/manual/gh_attestation_verify) with network access for this lookup. Check the returned subject digest and predicate contents as well as command success. The attestation is signed by GitHub's Actions attestation service for its recorded workflow run; it does not mean that GitHub signed the firmware or that an offline signing key was available to the workflow. Do not infer the result for a different file, tag, workflow or release from one successful verification.

## What verification evidence means

| Evidence | What it establishes | What it does not establish |
| --- | --- | --- |
| Firmware signature | The signed image matches the signing key used | That the key is trusted, the profile is suitable, or the image is safe for every device |
| Git commit or tag signature | A Git object was signed by a particular key | Firmware-image authenticity or binary equivalence |
| SHA-256 checksum | A file matches the published digest | Publisher identity when the digest source is untrusted |
| Build provenance | Information about a build's source and inputs | A clean or reproducible build unless that result has been demonstrated |
| GitHub artifact attestation | A verified statement by the named Actions workflow about the exact file digest and recorded source commit | Firmware signing-key custody, device behavior or a result for another artifact |
| Windows code signature | The signed Windows artifact and its signing identity | Firmware authenticity or trust in the complete product |

Our [build guide](BUILD.md) records the scope of the source-build check. The [device tests](TESTING.md) identify the signed firmware used on hardware. See [installation requirements](INSTALLATION.md) for factory-new and provisioned devices.
