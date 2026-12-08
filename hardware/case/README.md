# BitNeryvo Case

**Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS**

Two-piece enclosure for the [Waveshare RP2350-Touch-LCD-3.5](https://docs.waveshare.com/RP2350-Touch-LCD-3.5). The case geometry is licensed under **[CC BY 4.0](../../LICENSES/CC-BY-4.0.txt)**, including commercial reuse with attribution. The extension scripts retain **[Apache-2.0](../../LICENSE)**. See [LICENSING](LICENSING.md) for scope and attribution requirements.

## Frames and rear covers

We physically fit-tested all four parts on our module: frames R5 and R6, and rear covers R3 and R4.

| File | Description |
| --- | --- |
| [Frame R5](extracted/rahmen-original.stl) | Original frame geometry. |
| [Rear cover R3](extracted/deckel-original.stl) | Original rear-cover geometry. |
| [Frame R6](candidate/01_Rahmen_R6_PASSPROBE.stl) | Adds a short display support on the microSD side. |
| [Rear cover R4](candidate/02_Rueckdeckel_R4_PASSPROBE.stl) | Adds four screw supports. |
| [Frame extension source](candidate/01_Rahmen_R6_PASSPROBE.scad) · [Cover extension source](candidate/02_Rueckdeckel_R4_PASSPROBE.scad) | Additions to the imported base STLs, not the complete original parametric source for R5/R3. |

Keep the `extracted/` and `candidate/` directories together when opening the SCAD files so their base meshes load.

## Mounting screws

We used **four M2 × 6 mm metric machine screws** to secure the rear cover to the module. Insert one screw from the outside of the cover into each of the module's four M2 threaded mounts. The 6 mm length is measured from the underside of the head.

Both rear covers have a flat-bottomed recess for each screw head, nominally 4.3 mm in diameter and 1.2 mm deep. The following examples are matched to those dimensions. The Accu page identifies the correct NBK SSHS-M2-6 screw but marked it discontinued on 8 December 2026; check current availability before ordering.

| Example source | Screw head | Fit in the recess (nominal) |
| --- | --- | --- |
| [Accu · NBK SSHS-M2-6](https://accu-components.com/de/zylinderkopfschrauben-mit-extrem-niedriger-buchse/1007112-NBK-SSHS-M2-6) | Ultra-low head, 4.0 mm diameter, 1.1 mm high | Sits 0.1 mm below the cover surface. |
| [NormReich · M2 × 6 mm, sold individually](https://www.normreich.de/1x-Linsenkopfschraube-M2x6-ISO-7380-1-ISK-A2) | Button head, 3.4 mm diameter, 1.3 mm high | Projects 0.1 mm above the cover surface. |

Both options take a 1.3 mm hex key.

## Printing and assembly

All dimensions are in **millimetres**. The R6 support is nominally 18 mm long, 1.2 mm thick, and projects 1.5 mm inward. R4 ring supports are nominally 2.0 mm high, 4.0 mm in outside diameter, with 2.4 mm through-holes.

Check the module revision and inspect the sliced parts using settings suitable for your printer and material. The original project names mention PETG; no universal material or print profile is qualified. Trial-fit the unpowered module without force. Check all four supports, closure, buttons, USB and microSD access. Do not stress the display glass or use screw tension to compensate for an incorrect support height.

## Provenance and package contents

R5/R3 are our original case meshes; R6/R4 add supports to them. A community module reference informed an earlier dimensional comparison: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step), documented under [CC BY-SA 4.0](https://www.matrixmole.com/otp-gadget/docs/case). We did not incorporate its enclosure geometry. The reference model, derived module parts and comparison scenes are not included; the reference is not official Waveshare CAD.

The download contains four case meshes and two extension scripts. It does not include a print profile or the module's CAD design.

## Verify the files

The [manifest](MANIFEST.json) lists file revisions, licences and mesh hashes. From the repository root, verify the package with GNU Coreutils:

```sh
sha256sum --check hardware/case/SHA256SUMS
```

See the [hardware guide](../../docs/HARDWARE.md) for assembly information and [CAD review](../../docs/CAD_REVIEW.md) for mesh provenance.

## Attribution example

> BitNeryvo Case – Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. Geometry licensed under CC BY 4.0. Source: https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo. Changes: describe your modifications, or state that the geometry is unchanged.

Link to [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and retain supplied notices. Do not imply that modified or commercially supplied products are endorsed or certified by the project.
