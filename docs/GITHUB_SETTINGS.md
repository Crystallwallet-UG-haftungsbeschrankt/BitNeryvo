# Repository protections

We require pull requests for changes to `main`. The branch must be up to date, the **Repository checks** status must pass, and review conversations must be resolved. The rule has no bypass actors and does not require an independent reviewer. Force pushes and branch deletion are blocked. Existing release tags matching `v*` cannot be updated or deleted.

Our checks run on GitHub-hosted runners and verify Markdown links, package contents, case-file checksums and licence notices. Actions use a read-only token by default. We pin actions to full commit hashes and disable review approval by Actions. We sign production firmware offline.

We use GitHub Secret Scanning with push protection and Dependabot security alerts and updates. You can [report a vulnerability privately](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/security/advisories/new). See our [security policy](../SECURITY.md) and [contribution guide](../CONTRIBUTING.md).
