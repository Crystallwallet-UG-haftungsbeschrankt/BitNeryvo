# Testing and Limitations

As of 2 December 2026. This summary uses existing RC3 reports bound to artifacts. It does not claim that tests were rerun as part of the documentation change.

## Artifact Binding

Candidate: `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`.

| Artifact | SHA-256 |
| --- | --- |
| Raw ELF | `f691e3c5286d0df58866875285133674738c5421f5817a04c2eaca0a3647f1f2` |
| Final ELF before signing | `31261273f3f31a2c869076ca848b430ab3bdfa2c2f2e47ee48182df34ed51ef1` |
| Signed UF2 | `7fa1099c5b92aecddf27a4b52bc8f980157cd1bf2cf23aac397aa8beac7acbaf` |
| Package manifest | `2bcb8e7996eb3efc5f751912ed436f734177f619d91d0a4f72c5b4454fca60fa` |

These checksums identify the examined files; they are not download approval or an independent guarantee of origin.

## Documented Results

| Check | Documented result | Limit of claim |
| --- | --- | --- |
| Production and RAM-test builds | Successful local builds | No clean public rebuild; no hardware acceptance |
| UI variants | 180 passed | Preview/software check |
| QR from UI previews | 14 decoded | Not a substitute for camera/display tests |
| Actually linked ARM QR code | 35 decoded; 6 invalid cases rejected | Emulated execution |
| Linked ARM guard/MMIO | 916 cases passed | TrustZone TT result simulated; no physical attack test |
| Signing negative checks | 18 cases rejected | Specific package/verifier check |
| Separate internal, agent-assisted review | Package/source/hash binding checked | No external full audit |
| Installed firmware region | Full readback of 1,040,384 bytes documented | Confirms written contents, not subsequent secure operation |
| Normal startup and receive QR 0–4 | User confirmed on 2 December 2026; exact match with text | Not observed independently of the host |
| Rollback level after restart | Open | Last read was E8; target E9 |

The linked ARM report confirms that security, crypto, and SD sources were unchanged relative to its review baseline; matching earlier checks are therefore reused, not counted as new RC3 test runs. The linker reports 8,784 bytes of Secure reserve and 16,384 bytes of reserved Secure stack. This is not a complete runtime demonstration of maximum stack use.

## Before the Next Release

- Run targeted parser, cryptography, vault, USB, guard, and signing checks when their inputs change; reuse existing passing results only when artifact/source binding is identical.
- Develop and accept changes first on the separately identified unsigned test board. For the existing RC3 transfer, an explicit exception was documented because no test board was available; this does not change the rule for future work.
- Accept physical operation, touch/display, restart, interrupted writes, backup/recovery flow, and relevant USB cases on the intended profile.
- Read back the current public rollback level during a separately authorized device operation. This documentation work does not initiate such an operation.
- Check a publishable test environment from the sanitized source package. Test vectors must be clearly public/synthetic and must never protect real funds.

Testnet/Regtest are preferable for suitable test procedures; this does not automatically make the current limited Mainnet signing path a supported testnet product. Do not move real funds for repository review.

No external full audit, physical side-channel/glitch resistance, complete entropy qualification, or full hardware acceptance has been demonstrated. See [Security architecture](SECURITY_ARCHITECTURE.md).
