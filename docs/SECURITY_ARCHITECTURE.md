# Security architecture

Our **1.2.3-RC4 DIY** profile reads the board's public identifier from the RP2350 ROM. Chip identification and vault encryption serve different purposes. We use a storage passphrase and a random salt for the vault key. The public identifier is outside this key derivation.

## Wallet and key handling

The ARM Secure domain handles wallet state and signing. Separate Nonsecure USB code communicates through limited interfaces (`src/ns_usb/secure_usb.c`, `tz_usb.c`, `ns_usb_abi.h`). The Secure and Nonsecure domains share the RP2350.

`wallet_entropy_rp2350.c` reads the RP2350 TRNG and checks configuration, timing limits, and error states. `wallet_entropy.c` rejects constant or repeated blocks and conditions accepted data to 32 bytes with SHA-256. We have not established 256 bits of source entropy under SP 800-90B.

BIP39/BIP32 derivation and secp256k1 signing are implemented in `wallet_bip39.c`, `wallet_hd.c`, and `wallet_signing.c`, with included cryptographic modules. The production profile enables custom SHA2, HMAC, PBKDF2, and DRBG implementations; other Trezor components are also included.

The persistent vault uses PBKDF2-HMAC-SHA256 with 100,000 iterations and ChaCha20/Poly1305. The vault passphrase is separate from the interface PIN and optional BIP39 passphrase. The vault accepts a passphrase of 20–128 characters for storage encryption. The V2 format can store the BIP39 passphrase in the authenticated encrypted record when explicitly selected.

The vault uses two flash slots with commit and readback steps to limit incomplete writes; corrupted states are not silently replaced with an old wallet. Temporary keys and buffers are overwritten at designated points.

## Boot, updates, and transaction review

The DIY production profile requires Secure Boot, locked debug access and the Legacy PT0 layout before using the persistent wallet. Our original reference profile also checks a fixed chip allowlist. The DIY profile accepts a valid identifier on each compatible board. Provisioning and physical [test evidence](TESTING.md) are specific to each board and release.

On first boot the RP2350 can permanently raise the rollback floor. See our [device test results](TESTING.md) and [recovery limits](INSTALLATION.md).

The Windows helper receives public account data and transfers PSBTs over USB. Local device confirmation is required to approve a transaction. The review and signing path is implemented in `wallet_psbt_review.c`, `wallet_sign_transport.c`, and `wallet_signing.c`. Check the recipient, amount, and fees on the device display. The supported signing path is a limited BIP84/Mainnet development path; arbitrary PSBTs, scripts, and networks are not claimed as supported. Receive QR and displayed address text use the same public address.

## Threat boundaries

| Threat | Current measure | Remaining limit |
| --- | --- | --- |
| Compromised host | Local device review, USB boundary, and helper signature checks | The host can withhold data or expose privacy-sensitive account and transaction information; users must verify the device display |
| Malformed PSBT or USB data | Bounded parsers, state machines, and rejection of unsupported cases | Coverage is limited to the supported BIP84/Mainnet signing path |
| Modified firmware | Signature checks, configured Secure Boot, and rollback policy | Requires trusted provisioning and protected signing keys |
| Physical access | Locked debug interface and encrypted wallet record | See [physical access](#physical-access) for the limits of these controls |
| Entropy or key-handling failure | Health checks, conditioning, error rejection, and software tests | Tests do not replace physical source qualification or external cryptographic review |
| Supply chain and backups | Version/hash binding and separate backup practices | SDK, compiler, module, host, and backup retention remain relevant |

[Firmware test results](TESTING.md) · [Report a vulnerability](../SECURITY.md)

## Physical access

The reference module stores the encrypted wallet record on a separate flash chip. Someone with physical access to the board can copy that record. Its contents are protected by ChaCha20-Poly1305. The storage passphrase and a public salt determine the encryption key. Someone who has a copy can test candidate passphrases offline, beyond the reach of the wallet’s PIN lockout. Use a long, randomly generated storage passphrase. [Vault implementation](../firmware/source/src/wallet_vault.c)

While the wallet unlocks or signs, it processes secrets inside the RP2350. Measurements of power consumption or electromagnetic emissions can target that computation. A voltage or clock glitch can disturb its execution. We have not established how resistant the assembled wallet is to these attacks or how much effort recovering a key would take.

## Physischer Zugriff

Unser Referenzmodul speichert den verschlüsselten Wallet-Datensatz in einem separaten Flash-Chip. Wer physischen Zugriff auf die Platine hat, kann diesen Datensatz kopieren. ChaCha20-Poly1305 schützt seinen Inhalt. Der Schlüssel wird aus dem Speicherpasswort und einem öffentlichen Zufallswert (Salt) abgeleitet. An einer Kopie lassen sich mögliche Passwörter offline prüfen. Die PIN-Sperre am Gerät greift dabei nicht. Verwende ein langes, zufällig erzeugtes Speicherpasswort. [Implementierung der Wallet-Verschlüsselung](../firmware/source/src/wallet_vault.c)

Beim Entsperren und Signieren verarbeitet der RP2350 Geheimnisse. In diesen Phasen können Seitenkanalangriffe beim Stromverbrauch oder bei elektromagnetischen Abstrahlungen ansetzen. Kurze Störungen der Versorgungsspannung oder des Takts (Glitches) können den Programmablauf beeinflussen. Wie widerstandsfähig das zusammengebaute Wallet dagegen ist und wie aufwendig die Gewinnung eines Schlüssels wäre, haben wir nicht nachgewiesen.
