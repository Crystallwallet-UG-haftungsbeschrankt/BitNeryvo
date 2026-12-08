# RC5/E11 first-install source

Version 1.2.3-RC5 · E11 · XIP transport fix · 4 December 2026

We provide the first-install application, device-mock regression tests, SRAM diagnostic source and build recipes here. The installer checks a new RP2350 module, prepares its flash and applies the permanent security configuration through separate confirmation steps. See [the German/English installation guide](FIRST-INSTALL-DE-EN.md) for the device requirements and irreversible operations. Existing wallets use the separate firmware updater.

## Build inputs and availability

Use Windows x64 CPython 3.14.10 and the pinned dependencies in `helpers/windows/requirements-runtime.txt` and `helpers/windows/requirements-update-runtime.txt`. The build checks Python, PyInstaller and dependency versions.

For a complete Windows installer, place these signed files in one input directory:

| Input | SHA256 | Availability checked on 4 December 2026 |
| --- | --- | --- |
| `C-PRODUCTION.signed.uf2` | `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04` | Included in `BitNeryvo-FW1.2.3-RC5-FlashCompat-E11-DEV-download.zip` on the [RC5 release page](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5). |
| `B-PARTITION.signed.uf2` | `3b73c0b79115f59ac543a692c93bf584eac9e2a59bf90b6f9e726472baab232a` | Not currently published in the RC4 or RC5 release downloads. A separately supplied copy with this exact signature and hash is required. |

We checked both published firmware ZIPs: each contains the C update only. **The complete installer build therefore currently requires the separately supplied signed B file.** The SRAM build and offline tests below can run using public dependencies. The builder checks production signatures, E11 metadata and fixed file/image pins before packaging.

## Build the SRAM diagnostic

We use Pico SDK 2.3.1 commit `079c6f39023649b154152db30f1d781e884879bc`, its matching TinyUSB submodule, ARM GNU 13.2.Rel1, CMake/Ninja and Picotool 2.3.1. Supply these tools at the paths used below.

```powershell
./sram-probe/build.ps1 -SdkPath C:/toolchains/pico-sdk -ToolchainBin C:/toolchains/arm-gnu/bin -PicotoolCmakeDir C:/toolchains/picotool-cmake
$env:ARM_TOOLCHAIN_BIN = 'C:/toolchains/arm-gnu/bin'
python sram-probe/verify_artifacts.py
```

The diagnostic reads public identity and SFDP information, reports over CDC and returns to BOOTSEL. We build it as an unsigned SRAM-only image. The verifier checks segment and stack bounds, the reserved challenge area and the absence of flash/OTP write routines. Its UF2 SHA256 is `42cf8984e278af03e203e4eaf791b8f9e694fc69738732193479c493c45e2aa5`. A different image requires a separate review before changing this pin.

The SDK embeds a build date in the diagnostic. Our build script sets it to 4 December 2026 so that a later build can reproduce the pinned UF2. The firmware workflow rebuilds the diagnostic, verifies its structure and uses it with the pinned reader for all 20 offline probe tests.

## Prepare the native reader

Download `BitNeryvo-Firmware-Update-Windows-x64.zip` from the [official RC4 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4), then run:

```powershell
python prepare_materials.py --rc4-updater-zip C:/downloads/BitNeryvo-Firmware-Update-Windows-x64.zip --rebuilt-probe sram-probe/build/identity_probe.uf2
```

The script verifies the embedded native-source ZIP against SHA256 `0febe134d513bb06a92d977dbacf31912c5722bfb50ab89dbf31fc5886865f55` and checks the rebuilt SRAM image. It reconstructs `native-kit/` and the probe asset locally. These preparation and build commands do not access a device.

## Run offline tests

From this directory in PowerShell:

```powershell
$env:PYTHONPATH = Join-Path $PWD 'helpers/windows'
python -m unittest discover -s tests -v
python -m unittest first_install_probe.test_probe -v
```

We test device operations with mocks. The native-reader tests check its file hash and the intercepted command. For the flash-profile regression tests, use MSVC Build Tools with AddressSanitizer:

```powershell
python sram-probe/profile/run_host_checks.py
```

## Build the Windows application

After preparing the dependencies and obtaining both signed inputs:

```powershell
python helpers/windows/first_install_kit/build_kit.py --out outputs/installer --inputs C:/reviewed-signed-inputs --picotool native-kit/picotool-reader.exe
```

