# RC5 / E11 – Erstinstallation

Version 1.2.3-RC5 · Stand / Updated: 4 December 2026

## Deutsch

Wir haben den Schreibpfad dieser Fassung auf einem neuen Modul mit Flash `852018` im Labor geprüft. Die Abnahme des vollständigen Erstinstallers bis zum geschützten Start steht aus. Nach einem unklaren Schreibvorgang bleibt die Installation gesperrt. [Gerätetest](../../docs/INSTALLATION.md#ersteinrichtung-eines-neuen-moduls)

Wir verwenden diesen Ablauf für eine zuvor physisch bestätigte neue RP2350-Platine. Die Software kann das Waveshare-Modell nicht kryptografisch aus öffentlichen Chipdaten beweisen. Sie prüft frische Flash-Eigenschaften über den gebundenen SRAM-Diagnosekandidaten; eine JEDEC-Herstellerkennung allein genügt nicht. Das positive Ergebnis muss `compatible_rc5` sein. Eine gültige SFDP-Beschreibung wird unabhängig vom Hersteller bewertet. Fehlende ältere Angaben dürfen ausschließlich durch das dokumentierte, eng gebundene historische Profil ergänzt werden.

1. Das unveränderte signierte B und das separat produktiv signierte RC5-C bereitstellen. Die Prüfung verlangt die feste Produktionsidentität, E11-Metadaten, exakt den freigegebenen kanonischen Bilddigest und den finalen C-UF2-Dateihash. Nebenliegende Manifest-Hashes ersetzen diese Vertrauensanker nicht.
2. Die beabsichtigte Platine und ihre live gelesene Chip-ID bestätigen. Unprovisionierter öffentlicher Zustand ist noch kein Beweis für leeren Flash.
3. Dem flüchtigen SRAM-Diagnosestart separat zustimmen. Nur die identische, anschließend wieder in BOOTSEL erkannte Platine kann weiter geprüft werden. Der feste vollständige 16-MiB-Flash-Lesetest erkennt blanken Flash, bekannte oder wechselnde Demos und Anzeichen einer BitNeryvo-Installation. Erkennbar eingerichtete oder teilweise installierte BitNeryvo-Geräte werden gesperrt. Fehlende Anzeichen beweisen keine Wallet-Leere.
4. Bei Demo oder unbekanntem Inhalt ist die Installation zunächst gesperrt. Erst nach einer eigenen Bestätigung mit Chip-ID, Paket-ID und bisherigem Flash-Hash werden **alle 16 MiB Flash unwiderruflich gelöscht**, einschließlich fremder Daten und möglicher Geheimnisse. Die Software liest danach alle 16 MiB als `FF` zurück. Bei Abbruch oder unklarem Ergebnis keine automatische Wiederholung; Sperre und Beleg bleiben erhalten. Bereits vollständig leerer Flash überspringt diesen Schritt. Die Löschung setzt weder OTP/Debug-Sperren noch E11 und startet keine Firmware.
5. Erst nach dem vollständigen Lösch-Rücklesen dem Schreiben und Rücklesen des ersten MiB B+C separat zustimmen. Es erfolgt kein automatischer Start und keine OTP-Änderung in dieser Stufe.
6. OTP-Aktivierung separat mit Chip-ID und Aktionsphrase bestätigen. Sie setzt den historischen initialen Zähler E1, Boot-Schlüssel und dauerhafte Sperren. Nach Unterbrechung oder unklarem Ergebnis keine automatische Wiederholung. Frühere RC4-/RC5-Mutationssperren werden weiterhin beachtet; Belege oder Sperren nicht löschen, um einen Versuch zu erzwingen.
7. Den ersten regulären Kaltstart separat entscheiden. Dieser kann den Rollback-Zähler unwiderruflich auf E11 erhöhen. Menü und Funktionen direkt prüfen. Für die anschließende öffentliche Schutzprüfung selbst wieder BOOTSEL wählen; sie verlangt identische Chip-ID und exakt E11. Eine erfolgreiche Schutzprüfung beweist noch nicht sämtliche Wallet-Funktionen.

### Geprüfte Paketbindung

Wir binden den Installer-Build an die signierte RC5-C-UF2 mit SHA256 `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04` und an die unveränderte signierte B-UF2 mit SHA256 `3b73c0b79115f59ac543a692c93bf584eac9e2a59bf90b6f9e726472baab232a`. Wir prüfen den Produktionsschlüssel, E11-Metadaten und den kanonischen Bilddigest `a7fec38967df1ab733a92140123b48cbfdf4593dca0616e114126cbd9d1f4038`. Der C-Dateihash ist im gebauten Programm fest gepinnt. Die Geräteabnahme und die Entscheidung über den ersten E11-Start erfolgen separat.

Für einen eigenen Build: Die C-Datei ist im RC5-Release verfügbar; die benötigte B-Datei ist am 4. Dezember 2026 noch nicht öffentlich angeboten. Bezugsstand und genaue Build-Voraussetzungen stehen in der [Quellanleitung](README.md#build-inputs-and-availability).

## English

We verified the flash staging path in this version on a new `852018` module in the lab. Hardware acceptance of the full first installer through a protected cold start is pending. An uncertain write stops installation. [Device test results](../../docs/INSTALLATION.md#factory-new-reference-module)

We use this first-install procedure for a physically confirmed new RP2350 board. Public chip metadata cannot cryptographically prove the Waveshare model. Fresh flash properties are checked using the pinned SRAM diagnostic; JEDEC manufacturer identity alone is insufficient. A positive `compatible_rc5` result is required. Complete supported SFDP is manufacturer-independent; only documented, narrowly bound historical profiles may supply missing legacy fields.

1. Supply unchanged signed B and separately production-signed RC5 C. Verification requires the fixed production signer, E11 metadata, the exact approved canonical image digest and the final signed C-UF2 file hash. Downloaded manifest hashes cannot replace these anchors.
2. Confirm the physical board and its live chip ID. Unprovisioned public metadata does not prove empty flash.
3. Separately approve the volatile SRAM diagnostic. Only the same board returning to BOOTSEL may proceed. A fixed complete 16 MiB flash scan identifies erased flash, known or varying demos, and signs of an installed BitNeryvo image. Recognizable installed or partly installed BitNeryvo devices are blocked. The absence of such signs does not prove an empty wallet.
4. Demo or unknown contents initially block installation. Only a separate confirmation bound to the chip ID, package ID and previous flash hash permits **irreversibly erasing all 16 MiB of flash**, including other data and possible secrets. The software then reads back all 16 MiB as `FF`. Interruption or an uncertain result blocks automatic retry and retains the lock and receipt. Fully blank flash skips this step. Erasing does not activate OTP/debug locks or E11 and does not boot firmware.
5. Only after the complete erase readback, separately approve writing and verifying the first MiB of B+C. This stage does not start firmware or change OTP.
6. Separately approve OTP activation by typing the chip ID and action phrase. It applies the historical E1 initial counter, boot keys and permanent locks. Interruption or uncertainty blocks automatic retry. Previous RC4/RC5 mutation locks remain effective; do not delete locks or receipts to force another attempt.
7. Separately decide on the first normal cold boot, which can irreversibly advance rollback to E11. Inspect the menu and functions on the device. Manually return to BOOTSEL for the public post-check; it requires the same chip ID and exactly E11. A passed protection check is not full wallet functional acceptance.

### Verified package binding

We bind the installer build to the signed RC5 C UF2, SHA256 `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04`, and the unchanged signed B UF2, SHA256 `3b73c0b79115f59ac543a692c93bf584eac9e2a59bf90b6f9e726472baab232a`. We verify the production key, E11 metadata and canonical image digest `a7fec38967df1ab733a92140123b48cbfdf4593dca0616e114126cbd9d1f4038`. The C file hash is pinned in the built app. Device acceptance and the decision to perform the first E11 boot are separate steps.

For a source build: C is available in the RC5 release; the required signed B file is not publicly offered as of 4 December 2026. See the [source build prerequisites](README.md#build-inputs-and-availability) for current availability.

### Offline regression checks

From the project directory, set `PYTHONPATH` to this copy's `helpers/windows`, then run `python -m unittest discover -s tests -v`. We run these tests with mock devices and synthetic signature fixtures. They check the host workflow without accessing hardware.
