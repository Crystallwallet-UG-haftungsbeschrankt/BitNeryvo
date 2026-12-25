# Firmware installation and recovery

We provide a USB updater for **configured, compatible BitNeryvo wallets** with the Legacy PT0 layout. RC5 uses [SFDP capability checks](../firmware/FLASH-PROFILE.md). The microSD option is for public wallet export. For a new board, including a board running a demo, our [first-installation status](#factory-new-reference-module) applies.

## RC5 update on an already provisioned wallet

[Windows x64 · Downloads](USER_NOTICE.md#downloads) · [RC5 · SHA-256](RELEASES.md#rc5--e11) · [First boot and recovery / Kaltstart und Wiederherstellung](#first-boot-and-recovery)

**Deutsch**

1. Ich prüfe meine Offline-Sicherung einschließlich einer eventuell verwendeten BIP39-Passphrase. Wiederherstellungswörter und Passwörter bleiben außerhalb des Updaters.
2. Ich vergleiche die Prüfsummen von Firmware und Updater mit `SHA256SUMS.txt` aus dem RC5-Release und entpacke beide ZIPs in getrennte Ordner. In `BitNeryvo-Firmware-Update.exe` wähle ich **Signierte Update-Datei wählen** und öffne `C-PRODUCTION.signed.uf2` aus dem Firmwareordner.
3. Nur das vorgesehene Wallet ist per USB angeschlossen. Ich halte **USB BOOT** gedrückt, drücke kurz **RESET** und lasse **USB BOOT** los. Mit **Paket und Gerät prüfen** lasse ich den Helfer die signierte Firmware und die Gerätekonfiguration vergleichen.
4. Ich gleiche die Gerätekennung und die angezeigte Mindeststufe mit meinem Wallet ab. Für das Ziel **E11** wähle ich **Übertragung bestätigen** und gebe die angezeigte Bestätigung ein. Bis zum Ergebnis lasse ich USB angeschlossen und drücke keinen Reset.

**English**

1. I check my offline backup, including my BIP39 passphrase if I use one. I keep recovery words and passwords out of the updater.
2. I compare the firmware and updater ZIP hashes with `SHA256SUMS.txt` from the RC5 release and extract them to separate folders. In `BitNeryvo-Firmware-Update.exe` I choose **Select signed update file** and open `C-PRODUCTION.signed.uf2` from the firmware folder.
3. I connect only the intended wallet over USB. I hold **USB BOOT**, press and release **RESET**, then release **USB BOOT**. **Check package and device** verifies the signed firmware and device configuration.
4. I check the device ID and current minimum firmware level against my wallet. For target **E11** I choose **Confirm transfer** and enter the displayed confirmation. I keep USB connected and avoid resetting the wallet until the result appears.

## First boot and recovery

![Bei unklarem Schreibstatus starte ich weder das Gerät noch die Übertragung neu. If the write status is unknown I neither reboot nor retry.](diagrams/update.svg)

**Deutsch** · Bei **Prüfung gesperrt** vor dem Schreiben behebe ich die angezeigte Ursache und prüfe Datei und Gerät erneut. Bei **Schreibstatus unklar**, einem Abbruch nach möglichem Schreibbeginn oder einem fehlgeschlagenen Vergleich lasse ich das Gerät angeschlossen. Ich starte weder das Wallet noch die Übertragung neu und hole fachliche Hilfe zur Wiederherstellung.

Erst nach vollständigem, erfolgreichem Rücklesen und Vergleichen entscheide ich über den Kaltstart. **Der erste normale Start kann E11 dauerhaft setzen. Ältere Firmware unter E11 startet danach nicht mehr.** Wenn ich fortfahre, trenne ich USB kurz und verbinde das Wallet ohne Tastendruck wieder. Nach dem Entsperren prüfe ich die RC5-Version und meine bekannte erste Empfangsadresse am Gerät.

**English** · If I see **Check blocked** before writing, I resolve the cause and check the file and device again. If I see **Write status unknown**, if writing may have been interrupted or if the comparison fails, I leave the device connected. I avoid rebooting or retrying and seek expert recovery help.

Only after **Transfer and full readback verified** do I decide whether to restart. **The first normal boot can permanently set the minimum level to E11. Firmware below E11 will then stop booting.** If I proceed, I unplug and reconnect USB without pressing a button. After unlocking I check the RC5 version and my known first receive address on the device.

Firmware recovery requires an eligible image for the device profile. For wallet recovery I need my complete backup, including the correct BIP39 passphrase if I used one. Our [test record](TESTING.md) documents the RC5 checks. We did not separately measure the post-startup counter.

## Device compatibility

The DIY profile reads each board's public chip identifier from the ROM. It also checks the supported RP2350B revision, ROM version, flash and partitions. The persistent wallet requires a board provisioned for Secure Boot with debug access locked. A factory-new module still needs that setup. Our [signed RC5/E11 download](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) updates a board that already trusts our production signing key.

## Factory-new reference module

A new module can arrive with software already installed. We found contents different from our reference factory image on two unprovisioned modules. A full factory erase removes that software and all other flash data. For a configured wallet I use the regular update path.

**Deutsch:** Ein neues Modul kann mit vorinstallierter Software geliefert werden. Bei zwei noch unkonfigurierten Modulen wich der Flash-Inhalt von unserer Referenz-Werkssoftware ab. Ein vollständiges Löschen entfernt die Software und alle übrigen Flash-Daten. Für ein eingerichtetes Wallet nutze ich den normalen Updateweg.

The signed RC5/E11 update contains the wallet application. Before a new Waveshare RP2350-Touch-LCD-3.5 can run it as a protected wallet, the device needs our signed partition table, trusted public boot-key fingerprints, Secure Boot and locked debug access. These one-time settings persist across firmware updates. The updater checks them before it writes the application.

We check the flash capabilities before enabling Secure Boot. Our reference wallet has flash ID `204018`; a second Waveshare module reports `852018` with matching processor and ROM revisions. RC5 checks supported SFDP properties, not just manufacturer ID. Historical RC4 accepts only `204018`. The module name alone does not prove compatibility. Until first-installation acceptance is complete, I leave the security settings of new modules as supplied.

The complete first installation through to a protected cold start is still unverified. **We have not released a first-time installer.** The [signed RC5 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) updates an already configured, compatible wallet.

We verified RC5 on an unprovisioned `852018` module up to the firmware transfer. Following an interrupted erase, we confirmed that all 16 MiB were blank. In a supervised recovery session we wrote the signed partition table and RC5 application. The first MiB matched the signed package byte for byte, and the remaining 15 MiB were still blank. On a subsequent manual start the wallet displayed a security stop. We then read the public settings in BOOTSEL: Secure Boot and both debug locks were off, and the rollback floor was E0. RC5 requires these protections before opening the wallet. The [first-installer activation step](../tools/first-install-rc5/helpers/windows/first_install_commission/core.py) configures them once. A protected cold start remains unverified.

## Ersteinrichtung eines neuen Moduls

Das signierte RC5/E11-Update enthält die Wallet-Anwendung. Für den geschützten Betrieb braucht ein neues Waveshare RP2350-Touch-LCD-3.5 zusätzlich unsere signierte Partitionstabelle. Bei der Ersteinrichtung werden die Fingerabdrücke der vertrauenswürdigen öffentlichen Boot-Schlüssel im Chip hinterlegt, Secure Boot aktiviert und der Debug-Zugriff gesperrt. Diese Einstellungen gelten auch für spätere Updates. Der Windows-Updater prüft sie vor der Übertragung.

Wir prüfen die Flash-Eigenschaften vor dem Aktivieren von Secure Boot. Unser Referenz-Wallet hat die Kennung `204018`, das zweite Modul `852018`. RC5 prüft unterstützte SFDP-Eigenschaften; die Herstellerkennung allein reicht nicht. Historische RC4-Versionen akzeptieren nur `204018`. Bis zur vollständigen Erstinstallationsabnahme bleiben die Sicherheitseinstellungen neuer Module im Auslieferungszustand.

Die vollständige Erstinstallation bis zum geschützten Kaltstart steht noch aus. **Ein Erstinstaller ist noch nicht freigegeben.** Für ein bereits eingerichtetes, kompatibles Wallet gibt es das [signierte RC5-Update](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5).

Auf einem unkonfigurierten Modul mit Flash `852018` haben wir RC5 bis zur Firmwareübertragung geprüft. Nach einem unterbrochenen Löschlauf waren alle 16 MiB nachweislich leer. In einem beaufsichtigten Laborlauf haben wir die signierte Partitionstabelle und RC5 übertragen. Das erste MiB stimmte bytegenau mit dem Paket überein, die übrigen 15 MiB waren weiterhin leer. Beim anschließenden manuellen Start zeigte das Wallet einen Sicherheitsstopp. Danach haben wir in BOOTSEL den Gerätestatus gelesen. Secure Boot und beide Debug-Sperren waren aus, die Rollback-Stufe war E0. RC5 setzt diese Schutzfunktionen voraus, bevor sich das Wallet öffnen lässt. Der [Aktivierungsschritt im Erstinstaller](../tools/first-install-rc5/helpers/windows/first_install_commission/core.py) richtet sie einmalig ein. Der geschützte Kaltstart steht noch aus.
