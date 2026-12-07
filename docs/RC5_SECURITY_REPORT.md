# BitNeryvo 1.2.3-RC5 security test report

[Deutsch](RC5_SECURITY_REPORT.de.md)

On 7 December 2026 we tested our signed reference wallet and exercised the RC5 security checks on a Windows PC. The wallet rejected a test transaction from a different account. With two transactions built for the active account, it displayed the expected recipient, amount and network fee. We cancelled both on the touchscreen. The PC observed no USB connection offering a signed result in either run.

**Firmware tested** · `FW1.2.3-RC5-FlashCompat-E11` · Signed UF2 SHA-256 `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04`. E11 is the firmware's target rollback level. We used the previously installed image for this session. [Signed release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) · [Installation evidence](TESTING.md#123-rc5-signed-reference-wallet)

## Tests on the signed wallet

| Test | What we did | What we observed |
| --- | --- | --- |
| USB export before approval | We unlocked the wallet, opened Sparrow Export over USB and left the local approval button untouched. The PC queried the export status. | The wallet returned `UNARMED`. This was a status query. We tested the actual request for account data without approval separately on the PC. |
| Transaction from a different account | We sent an unsigned PSBT (Partially Signed Bitcoin Transaction) from an earlier test. Its input and its output marked as our own receiving address belonged to another account. | USB acknowledged the upload. The display showed **“SIGNIEREN: FEHLER / VORGANG ABGEBROCHEN”** before we could review the transaction. We then used the same RC5 parser on the PC. The identical file returned `BWT_PSBT_ORIGIN` with the current public account and `BWT_PSBT_OK` with the matching earlier account. The specific code comes from the PC test. |
| Transaction review and local cancellation | We locally approved a fresh public account export and built the two unsigned test transactions below. For each we checked the receiving address, amount and fee on the display, then tapped **Cancel**. | Both reviews showed the expected values and returned to the main menu. From the end of the upload through the return to the menu, the PC passively watched for a USB result connection. None appeared in either run. The PC received no signature. |

Both transactions used a fabricated input worth 100,000 sat and the same receiving address from our active wallet. We checked the following amounts with the RC5 parser. On the device we compared the receiving address, recipient amount and network fee. Neither transaction was broadcast.

| Test transaction | Recipient | Change | Network fee |
| --- | ---: | ---: | ---: |
| A | 40,000 sat | 59,000 sat | 1,000 sat |
| B | 40,000 sat | 58,000 sat | 2,000 sat |

## Tests on the PC

| Component and test input | How the check responded |
| --- | --- |
| **Encrypted wallet storage.** We made 86 individual changes to the header, ciphertext or authentication tag of a synthetic encrypted record. We also tried an incorrect storage passphrase on the intact record. | Every changed record produced `BW_VAULT_AUTH` or `BW_VAULT_CORRUPT`. No decrypted payload was available, and we checked that the working key buffer was zeroed. The incorrect passphrase returned `BW_VAULT_AUTH`. The payload and working-key buffers were zeroed and the simulated flash slots remained byte-for-byte identical. [Vault implementation](../firmware/source/src/wallet_vault.c) |
| **USB account export.** We requested account data before approval, read it once after approval, then tried again. | Before approval the response was `NOT_AUTHORIZED` with zero payload bytes. The first approved read returned exactly the expected public test packet and consumed the approval. Reusing the request ID returned `REPLAY`. A fresh request without renewed approval returned `NOT_AUTHORIZED`. Both error responses had empty payloads. [Protocol tests](../firmware/source/tests/test_wallet_protocol.c) |
| **Signing approval.** We called the signing API without approval and again after clearing the signing session. We also ran valid synthetic transactions as controls. | Both refusals returned zero output length and a zeroed output buffer. The development-mode host run passed 405 assertions. For the three positive controls we independently verified six signatures. The production-only gate for starting a private-key operation was outside this host run. [Signing implementation](../firmware/source/src/wallet_signing.c) |
| **Windows helpers.** We changed a test transaction signature. We separately tested the firmware updater with an altered UF2 image, the wrong trusted verification key, an additional unsigned page and a simulated readback mismatch. | The signing helper rejected the changed signature. The updater rejected the altered, untrusted or extended images. A readback mismatch produced a failure instead of an installation confirmation. All 11 updater backend tests passed with a simulated device. [Signature verifier](../helpers/windows/app/transport/bitneryvo_sign.py) · [Updater tests](../helpers/windows/update_helper/tests/test_backend_core.py) |

The storage tests also simulated 27 interrupted updates to a wallet record. We interrupted nine I/O steps at three write lengths. Each update returned `BW_VAULT_IO` and cleared the working-key and payload buffers. In a separate check, six known plaintext markers were absent from the 768-byte synthetic record, which decrypted to the expected contents with an independent implementation. This check covered that record only.

The public USB protocol suite passed 20,870 assertions with synthetic inputs. The vault and signing counts above are from local host tests. [Portable test runner](../firmware/source/tests/run_tests.py)

## What remains unverified

These are our own tests. The device observations cover one configured reference wallet. The storage and signing-buffer observations apply to the instrumented PC runs. We have no measurement from these tests of physical key extraction, side-channel or fault-injection resistance, or 256 bits of physical min-entropy. Whole-device independent review remains open. The public source and signed firmware have separate build evidence. [Threat model](THREAT_MODEL.md) · [Build comparison](BUILD.md) · [Independent review](../SECURITY.md#independent-review)
