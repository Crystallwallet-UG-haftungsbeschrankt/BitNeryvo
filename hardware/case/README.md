# BitNeryvo Case

**Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**

Two-piece enclosure for the documented Waveshare RP2350-Touch-LCD-3.5 setup. The selected case geometry is available under **[CC BY 4.0](../../LICENSES/CC-BY-4.0.txt)**, including commercial reuse with attribution. Extension scripts retain **[Apache-2.0](../../LICENSE)**. See [LICENSING](LICENSING.md) for the exact scope.

## Choose a frame and rear cover

We physically fit-tested the R5 and R6 frames and the R3 and R4 rear covers on our module.

| File | Design |
| --- | --- |
| [Frame R5](extracted/rahmen-original.stl) | Original frame geometry. |
| [Rear cover R3](extracted/deckel-original.stl) | Original rear-cover geometry. |
| [Frame R6](candidate/01_Rahmen_R6_PASSPROBE.stl) | Adds a short display support on the SD side. |
| [Rear cover R4](candidate/02_Rueckdeckel_R4_PASSPROBE.stl) | Adds four screw supports. |
| [Frame extension source](candidate/01_Rahmen_R6_PASSPROBE.scad) · [Cover extension source](candidate/02_Rueckdeckel_R4_PASSPROBE.scad) | Parameterised additions to the imported base STLs; not the full original parametric source of R5/R3. |

Keep the `extracted/` and `candidate/` directories together when opening the SCAD files so the base meshes load.

## Printing and fit limits

Units are **millimetres**. Check the module revision before assembly. Choose your printer, material and print settings for your build. The original project names mention PETG, but we have not qualified a universal print profile or material. Inspect orientation, supports and the sliced result in your own slicer.

The R6 design adds a nominal 18 mm long, 1.2 mm thick support projecting 1.5 mm inward. R4 adds nominal 2.0 mm high ring supports with 4.0 mm outside diameter and 2.4 mm through-holes. These are design values; our fit tests do not establish universal installation clearances or a screw-length specification. Check board tolerances, material shrinkage and screw selection for your build.

Trial-fit the **unpowered** module without force. Do not stress the glass or use screw tension to compensate for an incorrect support height. Check all four supports, closure, buttons, USB and microSD access.

## Provenance and package boundaries

R5/R3 are our original case meshes. We built R6/R4 by adding supports to those meshes. A community module reference informed an earlier dimensional comparison: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step), with [CC BY-SA 4.0 provenance](https://www.matrixmole.com/otp-gadget/docs/case). We did not incorporate that enclosure geometry or include the reference, derived module parts or comparison scenes. The reference is not official Waveshare CAD.

The download provides four case meshes and two extension scripts. It does not provide a print profile or the module's CAD design.

## File verification

Our [manifest](MANIFEST.json) identifies the files, revisions, licences and mesh hashes. To verify a download, run the following command from the repository root with GNU Coreutils:

```sh
sha256sum --check hardware/case/SHA256SUMS
```

See the [hardware guide](../../docs/HARDWARE.md) for assembly information and the [CAD notes](../../docs/CAD_REVIEW.md) for mesh provenance.

## Attribution example

> BitNeryvo Case – Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. Geometry licensed under CC BY 4.0. Source: https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo. Changes: describe your modifications, or state that the geometry is unchanged.

Include a link to [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and retain supplied notices. Do not imply that modified or commercially supplied products are endorsed or certified by the project.
