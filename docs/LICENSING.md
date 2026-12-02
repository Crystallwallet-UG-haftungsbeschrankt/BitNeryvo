# Licence allocation and rights

As of **2 December 2026**. This allocation preserves the existing Apache-2.0 decision and records the confirmed CC BY 4.0 decision for the four case geometries. It does not grant rights to unresolved images or third-party material, or claim a complete transfer of copyright to the company.

This repository contains documentation and the specifically identified [case package](../hardware/case/README.md). Firmware source, bootloaders, Windows programs and firmware binaries are not released by this documentation. The root licence text remains unchanged. The earlier local decision in `firmware/bitneryvo-rp2350-touch/LICENSING.txt`, dated 12 November 2026, covers the project's own software contributions in its stated directory, not every workspace file.

| Component | Allocation and limits |
| --- | --- |
| Own firmware and libraries | Apache-2.0 under the existing decision. Preserve copyright, NOTICE and `.license` files. Third-party components remain separate. |
| Bootloader, startup and update code | Own explicitly covered contributions use Apache-2.0. ROM, SDK boot code and third-party components retain their own rights. Establish the exact file allocation before releasing sources or binaries. |
| Windows helpers | The separate helper directory has its own existing Apache-2.0 allocation; the firmware-directory statement alone does not cover it. Separate public verification/update tools from internal manufacturer tools and verify file-level provenance, dependencies and notices before release. |
| SDKs and third-party libraries | See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). Mixed component licences remain applicable. |
| Documentation | Follow the existing repository licence and specific notices. Third-party illustrations, quoted material and manufacturer documents are not automatically original project documentation. |
| Case geometry and print files | **CC BY 4.0**, explicitly confirmed for the original frame R5 and back cover R3 and the R6/R4 trial-fit geometries. Attribution: **BitNeryvo Case – Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**. See [case licence allocation](../hardware/case/LICENSING.md) and [CAD review](CAD_REVIEW.md). |
| SCAD additions and case helper scripts | Existing Apache-2.0 headers cover script text. Imported CC BY 4.0 base meshes are not thereby relicensed under Apache; scripts are not automatically relicensed under CC. |
| Community module reference | OTP Gadget / Matrix Mole / Lapenas Solutions, CC BY-SA 4.0. Preserve provenance, changes and applicable Share-Alike obligations if distributing derivatives. Not official Waveshare CAD; not included in the case package. |
| Fonts and generated glyphs | Noto uses SIL OFL 1.1. Preserve the licence and provenance for derived assets. |
| Images, icons and portrait | Establish individual rights and redistribution permission separately. A software licence does not replace image or personality rights. |
| Sparrow icon | The user's reported permission for firmware-UI use is acknowledged. Document the scope and conditions of public asset/firmware redistribution; do not publish private correspondence. No certification or partnership is claimed. |
| BitNeryvo name and logo | Trademark and other identifier rights remain separate. Apache-2.0 does not grant a general trademark licence. |
| Waveshare module and manufacturer design | Purchased third-party hardware. Do not present it as an original project design or as licensed under the project's own licence. |

## Conditions for later packages

Every distributed file needs established provenance, applicable terms and required notices. A list of licence names does not replace the original texts required with distribution. Identify modifications as required by the relevant terms. For binaries, associate actual components, assets and runtime code with the specific build. The older third-party manifest does not by itself establish that allocation for the newer receive-QR build.

MIT, BSD and Apache components can generally be distributed together while retaining their respective conditions; OFL fonts and other mixed components require separate treatment. This is not a final compatibility determination for a source or binary package that has not yet been assembled. No additional prohibition on commercial use is introduced. The whole project is not described as fully open source until the necessary rights and materials are established.

## GPLv3 and Installation Information

No specific GPLv3 firmware component was identified in the firmware inventory reviewed here. The toolchain does contain GCC runtime terms requiring separate assessment. These do not establish that the firmware as a whole is GPLv3 without considering the Runtime Library Exception.

If a future package actually includes GPLv3 code, assess section 6, including Installation Information, for the actual distribution of any covered User Product. This depends on the distribution route, components and ability to install modified software. Possible approaches include a legally suitable separate component, a differently licensed replacement or an appropriate installation method; deciding requires the concrete facts. Production signing keys will not be published for this purpose, and security features will not be disabled without authorisation.

## Remaining release checks

1. **Before source/binary release:** complete a version-bound third-party inventory, original texts, build allocation and notices; resolve the Trezor revision and GCC/Newlib runtime allocation.
2. **Before asset redistribution:** document the Sparrow redistribution scope and image, portrait and logo rights.
3. **For the case package:** the user has confirmed rights and selected CC BY 4.0. Preserve exact file allocation and attribution. Physical R6/R4 fit testing and the limits of independent provenance verification remain separate; no repeated licence selection is required.
4. **Before Windows release:** select public files and dependencies and confirm their existing licence allocation.

## Sources and evidence limits

Reviewed on 2 December 2026: local licensing statements, `third-party-notices/manifest.json`, the RC2 publication review dated 1 December 2026, and the Nayuki headers/README in the current receive-QR source. The later case decision was explicitly confirmed by the user. It is not an independently verified chain-of-title certificate. Original licence texts were not rewritten.

- [Apache License 2.0, especially sections 4 and 6](https://www.apache.org/licenses/LICENSE-2.0), accessed 2 December 2026.
- [GPLv3, section 6](https://www.gnu.org/licenses/gpl-3.0.html) and [GCC Runtime Library Exception 3.1](https://www.gnu.org/licenses/gcc-exception-3.1.html): governing texts for the conditional assessment; no new GPLv3 conflict is asserted.
- [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and the [included original text](../LICENSES/CC-BY-4.0.txt): selected case-geometry licence.
- [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/): licence of the separate community reference identified in the provenance review.
