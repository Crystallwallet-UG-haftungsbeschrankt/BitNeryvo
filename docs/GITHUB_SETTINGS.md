# GitHub Security Settings

As of 2 December 2026. Repository: **Crystallwallet-UG-haftungsbeschrankt/BitNeryvo**, public, default branch main. The existing organization association was read, not changed by this task. Confirmed administrative maintainer: @CrystallWalletDe. No other independent reviewer is configured.

## Enabled and Read Back

- Private vulnerability reporting.
- Secret Scanning and Secret Scanning Push Protection.
- Dependabot security alerts and automatic security updates.
- GitHub Actions with a read-only token by default; Actions cannot approve PR reviews.
- Full commit SHA pins for Actions are enforced.
- No self-hosted runners are present in the repository (at time of review).

Dependency alerts require dependencies to have actually been detected. The current documentation state does not include a complete firmware dependency inventory. Secret Scanning does not detect every passphrase or wallet secret. Non-provider patterns and automatic validity checks are not claimed as enabled.

## Branch/Tag Protection and CI

- Main branch: active rule requires a pull request, successful GitHub Actions check **Repository checks**, up-to-date branch against the main branch, and resolved review conversations. Deletion and force-push are blocked; no bypass actors are configured. Rule ID 28555706 was read back via API.
- With only one confirmed maintainer, **zero required approvals from other people** are configured. This is not an independent security approval. CODEOWNERS names only the confirmed administrator.
- Release tags with prefix **v** cannot be rewritten or deleted after creation. Creation remains available to authorized maintainers; rule ID 28555714 was read back via API. Other tag naming patterns are not covered.
- The real **Repository checks** workflow ran successfully on 2 December 2026; the required check is bound to the GitHub Actions app (15368). [First successful run](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/actions/runs/46856979955). Further commits trigger new checks; the current PR status is authoritative.

The workflow uses GitHub-hosted runners, read-only contents permissions, a full checkout SHA, and no persistent checkout credentials. It runs on pull_request/push, not pull_request_target; there is no production signing, deployment, or production secret. The checks cover local document links, publication boundaries, the case manifest/checksum coverage, required case licence notices, and the checker itself. Negative tests reject changed meshes, missing licence notices, unlisted files and paths escaping the package. They do not build or certify firmware, execute CAD files, or establish physical fit.

The DCO process is prepared but is not enabled as a required server-side check. A second reviewer or required approval from a nonexistent person is not configured.

## Sources

- [GitHub: secure use of Actions](https://docs.github.com/en/actions/reference/security/secure-use)
- [GitHub: available rules for rulesets](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets)
- [GitHub: private vulnerability reporting](https://docs.github.com/en/code-security/how-tos/report-and-fix-vulnerabilities/configure-vulnerability-reporting/configure-for-a-repository)

Retrieved on 2 December 2026. Organization policies, user permissions, owners, visibility, and published license texts were not changed.
