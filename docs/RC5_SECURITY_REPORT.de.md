# BitNeryvo 1.2.3-RC5 – Bericht zu den Sicherheitstests

[English](RC5_SECURITY_REPORT.md)

Am 7. Dezember 2026 haben wir unser signiertes Referenz-Wallet und die Sicherheitsprüfungen von RC5 auf einem Windows-PC getestet. Das Wallet wies eine Testtransaktion aus einem anderen Konto ab. Bei zwei Transaktionen für das aktive Konto zeigte es die erwartete Empfangsadresse, den Betrag und die Netzwerkgebühr an. Wir brachen beide am Touchscreen ab. In beiden Durchgängen erschien am PC kein USB-Anschluss für ein signiertes Ergebnis.

**Geprüfte Firmware** · `FW1.2.3-RC5-FlashCompat-E11` · SHA-256 der signierten UF2-Datei `a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04`. E11 ist die angestrebte Mindeststufe für den Schutz vor älterer Firmware. Für diese Prüfung haben wir die bereits installierte Fassung verwendet. [Signierte Firmware](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) · [Installationsnachweis](TESTING.md#123-rc5-signed-reference-wallet)

## Tests am signierten Wallet

| Test | Was wir gemacht haben | Was wir beobachtet haben |
| --- | --- | --- |
| USB-Export vor der Freigabe | Wir entsperrten das Wallet, öffneten den Sparrow-Export über USB und ließen die lokale Freigabe unberührt. Der PC fragte den Freigabestatus ab. | Das Gerät meldete `UNARMED` (keine Freigabe). Das war eine Statusabfrage. Den tatsächlichen Abruf von Kontodaten ohne Freigabe haben wir separat am PC geprüft. |
| Transaktion aus einem anderen Konto | Wir übertrugen eine unsignierte Bitcoin-Transaktionsdatei (PSBT) aus einem früheren Test. Der Eingang und der als eigener Empfang gekennzeichnete Ausgang gehörten zu einem anderen Konto. | USB bestätigte die Übertragung. Vor der Transaktionsansicht erschien **„SIGNIEREN: FEHLER / VORGANG ABGEBROCHEN“**. Am PC prüften wir dieselbe Datei mit dem RC5-Parser. Mit dem aktuellen öffentlichen Konto ergab sie `BWT_PSBT_ORIGIN`, mit dem passenden früheren Konto `BWT_PSBT_OK`. Der genaue Fehlercode stammt aus dem PC-Test. |
| Transaktionsanzeige und Abbruch am Gerät | Wir gaben einen neuen öffentlichen Kontoexport am Gerät frei und erstellten daraus die beiden unsignierten Testtransaktionen unten. Wir verglichen jeweils Empfangsadresse, Betrag und Gebühr auf dem Display und tippten auf **„ABBRUCH“**. | Beide Anzeigen enthielten die erwarteten Werte. Nach jedem Abbruch erreichten wir das Hauptmenü. Der PC beobachtete vom Ende der Übertragung bis nach der Rückkehr ins Menü, ob ein USB-Anschluss für das Ergebnis erschien. In beiden Durchgängen blieb er aus. Der PC erhielt keine Signatur. |

Beide Transaktionen verwendeten einen erfundenen Eingang über 100.000 sat und dieselbe Empfangsadresse unseres aktiven Wallets. Die folgenden Beträge haben wir mit dem RC5-Parser geprüft. Am Gerät verglichen wir Empfangsadresse, Empfangsbetrag und Netzwerkgebühr. Beide Transaktionen blieben offline.

| Testtransaktion | Beim Empfänger | Wechselgeld | Netzwerkgebühr |
| --- | ---: | ---: | ---: |
| A | 40.000 sat | 59.000 sat | 1.000 sat |
| B | 40.000 sat | 58.000 sat | 2.000 sat |

## Tests am PC

| Komponente und Eingabe | Reaktion der Prüfung |
| --- | --- |
| **Verschlüsselter Wallet-Speicher.** Wir nahmen 86 einzelne Änderungen an Kopfbereich, verschlüsseltem Inhalt oder Authentifizierungs-Tag eines künstlichen Speicherdatensatzes vor. Am unveränderten Datensatz probierten wir zusätzlich eine falsche Speicherpassphrase. | Jede Veränderung ergab `BW_VAULT_AUTH` oder `BW_VAULT_CORRUPT`. Es ließen sich keine entschlüsselten Nutzdaten abrufen. Wir prüften, dass der Arbeitsschlüssel im Puffer mit Nullen überschrieben war. Bei falscher Passphrase erhielten wir `BW_VAULT_AUTH`. Nutzdaten- und Schlüsselpuffer waren genullt, die simulierten Flash-Speicherbereiche blieben bytegenau erhalten. [Speicherimplementierung](../firmware/source/src/wallet_vault.c) |
| **USB-Kontoexport.** Wir forderten Kontodaten vor der Freigabe an, riefen sie nach der Freigabe einmal ab und versuchten einen zweiten Abruf. | Vor der Freigabe kam `NOT_AUTHORIZED` mit null Byte Nutzdaten. Der erste freigegebene Abruf lieferte genau das erwartete öffentliche Testpaket und verbrauchte die Freigabe. Die wiederverwendete Anfragekennung ergab `REPLAY`. Ein neuer Abruf ohne erneute Freigabe ergab `NOT_AUTHORIZED`. Beide Fehlerantworten enthielten keine Nutzdaten. [Protokolltests](../firmware/source/tests/test_wallet_protocol.c) |
| **Signierfreigabe.** Wir riefen die Signierfunktion ohne Freigabe und nochmals nach dem Verwerfen der Signiersitzung auf. Als Gegenprobe verwendeten wir gültige Testtransaktionen. | Bei beiden Ablehnungen war die Ausgabelänge null und der Ausgabepuffer genullt. Im Entwicklungsmodus bestanden 405 Einzelprüfungen. Für drei gültige Testtransaktionen verifizierten wir sechs Signaturen mit einer zweiten Implementierung. Die zusätzliche Freigabe im Produktionsbetrieb vor dem Zugriff auf den privaten Schlüssel haben wir in diesem PC-Test nicht ausgeführt. [Signierimplementierung](../firmware/source/src/wallet_signing.c) |
| **Windows-Helfer.** Wir veränderten eine Testsignatur. Den Updater prüften wir separat mit einer veränderten UF2-Datei, einem falschen vertrauenswürdigen Prüfschlüssel, einer zusätzlichen unsignierten Speicherseite und einer simulierten Abweichung beim Zurücklesen. | Der Signierhelfer wies die veränderte Signatur ab. Der Updater lehnte die veränderten, nicht vertrauenswürdigen oder erweiterten Dateien ab. Bei abweichendem Rückleseergebnis meldete er einen Fehler. Alle elf Tests des Updater-Kerns bestanden mit einem simulierten Gerät. [Signaturprüfung](../helpers/windows/app/transport/bitneryvo_sign.py) · [Updater-Tests](../helpers/windows/update_helper/tests/test_backend_core.py) |

Wir simulierten außerdem 27 Unterbrechungen beim Aktualisieren eines Wallet-Datensatzes. Dafür unterbrachen wir neun Ein-/Ausgabeschritte bei jeweils drei Schreiblängen. Alle Versuche ergaben `BW_VAULT_IO`, Schlüssel- und Nutzdatenpuffer waren anschließend genullt. In einer separaten Prüfung fanden wir sechs bekannte Klartextmerkmale im 768 Byte langen künstlichen Datensatz nicht wieder. Eine zweite Implementierung entschlüsselte ihn zum erwarteten Inhalt. Diese Prüfung erfasste nur diesen Datensatz.

Die öffentliche USB-Protokolltestsuite bestand 20.870 Einzelprüfungen mit synthetischen Eingaben. Die Zahlen zu Wallet-Speicher und Signierfreigabe stammen aus lokalen PC-Tests. [Öffentlicher Testlauf](../firmware/source/tests/run_tests.py)

## Grenzen dieser Prüfung

Wir haben die Tests selbst durchgeführt. Die Gerätebeobachtungen gelten für ein eingerichtetes Referenz-Wallet. Die Aussagen zu Speicherinhalten und genullten Puffern beruhen auf den PC-Tests. Die Widerstandsfähigkeit gegen physisches Schlüsselauslesen, Seitenkanal- und Störangriffe sowie 256 Bit physikalische Min-Entropie wurden in dieser Reihe nicht gemessen. Ein unabhängiges Audit des gesamten Geräts steht aus. Für den öffentlichen Quellcode und die signierte Firmware liegen getrennte Build-Nachweise vor. [Bedrohungsmodell](THREAT_MODEL.md) · [Build-Vergleich](BUILD.md) · [Unabhängige Prüfung](../SECURITY.md#independent-review)
