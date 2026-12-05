# Firmware installation and recovery

The **RC5/E11 release** uses the Legacy PT0 flash layout and USB firmware updates. Its [SFDP capability checks](../firmware/FLASH-PROFILE.md) replace the historical RC4 single-ID restriction. The microSD slot supports public wallet export. Full new-device provisioning acceptance remains pending; no first installer is released.

## RC5 update on an already provisioned wallet

Use the [RC5 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) and the exact assets listed in [release verification](RELEASES.md). Download `BitNeryvo-FW1.2.3-RC5-FlashCompat-E11-DEV-download.zip` and `BitNeryvo-Firmware-Update-RC5-E11-Windows-x64.zip`. Check both ZIP hashes against `SHA256SUMS.txt`, extract each archive, start the RC5 updater and open the extracted firmware folder and select the file **`C-PRODUCTION.signed.uf2`**. The updater verifies the production signature, canonical RC5 image and connected device before asking for update confirmation. Keep the device connected until complete firmware-area readback succeeds.

There is no automatic firmware start. Decide separately before a normal cold boot: it can irreversibly raise rollback to E11. After starting, check the RC5 menu and your known receiving address on the device. Never enter your seed or storage password into the PC updater. This procedure updates a provisioned compatible device; it does not initialize a factory-new board.

**Deutsch:** Lade die beiden oben genannten RC5-ZIPs aus dem [RC5-Release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) und vergleiche ihre SHA-256-Werte mit `SHA256SUMS.txt`. Entpacke beide Archive, starte den RC5-Updater und wähle im entpackten Firmwareordner die Datei **`C-PRODUCTION.signed.uf2`**. Bestätige erst nach der Paket- und Geräteprüfung. Warte auf das vollständige Rücklesen. Ein normaler Kaltstart ist ein eigener Schritt und kann E11 dauerhaft setzen. Prüfe danach RC5-Menü und bekannte Empfangsadresse am Gerät. Gib keine Seedwörter oder Speicherpasswörter in den PC-Updater ein. Für fabrikneue Geräte ist dies keine Erstinstallation.

## Device compatibility

The DIY profile reads each board's public chip identifier from the ROM. It also checks the supported RP2350B revision, ROM version, flash and partitions. The persistent wallet requires a board provisioned for Secure Boot with debug access locked. A factory-new module still needs that setup. Our [signed RC5/E11 download](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) updates a board that already trusts our production signing key.

For an update on a provisioned device, match the module, flash layout and security profile to the signed image. Verify its signature with the trusted verification key and compare its checksum with the release manifest. Check the intended flash region before writing and compare its full contents with the signed image after transfer.

## Factory-new reference module

A new module can arrive with software already installed. We found contents different from our reference factory image on two unprovisioned modules. A full factory erase removes that software and all other flash data. Use the regular update path for an existing wallet.

**Deutsch:** Ein neues Modul kann mit vorinstallierter Software geliefert werden. Bei zwei noch unkonfigurierten Modulen wich der Flash-Inhalt von unserer Referenz-Werkssoftware ab. Ein vollständiges Löschen entfernt die Software und alle übrigen Flash-Daten. Verwende für ein bestehendes Wallet den normalen Updateweg.

The signed RC5/E11 update contains the wallet application. Before a new Waveshare RP2350-Touch-LCD-3.5 can run it as a protected wallet, the device needs our signed partition table, trusted public boot-key fingerprints, Secure Boot and locked debug access. These one-time settings persist across firmware updates. The updater checks them before it writes the application.

Check the flash capabilities before enabling Secure Boot. Our reference wallet has flash ID `204018`; a second Waveshare module reports `852018` with matching processor and ROM revisions. RC5 checks supported SFDP properties, not just manufacturer ID. Historical RC4 accepts only `204018`. The module name alone does not prove compatibility. Until first-installation acceptance is complete, leave new modules' security settings as supplied.

The complete first installation through to a protected cold start is still unverified. **We have not released a first-time installer.** The [signed RC5 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) updates an already configured, compatible wallet.

We verified RC5 on an unprovisioned `852018` module up to the firmware transfer. Following an interrupted erase, we confirmed that all 16 MiB were blank. In a supervised recovery session we wrote the signed partition table and RC5 application. The first MiB matched the signed package byte for byte, and the remaining 15 MiB were still blank. On a subsequent manual start the wallet displayed a security stop. We then read the public settings in BOOTSEL: Secure Boot and both debug locks were off, and the rollback floor was E0. RC5 requires these protections before opening the wallet. The [first-installer activation step](../tools/first-install-rc5/helpers/windows/first_install_commission/core.py) configures them once. A protected cold start remains unverified.

## Ersteinrichtung eines neuen Moduls

Das signierte RC5/E11-Update enthält die Wallet-Anwendung. Für den geschützten Betrieb braucht ein neues Waveshare RP2350-Touch-LCD-3.5 zusätzlich unsere signierte Partitionstabelle. Bei der Ersteinrichtung werden die Fingerabdrücke der vertrauenswürdigen öffentlichen Boot-Schlüssel im Chip hinterlegt, Secure Boot aktiviert und der Debug-Zugriff gesperrt. Diese Einstellungen gelten auch für spätere Updates. Der Windows-Updater prüft sie vor der Übertragung.

Prüfe die Flash-Eigenschaften vor dem Aktivieren von Secure Boot. Unser Referenz-Wallet hat die Kennung `204018`, das zweite Modul `852018`. RC5 prüft unterstützte SFDP-Eigenschaften; die Herstellerkennung allein reicht nicht. Historische RC4-Versionen akzeptieren nur `204018`. Bis zur vollständigen Erstinstallationsabnahme bleiben die Sicherheitseinstellungen neuer Module im Auslieferungszustand.

Die vollständige Erstinstallation bis zum geschützten Kaltstart steht noch aus. **Ein Erstinstaller ist noch nicht freigegeben.** Für ein bereits eingerichtetes, kompatibles Wallet gibt es das [signierte RC5-Update](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5).

Auf einem unkonfigurierten Modul mit Flash `852018` haben wir RC5 bis zur Firmwareübertragung geprüft. Nach einem unterbrochenen Löschlauf waren alle 16 MiB nachweislich leer. In einem beaufsichtigten Laborlauf haben wir die signierte Partitionstabelle und RC5 übertragen. Das erste MiB stimmte bytegenau mit dem Paket überein, die übrigen 15 MiB waren weiterhin leer. Beim anschließenden manuellen Start zeigte das Wallet einen Sicherheitsstopp. Danach haben wir in BOOTSEL den Gerätestatus gelesen. Secure Boot und beide Debug-Sperren waren aus, die Rollback-Stufe war E0. RC5 setzt diese Schutzfunktionen voraus, bevor sich das Wallet öffnen lässt. Der [Aktivierungsschritt im Erstinstaller](../tools/first-install-rc5/helpers/windows/first_install_commission/core.py) richtet sie einmalig ein. Der geschützte Kaltstart steht noch aus.

## First boot and recovery

A signed firmware image can permanently raise the RP2350's minimum rollback level on first boot. A normal start of signed RC5 can permanently raise the floor to E11, excluding older images below E11. Historical RC4 targeted E10 and RC3 targeted E9. See our [device test results](TESTING.md); the RC5 post-startup counter was not separately measured.

Firmware recovery requires an eligible image for the device's profile. Wallet recovery depends on your own complete backup, including the correct BIP39 passphrase if you use one. Verify the recovery process before relying on the device for funds.
