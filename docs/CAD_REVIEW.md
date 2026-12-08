# Case CAD and fit

## Frame R9

We compared the R9 frame with the 56 solids in the reference module, including the display glass, board and connectors. Both display ledges extend 1.1 mm under the edge of the glass, with 0.2 mm nominal clearance. We checked the board-first insertion path from the display opening and the position of the R4 cover. We found no solid interference in the nominal assembly.

In the K2 slice, support paths run under both ledges and perimeter paths form each ledge. Physical fit and retention under finger pressure still need testing on a printed R9 frame.

## Rear cover R4

We physically fit-tested this cover on our reference module. Its four screw supports align with the module mounts. The [case guide](../hardware/case/README.md) lists the screw dimensions and how to check the assembled fit.

## Models and reference

The [manifest](../hardware/case/MANIFEST.json) records the triangle counts and SHA-256 digests. The R9 ASCII STL preserves the vertices, normals and triangle order of the sliced frame. R4 retains its previously published file checksum.

The dimensions we compared come from the [OTP Gadget module assembly by Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step). The authors describe their reference under [CC BY-SA 4.0](https://www.matrixmole.com/otp-gadget/docs/case). Our published enclosure meshes and scripts have their own [licence notices](../hardware/case/LICENSING.md).
