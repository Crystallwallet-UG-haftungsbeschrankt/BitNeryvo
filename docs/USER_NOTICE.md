# Windows helper and user data

We use a local Windows helper for Sparrow exports and USB signing. A public download is unavailable.

## Before using a device

BitNeryvo is a DIY project in development. Software tests and confirmed individual device functions do not amount to independent security review of the complete system. Defects in firmware, hardware, random-number generation, key handling, helper software, or operation can put Bitcoin at risk or cause loss. Building or modifying the system can change its security behavior.

The current firmware reference is **1.2.3-RC3**, profile `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`. It is not a universal first-time installer for factory-new boards. Use only a device and firmware profile that match, and verify downloads through the official project release information. Provisioning and startup can have irreversible OTP/rollback effects. Read [installation](INSTALLATION.md) before considering any update.

Keep wallet recovery information safe, separate, and complete. Verify your recovery process before entrusting funds. Never enter seeds, private keys, PINs, passphrases, or personal backups into a helper or support report. Public test mnemonics must never protect real funds. Testnet or Regtest may be suitable for testing, but not every current firmware function supports those networks.

## Transactions and local files

The helper receives public account data and transfers PSBT files for local signing. Check recipient, amount, and fees on the device before approving a transaction. The helper does not itself broadcast transactions. Account exports and PSBTs can reveal sensitive information about your funds and activity; do not share them without review.

Our helper writes files to the selected folder, by default under `Downloads/BitNeryvo`, in `Exporte` and `Signaturen`. The helper uses `.bitneryvo-watch-status.json` for local reception status and `settings.json` for the selected output folder. The helper handles these files locally.

For current security information, use [SECURITY.md](../SECURITY.md). Further project and testing limits are in [DISCLAIMER.md](../DISCLAIMER.md) and [TESTING.md](TESTING.md).
