# BitNeryvo

We develop this Bitcoin signing device at **Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS** in Stuttgart, Germany. We use a Waveshare RP2350-Touch-LCD-3.5, review transactions on its touchscreen and export public wallet data for Sparrow over USB or microSD.

## Firmware 1.2.3-RC4 DIY

Our DIY profile reads each compatible RP2350B board's own chip identifier. The protected wallet requires Secure Boot, locked debug access and the supported flash layout. We built RC4 for the RP2350 and tested the chip policy on the host. We verified the complete firmware area on our provisioned reference wallet after installing the signed RC4/E10 image. The device then started normally. First boot can permanently raise the rollback floor to E10.

[**Download signed firmware and Windows tools**](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) · [**Download RC4 DIY firmware sources (.zip)**](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-source.zip) · [Release and checksums](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4-diy-source) · [Browse the source](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/v1.2.3-rc4-diy-source/firmware)

## Build and use

- [Order the standard Waveshare module (SKU 33894) from Waveshare or Amazon.de](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/v1.2.3-rc4-diy-source/docs/HARDWARE.md#supported-reference-module).
- [Print the fit-tested R5/R6 frames and R3/R4 rear covers](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/tree/v1.2.3-rc4-diy-source/hardware/case). We license the geometry under CC BY 4.0.
- [Download our Windows x64 apps for firmware updates, Sparrow export and PSBT signing](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4). Signing a transaction requires confirmation on the device.
- [Read our project licence](LICENSE) and [third-party notices](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/v1.2.3-rc4-diy-source/THIRD_PARTY_NOTICES.md).

## Deutsch

Wir entwickeln BitNeryvo als Bitcoin-Signiergerät zum Selbstbau. **1.2.3-RC4 DIY** liest die individuelle Chipkennung jedes kompatiblen Moduls aus. Für den geschützten Walletbetrieb muss die Platine mit Secure Boot, gesperrtem Debug-Zugriff und passendem Speicherlayout eingerichtet sein. Wir haben RC4 für den RP2350 gebaut und die Erkennung am Rechner getestet. Wir haben die signierte Firmware auf unserem Referenzgerät installiert und den gesamten Firmwarebereich zurückgelesen. Das Wallet startete anschließend normal. Beim ersten normalen Start kann die Mindeststufe dauerhaft auf E10 steigen.

[**Signierte RC4-Firmware und Windows-Helfer**](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc4) · [RC4-Quellcode herunterladen](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/download/v1.2.3-rc4-diy-source/BitNeryvo-1.2.3-RC4-DIY-source.zip) · [Modul bei Waveshare oder Amazon.de bestellen](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/blob/v1.2.3-rc4-diy-source/docs/HARDWARE.md#supported-reference-module) · [Projektwebsite](https://crystallwalletug.com/bitneryvo/) · [Freiwillige Bitcoin-Spenden](SPENDEN.md)
