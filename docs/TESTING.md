# Testing and evidence

We tested firmware candidate **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`). The table distinguishes tests on our signed wallet from emulation and software checks.

## Artifact identity

| Artifact | SHA-256 |
| --- | --- |
| Raw ELF | `f691e3c5286d0df58866875285133674738c5421f5817a04c2eaca0a3647f1f2` |
| Final ELF before signing | `31261273f3f31a2c869076ca848b430ab3bdfa2c2f2e47ee48182df34ed51ef1` |
| Signed UF2 | `7fa1099c5b92aecddf27a4b52bc8f980157cd1bf2cf23aac397aa8beac7acbaf` |
| Package manifest | `2bcb8e7996eb3efc5f751912ed436f734177f619d91d0a4f72c5b4454fca60fa` |

## Results

| Check | Recorded result | Evidence boundary |
| --- | --- | --- |
| Production and RAM-test profiles | Local build reports passed | Not a clean public rebuild or hardware acceptance |
| UI variants | 180 passed | Software preview |
| QR from UI previews | 14 decoded | Not a camera/display hardware test |
| Linked ARM QR | 35 decoded; 6 invalid cases rejected | Emulated execution |
| Linked ARM guard/MMIO | 916 cases passed | TrustZone TT outcomes simulated; no physical attack test |
| Signing negative checks | 18 cases rejected | Specific RC3 package/verifier |
| Signed firmware readback | 1,040,384 bytes matched | Confirms written firmware contents, not secure runtime behavior |
| Device startup and receive QR | On 2 December 2026 we restarted our signed wallet and scanned receiving addresses 0–4. All five matched the displayed text exactly | Physical display and camera check on our device |
| Rollback counter | E8 read before the manual restart; no post-startup readback | Current counter is unknown; E9 is the image target, not a confirmed device reading |

The security, crypto and SD inputs covered by earlier tests are unchanged in this build. Those results belong to the earlier runs. The linker reports 8,784 bytes of Secure reserve and 16,384 bytes of reserved Secure stack. Peak stack use at runtime remains unmeasured.

We have not completed physical side-channel or glitch evaluation, full entropy-source qualification, or an independent whole-device security audit. For other technical limits, see [build status](BUILD.md), [installation](INSTALLATION.md) and [security architecture](SECURITY_ARCHITECTURE.md).
