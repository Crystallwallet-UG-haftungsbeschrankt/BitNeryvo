# BitNeryvo · Windows x64

[Downloads](#downloads) · [Sparrow Export](#sparrow-export) · [PSBT Signer](#psbt-signer) · [Firmware Update](INSTALLATION.md#rc5-update-on-an-already-provisioned-wallet)

<a name="deutsch"></a>

## Downloads

**Deutsch** · Für ein eingerichtetes Wallet mit RC5 nutze ich die beiden unveränderten Sparrow-Helfer aus dem RC4-Release. Für ein Firmware-Update auf RC5 brauche ich beide ZIPs aus der letzten Zeile. Für ein [neues Modul](INSTALLATION.md#ersteinrichtung-eines-neuen-moduls) haben wir noch keinen Erstinstaller freigegeben.

**English** · On a configured RC5 wallet I use the two unchanged Sparrow apps from the RC4 release. For a firmware update to RC5 I need both ZIPs in the last row. We have yet to release a first installer for a [new module](INSTALLATION.md#factory-new-reference-module).

| Windows x64 · ZIP | EXE | SHA-256 |
| --- | --- | --- |
| [Sparrow Export](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4/BitNeryvo-Sparrow-Export-Windows-x64.zip) | `BitNeryvo-Sparrow-Export.exe` | [RC4](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4/SHA256SUMS.txt) |
| [PSBT Signer](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4/BitNeryvo-PSBT-Signer-Windows-x64.zip) | `BitNeryvo-PSBT-Signer.exe` | [RC4](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4/SHA256SUMS.txt) |
| [Firmware Update](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc5/BitNeryvo-Firmware-Update-RC5-E11-Windows-x64.zip) + [Firmware RC5/E11](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc5/BitNeryvo-FW1.2.3-RC5-FlashCompat-E11-DEV-download.zip) | `BitNeryvo-Firmware-Update.exe` | [RC5](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc5/SHA256SUMS.txt) |

**Deutsch** · Vor dem Entpacken vergleiche ich die SHA-256-Prüfsumme jeder ZIP mit der Zeile für genau diesen Dateinamen. Bei einer Abweichung breche ich ab. Die EXE hat keine Authenticode-Signatur. Windows kann einen unbekannten Herausgeber anzeigen. Ich lasse die EXE, `_internal` und `licenses` zusammen und schließe den Helfer vor dem Wechsel zur nächsten App.

**English** · Before extracting each ZIP I compare its SHA-256 with the entry for that exact filename. I stop on a mismatch. The EXE has no Authenticode signature, so Windows may show an unknown publisher. The German button names in parentheses are the labels in the published Sparrow helpers. I keep the EXE, `_internal` and `licenses` together and close one helper before starting the next.

```powershell
Get-FileHash .\BitNeryvo-Sparrow-Export-Windows-x64.zip -Algorithm SHA256
```

<a name="export-and-signing"></a>

## Sparrow Export

![Ich vergleiche die vollständige Empfangsadresse am selben Index in Sparrow und auf dem Wallet. I compare the full receive address at the same index on both screens.](diagrams/export.svg)

**Deutsch**

1. Ich wähle **XPub-Empfang starten** am PC und gebe auf dem Wallet unter **Sparrow Export** die Übertragung per USB frei.
2. Ich wähle **Exportordner öffnen** und verwende nur den neu angelegten Ordner. Ich vergleiche `packet_sha256` in `manifest.json` mit der Paket-Prüfsumme am Gerät. Wenn der Ordner fehlt oder die Werte abweichen, breche ich ab. Für einen neuen Versuch verbinde ich das Wallet erneut.
3. Ich importiere `sparrow-descriptor.txt` über den **Deskriptor-Import** von Sparrow. Das xpub-Feld erwartet einen einzelnen Kontoschlüssel. Die Datei halte ich privat, weil sie Einblick in Adressen und Kontoverlauf gibt.
4. Unter **Adressen** vergleiche ich die komplette Empfangsadresse mit der in Sparrow am selben Index. Die erste Adresse hat Index **0**. Bei einer Abweichung verwende ich diese Adresse nicht.

**English**

1. I select **Start XPub reception** (*XPub-Empfang starten*) on the PC and approve USB transfer under **Sparrow Export** on the wallet.
2. I select **Open export folder** (*Exportordner öffnen*) and use only the new folder. I compare `packet_sha256` in `manifest.json` with the package hash on the wallet. If the folder is missing or the values differ, I stop. I reconnect the wallet before another attempt.
3. I use Sparrow’s **descriptor import** for `sparrow-descriptor.txt`. The xpub field expects a single account key. I keep the file private because it reveals the account’s addresses and transaction history.
4. Under **Addresses** on the wallet I compare the full receive address with Sparrow’s at the same index. The first receive address has index **0**. I use the address only if both screens agree.

## PSBT Signer

![Ich prüfe die Transaktion am Wallet und entscheide in Sparrow separat über das Senden. I review the transaction on the wallet and decide separately whether to broadcast in Sparrow.](diagrams/sign.svg)

**Deutsch**

1. In Sparrow speichere ich eine unsignierte **binäre PSBTv0** mit höchstens **16 KiB**. Als Ausgabeordner nutze ich ein lokales NTFS-Laufwerk.
2. Im Helfer wähle ich **PSBT-Datei auswählen** und **Signierung starten**. Auf dem Wallet öffne ich **Signieren**. Dort erscheint **TRANSAKTION LADEN**.
3. Ich prüfe jede Empfängeradresse vollständig, jeden Betrag und die Netzwerkgebühr am Wallet. Nur wenn alles stimmt, gebe ich die Signatur dort frei. Breche ich nach der Übertragung am PC ab, breche ich auch eine offene Freigabe am Gerät ab.
4. Nach erfolgreicher Signaturprüfung wähle ich **Ergebnisordner öffnen** und öffne die neue `SIGNED-VERIFIED.psbt` in Sparrow. Dort entscheide ich separat über das Senden.

**English**

1. I save an unsigned **binary PSBTv0** of up to **16 KiB** in Sparrow and choose a local NTFS output folder for the helper.
2. In the helper I choose **Select PSBT file** (*PSBT-Datei auswählen*) and **Start signing** (*Signierung starten*). On the wallet I open **Sign** and look for **LOAD TRANSACTION**.
3. I check every full recipient address, each amount and the network fee on the wallet before approving there. If I cancel on the PC after transfer, I also cancel any pending approval on the wallet.
4. Once the helper verifies the signatures, I choose **Open result folder** (*Ergebnisordner öffnen*) and open the new `SIGNED-VERIFIED.psbt` in Sparrow. I decide separately whether to broadcast there.

## Update a Windows app

**Deutsch** · Wenn ich die optionale Versionsprüfung einschalte, erhält GitHub beim App-Start die IP-Adresse und die Helferversion. Erforderliche Sicherheitsupdates sind gekennzeichnet. Bei einer Meldung führt **Offizielle GitHub-Veröffentlichung öffnen** zum passenden Release. Ich prüfe die ZIP, entpacke sie in einen neuen Ordner und schließe die bisherige App. Die Prüfung kann ich im selben Fenster abschalten.

**English** · If I enable the optional startup check, GitHub receives the IP address and app version. Update notices flag required security updates. **Open official GitHub release** takes me to the matching release. I verify the ZIP, extract it to a new folder and close the previous app. I can disable checks in the same window. [GitHub privacy statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement)

## Files on the PC

| Standardpfad oder Datei / Default path or file | Inhalt / Contents |
| --- | --- |
| `Downloads/BitNeryvo/Exporte` | Kontodaten / Account exports |
| `Downloads/BitNeryvo/Signaturen` | Signierte Transaktionen / Signed transactions |
| `settings.json` | Ausgabeordner / Output folder |
| `.bitneryvo-watch-status.json` | Empfangsstatus / Local reception status |

PIN und Wallet-Passphrase gebe ich nur am Gerät ein. / I enter my PIN and wallet passphrase only on the device. [Risiken / Risks](../DISCLAIMER.md) · [Kompatibilität / Compatibility](INSTALLATION.md)

## Run from source

Our [source implementation](../helpers/windows) combines export and signing in one window. We tested on Windows x64 with Python 3.14.10 and Tcl/Tk. From the repository root I run the following in PowerShell.

```powershell
cd helpers/windows
py -3.14 -m venv .venv
.\.venv\Scripts\python.exe -m pip install --no-cache-dir --require-hashes -r requirements-bootstrap.txt
.\.venv\Scripts\python.exe -m pip install --no-cache-dir --no-build-isolation --require-hashes -r requirements-runtime.txt
.\.venv\Scripts\python.exe -m app.main --self-test
.\.venv\Scripts\python.exe -m app.main
```

The self-test checks a known signature and rejects a modified one without connecting a device. On each interactive launch, including `--watch`, I read the risk notice before selecting **Weiter / Continue**.
