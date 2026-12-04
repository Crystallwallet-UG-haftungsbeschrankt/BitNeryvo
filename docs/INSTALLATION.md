# Firmware installation and recovery

The current checkout is the **RC5 source profile**, targeting E11 when signed. Its [SFDP capability checks](../firmware/FLASH-PROFILE.md) replace the historical RC4 single-ID restriction. This does not release a first installer or establish that arbitrary new modules are compatible. Full new-device provisioning acceptance remains pending. The RC4 package descriptions below apply only to those existing historical downloads.

Our **1.2.3-RC4 DIY** profile uses the Legacy PT0 flash layout and USB firmware updates. The microSD slot supports public wallet export.

## RC5 update on an already provisioned wallet

Use the [RC5 release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) and the exact assets listed in [release verification](RELEASES.md). Download `BitNeryvo-FW1.2.3-RC5-FlashCompat-E11-DEV-download.zip` and `BitNeryvo-Firmware-Update-RC5-E11-Windows-x64.zip`. Check both ZIP hashes against `SHA256SUMS.txt`, extract each archive, start the RC5 updater and select the firmware directory containing `C-PRODUCTION.signed.uf2`. The updater verifies the production signature, canonical RC5 image and connected device before asking for update confirmation. Keep the device connected until complete firmware-area readback succeeds.

There is no automatic firmware start. Decide separately before a normal cold boot: it can irreversibly raise rollback to E11. After starting, check the RC5 menu and your known receiving address on the device. Never enter your seed or storage password into the PC updater. This procedure updates a provisioned compatible device; it does not initialize a factory-new board.

**Deutsch:** Lade die beiden oben genannten RC5-ZIPs aus dem [RC5-Release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5) und vergleiche ihre SHA-256-Werte mit `SHA256SUMS.txt`. Entpacke beide Archive, starte den RC5-Updater und wähle den Firmwareordner mit `C-PRODUCTION.signed.uf2`. Bestätige erst nach der Paket- und Geräteprüfung. Warte auf das vollständige Rücklesen. Ein normaler Kaltstart ist ein eigener Schritt und kann E11 dauerhaft setzen. Prüfe danach RC5-Menü und bekannte Empfangsadresse am Gerät. Gib keine Seedwörter oder Speicherpasswörter in den PC-Updater ein. Für fabrikneue Geräte ist dies keine Erstinstallation.

## Device compatibility

The DIY profile reads each board's public chip identifier from the ROM. It also checks the supported RP2350B revision, ROM version, flash and partitions. The persistent wallet requires a board provisioned for Secure Boot with debug access locked. A factory-new module still needs that setup. Our [signed RC4/E10 download](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) is an update for a board that already trusts our production signing key.

For an update on a provisioned device, match the module, flash layout and security profile to the signed image. Verify its signature with the trusted verification key and compare its checksum with the release manifest. Check the intended flash region before writing and compare its full contents with the signed image after transfer.

## Factory-new reference module

The separate `852018` test module has unprovisioned public security settings, but its complete read-only 16 MiB scan found neither erased flash nor the approved factory demonstration image. The first-install candidate therefore blocks overwriting it. The owner wishes to preserve those contents. Do not equate unprovisioned security bits with an empty device; blank-board-to-E11 acceptance remains pending.

**Deutsch:** Das separate Testmodul mit Flash-Kennung `852018` hat noch unprovisionierte öffentliche Sicherheitseinstellungen. Der vollständige lesende Vergleich aller 16 MiB erkannte jedoch weder leeren Flash noch das freigegebene Werksdemo. Der Erstinstallationskandidat sperrt deshalb das Überschreiben. Der vorhandene Inhalt soll erhalten bleiben; die vollständige Abnahme vom leeren Gerät bis E11 bleibt offen.

Our signed RC4/E10 update contains the wallet application. Before a new Waveshare RP2350-Touch-LCD-3.5 can run it as a protected wallet, the device needs our signed partition table, trusted public boot-key fingerprints, Secure Boot and locked debug access. These one-time settings persist across firmware updates. The updater checks them before it writes the application.

Check the flash variant before enabling Secure Boot. Our reference wallet has flash ID `204018`. On a second Waveshare module we measured `852018`, even though the processor and ROM revisions matched. RC4 checks the flash ID when it opens wallet storage and accepts only `204018`. If your module reports `852018`, leave its security settings as supplied. The module name alone does not distinguish the two variants.

We verified the signatures on the RC4 application and its partition table. The complete first installation through to a protected cold start is still unverified. **We have not released a first-time installer.** Our [signed release](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) updates an already configured, compatible wallet.

On our separate test board, the flash compatibility check for **1.2.3-RC5** recognized the `852018` chip. This read-only check ran in RAM. A first installation of signed RC5 through to a protected cold start on a new module remains unverified.

## Ersteinrichtung eines neuen Moduls

Das signierte RC4/E10-Update enthält die Wallet-Anwendung. Für den geschützten Betrieb braucht ein neues Waveshare RP2350-Touch-LCD-3.5 zusätzlich unsere signierte Partitionstabelle. Bei der Ersteinrichtung werden die Fingerabdrücke der vertrauenswürdigen öffentlichen Boot-Schlüssel im Chip hinterlegt, Secure Boot aktiviert und der Debug-Zugriff gesperrt. Diese Einstellungen gelten auch für spätere Updates. Der Windows-Updater prüft sie vor der Übertragung.

Prüfe die Flash-Variante vor dem Aktivieren von Secure Boot. Unser Referenz-Wallet hat die Flash-Kennung `204018`. Auf einem zweiten Waveshare-Modul haben wir `852018` gemessen, obwohl Prozessor- und ROM-Revision übereinstimmen. RC4 prüft die Kennung beim Öffnen des Wallet-Speichers und akzeptiert ausschließlich `204018`. Zeigt dein Modul `852018`, lass die Sicherheitseinstellungen im Auslieferungszustand. Die beiden Varianten tragen dieselbe Modulbezeichnung.

Wir haben die Signaturen der RC4-Anwendung und der zugehörigen Partitionstabelle geprüft. Die vollständige Erstinstallation bis zum geschützten Kaltstart steht noch aus. **Ein Erstinstaller ist noch nicht freigegeben.** Für ein bereits eingerichtetes, kompatibles Wallet gibt es das [signierte RC4-Update](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4).

Auf unserer separaten Testplatine hat die Flash-Prüfung für **1.2.3-RC5** den Baustein `852018` erkannt. Die Prüfung lief im RAM und hat den Flash nur ausgelesen. Die Erstinstallation der signierten RC5 bis zum geschützten Kaltstart auf einem neuen Modul ist noch ungeprüft.

## First boot and recovery

A signed firmware image can permanently raise the RP2350's minimum rollback level on first boot. Our signed RC3 reference image targets E9 and accepts only our enrolled reference wallet. A normal start of signed RC4 can permanently raise the floor to E10, which excludes older images below E10. See our [device test results](TESTING.md).

Firmware recovery requires an eligible image for the device's profile. Wallet recovery depends on your own complete backup, including the correct BIP39 passphrase if you use one. Verify the recovery process before relying on the device for funds.
