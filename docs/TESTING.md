# Testing and evidence

## 1.2.3-RC5 signed reference wallet

Our 7 December security report covers USB export approval, rejection of a transaction from another account, fee display, local cancellation and the host-side tamper checks. [English](RC5_SECURITY_REPORT.md) · [Deutsch](RC5_SECURITY_REPORT.de.md)

On 4 December 2026 we verified the full 1,040,384-byte firmware region on our configured reference wallet. After a cold start we opened the RC5 main menu and checked that the first receiving address matched. SHA-256 of the signed UF2: `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04`.

RC5 targets E11. We measured E10 before the first normal start. The minimum level after that start remains unmeasured on this wallet.

Our RC5 diagnostic recognized the flash profile on two separate Waveshare modules with ID `852018`. Both modules contained software before Secure Boot was enabled. On one of them we verified all 16 MiB after erasing the flash.

## 1.2.3-RC5 source checks

The portable suite checks the real SFDP collector/parser and fixed 5A adapter using mock hardware: 16,675 checks, including complete synthetic profiles from different manufacturers, the public Puya BFPT fixture, malformed tables, topology, timings and read failures. Core, receive QR, public protocol, framebuffer and reference/DIY chip-policy tests also pass. These are host tests, not physical flash or OTP acceptance.

The [RC5 source evidence](../firmware/RC5-SOURCE-EVIDENCE.json) records an earlier public build. At the corrected PR revision on 8 December, a local pinned Windows rebuild matched the unchanged signed RC5 image: 219,572 loaded bytes, 272 metadata bytes and 316 padding bytes; none differed, were missing or additional. [Build method and scope](BUILD.md#compare-the-complete-signed-image-offline). Full installation on a factory-new board, including irreversible provisioning and protected cold boot, remains a separate pending gate.

On 5 December 2026 we built the then-public RC5 source again in a separate directory. The USB-service binary, entry point and all seven ELF load-segment layouts matched our earlier public build. Both segments containing file data matched byte for byte; the complete debug ELF had a different hash. A later strict comparison against the signed RC5 image rejected that historical source: 153,505 load bytes differed and the signed image contained 208 additional load bytes. This result applies to the older source revision, not the corrected PR revision. The [build guide](BUILD.md#historical-component-comparison-5-december-2026) records both scopes.

## 1.2.3-RC4 DIY (historical)

We tested the DIY chip policy with two distinct, simulated chip identifiers. Both passed. The test rejected zero and all-ones identifiers, an incomplete ROM response, incorrect response flags and a modified partition layout. In the reference profile the same two unlisted identifiers were rejected. On 3 December 2026 we installed the production-signed RC4/E10 image on our provisioned reference wallet and verified all 1,040,384 bytes of its firmware area by USB readback. The signed UF2 has SHA-256 `eb2515454946a616e275c4be43ea5882f94b12cb9b9e30656c4b3c64ba4b788f`. We then started the wallet normally and checked that the firmware ran normally on the device. E10 is the image’s target. We did not independently read the hardware rollback counter after startup.

We cross-compiled `FW1.2.3-RC4-ReceiveQR-DIY-Single-USB-DEV` for the RP2350. The compiler output (raw ELF) has SHA-256 `01c61d1272661bcaa6f7c7987f2fd18a2ebede3e6aaf76225c72939aba1c2e96`. The built image contains the RC4 DIY label. Configuration checks rejected combinations with PRESTAGE and the R5 A/B layout.

## 1.2.3-RC3 signed reference wallet

The following artifacts and results belong to `FW1.2.3-RC3-ReceiveQR-Single-USB-E9`.

### Artifact identity

| Artifact | SHA-256 |
| --- | --- |
| Raw ELF | `f691e3c5286d0df58866875285133674738c5421f5817a04c2eaca0a3647f1f2` |
| Final ELF before signing | `31261273f3f31a2c869076ca848b430ab3bdfa2c2f2e47ee48182df34ed51ef1` |
| Signed UF2 | `7fa1099c5b92aecddf27a4b52bc8f980157cd1bf2cf23aac397aa8beac7acbaf` |
| Package manifest | `2bcb8e7996eb3efc5f751912ed436f734177f619d91d0a4f72c5b4454fca60fa` |

### Results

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
