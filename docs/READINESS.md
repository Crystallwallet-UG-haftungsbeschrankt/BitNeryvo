# Project status

| Area | Available today | Current limit |
| --- | --- | --- |
| Enclosure | We publish four [STL files and two OpenSCAD extensions](../hardware/case/README.md). Both frames (R5/R6) and both rear covers (R3/R4) fit our assembly in physical tests. | Print settings depend on the printer and material. |
| Firmware | The [signed RC5/E11 release](RELEASES.md) and [RC5 source](../firmware/README.md) are available. Full readback and operator-confirmed cold start, menu and first address passed on the provisioned reference wallet. | Full factory-new installation acceptance remains open; the post-startup rollback counter was not separately measured. |
| Installation | Our provisioned reference device accepts signed USB updates for its Legacy PT0 profile. | A factory-new board requires initial provisioning. |
| Windows apps | We provide [portable downloads and source](USER_NOTICE.md) for firmware updates, Sparrow export and USB signing. | The signing path supports mainnet BIP84 PSBTv0 transactions within the device's limits. |
| Security | We document our device, emulation and software tests by build. | Full physical entropy qualification, physical attack testing and an independent whole-device audit remain open. |

[Build requirements](BUILD.md) · [Installation](INSTALLATION.md) · [Test results](TESTING.md) · [Licences](LICENSING.md)
