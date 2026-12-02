# Windows helper

We provide the [Windows helper as Python source](../helpers/windows). It receives a watch-only account for Sparrow and transfers a partially signed Bitcoin transaction (PSBT) to BitNeryvo for review.

## Run from source

Use 64-bit Windows with Python 3.14 and Tcl/Tk installed. We tested on Python 3.14.10. From the repository root, run these commands in PowerShell. The installation downloads the pinned build tool and two runtime packages.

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
