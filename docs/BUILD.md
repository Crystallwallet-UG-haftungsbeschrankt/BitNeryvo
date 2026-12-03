# Build the BitNeryvo RC4 DIY firmware

Use the [RC4 build-source ZIP](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip) or this repository. Open a terminal in the directory containing `firmware`, `artwork` and `hardware`. The output is a locally compiled ARM ELF for the Waveshare RP2350-Touch-LCD-3.5. To print the frame and rear cover, see the [case files and assembly guide](../hardware/case/README.md).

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
../bn-build-env/Scripts/python.exe firmware/build_diy.py --sdk ../pico-sdk --toolchain-dir ../arm-gnu-toolchain --picotool-dir ../pico-tools/picotool --pioasm-dir ../pico-tools/pioasm --sparrow-png ../sparrow-icon.png --out-dir ../bn-rc4-build
```

Choose a new, empty output directory. The script generates the display headers there, builds the Nonsecure USB service, tests its embedded image, then links the Secure wallet. It prints the path and SHA-256 of `main-build/bitneryvo_wallet_ram_candidate.raw.elf`. On other platforms, use the Python interpreter and matching native Pico tools for your host. See `python firmware/build_diy.py --help` for alternative tool paths.

## What the build covers

We build the RC4 DIY production policy for ARM with the Legacy PT0 layout, persistent encrypted wallet storage, native USB, PSBT signing and microSD public export. The Secure target uses the reference CMake configuration named `Debug`. Device debug access is controlled separately by the chip's security configuration.

We built the ARM ELF from the public inputs. The USB service matches the reference binary (SHA-256 `6e7d0d178e6f9ac596babde893e15eeee36d8760eaa80e1b353288aec51f3b8f`). The generator verifies the original startup graphic and both display headers used by this profile. The public source omits an unused laboratory diagnostic. In a comparison of the seven loadable ELF segments, the first and fourth differed from our original RC4 reference build. The signed release has its own hardware test record. The [portable firmware tests](../firmware/README.md) run separately with a host C11 compiler.

The historical `firmware/SOURCE-MANIFEST.json` describes the earlier portable-test archive. The [build-source ZIP checksum](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-build-source.zip.sha256) identifies this build-source download.

Building the sources requires no connected wallet. A board provisioned for our production signing key requires the [official signed RC4/E10 update](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4). Factory-new boards still need a separately validated first-time setup for Secure Boot, debug locking and the flash layout. See [installation](INSTALLATION.md) and [device test results](TESTING.md).
