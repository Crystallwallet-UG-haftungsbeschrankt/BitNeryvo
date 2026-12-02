# GitHub-Schutzfunktionen

Stand: 02.12.2026. Repository: **Crystallwallet-UG-haftungsbeschrankt/BitNeryvo**, öffentlich, Standardbranch main. Die bereits erfolgte Organisationszuordnung wurde gelesen, nicht durch diesen Auftrag verändert. Bestätigter administrativer Maintainer: @CrystallWalletDe. Kein weiterer unabhängiger Reviewer ist eingerichtet.

## Aktiviert und zurückgelesen

- Private Vulnerability Reporting.
- Secret Scanning und Secret Scanning Push Protection.
- Dependabot-Sicherheitsmeldungen und automatische Sicherheitsupdates.
- GitHub Actions mit standardmäßig lesendem Token; Actions dürfen keine PR-Reviews genehmigen.
- Vollständige Commit-SHA-Pins für Actions erzwungen.
- Keine Self-hosted Runner am Repository vorhanden (zum Prüfzeitpunkt).

Dependency-Meldungen benötigen tatsächlich erfasste Abhängigkeiten. Der aktuelle Dokumentationsstand enthält keine vollständige Firmware-Abhängigkeitsinventur. Secret Scanning erkennt nicht jede Passphrase oder jedes Wallet-Geheimnis. Nichtanbieter-Muster und automatische Gültigkeitsprüfungen sind nicht als aktiviert behauptet.

## Branch-/Tagschutz und CI

- Hauptbranch: aktive Regel verlangt einen Pull Request, den erfolgreichen GitHub-Actions-Check **Repository checks**, aktuellen Bezug zum Hauptbranch und aufgelöste Reviewdiskussionen. Löschen und Force-Push sind gesperrt; keine Bypass-Akteure eingerichtet. Regel-ID 28555706 wurde per API zurückgelesen.
- Wegen nur eines bestätigten Maintainers sind **null verpflichtende fremde Genehmigungen** eingestellt. Das ist keine unabhängige Sicherheitsfreigabe. CODEOWNERS benennt nur den bestätigten Administrator.
- Release-Tags mit Präfix **v** dürfen nach Erstellung weder umgeschrieben noch gelöscht werden. Erstellung bleibt für berechtigte Maintainer möglich; Regel-ID 28555714 wurde per API zurückgelesen. Andere Tag-Namensmuster sind nicht erfasst.
- Der reale Workflow **Repository checks** lief am 02.12.2026 erfolgreich; der erforderliche Check ist an die GitHub-Actions-App (15368) gebunden. [Erster erfolgreicher Lauf](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/actions/runs/46856979955). Weitere Commits lösen erneute Prüfungen aus; der aktuelle PR-Status ist maßgeblich.

Der Workflow nutzt GitHub-gehostete Runner, ausschließlich lesende Inhaltsrechte, vollständigen Checkout-SHA und keine persistenten Checkout-Zugangsdaten. Er wird über pull_request/push ausgeführt, nicht über pull_request_target; keine Produktionssignierung, kein Deployment, keine Produktionsgeheimnisse. Die Tests prüfen lokale Dokumentenlinks, Veröffentlichungsgrenzen und den Prüfer selbst. Sie bauen oder zertifizieren keine Firmware.

DCO-Prozess ist vorbereitet, nicht als serverseitiger Pflichtcheck aktiviert. Ein zweiter Prüfer oder erforderliche Freigabe durch eine nicht vorhandene Person wird nicht eingerichtet.

## Quellen

- [GitHub: sichere Actions](https://docs.github.com/en/actions/reference/security/secure-use)
- [GitHub: verfügbare Regeln](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets)
- [GitHub: private Sicherheitsmeldungen](https://docs.github.com/en/code-security/how-tos/report-and-fix-vulnerabilities/configure-vulnerability-reporting/configure-for-a-repository)

Abgerufen am 02.12.2026. Organisationsrichtlinien, Benutzerberechtigungen, Eigentümer, Sichtbarkeit und veröffentlichte Lizenztexte werden nicht geändert.
