# Project status

| Area | Available today | Current limit |
| --- | --- | --- |
| Enclosure | [R9 frame, R4 rear cover and editing scripts](../hardware/case/README.md). We checked R9 against the module model and physically fit-tested R4. | Physical fit of the R9 frame is unconfirmed. |
| Firmware | The [signed RC5/E11 release](RELEASES.md) and [RC5 source](../firmware/README.md) are available. We checked the complete firmware region, cold start, main menu and first receiving address on our configured reference wallet. | Full factory-new installation acceptance remains open; the post-startup rollback counter was not separately measured. |
| Source verification | Our [build guide](BUILD.md) provides pinned Windows and Linux paths and an offline signed-image checker. At the corrected PR revision, a local pinned Windows rebuild matched the unchanged signed RC5 image's 219,572 loaded bytes, 272 metadata bytes and 316 padding bytes. Earlier Windows/Linux consistency results belong to an earlier PR revision. | Record the exact reviewed PR commit and repeat checks after changes. The historical RC5 tag's source differs and failed the strict comparison. No GitHub production attestation of the existing RC5 download has been established. |
| Installation | Our provisioned reference device accepts signed USB updates for its Legacy PT0 profile. | A factory-new board requires initial provisioning. |
| Windows apps | We provide [portable downloads and source](USER_NOTICE.md) for firmware updates, Sparrow export and USB signing. | The signing path supports mainnet BIP84 PSBTv0 transactions within the device's limits. |
| Security | We document our device, emulation and software tests by build. | Full physical entropy qualification, physical attack testing and an independent whole-device audit remain open. |

[Build requirements](BUILD.md) · [Installation](INSTALLATION.md) · [Test results](TESTING.md) · [Licences](LICENSING.md)
