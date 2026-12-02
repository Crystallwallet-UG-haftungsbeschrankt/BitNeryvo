# Security Architecture

As of 2 December 2026. This describes the local candidate `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`; it is not a general security approval. The source code and firmware are not yet provided as a public release with this documentation. See [Testing status](TESTING.md), [Installation](INSTALLATION.md), and [Risks](../DISCLAIMER.md).

## Trust Boundaries and Secrets

The ARM Secure domain handles wallet state and signatures. Separate Nonsecure USB code communicates with it through limited interfaces (`src/ns_usb/secure_usb.c`, `tz_usb.c`, `ns_usb_abi.h`). This separation depends on the appropriate hardware configuration and intact Secure firmware. TrustZone is not a separate secure element and does not replace physical attack testing.

`wallet_entropy_rp2350.c` reads the RP2350 TRNG and checks configuration, timing limits, and error states. `wallet_entropy.c` rejects constant and repeated blocks and conditions accepted data with SHA-256 to 32 bytes. **A 256-bit output is not proof of 256 bits of physical entropy.** Full qualification of the physical source, for example to SP 800-90B, has not been demonstrated. Errors must not be bypassed with an uncontrolled replacement generator.

BIP39/BIP32 and secp256k1-based derivation and signing are present (`wallet_bip39.c`, `wallet_hd.c`, `wallet_signing.c`, and included cryptographic modules). The specific production profile enables custom SHA2, HMAC, PBKDF2, and DRBG implementations; other Trezor components remain included. Vendor or library reviews do not automatically cover their integration.

The persistent vault uses PBKDF2-HMAC-SHA256 with 100,000 iterations and ChaCha20/Poly1305. The vault passphrase is distinct from the user-interface PIN and the optional BIP39 passphrase. `wallet_vault.h` requires a vault passphrase of 20 to 128 characters; length alone does not establish strength. A PIN alone is not claimed to protect data at rest. The V2 format can, when explicitly selected, also store the BIP39 passphrase in the authenticated encrypted record. This must be considered when assessing backups and loss.

Two flash slots with commit/readback steps limit incomplete writes; corrupted states are not silently replaced with an old wallet. Temporary keys and buffers are overwritten at designated points. Deletion in the program proves neither removal of every external backup nor resistance to physical memory analysis.

## Boot, Updates, and Communication

The RC3 profile is `PRODUCTION`, Legacy PT0, E9, with a persistent vault and USB PSBT signing; R5-A/B is disabled. Boot/debug checks are in `boot_policy*.c` and `glitch_guard*.c`. The already provisioned reference device must be distinguished from a factory-new DIY board. The documented Secure Boot/debug-lock configuration is not an automatic property of a downloaded source tree.

Signing, flash transfer, full readback, and normal startup are separate forms of evidence. On first startup, the ROM rollback mechanism may permanently increase OTP. E9 is the target of the RC3 artifact; the last device state read before the manual startup was E8. E9 has not been read back since.

The Windows helper receives public account data and transports PSBTs over USB. This does not give it authority to approve a transaction without local device confirmation. `wallet_psbt_review.c`, `wallet_sign_transport.c`, and `wallet_signing.c` constrain accepted inputs and connect review to the device display. Users must check recipient, amount, and fees on the device. The supported path is a limited BIP84/Mainnet development path; general support for arbitrary PSBTs, scripts, or networks is not claimed. The receive QR code and displayed text are generated from the same public address.

## Evidence Table

| Claim | Implementation or configuration | Evidence | Scope of checks | Open limitation |
| --- | --- | --- | --- | --- |
| USB and wallet are separated | Secure/Nonsecure USB ABI, ARM Secure profile | RC3 production build and linked ARM report | Actually linked guard adapter, 916 cases | TrustZone TT results simulated in test; physical isolation not measured |
| Error states are rejected with a lockout | Boot/glitch guards | Linked ARM report | MMIO boundaries, single-bit faults, and locked rejection | No physical glitch or side-channel evidence |
| Vault data is encrypted | PBKDF2 and ChaCha20/Poly1305, flash adapter | Source review; security-relevant sources unchanged from review baseline | Existing tests are reused only when inputs are identical | No full audit, no assurance against offline password guessing |
| Random output is checked and conditioned | TRNG adapter, health checks, SHA-256 | Source review and existing test implementations | Software paths present | No reliable physical entropy measurement for the full assembly |
| Firmware comes from the signing process | Production signature, bound manifest | RC3 signing check, 18 negative cases; full flash readback | Specific RC3 artifact | Private keys and signing computer remain trust assumptions |
| Secure Boot and debug lock are required | Production policy; provisioned reference device | Existing configuration/installation evidence | Device and profile examined | No evidence for factory-new or other devices; current E9 readback is open |
| Receive QR matches the text | Shared address as input | 35 linked ARM decodings, 14 preview decodings | Also user confirmation for indices 0–4 | User report, not independent full hardware acceptance |

Local files include `production-build.json`, `LINKED-ARM-REPORT.json`, `linked-qr.json`, and `USER-QR-ACCEPTANCE.json`. Their sanitized summary is in [TESTING.md](TESTING.md). Unsanitized device logs are not public attachments.

## Compact Threat Model

| Threat | Existing mitigation | Remaining assumption or limit |
| --- | --- | --- |
| Compromised computer | Local transaction review, USB boundaries, signature check in helper | User checks device display; host can withhold data and violate privacy |
| Malicious USB/PSBT data | Bounded parsers, state machines, rejection of unsupported cases | Undiscovered implementation defects are possible |
| Modified firmware | Signature check, matching Secure Boot profile, rollback policy | Trusted provisioning and protected signing key required |
| Physical access | Debug-lock policy, software guards, encrypted vault | No confirmed resistance to invasive attacks, side channels, or fault injection |
| Faulty entropy/key handling | Health checks, conditioning, error rejection, test vectors | Software tests replace neither source qualification nor external cryptographic audit |
| Supply chain and backups | Version/hash binding and separate backups | SDK, compiler, module, host, and retention remain relevant |

There has been no independent external full audit and no confirmed physical security acceptance. The existing separate internal, agent-assisted package/source review is explicitly distinct from these. Please report security issues through [SECURITY.md](../SECURITY.md).
