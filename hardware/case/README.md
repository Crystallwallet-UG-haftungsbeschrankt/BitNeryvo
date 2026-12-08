# BitNeryvo enclosure

Download one frame and one rear cover for the [Waveshare RP2350-Touch-LCD-3.5](https://docs.waveshare.com/RP2350-Touch-LCD-3.5). Both STL files use millimetres. Import them into your slicer at 100% scale.

| Part | Download | Fit |
| --- | --- | --- |
| Frame R9 | [Download STL](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/raw/refs/heads/main/hardware/case/models/frame-r9.stl) · [View model](models/frame-r9.stl) | Two opposing ledges support the display glass. We checked the frame against the 56 solids in the reference module, the R4 cover and the sliced toolpaths. Physical fit of R9 is unconfirmed. |
| Rear cover R4 | [Download STL](https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/raw/refs/heads/main/hardware/case/models/rear-cover-r4.stl) · [View model](models/rear-cover-r4.stl) | Four screw supports line up with the module mounts. We physically fit-tested this cover. |

## Printing and assembly

1. Place the frame display-side down and the cover outer-face down. We sliced each part separately for a Creality K2 with a 0.4 mm nozzle, PETG, three wall lines and a nominal layer height of 0.16 mm. Our trial settings use 260 °C at the nozzle and 75 °C at the bed. Check the temperature range on your spool before using those settings.
2. Use supports under the frame's overhangs. After printing, remove the temporary supports under the two display ledges. Each permanent ledge is 18 mm long, 1.2 mm thick and projects 1.5 mm inward. The cover can be printed without supports.
3. With the module powered off, insert it board-first through the display opening. The ledges sit on the microSD side and directly opposite. Each extends 1.1 mm under the glass edge, with 0.2 mm nominal clearance. Check that the glass sits flush and that the side buttons, USB-C and microSD slot are accessible.
4. Seat the cover before tightening the screws. Its four ring supports are 2.0 mm high with 2.4 mm through-holes. If the cover rocks or the glass is under pressure, check the fit before tightening.

## Mounting screws

We used **four M2 × 6 mm metric machine screws** to secure the rear cover to the module. Insert one screw from the outside of the cover into each of the module's four M2 threaded mounts. The 6 mm length is measured from the underside of the head.

The R4 rear cover has a flat-bottomed recess for each screw head, nominally 4.3 mm in diameter and 1.2 mm deep. The following examples are matched to those dimensions. The Accu page identifies the correct NBK SSHS-M2-6 screw but marked it discontinued on 8 December 2026; check current availability before ordering.

| Example source | Screw head | Fit in the recess (nominal) |
| --- | --- | --- |
| [Accu · NBK SSHS-M2-6](https://accu-components.com/de/zylinderkopfschrauben-mit-extrem-niedriger-buchse/1007112-NBK-SSHS-M2-6) | Ultra-low head, 4.0 mm diameter, 1.1 mm high | Sits 0.1 mm below the cover surface. |
| [NormReich · M2 × 6 mm, sold individually](https://www.normreich.de/1x-Linsenkopfschraube-M2x6-ISO-7380-1-ISK-A2) | Button head, 3.4 mm diameter, 1.3 mm high | Projects 0.1 mm above the cover surface. |

Both options take a 1.3 mm hex key.

## Editing and verification

For a custom frame, use the [Python frame editor](models/frame-r9.py) with the R9 STL. For a different screw support height, open the [cover script](models/rear-cover-r4.scad) in OpenSCAD with the R4 STL in the same folder. The default settings use the published geometry. See the [CAD review](../../docs/CAD_REVIEW.md) for the fit checks and [hardware guide](../../docs/HARDWARE.md) for the module and parts list.

To change the frame ledges, install `numpy`, `trimesh` and `manifold3d` in a Python environment. Run `python frame-r9.py --help` from the `models` directory for dimensions and options. Write custom models to a separate file and check their clearance against your module.

The [manifest](MANIFEST.json) records the model revisions, triangle counts, checksums and test status. To verify the files, run the following command from the repository root:

```sh
sha256sum --check hardware/case/SHA256SUMS
```

## Attribution

BitNeryvo Case – Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. We license the geometry under [CC BY 4.0](../../LICENSES/CC-BY-4.0.txt) and the editing scripts under [Apache-2.0](../../LICENSE). See the [licence and attribution details](LICENSING.md).

We used a [community module reference from OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step) for the clearance checks. The authors document the reference under [CC BY-SA 4.0](https://www.matrixmole.com/otp-gadget/docs/case).
