# Risks and limitations

BitNeryvo is a DIY Bitcoin signing-device project. This repository publishes project documentation and the identified [case files](hardware/case/README.md). The current firmware candidate is **1.2.3-RC3**, `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`; it is not a generally released firmware package here. We do not offer a finished device or kit through this repository.

Errors in firmware, hardware, helper software, assembly, or operation can expose private keys, alter transactions, or cause irreversible loss of bitcoin. Faulty random-number generation or key derivation can compromise keys even when the interface appears to work normally. Other risks include tampered downloads, compromised computers, unsafe updates, physical modification, side-channel attacks, and fault injection. Individual components and assembly choices affect the behaviour of the finished device. A third-party module's tests or claims do not automatically apply to the complete BitNeryvo device.

Public source code, a signature, and successful individual tests do not establish that a device or artifact is free from defects. A signature can help establish an artifact's origin and integrity; it does not prove that the artifact is error-free. See [SECURITY_ARCHITECTURE.md](docs/SECURITY_ARCHITECTURE.md) for the documented security scope and limitations.

## Careful use

- Use clearly identified test data. Use Regtest or Testnet for workflows that support those networks. Never use a publicly known test mnemonic to secure real funds.
- Obtain downloads from the official [project repository](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo). Check the release information, signature, checksum, and matching device profile using the verification method provided for that artifact. A checksum alone does not authenticate its source.
- Verify the recipient, amount, and fees on the trusted device display. A compromised computer may display or transmit different data.
- Create and verify backups using the documented procedure. Keep recovery words and any passphrase away from unprotected computers; never disclose them to support.
- Report security problems through [SECURITY.md](SECURITY.md). Do not send seeds, private keys, PINs, passphrases, or production wallet backups. If keys may have been exposed, a firmware update alone cannot make them secret again.

These precautions reduce risk but cannot eliminate failures.

## Statutory rights and licences

This notice describes risks; it does not impose a blanket waiver of liability. Downloading, building, supporting the project, or acknowledging this notice does not exclude mandatory statutory rights. Free availability, open-source licensing, and voluntary support do not by themselves remove provider or product obligations.

The original licence texts apply to their respective components; this notice does not amend them. German law limits advance exclusions of liability, including under [section 276(3) BGB](https://www.gesetze-im-internet.de/bgb/__276.html), and regulates standard terms under [section 307](https://www.gesetze-im-internet.de/bgb/__307.html) and [section 309, point 7 BGB](https://www.gesetze-im-internet.de/bgb/__309.html). See [COMPLIANCE.md](docs/COMPLIANCE.md).
