// Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
// SPDX-License-Identifier: Apache-2.0
// Script: Apache-2.0. Imported R4 cover geometry: CC BY 4.0, same owner;
// see rear-cover-r4.stl.license and ../LICENSING.md. All dimensions in mm.
// Zero changes import the published R4 mesh without rebuilding its geometry.

support_height = 2.00; // R4 ring top is z=0.30+height+0.10.
assert(support_height >= 0.5 && support_height <= 4.0);
$fn = 96;

module published_cover() {
    import("rear-cover-r4.stl", convexity=10);
}

module old_ring_cutouts() {
    // Only the four raised R4 rings are removed above the cover face z=0.40.
    // The cover plate, through holes, and screw recesses stay in the STL.
    for (x=[-36,36], y=[-24.25,24.25])
        translate([x,y,0.40])
            cylinder(h=2.01, d=4.01);
}

module new_rings() {
    for (x=[-36,36], y=[-24.25,24.25])
        translate([x,y,0.30])
            difference() {
                cylinder(h=support_height+0.10, d=4.00);
                translate([0,0,-0.01])
                    cylinder(h=support_height+0.12, d=2.40);
            }
}

if (support_height == 2.00)
    published_cover();
else
    union() {
        difference() {
            published_cover();
            old_ring_cutouts();
        }
        new_rings();
    }
