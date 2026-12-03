# Windows apps for Sparrow

We provide two portable apps for 64-bit Windows. Download the ZIP for the task you want from the [Windows apps release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v0.1.0-rc2-windows-helpers).

| App | Open after extracting the entire ZIP | What it does |
| --- | --- | --- |
| Sparrow Export | `BitNeryvo-Sparrow-Export.exe` | Receives a watch-only account over USB after you approve the export on your wallet. |
| PSBT Signer | `BitNeryvo-PSBT-Signer.exe` | Sends an unsigned Bitcoin transaction to the wallet for review and checks the signatures it returns. |

Keep the EXE, `_internal` and `licenses` together. Double-click the EXE in File Explorer to open the graphical interface. You can also create a desktop shortcut to the EXE. Close one app before opening the other. We include the Python runtime, so you can run either app as a regular Windows user.

The ZIP files have SHA-256 checksums on the release page. In PowerShell, run `Get-FileHash .\BitNeryvo-Sparrow-Export-Windows-x64.zip` or `Get-FileHash .\BitNeryvo-PSBT-Signer-Windows-x64.zip` and compare the result for that filename. The executables in this preview have no Authenticode publisher signature. Windows may show an unknown-publisher warning.

## Run from source

Our [source implementation](../helpers/windows) also provides both workflows in one window. Use 64-bit Windows with Python 3.14 and Tcl/Tk installed. We tested on Python 3.14.10. From the repository root, run these commands in PowerShell. The installation downloads the pinned build tool and two runtime packages.

```powershell
cd helpers/windows
py -3.14 -m venv .venv
.\.venv\Scripts\python.exe -m pip install --no-cache-dir --require-hashes -r requirements-bootstrap.txt
.\.venv\Scripts\python.exe -m pip install --no-cache-dir --no-build-isolation --require-hashes -r requirements-runtime.txt
.\.venv\Scripts\python.exe -m app.main --self-test
.\.venv\Scripts\python.exe -m app.main
```

The self-test checks a known signature and rejects a modified one. It runs without a connected device. On each interactive launch, read the German or English risk notice, tick the box and choose **Weiter / Continue**. You can close the window to exit. The same confirmation applies when starting with `--watch`.

## Export and signing

**Receive a Sparrow account.** Choose an output folder and select **XPub-Empfang starten**. On the wallet, open **Sparrow Export** and grant local approval. Import the resulting `sparrow-descriptor.txt` into Sparrow. Anyone with this file can follow the account's addresses and transaction history.

**Sign a transaction.** Save an unsigned binary PSBTv0 from Sparrow. In **PSBT signieren**, select the file and choose **Signierung starten**. Open **Signieren** on the wallet. Verify the destination address, recipient amount and network fee before approving on its touchscreen. The helper checks the returned signatures and saves `SIGNED-VERIFIED.psbt` for opening in Sparrow. If you cancel on the PC after transfer, also cancel any pending approval on the wallet. Use a local output folder on an NTFS volume for signing.

## Files on the PC

| Location | Contents |
| --- | --- |
| `Downloads/BitNeryvo/Exporte` | Public wallet exports, under the default output folder |
| `Downloads/BitNeryvo/Signaturen` | Signed transaction files, under the default output folder |
| `settings.json` | Selected output folder |
| `.bitneryvo-watch-status.json` | Local reception status |

Enter your PIN and wallet passphrases on the device. See [device risks](../DISCLAIMER.md) and [firmware compatibility](INSTALLATION.md).
