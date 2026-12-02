# Windows helper

We use our Windows helper to export a watch-only wallet for Sparrow and transfer partially signed Bitcoin transactions (PSBTs) over USB. A public download is currently unavailable.

## Export and signing

Choose the output folder before exporting. A watch-only export lets Sparrow follow the account’s addresses and transaction history. For signing, review the recipient, amount and network fee on BitNeryvo. Approve on the touchscreen. The helper saves the signed transaction for use in Sparrow. It does not broadcast it.

## Files on the PC

| Location | Contents |
| --- | --- |
| `Downloads/BitNeryvo/Exporte` | Public wallet exports, under the default output folder |
| `Downloads/BitNeryvo/Signaturen` | Signed transaction files, under the default output folder |
| `settings.json` | Selected output folder |
| `.bitneryvo-watch-status.json` | Local reception status |

Enter your PIN and wallet passphrases on the device. See [device risks](../DISCLAIMER.md) and [firmware compatibility](INSTALLATION.md).
