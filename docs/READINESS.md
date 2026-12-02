# Publication readiness

As of 2 December 2026. This change set prepares documentation and a bounded **case-file publication**, not a production firmware release. The PR is not merged automatically.

## Ready for review

Project description, provider information, risks, licence mapping, security architecture, build/installation boundaries, release process, contribution rules, templates and working CI are prepared. The existing Apache-2.0 licence and confirmed public support addresses are preserved. The user has authorised CC BY 4.0 for the specifically identified case geometry; existing extension scripts retain Apache-2.0.

Four case meshes, two extension scripts, their licence mapping, revision limits and hashes are included. Original R5/R3 geometry is preserved exactly through a binary-to-ASCII conversion; R6/R4 remain clearly labelled unverified trial-fit designs. Third-party module geometry, original 3MF printer profiles, firmware and private files are excluded.

The publication check scans selected current files and all reachable historical Git blobs for blocked file types and known sensitive patterns. The documents were also reviewed for their content. This cannot guarantee detection of every secret, especially arbitrary passphrases or context-sensitive private information. Secret Scanning is additional protection. Adding a file to .gitignore does not remove previously committed data.

## Remaining release gates

| Priority | Area | Missing evidence and next step |
| --- | --- | --- |
| P1 before firmware publication | Source/build package | Existing local caches and generated Nonsecure inputs do not establish an independent public build. Assemble a clean source tree with pinned dependencies and verify a fresh build from that package. |
| P1 before DIY first installation | Device profile | The production update expects existing security provisioning. Develop and separately test an initial installer for supported module revisions; no OTP operations in this task. |
| P1 before source/binary/asset distribution | Third-party rights | Complete version-bound mapping for Trezor, toolchain/runtime, USB components and assets, including original licence texts. Do not silently change existing licences. |
| P1 before construction-ready case release | Mechanical validation | Case reuse licence is settled; screws, board revision, print settings and physical fit of the modifications remain open. Record a real fit test before claiming assembly approval. |
| P1 before helper release | Windows | Complete the public package and origin-verification process; implement and test the prepared notice before device actions. Keep manufacturer tools separate. |
| P1 before software/product release | Legal/offer classification | Finalise the actual offer, CRA role and company evidence with the provider and qualified legal review where required. The final official German gazette text has been checked. No blanket legal approval is asserted. |
| P2 before merge | Contributions | Confirm DCO introduction and exceptions. No sign-offs have been invented for earlier commits or other people. |
| P2 device evidence | Rollback | E9 is in the package; the counter has not been read after the user's cold start. Read the public counter at a suitable device session. |
| Separate security acceptance | Entropy/physical attacks | Full 256-bit entropy-source qualification, physical attack assessment and independent whole-product audit remain open. Follow the documented plan without substituting a marketing claim. |

The case-licence decision is documented in [CAD_REVIEW](CAD_REVIEW.md); it does not license unrelated media, trademarks or software under CC BY 4.0.

## Evidence is not interchangeable

Existing artifact-bound RC3 build/signing/UI/guard evidence is summarised in [TESTING](TESTING.md). It does not approve every possible DIY build. Describing an untested boundary does not make the missing test pass.

Repository settings are recorded separately in [GITHUB_SETTINGS](GITHUB_SETTINGS.md). A CODEOWNERS file is not proof of an enabled protection rule. The website describes both projects as DIY and must not imply that a complete public firmware installer is already available.
