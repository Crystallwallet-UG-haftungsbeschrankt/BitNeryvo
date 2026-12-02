# Contributing

Contributions from personal GitHub accounts are welcome. An organization account or employment relationship is not required. The legal classification of a collaboration depends on the actual circumstances.

## Pull Requests

Work on your own branch. Describe the problem, change, checks performed, actual results, and limitations. Add only content that you are permitted to contribute under the applicable license; preserve third-party notices and document sources and changes. See [License Attribution](docs/LICENSING.md).

Checks: `python tools/check_repository.py` and `python -m unittest discover -s tests -p "test_*.py"`. These check documents and publication boundaries, not firmware security. New software requires its own appropriate tests and a verifiable build guide.

Do not submit secrets, wallet exports, memory dumps, or private signing materials. Report security vulnerabilities through [SECURITY.md](SECURITY.md).

## DCO 1.1

For future contributions, the unmodified [Developer Certificate of Origin 1.1](DCO.txt) is being prepared as a statement of origin. Anyone who can truthfully make this declaration adds a sign-off to their own commit with `git commit -s`. `Signed-off-by` contains a name and a suitable contact or GitHub noreply address, and becomes public.

A sign-off is not a cryptographic commit signature, a security guarantee, or a complete transfer of rights. No one may invent sign-offs for others or add historical attestations retroactively. No sign-off will be fabricated for this preparation PR. Adoption as a requirement and any exceptions remain to be confirmed before merge; there is currently no mandatory DCO check.

## Review and approval

Cryptography, entropy, storage, unlocking, updates, and build and release tools require expert review. Where an independent second review is needed, the change remains open until that review has actually taken place. Only an administrative maintainer is currently confirmed; no second reviewer is implied. See [GOVERNANCE](GOVERNANCE.md).

CI runs on GitHub-hosted runners without production secrets. Signing and publication are separate controlled steps. Community forks must not imply official approval.
