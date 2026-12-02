# Review of the case download

Status and source access: **2 December 2026**. This supplements the [compliance overview](COMPLIANCE.md) and [licence allocation](LICENSING.md). The user has confirmed **CC BY 4.0** for the four case geometries, including commercial use with attribution. Existing Apache-2.0 script licensing remains unchanged.

## Package and provenance

The package contains the frame R5 and back-cover R3 geometry extracted from the user-supplied Creality projects. The user confirmed the fit of their existing assembly. R6 adds a short display support; R4 adds four screw supports. These remain separate trial-fit designs without a confirmed physical fit test. Two SCAD scripts describe the additions and import the base STLs. Full original parametric design sources for R5/R3 are not part of this package.

The local package review checked the source meshes, known input hashes, expected STL structures/triangle counts, finite coordinates and resolvable relative SCAD imports. The base meshes are supplied as ASCII STL while preserving the original floating-point geometry values; this is a format conversion, not a byte-identical copy of the binary input. No new slicing, printing or assembly test was performed. Original 3MF printer profiles, absolute source paths, firmware, images, reference modules and comparison scenes are excluded. The public package consists of four STLs and two SCAD scripts, with documentation and licence notices.

The construction note records the use of the original meshes and newly designed supports, without importing OTP enclosure geometry. A community reference was used for dimensional and assembly comparison: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step). Its [upstream documentation](https://www.matrixmole.com/otp-gadget/docs/case) specifies CC BY-SA 4.0. Derived module models and comparison scenes contain third-party geometry and are excluded. This reference is not official Waveshare CAD.

A separate fit reference does not automatically impose Share-Alike on independently created enclosure parts. Actual incorporation of protected design elements would require a different assessment. The processing history is documented; this does not establish an independently verified, complete creation history for the supplied original meshes.

## Confirmed licence scope

The user confirmed the rights/licensing request and the explicitly explained CC BY 4.0 allocation with attribution:

**BitNeryvo Case – Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**

This records user authorisation, not an invented signature, DCO sign-off or independently verified transfer instrument. The previous request for a geometry-licence decision is resolved for the four identified meshes.

[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) permits commercial redistribution and adaptations subject to its conditions. Preserve appropriate attribution, licence and source references, existing notices and indications of changes. It does not impose Share-Alike on adaptations. Attribution does not require presenting a modified third-party build as an official company product or implying endorsement. Patent and trademark rights are not licensed by CC BY 4.0. Licensors can grant only rights they hold; the public licence is generally irrevocable. See the [unchanged licence text](../LICENSES/CC-BY-4.0.txt) and [file-level case allocation](../hardware/case/LICENSING.md).

The SCAD addition scripts and existing helper scripts retain **Apache-2.0** for their text. This does not automatically relicense imported meshes or complete STL outputs. Importing CC BY 4.0 geometry likewise does not automatically relicense the scripts or other project software under CC. No additional non-commercial restriction is introduced.

The separate community reference retains CC BY-SA 4.0. The confirmed CC BY 4.0 decision does not override third-party conditions. No reference geometry is distributed in this package.

## German law: distinctions reviewed

[Section 2 UrhG](https://www.gesetze-im-internet.de/urhg/__2.html) includes applied art and technical representations, subject to the requirement for a personal intellectual creation. This review does not classify every technical dimension as protected or the complete enclosure as unprotected.

[Section 29 UrhG](https://www.gesetze-im-internet.de/urhg/__29.html) distinguishes generally non-transferable authorship copyright from rights of use that may be granted. [Section 31 UrhG](https://www.gesetze-im-internet.de/urhg/__31.html) and, where applicable, [section 35 UrhG](https://www.gesetze-im-internet.de/urhg/__35.html) govern the relevant rights chain. Possession of a file, permission to print it or confirmed fit alone does not establish authority to offer a broad public licence. No complete transfer of authorship copyright to the company is claimed.

[Section 32(3) UrhG](https://www.gesetze-im-internet.de/urhg/__32.html) permits non-exclusive rights to be granted to everyone free of charge. Separate contractual and remuneration questions involving other contributors remain unaffected. No expiry of copyright under [section 64 UrhG](https://www.gesetze-im-internet.de/urhg/__64.html) is claimed for these recent files.

## Offering and European framework

The enacted new product liability legislation expressly includes digital manufacturing files containing functional information for automated production: [BGBl. 2026 I No. 321](https://www.recht.bund.de/bgbl/1/2026/321/VO.html). The transition rules documented in COMPLIANCE remain relevant. A printable enclosure dataset is therefore not treated as documentation without possible legal consequences. The FOSS exception for software is not automatically extended to digital manufacturing files. Publication before a cutoff date does not provide blanket protection for later versions.

The CRA dates and roles already reviewed require separate assessment for passive enclosure geometry, executable firmware and electronic kits. This case-file package is not represented as CRA-certified. Adding software, electronics or sales requires a renewed assessment of the actual offering. Neither a universal CE obligation for every CAD download nor a general exemption through DIY, free availability or voluntary support is claimed.

## Evidence limits

Official UrhG provisions and CC licence texts were checked on the date above. The current German/EU review in COMPLIANCE is reused. Contracts, transfer instruments and patent/design registers were not comprehensively investigated. The user has confirmed the rights and licence choice; independent provenance limitations and outstanding physical R6/R4 trial fitting remain. This is a documented review with specific limits, not comprehensive approval by legal counsel.
