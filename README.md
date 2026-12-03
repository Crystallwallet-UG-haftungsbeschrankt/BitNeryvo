# BitNeryvo

We develop this Bitcoin signing device at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS** in Stuttgart, Germany. We use a Waveshare RP2350-Touch-LCD-3.5, review transactions on its touchscreen and export public wallet data for Sparrow over USB or microSD.

## Firmware 1.2.3-RC4 DIY

Our DIY profile reads each compatible RP2350B board's own chip identifier. The protected wallet requires Secure Boot, locked debug access and the supported flash layout. We built RC4 for the RP2350 and tested the chip policy on the host. Device acceptance is pending. The current download contains source code.

[**Download RC4 DIY firmware sources (.zip)**](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-source.zip) · [Release and checksums](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source) · [Browse the source](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/v1.2.3-rc4-diy-source/firmware)

## Build and use

- [Order the standard Waveshare module (SKU 33894) from Waveshare or Amazon.de](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/v1.2.3-rc4-diy-source/docs/HARDWARE.md#supported-reference-module).
- [Print the fit-tested R5/R6 frames and R3/R4 rear covers](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/v1.2.3-rc4-diy-source/hardware/case). We license the geometry under CC BY 4.0.
- [Download our Windows apps for Sparrow export and PSBT signing](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v0.1.0-rc2-windows-helpers). Signing a transaction requires confirmation on the device.
- [Read our project licence](LICENSE) and [third-party notices](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/v1.2.3-rc4-diy-source/THIRD_PARTY_NOTICES.md).

## Deutsch

Wir entwickeln BitNeryvo als Bitcoin-Signiergerät zum Selbstbau. **1.2.3-RC4 DIY** liest die individuelle Chipkennung jedes kompatiblen Moduls aus. Für den geschützten Walletbetrieb muss die Platine mit Secure Boot, gesperrtem Debug-Zugriff und passendem Speicherlayout eingerichtet sein. Wir haben RC4 für den RP2350 gebaut und die Erkennung am Rechner getestet. Der Gerätetest steht aus.

[RC4-Quellcode herunterladen](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-source.zip) · [Modul bei Waveshare oder Amazon.de bestellen](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/v1.2.3-rc4-diy-source/docs/HARDWARE.md#supported-reference-module) · [Projektwebsite](https://crystallwalletug.com/bitneryvo/) · [Freiwillige Bitcoin-Spenden](SPENDEN.md)
