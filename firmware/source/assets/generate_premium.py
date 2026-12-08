# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Deterministic UI-only asset conversion. Python 3 + Pillow 13.0.0.

No private wallet data is read. Original artwork is preserved alongside output.
The old logo is compressed losslessly from its already validated pixel table.
"""
from pathlib import Path
import hashlib
import json
import re
from PIL import Image, ImageDraw, ImageFont, ImageOps
from pack_portrait import pack_rows

ROOT = Path(__file__).resolve().parent
SRC = ROOT / "premium"
DEST = ROOT / "bw_premium_assets.h"

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

EXPECTED = {
    "teddysolutions-original.png":"3da3def0f2c38aaa9c57d831c23d03fc3e247d62ebcb643c425e6a7f8876346e",
    "sparrow-original.png":"44522b198523f973316d339a8246bca2ef9a174d767bfedb551c952f63b57f44",
    "emblem-original.png":"8a34917d8f1c974e93ec84bad366e5719cbad16bd3d57a1fd10e2752e9d65fb2",
    "NotoSans-Regular.ttf":"b85c38ecea8a7cfb39c24e395a4007474fa5a4fc864f6ee33309eb4948d232d5",
    "NotoSans-Bold.ttf":"c976e4b1b99edc88775377fcc21692ca4bfa46b6d6ca6522bfda505b28ff9d6a",
}
for filename, expected in EXPECTED.items():
    assert digest(SRC/filename)==expected, f"Unreviewed source asset: {filename}"

def rgb(v):
    return ((v >> 11) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)

arrays = []
sizes = {}
def array(name, data, ctype="uint8_t", columns=24):
    sizes[name] = len(data) * (2 if ctype == "uint16_t" else 1)
    arrays.append(f"static const {ctype} {name}[{len(data)}] = {{")
    for i in range(0, len(data), columns):
        arrays.append("    " + ",".join(f"0x{x:x}" for x in data[i:i+columns]) + ",")
    arrays.append("};")

def packed(values, bits):
    assert len(values) % (8 // bits) == 0
    out = bytearray()
    for i in range(0, len(values), 8 // bits):
        value = 0
        for pixel in values[i:i+8//bits]:
            value = (value << bits) | pixel
        out.append(value)
    return out

def encode_portrait_runs(pixels, width=288, height=292):
    """Two-bit color / six-bit run length, with independent 16-bit row offsets."""
    assert len(pixels) == width * height
    runs = bytearray()
    offsets = [0]
    for row in range(height):
        col = 0
        while col < width:
            color = pixels[row * width + col]
            assert 0 <= color < 4
            length = 1
            while (col + length < width and length < 64 and
                   pixels[row * width + col + length] == color):
                length += 1
            runs.append((color << 6) | (length - 1))
            col += length
        offsets.append(len(runs))
    assert len(runs) < 65536
    return runs, offsets

old = (ROOT / "brand_boot_user_288.h").read_text()
palette = [int(v, 16) for v in re.findall(r"0x([0-9a-f]+)", old.split("bw_brand_boot_palette")[1].split("};")[0])]
raw = bytes(int(v, 16) for v in re.findall(r"0x([0-9a-f]+)", old.split("bw_brand_boot_4bpp")[1].split("};")[0]))
pixels = [v for b in raw for v in (b >> 4, b & 15)]
assert len(pixels) == 288 * 288
# Nibble run: color in high nibble, length 1..15 in low nibble;
# low nibble zero means next byte contains length 16..255.
encoded = bytearray()
for y in range(288):
    x = 0
    while x < 288:
        color = pixels[y*288+x]
        n = 1
        while x+n < 288 and n < 255 and pixels[y*288+x+n] == color:
            n += 1
        encoded.append((color << 4) | (n if n < 16 else 0))
        if n >= 16:
            encoded.append(n)
        x += n
decoded = []
i = 0
while i < len(encoded):
    code = encoded[i]; i += 1
    n = code & 15
    if not n:
        n = encoded[i]; i += 1
        assert n >= 16
    decoded.extend([code >> 4]*n)
assert decoded == pixels
assert not set(pixels) & {11, 12, 13, 14}
array("bw_visual_boot_palette", palette, "uint16_t")
array("bw_visual_boot_runs", encoded)

portrait = ImageOps.fit(Image.open(SRC/"teddysolutions-original.png").convert("RGB"),
                        (288, 292), Image.Resampling.LANCZOS, centering=(.5, .17))
portrait_colors = [0x0000, 0x8410, 0xffff, 0xf800]
pc = list(map(rgb, portrait_colors))
pp = [min(range(4), key=lambda i:sum((p[j]-pc[i][j])**2 for j in range(3))) for p in portrait.get_flattened_data()]
portrait_runs, portrait_offsets = encode_portrait_runs(pp)
portrait_packed, portrait_offsets, portrait_dictionary = pack_rows(portrait_runs, portrait_offsets)
array("bw_visual_portrait_packed", portrait_packed)
array("bw_visual_portrait_offsets", portrait_offsets, "uint16_t", columns=16)
array("bw_visual_portrait_dictionary", portrait_dictionary)
array("bw_visual_portrait_palette", portrait_colors, "uint16_t")

# Logo transparency is flattened onto the actual screen background. Four tones.
logo_colors = [0x0000, 0x4a49, 0x8410, 0xb596]
lc = list(map(rgb, logo_colors))
for size in (28, 80):
    im = Image.open(SRC/"sparrow-original.png").convert("RGBA").resize((size,size), Image.Resampling.LANCZOS)
    canvas = Image.new("RGB", im.size)
    canvas.paste(im, mask=im.getchannel("A"))
    p = [min(range(4), key=lambda i:sum((v[j]-lc[i][j])**2 for j in range(3))) for v in canvas.get_flattened_data()]
    array(f"bw_visual_sparrow_{size}", packed(p, 2))
array("bw_visual_sparrow_palette", logo_colors, "uint16_t")
emblem = Image.open(SRC/"emblem-original.png").convert("RGBA")
emblem.thumbnail((26,29), Image.Resampling.LANCZOS)
em = Image.new("RGB", (26,29))
em.paste(emblem, ((26-emblem.width)//2, (29-emblem.height)//2), emblem)
ev = [int(max(p)>80) for p in em.get_flattened_data()]
ev += [0]*((-len(ev))%8)
array("bw_visual_emblem_bits", packed(ev, 1))

# Per glyph: bitmap offset (16 bits), width/advance, top and height.
# Tight boxes with continuous packed bits avoid byte-per-row padding.
glyphs = ''.join(chr(c) for c in range(32,127)) + 'äöüÄÖÜß'
for size in (12,15,18,24):
    # Preserve the reviewed single-glyph metrics on every host. Pillow otherwise
    # selects RAQM when bundled (Linux) and BASIC when absent (Windows).
    font = ImageFont.truetype(str(SRC/("NotoSans-Bold.ttf" if size>=18 else "NotoSans-Regular.ttf")),
                              size, layout_engine=ImageFont.Layout.BASIC)
    raster, metadata = bytearray(), []
    # Stable top anchored at the capital/ascender top; includes umlaut accents.
    top = min(font.getbbox(c)[1] for c in glyphs)
    for c in glyphs:
        l,t,r,b = font.getbbox(c)
        advance = max(1, round(font.getlength(c)))
        width = max(advance, r-l)
        height = b-t
        im = Image.new('1',(width,max(1,height)))
        ImageDraw.Draw(im).text((-l,-t),c,font=font,fill=1)
        values = list(im.get_flattened_data()) if height else []
        values += [0]*((-len(values))%8)
        metadata.append((len(raster), width, advance, l, t-top, height))
        raster += packed(values,1)
    assert len(raster)<65536
    array(f"bw_visual_font_{size}_bits", raster)
    arrays.append(f"static const bw_visual_glyph bw_visual_font_{size}_glyphs[102] = {{")
    arrays.extend("    {"+','.join(map(str,m))+"}," for m in metadata)
    arrays.append("};")
    sizes[f"bw_visual_font_{size}_glyphs"] = len(metadata)*8

header = ["#ifndef BW_PREMIUM_ASSETS_H", "#define BW_PREMIUM_ASSETS_H", "#include <stdint.h>",
          "/* Generated by assets/generate_premium.py; original files and licenses in assets/premium. */",
          "typedef struct { uint16_t offset; uint8_t width,advance; int8_t left; uint8_t top,height; } bw_visual_glyph;"]
DEST.write_bytes('\n'.join(header+arrays+["#endif",""]).encode('ascii'))
from pack_visuals import generate as pack_visual_constants
pack_visual_constants()
report = {"source_sha256":{p.name:digest(p) for p in sorted(SRC.iterdir()) if p.is_file() and p.name!='generated-report.json'},
          "old_boot_pixel_sha256":hashlib.sha256(raw).hexdigest(),"boot_lossless":True,
          "boot_old_bytes":len(raw),"boot_new_bytes":len(encoded),
          "asset_sizes":sizes,"total_asset_bytes":sum(sizes.values()),
          "generated_sha256":digest(DEST)}
(SRC/'generated-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(json.dumps({k:v for k,v in report.items() if k not in ('source_sha256','generated_sha256')},indent=2))
