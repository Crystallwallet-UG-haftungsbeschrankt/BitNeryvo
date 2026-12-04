# Build the BitNeryvo RC5 DIY firmware

Use this repository checkout for **RC5**. No RC5 source ZIP or installer asset is linked here before publication. The existing RC4 download remains a historical source snapshot and builds RC4. Open a terminal in the directory containing `firmware`, `artwork` and `hardware`. The output is a locally compiled ARM ELF for the supported Waveshare RP2350-Touch-LCD-3.5 profile; it is not signed and is not an installation package.

## Tools and external inputs

| Requirement | Version or source |
| --- | --- |
| Python and image library | Python 3.11 or later with [Pillow 13.0.0](https://pypi.org/project/pillow/13.0.0/) |
| Build programs | CMake 3.25 or newer and Ninja, both on your PATH |
| ARM compiler | [Arm GNU Toolchain 13.2.Rel1](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads/13-2-rel1), **arm-none-eabi** |
| Pico SDK and TinyUSB | [Pico SDK 2.3.1](https://github.com/raspberrypi/pico-sdk/tree/079c6f39023649b154152db30f1d781e884879bc) with its pinned `lib/tinyusb` submodule |
| Pico host tools | picotool 2.3.1 and pioasm 2.3.1. On Windows x64, extract [picotool](https://github.com/raspberrypi/pico-sdk-tools/releases/download/v2.3.1-0/picotool-2.3.1-x64-win.zip) and [pico-sdk-tools](https://github.com/raspberrypi/pico-sdk-tools/releases/download/v2.3.1-0/pico-sdk-tools-2.3.1-x64-win.zip) into the same tools directory. Use the resulting `picotool` and `pioasm` subdirectories. |
| Sparrow icon | Save the [original PNG from Sparrow](https://raw.githubusercontent.com/sparrowwallet/sparrow/16e73ebc3244e3ac89aa1cd4f4a535cbe2dc0ea2/src/main/resources/image/sparrow-icon.png) as `sparrow-icon.png`. The generator checks its SHA-256 against `44522b198523f973316d339a8246bca2ef9a174d767bfedb551c952f63b57f44`. |

We include our three [CC BY 4.0 images](../artwork/interface/README.md) and the two [Noto fonts and their licence](../firmware/source/assets/premium/README.md). Builders obtain the Sparrow icon separately from its publisher. Our permission covers its use on our Sparrow Export screen and depictions of that screen. Consult the rights holder about redistribution in your own product or source archive.

## Build on Windows

The example uses sibling directories named `pico-sdk`, `arm-gnu-toolchain` (containing `bin`) and `pico-tools`. Put `sparrow-icon.png` next to these directories. Adjust the tool paths to match your installation. Run these commands from the extracted project root.

```powershell
git clone --depth 1 --branch 2.3.1 https://github.com/raspberrypi/pico-sdk.git ../pico-sdk
git -C ../pico-sdk submodule update --init --depth 1 lib/tinyusb
python -m venv ../bn-build-env
../bn-build-env/Scripts/python.exe -m pip install --only-binary=:all: Pillow==13.0.0
../bn-build-env/Scripts/python.exe firmware/build_diy.py --sdk ../pico-sdk --toolchain-dir ../arm-gnu-toolchain --picotool-dir ../pico-tools/picotool --pioasm-dir ../pico-tools/pioasm --sparrow-png ../sparrow-icon.png --out-dir ../bn-rc5-build
```

Choose a new, empty output directory. The script generates the display headers there, builds the Nonsecure USB service, tests its embedded image, then links the Secure wallet. It prints the path and SHA-256 of `main-build/bitneryvo_wallet_ram_candidate.raw.elf`. On other platforms, use the Python interpreter and matching native Pico tools for your host. See `python firmware/build_diy.py --help` for alternative tool paths.

## What the build covers

We build the RC5 DIY production policy for ARM with the Legacy PT0 layout, persistent encrypted wallet storage, native USB, PSBT signing and microSD public export. The Secure target uses the reference CMake configuration named `Debug`. Device debug access is controlled separately by the chip's security configuration.

The source adds the RC5 bounded SFDP parser and fixed read-only adapter to the real vault path, retaining the existing hardware guards, partitions and watchdog. The compact glyph metrics reconstruct all original offsets and fields without changing bitmap pixels. See the [profile and limitations](../firmware/FLASH-PROFILE.md).

The repository preserves the public-source adaptations already used for RC4: explicit DIY-only selection, no unused laboratory diagnostic, public synthetic protocol fixtures, portable artwork generation and licence annotations. Consequently the locally rebuilt ELF must not be presented as byte-identical to the private reference ELF or as carrying its signature. The [RC5 source evidence](../firmware/RC5-SOURCE-EVIDENCE.json) identifies the reviewed reference inputs and the scope of the public rebuild. Host tests run separately with `python firmware/source/tests/run_tests.py`.

The historical `firmware/SOURCE-MANIFEST.json` describes the earlier RC4 portable-test archive; it is not a manifest of this RC5 tree. The [RC4 source release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source) remains available for that version.

Building requires no connected wallet or private signing key. A production-provisioned board requires an appropriately signed image. Do not load a locally built unsigned ELF as an update. First normal boot of an RC5 image signed for E11 can permanently advance rollback to E11. Factory-new boards still require separate acceptance of the full partition/flash/OTP/first-boot workflow. See [installation](INSTALLATION.md) and [test results](TESTING.md).
