# Case CAD and fit

Our [case download](../hardware/case/README.md) contains two frame revisions (R5 and R6) and two rear-cover revisions (R3 and R4). We physically fit-tested all four parts with our assembly. A fit test of our parts does not establish a universal fit for other board revisions, printers, materials or screws, and it is not product-safety certification.

R5 and R3 came from our Creality projects. We converted their binary STL meshes to ASCII while preserving every normal and vertex. R6 adds a short display support to R5; R4 adds four screw supports to R3. Their SCAD scripts import the base STLs and describe only these additions. We do not have complete original parametric source files for R5 and R3 in this download.

We checked the STL structures, expected triangle counts, finite coordinates and SCAD imports. Mesh checks found closed geometry, no zero-area faces and one connected component for each modified part. The [manifest](../hardware/case/MANIFEST.json) and [checksums](../hardware/case/SHA256SUMS) identify the published files. Our physical fit tests and mesh checks do not specify a print profile or replace inspection of a new assembly.

We used a community module reference for an earlier dimensional comparison: [OTP Gadget / Matrix Mole / Lapenas Solutions](https://github.com/matrix-mole/otp-gadget/blob/0e7c8e4f19b510553d02a1a7efe6943357558441/case-design/Case.step). Its [documentation](https://www.matrixmole.com/otp-gadget/docs/case) identifies CC BY-SA 4.0. We did not incorporate its enclosure geometry into our case meshes. We do not include the reference model, derived module models or comparison scenes. The reference is not official Waveshare CAD.

We offer the four case meshes under [CC BY 4.0](../hardware/case/LICENSING.md). The two SCAD extension scripts retain Apache-2.0 for their script text. The case licence does not cover third-party module geometry, other project software, patents or trademarks. See the [full licence allocation](../hardware/case/LICENSING.md) and [risk information](../DISCLAIMER.md).
