# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Lossless packing of the already reviewed portrait; never resample artwork."""
from pathlib import Path
from collections import Counter
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]
ORIGINAL_SHA = '3dde4279abf2468a5a7ac9a742610a63e18bebf0ad1fa46cab4d030e788eb55e'


def encode_runs(pixels, width=288, height=292):
    assert len(pixels) == width * height
    stream = bytearray()
    offsets = [0]
    for row in range(height):
        col = 0
        while col < width:
            color = pixels[row * width + col]
            length = 1
            while col + length < width and length < 64 and pixels[row * width + col + length] == color:
                length += 1
            stream.append((color << 6) | (length - 1))
            col += length
        offsets.append(len(stream))
    return bytes(stream), offsets


def pack_rows(runs, offsets):
    """15 common tokens; nibble 15 escapes one literal byte. Rows byte aligned."""
    counts = Counter(runs)
    dictionary = bytes(sorted(counts, key=lambda value: (-counts[value], value))[:15])
    assert len(dictionary) == 15
    indices = {value: index for index, value in enumerate(dictionary)}
    packed = bytearray()
    row_offsets = [0]
    for start, end in zip(offsets, offsets[1:]):
        nibbles = []
        for value in runs[start:end]:
            if value in indices:
                nibbles.append(indices[value])
            else:
                nibbles.extend((15, value >> 4, value & 15))
        if len(nibbles) & 1:
            nibbles.append(0)
        packed.extend((nibbles[i] << 4) | nibbles[i + 1] for i in range(0, len(nibbles), 2))
        row_offsets.append(len(packed))
    assert len(packed) < 65536
    return bytes(packed), row_offsets, dictionary


def c_array(name, kind, values, columns=24):
    rows = [f'static const {kind} {name}[{len(values)}] = {{']
    rows.extend('    ' + ','.join(f'0x{x:x}' for x in values[i:i + columns]) + ','
                for i in range(0, len(values), columns))
    return '\n'.join(rows + ['};'])


def generate():
    original = (ROOT / 'tests/fixtures/portrait-original-2bpp.bin').read_bytes()
    assert len(original) == 21024 and hashlib.sha256(original).hexdigest() == ORIGINAL_SHA
    pixels = [(value >> shift) & 3 for value in original for shift in (6, 4, 2, 0)]
    runs, offsets = encode_runs(pixels)
    packed, packed_offsets, dictionary = pack_rows(runs, offsets)
    replacement = '\n'.join((c_array('bw_visual_portrait_packed', 'uint8_t', packed),
                              c_array('bw_visual_portrait_offsets', 'uint16_t', packed_offsets, 16),
                              c_array('bw_visual_portrait_dictionary', 'uint8_t', dictionary)))
    asset = ROOT / 'assets/bw_premium_assets.h'
    text = asset.read_text(encoding='utf-8')
    pattern = r'static const uint8_t bw_visual_portrait_(?:runs|packed)\[\d+\] = \{.*?\};\s*static const uint16_t bw_visual_portrait_offsets\[293\] = \{.*?\};(?:\s*static const uint8_t bw_visual_portrait_dictionary\[15\] = \{.*?\};)?'
    text, count = re.subn(pattern, replacement, text, flags=re.S)
    assert count == 1
    asset.write_bytes(text.encode('utf-8'))
    from pack_visuals import generate as pack_visual_constants
    pack_visual_constants()
    report = {'original_2bpp_sha256': ORIGINAL_SHA, 'original_run_bytes': len(runs),
              'packed_bytes': len(packed), 'dictionary_bytes': len(dictionary),
              'row_offset_bytes': 2 * len(packed_offsets),
              'asset_saving_bytes': len(runs) - len(packed) - len(dictionary),
              'packed_sha256': hashlib.sha256(packed).hexdigest(),
              'format': 'per-row byte-aligned nibbles: 0..14 dictionary, 15 plus two nibbles literal, zero padding'}
    (ROOT / 'assets/premium/portrait-packing.json').write_text(json.dumps(report, indent=2) + '\n')
    return report


if __name__ == '__main__':
    print(json.dumps(generate(), indent=2))
