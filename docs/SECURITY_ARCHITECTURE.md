# Security architecture

We use the following architecture in **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`) on our provisioned wallet.

## Wallet and key handling

The ARM Secure domain handles wallet state and signing. Separate Nonsecure USB code communicates through limited interfaces (`src/ns_usb/secure_usb.c`, `tz_usb.c`, `ns_usb_abi.h`). This depends on the configured hardware profile and intact Secure firmware. TrustZone is not a separate secure element and does not establish resistance to physical attacks.

`wallet_entropy_rp2350.c` reads the RP2350 TRNG and checks configuration, timing limits, and error states. `wallet_entropy.c` rejects constant or repeated blocks and conditions accepted data to 32 bytes with SHA-256. A 256-bit output length is not evidence of 256 bits of physical entropy. We have not demonstrated full physical-source qualification, including to SP 800-90B. Entropy errors must not be bypassed with an uncontrolled replacement generator.

BIP39/BIP32 derivation and secp256k1 signing are implemented in `wallet_bip39.c`, `wallet_hd.c`, and `wallet_signing.c`, with included cryptographic modules. The production profile enables custom SHA2, HMAC, PBKDF2, and DRBG implementations; other Trezor components are also included. Third-party review does not automatically cover our integration.

The persistent vault uses PBKDF2-HMAC-SHA256 with 100,000 iterations and ChaCha20/Poly1305. The vault passphrase is separate from the interface PIN and optional BIP39 passphrase. The vault passphrase accepts 20–128 characters; length alone does not ensure strength, and a PIN alone is not claimed to protect data at rest. The V2 format can store the BIP39 passphrase in the authenticated encrypted record when explicitly selected. Consider this when protecting backups and recovery information.

The vault uses two flash slots with commit and readback steps to limit incomplete writes; corrupted states are not silently replaced with an old wallet. Temporary keys and buffers are overwritten at designated points. Software deletion does not prove that every external backup is erased or that data resists physical memory analysis.

## Boot, updates, and transaction review

RC3 uses the `PRODUCTION`, Legacy PT0 profile with persistent vault, USB PSBT signing, and rollback target E9. The R5-A/B profile is disabled. Boot and debug checks are implemented in `boot_policy*.c` and `glitch_guard*.c`. The signed reference device is already provisioned; these settings are not automatically established on a factory-new DIY board.

On first boot the RP2350 can permanently raise the rollback floor. See our [device test results](TESTING.md) and [recovery limits](INSTALLATION.md).

The Windows helper receives public account data and transfers PSBTs over USB. Local device confirmation is required to approve a transaction. The review and signing path is implemented in `wallet_psbt_review.c`, `wallet_sign_transport.c`, and `wallet_signing.c`. Check the recipient, amount, and fees on the device display. The supported signing path is a limited BIP84/Mainnet development path; arbitrary PSBTs, scripts, and networks are not claimed as supported. Receive QR and displayed address text use the same public address.

## Threat boundaries

| Threat | Current measure | Remaining limit |
| --- | --- | --- |
| Compromised host | Local device review, USB boundary, and helper signature checks | The host can withhold data or expose privacy-sensitive account and transaction information; users must verify the device display |
| Malformed PSBT or USB data | Bounded parsers, state machines, and rejection of unsupported cases | Implementation defects may remain |
| Modified firmware | Signature checks, configured Secure Boot, and rollback policy | Requires trusted provisioning and protected signing keys |
| Physical access | Debug-lock policy, software guards, encrypted vault | No confirmed resistance to invasive attacks, side channels, or fault injection |
| Entropy or key-handling failure | Health checks, conditioning, error rejection, and software tests | Tests do not replace physical source qualification or external cryptographic review |
| Supply chain and backups | Version/hash binding and separate backup practices | SDK, compiler, module, host, and backup retention remain relevant |

Report vulnerabilities through [SECURITY.md](../SECURITY.md). Do not include seeds, private keys, PINs, passphrases, or personal backups.
