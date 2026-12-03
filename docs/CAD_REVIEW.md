# Case CAD and fit

Our [case download](../hardware/case/README.md) contains two frame revisions (R5/R6) and two rear-cover revisions (R3/R4). We physically fit-tested all four parts with our assembly. This does not establish fit for other board revisions, printers, materials or screws, or certify product safety.

R5/R3 came from our Creality projects. We converted their binary STL meshes to ASCII, preserving every normal and vertex. R6 adds a short display support to R5; R4 adds four screw supports to R3. Their SCAD scripts import the base STLs and describe only these additions; complete original parametric sources for R5/R3 are not included.

We checked STL structure, expected triangle counts, finite coordinates and SCAD imports. Mesh checks found closed geometry, no zero-area faces and one connected component for each modified part (R6 and R4). The [manifest](../hardware/case/MANIFEST.json) and [checksums](../hardware/case/SHA256SUMS) identify the published files. Mesh checks and physical fit tests do not specify a print profile; inspect each new assembly.

A community module reference informed an earlier dimensional comparison: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step). Its [documentation](https://www.matrixmole.com/otp-gadget/docs/case) identifies CC BY-SA 4.0. We did not incorporate its enclosure geometry. The reference model, derived module models and comparison scenes are not included; it is not official Waveshare CAD.

The four case meshes are offered under [CC BY 4.0](../hardware/case/LICENSING.md); the two SCAD extension scripts retain Apache-2.0 for their script text. These licences do not cover third-party module geometry, other project software, patents or trademarks. See [licence allocation](../hardware/case/LICENSING.md) and [risk information](../DISCLAIMER.md).
