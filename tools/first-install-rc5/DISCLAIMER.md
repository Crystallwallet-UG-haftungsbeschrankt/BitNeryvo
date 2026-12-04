# Risks and limitations

This **1.2.3-RC5/E11 first-install package** targets physically confirmed, unprovisioned RP2350 reference modules with a live compatible flash profile. Its separately confirmed factory erase destroys all 16 MiB of flash data. No chip ID or public snapshot proves that a wallet is empty. A fault in the random-number generator or key derivation can compromise a wallet even when receiving addresses display correctly.

- Before signing, compare the recipient, amount and network fee on the device with the payment you intended. A compromised host can supply a different transaction.
- Before a firmware update, check the device profile and rollback target. The first boot can permanently prevent an older signed image from running. See [installation and recovery](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/main/docs/INSTALLATION.md).
- Verify wallet recovery with your backup and the correct BIP39 passphrase if you use one. Use dedicated test data for experiments. A firmware update cannot revoke an exposed Bitcoin key.

## Statutory rights and licences

Your mandatory statutory rights remain unaffected.

German law limits advance exclusions of liability, including under [section 276(3) BGB](https://www.gesetze-im-internet.de/bgb/__276.html), and regulates standard terms under [section 307](https://www.gesetze-im-internet.de/bgb/__307.html) and [section 309, point 7 BGB](https://www.gesetze-im-internet.de/bgb/__309.html). See [COMPLIANCE.md](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/main/docs/COMPLIANCE.md).
