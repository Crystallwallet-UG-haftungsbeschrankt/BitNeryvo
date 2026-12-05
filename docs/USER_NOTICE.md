# Windows apps for BitNeryvo

The [RC5/E11 firmware updater](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc5/BitNeryvo-Firmware-Update-RC5-E11-Windows-x64.zip) includes German and English instructions. Download the matching [signed RC5 firmware](RELEASES.md), compare the checksums, extract both ZIPs separately and select the extracted file `C-PRODUCTION.signed.uf2`. The app checks the firmware and connected device before asking for transfer confirmation. Follow the [RC5 update and rollback guide](INSTALLATION.md#rc5-update-on-an-already-provisioned-wallet).

The Sparrow Export and PSBT Signer helpers are unchanged; download their portable ZIPs for 64-bit Windows from the [existing RC4 Windows apps release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4).

| App | Open after extracting the entire ZIP | What it does |
| --- | --- | --- |
| Firmware Update | `BitNeryvo-Firmware-Update.exe` | Installs the signed RC5/E11 image after you check the device and confirm the transfer. |
| Sparrow Export | `BitNeryvo-Sparrow-Export.exe` | Receives a watch-only account over USB after you approve the export on your wallet. |
| PSBT Signer | `BitNeryvo-PSBT-Signer.exe` | Sends an unsigned Bitcoin transaction to the wallet for review and checks the signatures it returns. |

Keep the EXE, `_internal` and `licenses` together. Double-click the EXE in File Explorer to open the graphical interface. You can also create a desktop shortcut to the EXE. Close one app before opening the other. We include the Python runtime, so you can run each app as a regular Windows user.

The ZIP files have SHA-256 checksums on the release page. In PowerShell, run `Get-FileHash .\BitNeryvo-Sparrow-Export-Windows-x64.zip` or `Get-FileHash .\BitNeryvo-PSBT-Signer-Windows-x64.zip` and compare the result for that filename. The executables in this preview have no Authenticode publisher signature. Windows may show an unknown-publisher warning.

## Update a Windows app

Online version checks are optional. Once enabled, the app checks our public version list at startup and marks required security updates. GitHub receives the connection IP address and the helper version in the request header. You can turn the checks off in the same window. [GitHub privacy statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement)

When an update appears, select **Open official GitHub release**. Under **Assets**, download the ZIP with your app’s name. Compare its SHA-256 with `SHA256SUMS.txt`, extract it into a new folder, close the previous app and open the new EXE. The three ZIPs are distributed through [our official GitHub releases](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases).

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

**Check a receiving address.** On a configured wallet, open **Addresses**. In Sparrow, select the receiving address at the same index (index 0 for the first one). Compare the entire address on both screens. The QR code on the wallet encodes the address printed beside it. If the addresses differ, stop before sharing the address or sending funds. For a new module, see [first installation](INSTALLATION.md#factory-new-reference-module).

**Sign a transaction.** Save an unsigned binary PSBTv0 from Sparrow. In **PSBT signieren**, select the file and choose **Signierung starten**. Open **Signieren** on the wallet. Verify the destination address, recipient amount and network fee before approving on its touchscreen. The helper checks the returned signatures and saves `SIGNED-VERIFIED.psbt` for opening in Sparrow. If you cancel on the PC after transfer, also cancel any pending approval on the wallet. Use a local output folder on an NTFS volume for signing.

## Deutsch

**Firmware-Update RC5/E11.** Lade das passende Firmware-ZIP und den RC5-Updater aus dem [RC5-Release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5). Prüfe die Prüfsummen, entpacke beide Archive und wähle im entpackten Firmwareordner die Datei **`C-PRODUCTION.signed.uf2`**. Der Kaltstart ist separat und kann E11 dauerhaft setzen. [Updateanleitung](INSTALLATION.md#rc5-update-on-an-already-provisioned-wallet). Sparrow Export und PSBT Signer bleiben die unveränderten Helfer aus dem RC4-Release.

Entpacke das vollständige ZIP für Windows x64, vergleiche seine SHA-256-Prüfsumme mit der Angabe im Release und öffne die EXE im entpackten Ordner. Lass den Ordner `_internal` neben der EXE. Die Windows-Apps zeigen beim Start einen Risikohinweis. Windows kann beim Öffnen dieser Ausgabe einen unbekannten Herausgeber anzeigen.

**Neue Helferversion herunterladen.** Aktiviere die Online-Prüfung im Helfer, wenn du beim Start Versions- und Sicherheitsmeldungen sehen möchtest. Wähle bei einer Meldung „Offizielle GitHub-Veröffentlichung öffnen“. Unter „Assets“ findest du die ZIP mit dem Namen deines Helfers. Vergleiche die Prüfsumme, entpacke die ZIP in einen neuen Ordner, schließe die bisherige App und öffne die neue EXE. Bei der Abfrage erhält GitHub die IP-Adresse und die Helferversion. Du kannst die Prüfung im selben Fenster abschalten. [Offizielle Downloads](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases)

**Sparrow Export.** Öffne am PC „XPub-Empfang starten“ und am Gerät „Sparrow Export“. Gib den Export am Wallet frei. Importiere die Datei `sparrow-descriptor.txt` in Sparrow. Wer diese Datei erhält, kann die Adressen und die Transaktionshistorie des Kontos einsehen.

**Empfangsadresse prüfen.** Öffne am eingerichteten Wallet **Adressen**. Wähle in Sparrow die Empfangsadresse mit demselben Index (bei der ersten Adresse 0). Vergleiche die vollständige Adresse auf beiden Bildschirmen. Der QR-Code am Wallet enthält die daneben angezeigte Adresse. Bei einer Abweichung verwende die Adresse weder zum Teilen noch zum Überweisen. Für ein neues Modul gilt die [Anleitung zur Ersteinrichtung](INSTALLATION.md#ersteinrichtung-eines-neuen-moduls).

**PSBT Signer.** Wähle eine unsignierte PSBTv0-Datei aus Sparrow aus. Prüfe am Wallet die vollständige Empfängeradresse, den Betrag und die Netzwerkgebühr, bevor du die Transaktion bestätigst. Öffne anschließend die geprüfte `SIGNED-VERIFIED.psbt` in Sparrow. Wenn du am PC abbrichst, brich auch eine noch offene Freigabe am Wallet ab. PIN und Wallet-Passphrasen gibst du direkt am Gerät ein.

## Files on the PC

| Location | Contents |
| --- | --- |
| `Downloads/BitNeryvo/Exporte` | Public wallet exports, under the default output folder |
| `Downloads/BitNeryvo/Signaturen` | Signed transaction files, under the default output folder |
| `settings.json` | Selected output folder |
| `.bitneryvo-watch-status.json` | Local reception status |

Enter your PIN and wallet passphrases on the device. See [device risks](../DISCLAIMER.md) and [firmware compatibility](INSTALLATION.md).
