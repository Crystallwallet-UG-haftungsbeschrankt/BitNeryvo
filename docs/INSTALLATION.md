# Firmware installation and recovery

Our **1.2.3-RC4 DIY** profile uses the Legacy PT0 flash layout and USB firmware updates. The microSD slot supports public wallet export.

## Device compatibility

The DIY profile reads each board's public chip identifier from the ROM. It also checks the supported RP2350B revision, ROM version, flash and partitions. The persistent wallet requires a board provisioned for Secure Boot with debug access locked. A factory-new module still needs that setup. Our [signed RC4/E10 download](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) is an update for a board that already trusts our production signing key.

For an update on a provisioned device, match the module, flash layout and security profile to the signed image. Verify its signature with the trusted verification key and compare its checksum with the release manifest. Check the intended flash region before writing and compare its full contents with the signed image after transfer.

## Factory-new reference module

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
