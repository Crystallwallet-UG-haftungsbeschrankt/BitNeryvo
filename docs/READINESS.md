# Project status

| Area | Available today | Current limit |
| --- | --- | --- |
| Enclosure | We publish four [STL files and two OpenSCAD extensions](../hardware/case/README.md). Both frames (R5/R6) and both rear covers (R3/R4) fit our assembly in physical tests. | Screw selection and print settings depend on the build. |
| Firmware | We run **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`) on our provisioned wallet. | The complete public source and binary packages are unavailable. A clean build from published inputs and the licence mapping for all linked components remain open. |
| Installation | Our provisioned reference device accepts signed USB updates for its Legacy PT0 profile. | A first-time installer for factory-new boards is unavailable. |
| Windows helper | We provide [Python source and instructions](USER_NOTICE.md) for Sparrow export and USB signing. | The signing path supports mainnet BIP84 PSBTv0 transactions within the device's limits. |
| Security | We document our device, emulation and software tests by build. | Full physical entropy qualification, physical attack testing and an independent whole-device audit remain open. |

[Build requirements](BUILD.md) · [Installation](INSTALLATION.md) · [Test results](TESTING.md) · [Licences](LICENSING.md)
