# Security architecture

Our **1.2.3-RC5 DIY** profile reads the board's public identifier from the RP2350 ROM. Chip identification and vault encryption serve different purposes. We use a storage passphrase and a random salt for the vault key. The public identifier is outside this key derivation.

Our [threat model](THREAT_MODEL.md) covers a compromised computer, a copied vault, modified updates and physical access to a running device.

## Wallet and key handling

The ARM Secure domain handles wallet state and signing. The Nonsecure USB service shares the RP2350 with it. Their interface restricts request and response sizes. [Mailbox layout](../firmware/source/src/ns_usb/ns_usb_abi.h) · [Secure-side USB handling](../firmware/source/src/ns_usb/secure_usb.c)

```mermaid
flowchart LR
    PC["Sparrow and Windows helper"] <-->|USB| NS
    subgraph RP["Waveshare module · RP2350"]
        NS["Nonsecure USB service"] <-->|Bounded messages| S["Secure wallet and signing"]
        T["Hardware TRNG"] -->|Entropy input| S
    end
    S <-->|Review and local approval| UI["Touchscreen"]
    S <-->|Encrypted vault record| F["External flash"]
    S -->|Public account export| SD["microSD"]
```

`wallet_entropy_rp2350.c` reads the RP2350 TRNG and checks configuration, timing limits, and error states. `wallet_entropy.c` rejects constant or repeated blocks and conditions accepted data to 32 bytes with SHA-256. We have not established 256 bits of source entropy under SP 800-90B.

BIP39/BIP32 derivation and secp256k1 signing are implemented in `wallet_bip39.c`, `wallet_hd.c`, and `wallet_signing.c`, with included cryptographic modules. The production profile enables custom SHA2, HMAC, PBKDF2, and DRBG implementations; other Trezor components are also included.

The persistent vault uses PBKDF2-HMAC-SHA256 with 100,000 iterations and ChaCha20/Poly1305. The vault passphrase is separate from the interface PIN and optional BIP39 passphrase. The vault accepts a passphrase of 20–128 characters for storage encryption. The V2 format can store the BIP39 passphrase in the authenticated encrypted record when explicitly selected.

The vault uses two flash slots with commit and readback steps to limit incomplete writes; corrupted states are not silently replaced with an old wallet. Temporary keys and buffers are overwritten at designated points.

## Boot, updates, and transaction review

The DIY production profile requires Secure Boot, locked debug access and the Legacy PT0 layout before using the persistent wallet. Our original reference profile also checks a fixed chip allowlist. The DIY profile accepts a valid identifier on each compatible board. Provisioning and physical [test evidence](TESTING.md) are specific to each board and release.

On first boot the RP2350 can permanently raise the rollback floor. RC5 targets E11; the recorded reference-wallet reading was E10 before startup, and the post-startup floor remains unmeasured. Full factory-new provisioning and protected cold-boot acceptance remain pending. See our [device test results](TESTING.md) and [recovery limits](INSTALLATION.md).

The Windows helper receives public account data and transfers PSBTs over USB. Local device confirmation is required to approve a transaction. The review and signing path is implemented in `wallet_psbt_review.c`, `wallet_sign_transport.c`, and `wallet_signing.c`. Check the recipient, amount, and fees on the device display. The supported signing path is a limited BIP84/Mainnet development path; arbitrary PSBTs, scripts, and networks are not claimed as supported. Receive QR and displayed address text use the same public address.

## Threat boundaries

The [RC5 threat model](THREAT_MODEL.md) maps each boundary to its source implementation and remaining risks. Our [test record](TESTING.md) identifies which protections have device measurements.

## Physical access

The reference module stores the encrypted wallet record on a separate flash chip. Someone with physical access to the board can copy that record. Its contents are protected by ChaCha20-Poly1305. The storage passphrase and a public salt determine the encryption key. Someone who has a copy can test candidate passphrases offline, beyond the reach of the wallet’s PIN lockout. Use a long, randomly generated storage passphrase. [Vault implementation](../firmware/source/src/wallet_vault.c)

While the wallet unlocks or signs, it processes secrets inside the RP2350. Measurements of power consumption or electromagnetic emissions can target that computation. A voltage or clock glitch can disturb its execution. We have not established how resistant the assembled wallet is to these attacks or how much effort recovering a key would take.

## Physischer Zugriff

Unser Referenzmodul speichert den verschlüsselten Wallet-Datensatz in einem separaten Flash-Chip. Wer physischen Zugriff auf die Platine hat, kann diesen Datensatz kopieren. ChaCha20-Poly1305 schützt seinen Inhalt. Der Schlüssel wird aus dem Speicherpasswort und einem öffentlichen Zufallswert (Salt) abgeleitet. An einer Kopie lassen sich mögliche Passwörter offline prüfen. Die PIN-Sperre am Gerät greift dabei nicht. Verwende ein langes, zufällig erzeugtes Speicherpasswort. [Implementierung der Wallet-Verschlüsselung](../firmware/source/src/wallet_vault.c)

Beim Entsperren und Signieren verarbeitet der RP2350 Geheimnisse. In diesen Phasen können Seitenkanalangriffe beim Stromverbrauch oder bei elektromagnetischen Abstrahlungen ansetzen. Kurze Störungen der Versorgungsspannung oder des Takts (Glitches) können den Programmablauf beeinflussen. Wie widerstandsfähig das zusammengebaute Wallet dagegen ist und wie aufwendig die Gewinnung eines Schlüssels wäre, haben wir nicht nachgewiesen.
