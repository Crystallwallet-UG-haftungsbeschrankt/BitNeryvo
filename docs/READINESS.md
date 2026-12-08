# Project status

| Area | Available today | Current limit |
| --- | --- | --- |
| Enclosure | We publish four [STL files and two OpenSCAD extensions](../hardware/case/README.md). Both frames (R5/R6) and both rear covers (R3/R4) fit our assembly in physical tests. | Print settings depend on the printer and material. |
| Firmware | The [signed RC5/E11 release](RELEASES.md) and [RC5 source](../firmware/README.md) are available. We checked the complete firmware region, cold start, main menu and first receiving address on our configured reference wallet. | Full factory-new installation acceptance remains open; the post-startup rollback counter was not separately measured. |
| Source verification | Our [build guide](BUILD.md) provides pinned Windows and Linux paths and an offline signed-image checker. Two local Windows builds matched each other. A local native WSL/Linux build matched their Nonsecure binary, entry point and all seven loadable ELF segments; its complete debug ELF differs. The historical public RC5 build passed a narrower component check. | Check the runs for the exact commit for hosted results. A strict comparison rejected the historical public build against the signed RC5 image. A complete public rebuild match and attestation of the existing RC5 download have not been established. |
| Installation | Our provisioned reference device accepts signed USB updates for its Legacy PT0 profile. | A factory-new board requires initial provisioning. |
| Windows apps | We provide [portable downloads and source](USER_NOTICE.md) for firmware updates, Sparrow export and USB signing. | The signing path supports mainnet BIP84 PSBTv0 transactions within the device's limits. |
| Security | We document our device, emulation and software tests by build. | Full physical entropy qualification, physical attack testing and an independent whole-device audit remain open. |

[Build requirements](BUILD.md) · [Installation](INSTALLATION.md) · [Test results](TESTING.md) · [Licences](LICENSING.md)
