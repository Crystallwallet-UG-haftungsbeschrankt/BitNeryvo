# Portable Windows desktop applications

This recipe builds two independent Windows x64 ZIP files. Users extract one ZIP
completely and start its EXE; installation, Python and administrator rights are
not required. Building does not install, publish or access a connected device.

## Rebuild

Use Windows x64 and Python 3.14.10 (64 bit). From `helpers/windows`, create an
empty virtual environment, then install the pinned packages:

```powershell
py -3.14 -m venv .venv
.venv\Scripts\python.exe -m pip install --require-hashes -r requirements-bootstrap.txt
.venv\Scripts\python.exe -m pip install --no-cache-dir --no-build-isolation --require-hashes -r requirements-runtime.txt -r packaging\requirements-build.txt
.venv\Scripts\python.exe packaging\build_desktop.py --out out
```

For an offline rebuild, download and verify the same dependency distributions
ahead of time and add `--no-index --find-links <wheelhouse>` to both `pip install`
commands. The build script has no machine-specific path. It checks all installed
versions before building and accepts only a new or empty output directory.

Output files are `out/BitNeryvo-Sparrow-Export-Windows-x64.zip` and
`out/BitNeryvo-PSBT-Signer-Windows-x64.zip`. Each ZIP has its own EXE and
`_internal` runtime under one top-level folder. Build logs, SHA256 hashes and
local frozen self-test results are written to `out`. The self-tests run without
device access. They do not replace user-flow or hardware checks.
Before each self-test, the builder checks the extracted EXE for AMD64 PE32+ and
Windows GUI subsystem 2. It also rejects additional executable or terminal
launcher files in the ZIP.

PyInstaller receives an isolated staging copy of only `helpers/windows/app`
Python sources and one launcher in this directory. The package also includes
the required licence notices and the public project's `LICENSE` and `NOTICE`.
Windows 10/11 supplies the API set and Universal CRT system DLLs; the builder
removes PyInstaller's host copies of `api-ms-win-*`, `ext-ms-win-*` and
`ucrtbase.dll` before packaging and verifies the extracted apps afterward.
See Microsoft's [UCRT deployment](https://learn.microsoft.com/en-us/cpp/windows/universal-crt-deployment)
and [Windows API sets](https://learn.microsoft.com/en-us/windows/win32/apiindex/windows-apisets)
documentation for that target-platform decision.
The embit verifier uses its Python secp256k1 backend; the native ctypes
backend is excluded and the frozen self-test checks this choice.
The default PyInstaller icon is used. These local builds are unsigned; there is no
public code-signing setup or certificate in this repository. Signing an EXE
would require a separate release process and a trusted certificate.
