# Build the BitNeryvo RC5 DIY firmware

Use the [RC5 sources in this repository](../firmware/README.md) at the fixed public review commit `eeefdc5e6da8bfbc2fc559783e67f92917e54906` from [pull request #23](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/pull/23). It contains the corrected firmware sources and the current build checker and workflow. After merging, `main` will contain this source state or a reviewed successor; record the exact commit you build. The historical `v1.2.3-rc5` tag contains an earlier, differing source tree. Open a terminal in the directory containing `firmware`, `artwork` and `hardware`. The output is a locally compiled ARM ELF for the supported Waveshare RP2350-Touch-LCD-3.5 profile; it is not signed and is not an installation package.

## Select the source revision

For the measured RC5 rebuild, use the fixed source commit below. From a parent directory where the checkout does not yet exist, run:

```sh
git clone https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo.git BitNeryvo-RC5-review
git -C BitNeryvo-RC5-review fetch origin refs/pull/23/head
git -C BitNeryvo-RC5-review checkout --detach eeefdc5e6da8bfbc2fc559783e67f92917e54906
git -C BitNeryvo-RC5-review rev-parse HEAD
```

Confirm that the final command prints exactly `eeefdc5e6da8bfbc2fc559783e67f92917e54906`. The PR fetch makes the commit available even before it reaches `main`; the detached checkout pins the build to that commit, regardless of later PR changes. After merging, you may instead select a later `main` commit by its own full SHA, but its build result needs a separate comparison. The only separate checkout needed for the historical comparison is the old tag's source tree.

To inspect or rebuild the **historical RC5 release source** instead, use a separate checkout:

```sh
git clone --branch v1.2.3-rc5 --depth 1 https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo.git BitNeryvo-RC5-release
git -C BitNeryvo-RC5-release rev-parse HEAD
```

The historical tag must resolve to `ef7ef520264bb83610248c48216cc40173db89a5`; stop if it differs. That source tree predates the pinned build entries, complete signed-image checker and attestation workflow. Its earlier comparison results do not describe the current PR revision. A later checker can evaluate old artifacts but cannot establish that it ran at the old release date.

## Tools and external inputs

| Requirement | Version or source |
| --- | --- |
| Python and libraries | Both pinned build entries require CPython 3.13.7 x64. A manual build accepts Python 3.11 or later with [Pillow 13.0.0](https://pypi.org/project/pillow/13.0.0/). The offline signed-image checker also requires `cryptography==50.0.0`. |
| Build programs | CMake 3.25 or newer and Ninja, both on your PATH |
| ARM compiler | [Arm GNU Toolchain 13.2.Rel1](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads/13-2-rel1), **arm-none-eabi** |
| Pico SDK and TinyUSB | [Pico SDK 2.3.1](https://github.com/raspberrypi/pico-sdk/tree/079c6f39023649b154152db30f1d781e884879bc) with its pinned `lib/tinyusb` submodule |
| Pico host tools | picotool 2.3.1 and pioasm 2.3.1. On Windows x64, extract [picotool](https://github.com/raspberrypi/pico-sdk-tools/releases/download/v2.3.1-0/picotool-2.3.1-x64-win.zip) and [pico-sdk-tools](https://github.com/raspberrypi/pico-sdk-tools/releases/download/v2.3.1-0/pico-sdk-tools-2.3.1-x64-win.zip) into the same tools directory. Use the resulting `picotool` and `pioasm` subdirectories. |
| Sparrow icon | Save the [original PNG from Sparrow](https://raw.githubusercontent.com/sparrowwallet/sparrow/16e73ebc3244e3ac89aa1cd4f4a535cbe2dc0ea2/src/main/resources/image/sparrow-icon.png) as `sparrow-icon.png`. The generator checks its SHA-256 against `44522b198523f973316d339a8246bca2ef9a174d767bfedb551c952f63b57f44`. |

We include our three [CC BY 4.0 images](../artwork/interface/README.md) and the two [Noto fonts and their licence](../firmware/source/assets/premium/README.md). Builders obtain the Sparrow icon separately from its publisher. Our permission covers its use on our Sparrow Export screen and depictions of that screen. Consult the rights holder about redistribution in your own product or source archive.

## Build on Windows

For a pinned Windows x64 build, install PowerShell 7, Git and the [64-bit Python 3.13.7 installer from Python.org](https://www.python.org/downloads/release/python-3137/). In PowerShell, from the project root, choose a new empty output directory:

```powershell
pwsh -File firmware/build_windows_pinned.ps1 -OutDir C:\bn1
```

The entry downloads CMake, Ninja, Pillow, Arm GNU Toolchain, Pico host tools and the Sparrow icon with pinned SHA-256 values. It checks out the pinned Pico SDK and TinyUSB commits, then calls the isolated firmware build. Use a short output path such as `C:\bn1` because the ARM compiler can hit Windows path-length limits. The script uses a download cache under the system temporary directory and creates a separate `.tools` directory beside the chosen output; `-CacheDir` chooses another download cache, and `-Python` selects a Python 3.13.7 x64 executable if `python` is a different version. The build performs no signing or device operation. Downloaded tools come from their publishers; inspect the script and its hashes before relying on them.

### Manual Windows build

The example uses sibling directories named `pico-sdk`, `arm-gnu-toolchain` (containing `bin`) and `pico-tools`. Put `sparrow-icon.png` next to these directories. Adjust the tool paths to match your installation. Run these commands from the extracted project root.

```powershell
git clone --depth 1 --branch 2.3.1 https://github.com/raspberrypi/pico-sdk.git ../pico-sdk
git -C ../pico-sdk submodule update --init --depth 1 lib/tinyusb
python -m venv ../bn-build-env
../bn-build-env/Scripts/python.exe -m pip install --only-binary=:all: Pillow==13.0.0
../bn-build-env/Scripts/python.exe firmware/build_diy.py --sdk ../pico-sdk --toolchain-dir ../arm-gnu-toolchain --picotool-dir ../pico-tools/picotool --pioasm-dir ../pico-tools/pioasm --sparrow-png ../sparrow-icon.png --out-dir C:/bn2
```

Choose a new, empty output directory. The script generates the display headers there, builds the Nonsecure USB service, tests its embedded image, then links the Secure wallet. It prints the path and SHA-256 of `main-build/bitneryvo_wallet_ram_candidate.raw.elf`. On other platforms, use the Python interpreter and matching native Pico tools for your host. See `python firmware/build_diy.py --help` for alternative tool paths.

## Build on Linux

On Linux x86_64, install Git and CPython 3.13.7. From the project root, choose a new empty directory and run:

```sh
python3.13 firmware/build_linux_pinned.py --out-dir ../bn-rc5-linux
```

The script checks the exact Python patch version, downloads hash-pinned Linux host tools, ARM compiler, Pillow wheel and Sparrow icon, and checks out pinned Pico SDK and TinyUSB commits from [the shared build lock](../firmware/build-lock.json) and [Linux lock](../firmware/build-linux-lock.json). It uses native Linux compiler and linker programs, but takes exactly two ARM target archives, `libg.a` and `libgcc.a`, from the SHA-256-pinned public Windows toolchain ZIP so their linked bytes and archive order match the Windows reference. It creates a sibling `.tools` directory, compiles an unsigned ARM ELF and Nonsecure binary, and writes `linux-build-report.json` with measured hashes and Windows public-baseline component checks. `--cache-dir` selects another verified download cache. It does not sign, install, provision or publish firmware.

### Manual Linux build

Install Python 3.11 or newer, CMake 3.25 or newer, Ninja, a host C/C++ compiler and the Arm GNU Toolchain 13.2.Rel1 (`arm-none-eabi`). Use Pico SDK 2.3.1 with its pinned TinyUSB submodule. The build script accepts host-native picotool and pioasm CMake package directories when the SDK cannot find or build those tools itself. Run from the project root and adjust the paths to your installed tools:

```sh
git clone --depth 1 --branch 2.3.1 https://github.com/raspberrypi/pico-sdk.git ../pico-sdk
git -C ../pico-sdk submodule update --init --depth 1 lib/tinyusb
python3 -m venv ../bn-build-env
../bn-build-env/bin/python -m pip install --only-binary=:all: Pillow==13.0.0
../bn-build-env/bin/python firmware/build_diy.py --sdk ../pico-sdk --toolchain-dir ../arm-gnu-toolchain --sparrow-png ../sparrow-icon.png --out-dir ../bn-rc5-build
```

Save the separately obtained Sparrow PNG at `../sparrow-icon.png` first. The generator verifies its pinned hash. If CMake cannot locate host-native tools, supply `--picotool-dir` and `--pioasm-dir` pointing to directories containing `picotoolConfig.cmake` and `pioasmConfig.cmake`. The paths and executables must be Linux builds; the Windows ZIPs listed above cannot run here. This also cross-compiles the ARM firmware on a Linux host. Results from this manual route and byte identity with the pinned Windows reference build are not established by these instructions.

### Run the Windows reference path from Linux

One option is a Windows x64 virtual machine with PowerShell 7, Git and Python 3.13.7 x64. Clone the intended source revision in the VM and run the pinned Windows command above. Keep the revision and the resulting ELF, Nonsecure binary and tool versions with your report.

Alternatively, enable GitHub Actions in your own fork and run the [firmware verification workflow](../.github/workflows/firmware-verification.yml) in `rebuild` mode. The workflow must be enabled and present on the fork's default branch for manual dispatch, and present in the selected branch or tag. From Linux, with [GitHub CLI](https://cli.github.com/manual/gh_workflow_run) signed into your fork:

```sh
gh workflow run firmware-verification.yml --repo YOUR_OWNER/BitNeryvo --ref YOUR_BRANCH_OR_TAG -f mode=rebuild
```

Choose a branch or tag that contains the exact source and workflow you intend to check; record its full commit SHA from the run. For an arbitrary commit, first create a branch or tag pointing to it. `rebuild` runs the pinned Windows builds and compares their outputs, then uploads `firmware-evidence` with `firmware-verification.json`. It also uploads `rc5-published-content-check.json` in the `rc5-published-content-check` artifact after an offline comparison with the unchanged published RC5 UF2. PR builds run that comparison too; forks can run `rebuild`. This mode needs no signed draft and creates no attestation or publication. The historical RC5 tag predates this workflow, so selecting that tag directly cannot run this new job. A successful fork rebuild applies to the selected fork commit and does not establish historical release-time attestation or device acceptance.

## What the build covers

We build the RC5 DIY production policy for ARM with the Legacy PT0 layout, persistent encrypted wallet storage, native USB, PSBT signing and microSD public export. The Secure target uses the reference CMake configuration named `Debug`. Device debug access is controlled separately by the chip's security configuration.

The source adds the RC5 bounded SFDP parser and fixed read-only adapter to the real vault path, retaining the existing hardware guards, partitions and watchdog. The compact glyph metrics reconstruct all original offsets and fields without changing bitmap pixels. See the [profile and limitations](../firmware/FLASH-PROFILE.md).

The repository preserves public-source adaptations: explicit DIY-only selection, no unused laboratory diagnostic, public synthetic protocol fixtures, portable artwork generation and licence annotations. The [RC5 source evidence](../firmware/RC5-SOURCE-EVIDENCE.json) records the earlier public rebuild and reference inputs; its historical hashes must not be applied to a different revision. The locally built ELF is unsigned. Host tests run separately with `python firmware/source/tests/run_tests.py`.

The historical `firmware/SOURCE-MANIFEST.json` describes the earlier RC4 portable-test archive; it is not a manifest of this RC5 tree. The [RC4 source release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source) remains available for that version.

## Compare the complete signed image offline

The strict verifier authenticates the published RC5 UF2 with the pinned production key and image digest, reconstructs the supported picotool 2.3.1 metadata, and compares every load byte from the local raw ELF with the signed image. Run it from the project root with the build directory produced above and `C-PRODUCTION.signed.uf2` extracted from the [RC5 firmware ZIP](RELEASES.md):

```powershell
python -m venv ../bn-check-env
../bn-check-env/Scripts/python.exe -m pip install cryptography==50.0.0
../bn-check-env/Scripts/python.exe tools/verify_rc5_signed_build.py C:/bn1 --release-uf2 ../C-PRODUCTION.signed.uf2 --output ../rc5-proof.json
```

On Linux, use a separate check environment and point the checker at the pinned Linux output (or at your manual output directory):

```sh
python3.13 -m venv ../bn-check-env
../bn-check-env/bin/python -m pip install cryptography==50.0.0
../bn-check-env/bin/python tools/verify_rc5_signed_build.py ../bn-rc5-linux --release-uf2 ../C-PRODUCTION.signed.uf2 --output ../rc5-proof.json
```

A successful result establishes a match for the authenticated load content and metadata of this pinned release. It does not by itself establish the origin of the source tree, byte identity of the complete debug ELF, a device test or the rollback state. Preserve the JSON report and the exact source commit, tool versions and input hashes with your result. If the checker reports a difference or cannot verify an input, do not call the build equivalent to the signed release.

At corrected source commit `e12a298c72ed1dfb4f64824433cb64de38054c64` on 8 December 2026, the local pinned Windows build produced an unsigned raw ELF with SHA-256 `10676a7575f27ea4abf4158a8f21ed3e540e3d1f16b6b115fcbbd89437c59fed`. Its offline comparison with the unchanged signed RC5 UF2 returned `PASS_BUILD_CONTENT_MATCH`: all 219,572 loaded bytes, 272 signing-metadata bytes and 316 UF2 padding bytes matched; no loaded bytes differed, were missing or were additional. The recommended review commit `eeefdc5e6da8bfbc2fc559783e67f92917e54906` includes the same corrected firmware sources and newer verification tools. Repeat the build comparison for a later source revision or merge commit. This is a local, artifact-bound result, not a production attestation or new hardware acceptance.

## Earlier PR Windows and Linux measurement (8 December 2026)

At earlier PR commit `c969e095a731e53db716165d9c51b2d59549479c`, two pinned Windows builds produced identical complete raw ELFs, SHA-256 `104c589bf5204df19b3c2302150e07d881b39d94660ae86e3c1f66e9a1870212`, and identical Nonsecure binaries, SHA-256 `6e7d0d178e6f9ac596babde893e15eeee36d8760eaa80e1b353288aec51f3b8f`. A native Linux GCC/linker build under WSL2 produced the same Nonsecure binary, entry point and all seven `PT_LOAD` segments, including addresses, flags, sizes and file bytes. Its complete debug ELF differed: SHA-256 `dca9043a1eb249bb9d005558dd2cb61aaf14ab3643aa4467a3518c789639e3ee`. The Linux build used two pinned ARM target archives from the public Windows toolchain ZIP. This earlier revision did not match the complete signed RC5 content; its measurements must not be used as evidence for the corrected source. [Earlier CI run](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/actions/runs/48041034562).

## Historical component comparison (5 December 2026)

These are historical results from 5 December 2026. To repeat that comparison, build [release commit `ef7ef52`](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/ef7ef520264bb83610248c48216cc40173db89a5) separately. Run the component checker from the recommended review checkout, using its `--historical` mode with the historical build output:

```powershell
python tools/compare_rc5_builds.py C:/historical-rc5-build --historical
```

For a comparison with the shipped firmware, extract `C-PRODUCTION.signed.uf2` from the official [RC5 firmware ZIP](RELEASES.md). Pass its path as the second option:

```powershell
python tools/compare_rc5_builds.py C:/historical-rc5-build --historical --release-uf2 ../C-PRODUCTION.signed.uf2
```

| Comparison | Result from our fresh build on 5 December 2026 |
| --- | --- |
| Public build versus earlier public build | The Nonsecure USB binary, ARM entry point and layouts of all seven ELF load segments matched. Both segments with file data matched byte for byte. |
| Entire debug ELF versus earlier public ELF | The hashes differed. The new SHA-256 was `9128033abed08d0380a35671485e713b143e141d0c3e41b1d44a53e79a38c11a`. The two files contain different build paths outside the loadable segments. |
| Rebuilt USB service versus signed RC5 download | All 9,056 code bytes and all 17 initialized data bytes matched at flash addresses `0x1002e7f4` and `0x1002e7e0`, respectively. The [firmware embedder](../firmware/source/src/ns_usb/embed_ram_candidate.py) omits a run of zeros between them. Restoring those zeros reproduces the 69,649-byte USB binary with SHA-256 `6e7d0d178e6f9ac596babde893e15eeee36d8760eaa80e1b353288aec51f3b8f`. |
| Historical public build versus production release | That historical build differs from the original signing reference; this result does not decide the current PR rebuild. |

In a later strict comparison of this historical public build with the published RC5 UF2, 153,505 load bytes differed and the signed image had 208 additional load bytes. This is a failed full-content match even though the narrower USB ranges above matched. A separate control using the original raw signing input matched 219,572 load bytes, 272 metadata bytes and 316 zero-padding bytes. Those controls distinguish a matching artifact from a different historical public build. The corrected PR revision's separate positive result is recorded [above](#compare-the-complete-signed-image-offline).

The checker reads local files. It checks the reference hashes against the [original public build record](../firmware/RC5-SOURCE-EVIDENCE.json), then compares the entry point, load layout and contents against our [component reference](../tools/rc5_public_components.json). It reports the complete ELF hash separately. Exit code 0 means the selected component checks passed, 1 means a component differed, and 2 means the check could not run with the supplied inputs.

With `--release-uf2`, it also requires the published UF2 SHA-256 and compares both USB ranges in that file. We separately verified the production signature with the [release verifier](../helpers/windows/update_helper/signed_image.py) and confirmed that both ranges lie inside a signed load. For a future release to qualify as fully reproducible, an independent builder must be able to regenerate the complete authenticated payload and match its digest to the verified release file.

Building requires no connected wallet or private signing key. A production-provisioned board requires an appropriately signed image. Do not load a locally built unsigned ELF as an update. First normal boot of an RC5 image signed for E11 can permanently advance rollback to E11. Factory-new boards still require separate acceptance of the full partition/flash/OTP/first-boot workflow. See [installation](INSTALLATION.md) and [test results](TESTING.md).
