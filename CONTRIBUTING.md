# Beiträge

Beiträge sind auch über persönliche GitHub-Accounts willkommen. Ein Organisationsaccount oder Arbeitsverhältnis ist dafür keine Voraussetzung. Die rechtliche Einordnung einer Zusammenarbeit richtet sich nach den tatsächlichen Umständen.

## Pull Requests

Arbeite auf einem eigenen Branch. Beschreibe Problem, Änderung, Prüfschritte, tatsächliche Ergebnisse und Grenzen. Füge nur Inhalte hinzu, die du unter der jeweils geltenden Lizenz einreichen darfst; bewahre fremde Hinweise und dokumentiere Quellen und Änderungen. Siehe [Lizenzzuordnung](docs/LICENSING.md).

Prüfungen: `python tools/check_repository.py` und `python -m unittest discover -s tests -p "test_*.py"`. Diese prüfen Dokumente und Veröffentlichungsgrenzen, nicht die Sicherheit einer Firmware. Neue Software benötigt eigene passende Tests und eine überprüfbare Buildanleitung.

Keine Geheimnisse, Wallet-Exporte, Speicherabbilder oder privaten Signierunterlagen einreichen. Sicherheitslücken über [SECURITY.md](SECURITY.md) melden.

## DCO 1.1

Für künftige Beiträge wird der unveränderte [Developer Certificate of Origin 1.1](DCO.txt) als Herkunftserklärung vorbereitet. Wer diese Erklärung wahrheitsgemäß abgeben kann, ergänzt seinen eigenen Commit mit `git commit -s`. `Signed-off-by` enthält Namen und eine geeignete Kontakt- oder GitHub-Noreply-Adresse und wird öffentlich.

Ein Sign-off ist keine kryptografische Commit-Signatur, Sicherheitsgarantie oder vollständige Rechteübertragung. Niemand darf Sign-offs für andere erfinden oder historische Zusicherungen nachtragen. Dieser Vorbereitungs-PR erhält keinen automatisch erfundenen Sign-off. Verbindliche Einführung und Ausnahmen bleiben vor dem Merge zu bestätigen; aktuell gibt es keinen DCO-Pflichtcheck.

## Review und Freigabe

Kryptografie, Entropie, Speicher, Entsperrung, Updates, Build- und Releasewerkzeuge benötigen fachliche Prüfung. Wo eine unabhängige Zweitprüfung nötig ist, bleibt die Änderung bis zur tatsächlich erfolgten Prüfung offen. Derzeit ist nur ein administrativer Maintainer bestätigt; ein zweiter Reviewer wird nicht vorgetäuscht. Siehe [GOVERNANCE](GOVERNANCE.md).

CI läuft ohne Produktionsgeheimnisse auf GitHub-gehosteten Runnern. Signierung und Veröffentlichung sind getrennte kontrollierte Schritte. Community-Forks dürfen keine offizielle Freigabe vortäuschen.
