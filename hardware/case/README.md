# BitNeryvo Case

**Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**

Two-piece enclosure for the documented Waveshare RP2350-Touch-LCD-3.5 setup. The selected case geometry is available under **[CC BY 4.0](../../LICENSES/CC-BY-4.0.txt)**, including commercial reuse with attribution. Extension scripts retain **[Apache-2.0](../../LICENSE)**. See [LICENSING](LICENSING.md) for the exact scope.

## Choose the correct revision

| File | Revision and evidence |
| --- | --- |
| [Frame R5](extracted/rahmen-original.stl) | Existing geometry. The user confirmed the fit of their already assembled device; no new fit test was performed for this publication. |
| [Rear cover R3](extracted/deckel-original.stl) | Existing geometry with the same evidence boundary. |
| [Frame R6 — trial fit](candidate/01_Rahmen_R6_PASSPROBE.stl) | Adds a short display support on the SD side. **Not physically fit-tested; not an assembly-approved revision.** |
| [Rear cover R4 — trial fit](candidate/02_Rueckdeckel_R4_PASSPROBE.stl) | Adds four screw supports. **Not physically fit-tested; not an assembly-approved revision.** |
| [Frame extension source](candidate/01_Rahmen_R6_PASSPROBE.scad) · [Cover extension source](candidate/02_Rueckdeckel_R4_PASSPROBE.scad) | Parameterised additions to the imported base STLs; not the full original parametric source of R5/R3. |

“PASSPROBE” in the filenames means **trial fit**. Keep the extracted/ and candidate/ directory structure when opening the SCAD files so their imports resolve.

## Printing and fit limits

Units are **millimetres**. Obtain the module separately and check its actual revision before assembly. These STLs do not prescribe a printer, material, colour, temperature, layer height or print orientation. The original project names mention PETG, but no universal print profile or material qualification is provided. Inspect orientation, supports and the sliced result in your own slicer. There is no printer-control code in this package.

The R6 design adds a nominal 18 mm long, 1.2 mm thick support projecting 1.5 mm inward. R4 adds nominal 2.0 mm high ring supports with 4.0 mm outside diameter and 2.4 mm through-holes. These are design values, not a verified installation clearance or screw-length specification. Board tolerances, material shrinkage and the precise screws remain to be established.

Trial-fit the **unpowered** module without force. Do not stress the glass or use screw tension to compensate for an incorrect support height. Check all four supports, closure, buttons, USB and microSD access. A published mesh does not by itself establish the safety or suitability of the assembled device.

## Provenance and package boundaries

R5/R3 come from the supplied project case meshes. The recorded construction process for R6/R4 adds newly constructed supports and does not incorporate OTP Gadget case geometry. A community module reference was used for earlier dimensional comparison: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step), with [CC BY-SA 4.0 provenance](https://www.matrixmole.com/otp-gadget/docs/case). Neither that reference nor derived module parts or comparison scenes are included. It is not official Waveshare CAD.

Original Creality 3MF projects remain outside this download. No printer/filament profiles, absolute local paths, device information, manufacturer images, Blender scenes or GLB files are included. The module itself is not our design.

## Verification

[MANIFEST.json](MANIFEST.json) records each file's hash, input hash, revision and licence. [SHA256SUMS](SHA256SUMS) covers the package files and the exact licence texts, using paths relative to the repository root. R5/R3 binary STL meshes were converted to ASCII; every normal and vertex was compared and preserved exactly. R6/R4 STL files are byte-for-byte copies of the reviewed trial-fit meshes. STL structures, expected triangle counts, finite coordinates and SCAD imports were checked. Hashes detect changes relative to this publication; they do not prove a trusted download origin by themselves.

Earlier mesh checks found closed geometry, no zero-area faces and one connected component for each modified part. No new slicing, printing or physical fit test was performed. See [hardware status](../../docs/HARDWARE.md), [CAD review](../../docs/CAD_REVIEW.md), [risks](../../DISCLAIMER.md) and [provider information](../../IMPRESSUM.md).

## Attribution example

> BitNeryvo Case – Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. Geometry licensed under CC BY 4.0. Source: https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo. Changes: describe your modifications, or state that the geometry is unchanged.

Include a link to [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and retain supplied notices. Do not imply that modified or commercially supplied products are endorsed or certified by the project.
