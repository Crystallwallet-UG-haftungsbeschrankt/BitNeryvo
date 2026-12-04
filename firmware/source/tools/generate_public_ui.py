# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Generate RC5 UI headers in an isolated source copy from reviewed inputs."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

import PIL
from PIL import Image


EXPECTED = {
    "boot.png": "3966240de16a769f0f26f659f008495d722defdf1f97139ace6237db45d16400",
    "portrait.png": "3da3def0f2c38aaa9c57d831c23d03fc3e247d62ebcb643c425e6a7f8876346e",
    "emblem.png": "8a34917d8f1c974e93ec84bad366e5719cbad16bd3d57a1fd10e2752e9d65fb2",
    "sparrow-icon.png": "44522b198523f973316d339a8246bca2ef9a174d767bfedb551c952f63b57f44",
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def checked(path, expected):
    actual = sha(path)
    if actual != expected:
        raise ValueError(f"SHA-256 mismatch: {path.name}: {actual}")
    return actual


def emblem_header(source, destination):
    """The legacy 46x51 emblem is used by a separate UI profile."""
    image = Image.open(source).convert("RGBA")
    if image.size != (46, 51):
        raise ValueError("emblem must be 46 x 51")
    canvas = Image.new("RGB", image.size)
    canvas.paste(image, mask=image.getchannel("A"))
    bits = [int(max(pixel) > 80) for pixel in canvas.get_flattened_data()]
    bits += [0] * (-len(bits) % 8)
    data = [sum(bits[i + j] << (7 - j) for j in range(8)) for i in range(0, len(bits), 8)]
    lines = [
        "/* Derived from artwork/interface/emblem.png, CC BY 4.0. */",
        "#ifndef BW_BRAND_EMBLEM_H", "#define BW_BRAND_EMBLEM_H", "#include <stdint.h>",
        "#define BW_BRAND_WIDTH 46u", "#define BW_BRAND_HEIGHT 51u",
        "static const uint8_t bw_brand_emblem_bits[306] = {",
    ]
    lines += ["    " + ", ".join(f"0x{x:02x}" for x in data[i:i+12]) + "," for i in range(0, len(data), 12)]
    destination.write_bytes("\n".join(lines + ["};", "#endif", ""]).encode("ascii"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--artwork-dir", type=Path, required=True)
    parser.add_argument("--sparrow-png", type=Path, required=True,
                        help="Local official upstream sparrow-icon.png; never add it to this repository")
    parser.add_argument("--out-dir", type=Path, required=True,
                        help="assets directory of an isolated build source copy")
    args = parser.parse_args()
    if PIL.__version__ != "13.0.0":
        parser.error(f"Pillow 13.0.0 required for RC5 pixel identity; found {PIL.__version__}")
    assets = args.out_dir.resolve()
    script_assets = Path(__file__).resolve().parents[1] / "assets"
    if assets == script_assets:
        parser.error("--out-dir cannot be the original source/assets directory")
    premium = assets / "premium"
    if not (assets / "generate_premium.py").is_file():
        parser.error("--out-dir must point to a copy of firmware/source/assets")
    sources = {name: args.artwork_dir / name for name in ("boot.png", "portrait.png", "emblem.png")}
    sources["sparrow-icon.png"] = args.sparrow_png
    digests = {name: checked(path, EXPECTED[name]) for name, path in sources.items()}
    premium.mkdir(exist_ok=True)
    for original, local in (("portrait.png", "teddysolutions-original.png"),
                            ("emblem.png", "emblem-original.png"),
                            ("sparrow-icon.png", "sparrow-original.png")):
        shutil.copyfile(sources[original], premium / local)
    shutil.copyfile(sources["boot.png"], assets / "brand_boot_user.png")
    subprocess.run([sys.executable, str(assets / "generate_brand_boot.py")], check=True, cwd=assets)
    subprocess.run([sys.executable, str(assets / "generate_premium.py")], check=True, cwd=assets)
    subprocess.run([sys.executable, str(assets / "pack_glyph_metrics.py")], check=True, cwd=assets)
    emblem_header(sources["emblem.png"], assets / "brand_emblem_46x51.h")
    outputs = {name: sha(assets / name) for name in
               ("brand_boot_user_288.h", "bw_premium_assets.h", "bw_packed_visuals.h", "brand_emblem_46x51.h")}
    for name, expected in {
        "brand_boot_user_288.h": "ea8b4b2b30f338c915c93c64e05b6adf685370b9ab4a8e01a28b4bd4588b048c",
        "bw_premium_assets.h": "42381cd5adc68b9476b2173755f765a502ede4f2a90fa6ef21fb24995f4fd221",
        "bw_packed_visuals.h": "c43d66eb42a1600be6ae8232b7a2222a1a73c0d62c19485c0dbf6c1a4cfe40c4",
    }.items():
        if outputs[name] != expected:
            raise ValueError(f"RC5 UI output differs: {name}: {outputs[name]}")
    print(json.dumps({"input_sha256": digests, "generated_sha256": outputs}, indent=2))


if __name__ == "__main__":
    main()
