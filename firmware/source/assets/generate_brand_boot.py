# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Derive a 288px palette copy for the fixed 4bpp UI canvas.

The source PNG stays byte-for-byte unchanged. Run from the repository root with
Pillow installed; this is an asset conversion, not an image redesign.
"""

from pathlib import Path
from PIL import Image
import hashlib

root = Path(__file__).resolve().parent
source = root / "brand_boot_user.png"
target = root / "brand_boot_user_288.h"
expected = "3966240de16a769f0f26f659f008495d722defdf1f97139ace6237db45d16400"
assert hashlib.sha256(source.read_bytes()).hexdigest() == expected

palette = (
    0x0000, 0x0822, 0x10A3, 0x4A49, 0xFFFF, 0xB596, 0xFD20, 0x4E9F,
    0x3E27, 0xF9A4, 0xF800, 0x07E0, 0x07FF, 0x001F, 0xF81F, 0x8410,
)


def rgb565_rgb(value: int) -> tuple[int, int, int]:
    r = (value >> 11) & 31
    g = (value >> 5) & 63
    b = value & 31
    return (r * 255 // 31, g * 255 // 63, b * 255 // 31)


colors = [rgb565_rgb(p) for p in palette]
image = Image.open(source).convert("RGBA")
assert image.size == (1080, 1080)
image = image.resize((288, 288), Image.Resampling.LANCZOS)
pixels = []
for r, g, b, a in image.getdata():
    rgb = (r * a // 255, g * a // 255, b * a // 255)
    pixels.append(min(range(16), key=lambda i: sum((rgb[j] - colors[i][j]) ** 2 for j in range(3))))
packed = bytes((pixels[i] << 4) | pixels[i + 1] for i in range(0, len(pixels), 2))
lines = [
    "#ifndef BW_BRAND_BOOT_USER_288_H",
    "#define BW_BRAND_BOOT_USER_288_H",
    "#include <stdint.h>",
    "/* Derived from the unchanged original PNG, SHA-256 " + expected + ". */",
    "#define BW_BRAND_BOOT_SIZE 288u",
    "static const uint16_t bw_brand_boot_palette[16] = {",
    "    " + ",".join(f"0x{v:04x}u" for v in palette) + "};",
    "static const uint8_t bw_brand_boot_4bpp[41472] = {",
]
for start in range(0, len(packed), 24):
    lines.append("    " + ",".join(f"0x{x:02x}" for x in packed[start : start + 24]) + ",")
lines.extend(("};", "#endif", ""))
target.write_bytes("\n".join(lines).encode("ascii"))
print(target, len(packed), hashlib.sha256(target.read_bytes()).hexdigest())
