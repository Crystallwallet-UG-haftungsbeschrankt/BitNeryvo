// Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
// SPDX-License-Identifier: Apache-2.0
// Imported base geometry: CC-BY-4.0; see ../LICENSING.md.
// Additive modification of the supplied R5 frame. Millimetres.
// CAD-based trial fit, not physically approved. Module reference is separately
// credited in ../README.md; it is not incorporated into this mesh.
// Front is negative Z. Nominal glass underside Z=-5.65; clearance 0.20.
glass_clearance = 0.20;
support_length = 18.0;
support_thickness = 1.20;
support_projection = 1.50;
assert(glass_clearance >= 0 && glass_clearance <= 0.5);
union() {
    import("../extracted/rahmen-original.stl", convexity=10);
    // SD side: Y negative. 0.30 mm connection into the existing wall.
    translate([-34.0, -31.20, -5.65 + glass_clearance])
        cube([support_length, support_projection + 0.30, support_thickness]);
}
