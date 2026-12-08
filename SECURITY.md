# BitNeryvo security reports and independent reviews

## Report a vulnerability

Send us a [private GitHub security report](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/security/advisories/new). For an initial enquiry you can also email **kontakt@crystallwalletug.com**.

Include the firmware or helper version, module revision, impact and steps to reproduce with test data. If the wallet displayed a security stop, include the diagnostic code shown on screen.

Our current DIY pre-release is **1.2.3-RC5**, profile `FW1.2.3-RC5-FlashCompat-E11`. We identify the signed firmware and Windows updater separately in our [release checksums](docs/RELEASES.md).

## Independent review

We have no published independent whole-device audit for RC5. Our [test record](docs/TESTING.md) identifies the builds and devices we tested. If you review one component, the [existing review thread](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/issues/6) is open for results from independent developers and researchers. Its original request and findings should be read against the revision they name.

| Review area | Starting point | Question |
| --- | --- | --- |
| Source and release | [Build guide](docs/BUILD.md) and [revision-specific results](docs/TESTING.md#123-rc5-source-checks) | Can you independently reproduce the current PR revision's full-content match to the signed RC5 image? Which results apply only to the historical RC5 tag? |
| Device and host | [Security architecture](docs/SECURITY_ARCHITECTURE.md) and [threat model](docs/THREAT_MODEL.md) | Which decisions belong to the device when a computer requests an export or signature? |
| Initial setup and updates | [Installation guide](docs/INSTALLATION.md) and [first-installer source](tools/first-install-rc5/README.md) | Which checks establish trust on a new module, and which depend on a previously configured device? |

For a public review, include the reviewer or team, date, exact Git commit or release artifact hash, components examined, method and results. Name exclusions and any fixes you verified. Link an independent report with its author's permission. For a build comparison, include the tool versions, both hashes and the artifact each hash covers. For a potential vulnerability, use the private channel above before posting technical details.
