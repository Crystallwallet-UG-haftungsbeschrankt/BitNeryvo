// Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
// SPDX-License-Identifier: Apache-2.0
// Imported base geometry: CC-BY-4.0; see ../LICENSING.md.
// Additive modification of the supplied R3 cover. Millimetres.
// Nominal height from the CAD assembly; verify with a trial print before release.
// The original screw bores and head recesses are preserved.
support_height = 2.00;
support_outer_diameter = 4.00;
through_diameter = 2.40;
$fn=96;
assert(support_height > 0 && support_height <= 4);
union() {
    import("../extracted/deckel-original.stl", convexity=10);
    for (x=[-36,36], y=[-24.25,24.25])
        translate([x,y,0.30])
            difference() {
                cylinder(h=support_height+0.10,d=support_outer_diameter);
                translate([0,0,-0.01]) cylinder(h=support_height+0.12,d=through_diameter);
            }
}