The builder bundles the SRAM diagnostic, native reader, notices and relinking materials, checks the archive contents and runs the extracted executable's offline self-test. The Windows application has no Authenticode signature.

We checked this source against the runtime modules of `BitNeryvo-RC5-Ersteinrichtung-Windows-x64.zip`, SHA256 `01c52585a36b9f468cf415a608bf014de9ab85a27b97fc2a062cadb77cbf0dc4`. The portable recipes reconstruct dependency materials differently, so their output ZIP is not byte-identical to that reference build. Build and mock-test results cover the host software; device acceptance remains a separate check.

## Validation of this code version

We verified 35 integration tests, 20 probe tests and three material-boundary tests offline. The transport retains the same exclusive USB handle and avoids GET_INFO between EXIT_XIP and the fixed flash operations; failures retain phase, flash address and available Win32 error information in the journal.

We verified this version’s signed partition-table and firmware transfer on a new module in a supervised recovery session. The full erase with this transport revision, the permanent security setup and a protected cold start through the standard installer still await hardware acceptance. The earlier USB interruption could not be tied to a specific command. The installer stops after an uncertain write. [Device test results](../../docs/INSTALLATION.md#factory-new-reference-module)

## Licenses and relinking

We license our original installer and diagnostic contributions under Apache-2.0; see `LICENSE` and `NOTICE`. Third-party terms remain separate:

- Picotool 2.3.1 and Pico SDK use BSD-3-Clause; libusb 1.0.29 uses LGPL-2.1-or-later. The generated `native-kit/relink/` supplies their source and relinking materials, plus the other native component notices. See its `README.md` for replacing libusb. The shared materials also contain the historical protected-writer source and objects; the installer uses the reader.
- cryptography 50.0.0 uses Apache-2.0 OR BSD-3-Clause; OpenSSL 4.0.1 uses Apache-2.0. cffi 2.1.1 uses MIT-0 and pycparser 3.12 uses BSD-3-Clause. `runtime-licenses/` supplies the cryptography/OpenSSL and Cargo dependency notices.
- PyInstaller uses GPLv2-or-later with its distribution exception. `helpers/windows/packaging/notices/` collects its terms and the Python, Tcl/Tk and other runtime notices from the pinned build environment.
- The reconstructed SDK archive omits its public demonstration key `tools/example_keys/private.pem`. Runtime source, libusb source and relink object archives remain unchanged; `native-overlay/MANIFEST.json` records the resulting hashes.

Modified native libraries can be relinked. The installer accepts their binaries only after review and an explicit update of the pinned hashes.

## Deutsch

Wir stellen hier die Quellen, Prüfroutinen und Build-Anleitungen für die Erstinstallation von RC5/E11 bereit. Die [deutsche Installationsanleitung](FIRST-INSTALL-DE-EN.md#deutsch) beschreibt die getrennten Bestätigungen für SRAM-Diagnose, optionale vollständige Flash-Löschung, B+C-Installation, OTP-Aktivierung und ersten E11-Kaltstart.

**Stand 4. Dezember 2026:** Die signierte C-Datei ist im RC5-Firmwaredownload verfügbar. Die benötigte `B-PARTITION.signed.uf2` ist bislang weder im RC4- noch im RC5-Release veröffentlicht und muss für den vollständigen Windows-Build separat mit dem oben angegebenen Hash vorliegen. SRAM-Build und Offline-Tests sind mit den öffentlichen Abhängigkeiten möglich.

Wir haben die Laufzeitquellen mit dem oben genannten Windows-Referenzpaket abgeglichen. Die portablen Buildrezepte erzeugen wegen der anders zusammengestellten Abhängigkeiten keine bytegleiche ZIP-Datei. Die Tests ersetzen keine Geräteabnahme.

### Prüfstand dieser Codeversion

Wir haben 35 Integrationstests, 20 Probe-Tests und drei Tests der Materialgrenzen offline geprüft. Der Transport behält denselben exklusiven USB-Handle und vermeidet GET_INFO zwischen EXIT_XIP und den festen Flash-Befehlen. Fehlerbelege enthalten Phase, Flash-Adresse und den verfügbaren Win32-Fehler. Für diese Version liegt noch keine Hardwareabnahme vor. Beim ursprünglichen Gerätefehler fehlte die genaue Fehlerphase; seine Ursache ist deshalb weiterhin unbestätigt. Nach einem unklaren Schreibvorgang bleibt der Ablauf gesperrt; ein automatischer Wiederholungs- oder Wiederherstellungsweg ist nicht vorgesehen.
