"""Adjust only the two display shelves of the published R9 frame (mm).

Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
SPDX-License-Identifier: Apache-2.0
Imported frame: CC BY 4.0, same owner; see frame-r9.stl.license.

With default parameters the source STL is copied byte for byte. The changed
case requires numpy, trimesh and manifold3d and writes to --output only.
"""

import argparse
from io import BytesIO
from pathlib import Path
import shutil


SOURCE = Path(__file__).with_name("frame-r9.stl")


def box(md, lo, hi):
    import numpy as np

    return md.Manifold.cube(np.subtract(hi, lo)).translate(lo)


def solid(md, mesh):
    import numpy as np

    body = md.Manifold(
        md.Mesh64(
            np.ascontiguousarray(mesh.vertices, dtype=np.float64),
            np.ascontiguousarray(mesh.faces, dtype=np.uint64),
        )
    )
    if body.status() != md.Error.NoError or body.is_empty():
        raise ValueError("R9 source is not a valid closed mesh")
    return body


def bounded(value, low, high, name):
    if not low <= value <= high:
        raise ValueError(f"{name} must be between {low} and {high} mm")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--z-shift", type=float, default=0.0,
                        help="move both display shelves along Z (mm)")
    parser.add_argument("--length", type=float, default=18.0,
                        help="shelf X length, starting at x=-34 (mm)")
    parser.add_argument("--projection", type=float, default=1.5,
                        help="inward reach from each wall (mm)")
    parser.add_argument("--thickness", type=float, default=1.2,
                        help="shelf Z thickness (mm)")
    args = parser.parse_args()
    if args.output.resolve() == SOURCE.resolve():
        parser.error("--output must not overwrite frame-r9.stl")
    bounded(args.z_shift, -0.5, 0.5, "z-shift")
    bounded(args.length, 5.0, 24.0, "length")
    bounded(args.projection, 0.5, 2.5, "projection")
    bounded(args.thickness, 0.6, 2.0, "thickness")

    if (args.z_shift, args.length, args.projection, args.thickness) == (0, 18, 1.5, 1.2):
        shutil.copyfile(SOURCE, args.output)
        return

    import manifold3d as md
    import trimesh

    original = trimesh.load_mesh(SOURCE)
    frame = solid(md, original)
    # Remove just the 1.50 mm protrusions. Their 0.30 mm wall roots remain
    # within the unchanged frame. The replacement overlaps the wall by 0.30.
    old_shelves = (
        box(md, (-34.001, -30.90, -5.451), (-15.999, -29.399, -4.249))
        + box(md, (-34.001, 29.399, -5.451), (-15.999, 30.90, -4.249))
    )
    revised = frame - old_shelves
    z0 = -5.45 + args.z_shift
    for lo_y, hi_y in (
        (-31.20, -30.90 + args.projection),
        (30.90 - args.projection, 31.20),
    ):
        revised += box(md, (-34, lo_y, z0),
                       (-34 + args.length, hi_y, z0 + args.thickness))
    parts = sorted(revised.decompose(), key=lambda part: part.volume(), reverse=True)
    if not parts or sum(part.volume() for part in parts[1:]) > 0.001:
        raise ValueError("Adjusted frame is not one closed, connected volume")
    revised = parts[0]  # Discard sub-microlitre cutter-edge numerical splinters.
    if revised.status() != md.Error.NoError or revised.is_empty():
        raise ValueError("Adjusted frame is invalid")

    # All modified material must stay within the two shelf neighbourhoods.
    region = (
        box(md, (-34.01, -31.21, -5.96), (-9.99, -28.39, -2.94))
        + box(md, (-34.01, 28.39, -5.96), (-9.99, 31.21, -2.94))
    )
    changed_outside = ((frame - revised) + (revised - frame)) - region
    if changed_outside.volume() > 0.001:
        raise ValueError("Unexpected change outside the display shelves")

    output = revised.to_mesh64()
    mesh = trimesh.Trimesh(output.vert_properties[:, :3], output.tri_verts)
    mesh.vertices = mesh.vertices.astype("float32").astype("float64")
    mesh.merge_vertices()
    mesh.update_faces(mesh.nondegenerate_faces() & mesh.unique_faces())
    mesh.remove_unreferenced_vertices()
    if not mesh.is_watertight:
        mesh.fill_holes()
    if not mesh.is_volume or mesh.body_count != 1:
        raise ValueError(f"Exported frame is not one closed volume: "
                         f"watertight={mesh.is_watertight}, winding={mesh.is_winding_consistent}, "
                         f"bodies={mesh.body_count}, volume={mesh.volume}")
    data = mesh.export(file_type="stl")
    printed = trimesh.load_mesh(BytesIO(data), file_type="stl")
    if not printed.is_volume or printed.body_count != 1:
        raise ValueError("Reloaded STL is not one closed volume")
    exported = solid(md, printed)
    exported_outside = ((frame - exported) + (exported - frame)) - region
    if exported_outside.volume() > 0.001:
        raise ValueError("Reloaded STL changed geometry outside the display shelves")
    args.output.write_bytes(data)


if __name__ == "__main__":
    main()
