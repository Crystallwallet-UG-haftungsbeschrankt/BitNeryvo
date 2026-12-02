# Contributing

We welcome contributions from individuals and teams. You do not need an organisation account or employment relationship to contribute.

## Pull requests

Please use your own branch and describe the problem, your changes, relevant checks, and any known limits. Contribute only material you are entitled to submit under the applicable licence. Preserve third-party notices and identify the origin of copied or adapted material. See [LICENSING.md](docs/LICENSING.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

For repository documentation changes, run `python tools/check_repository.py --history` and `python -m unittest discover -s tests -p "test_*.py"`. These checks do not assess firmware security. Software changes should include relevant tests and build instructions.

Do not submit secrets, wallet exports, memory dumps, seeds, or private signing material. Report security vulnerabilities using the confidential methods in [SECURITY.md](SECURITY.md), not a public issue or pull request.

## Developer Certificate of Origin

We do not require a Developer Certificate of Origin sign-off for contributions. The repository includes the unmodified [Developer Certificate of Origin 1.1](DCO.txt) for contributors who choose to sign their own commits. A `Signed-off-by` line is an authorship and licence-origin statement, not a cryptographic commit signature or a complete transfer of rights. It becomes part of the public commit record. Never add a sign-off for someone else or retroactively attest to another person's work.

## Review

We review contributions through pull requests. Cryptography, entropy, storage, unlocking, updates, and build or release tools require review appropriate to the change. A successful CI check or maintainer review does not constitute an independent security audit. We sign production firmware offline. See [GOVERNANCE.md](GOVERNANCE.md) and [GitHub repository security](docs/GITHUB_SETTINGS.md).
