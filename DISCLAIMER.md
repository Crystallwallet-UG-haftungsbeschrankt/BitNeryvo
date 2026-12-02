# Risks and limitations

BitNeryvo is a DIY Bitcoin signing-device project. This repository provides documentation and the specifically identified case files. It does not release production firmware, a kit or a finished device. R6/R4 case files are trial-fit designs without a confirmed physical fit test; see the [case documentation](hardware/case/README.md).

Errors in firmware, hardware, Windows helpers or operation can expose private keys, alter transactions and cause irreversible loss of bitcoin. Faulty random-number generation or key derivation can compromise keys even when the interface appears to work normally.

Other risks include tampered downloads, compromised computers and insufficiently tested updates. Physical access, device modification, side channels and fault injection belong in the threat model. Component choices, assembly and individual modifications can change security behaviour. Using a Waveshare module does not automatically extend its manufacturer's tests or claims to the complete BitNeryvo device.

Public source code, a signature and successful individual tests do not establish general freedom from defects. A signature can establish an artifact's origin and integrity; it does not prove that the artifact is error-free. An independent whole-product audit is not evidenced in this release documentation. [SECURITY_ARCHITECTURE.md](docs/SECURITY_ARCHITECTURE.md) describes the actual scope and remaining limitations.

## Careful use

- First test the intended workflow with Regtest or Testnet and clearly identified test values only. Publicly known test mnemonics must never secure real funds.
- Check the download source, checksums, signature and matching device profile against the release documentation. A checksum alone does not authenticate the source.
- Check the recipient, amount and fees on the trusted device display. A compromised computer can display or transmit different data.
- Create and verify secure backups using the documented procedure. Keep the seed and any passphrase away from unprotected computers; never disclose them to support.
- Report security problems through [SECURITY.md](SECURITY.md). Do not send seeds, private keys, PINs or production wallet backups. An update alone cannot make previously exposed keys secret again.

These precautions reduce risks but do not rule out failures. Users are not required to claim that they have reviewed all source code or can discover every defect themselves.

## Statutory rights and licences

This notice explains risks and does not impose a blanket waiver of liability. Downloading, building, supporting the project or acknowledging this notice does not exclude mandatory statutory rights. Free availability, open source and voluntary support do not create a general exemption from provider or product obligations.

The unchanged licence texts apply to their respective components. This risk notice does not amend them. No additional contractual limitation of liability is agreed here; any such limitation would require a separate review of the actual offering. Relevant limits include [section 276(3) BGB](https://www.gesetze-im-internet.de/bgb/__276.html), [section 307 BGB](https://www.gesetze-im-internet.de/bgb/__307.html) and [section 309, point 7 BGB](https://www.gesetze-im-internet.de/bgb/__309.html). Sources checked: 2 December 2026. See [COMPLIANCE.md](docs/COMPLIANCE.md).
