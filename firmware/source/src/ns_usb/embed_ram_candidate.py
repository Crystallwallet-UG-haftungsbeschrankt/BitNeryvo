# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Compact only proven zero padding; preserve the byte-exact DEV NS image.
Writes into a NEW candidate build directory only. No hardware or signing.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

CODE_LIMIT = 0x10000
DATA_OFFSET = 0x11000
MAX_IMAGE = 0x18000


def compact(data):
    if not DATA_OFFSET < len(data) <= MAX_IMAGE:
        raise ValueError("NS image size outside ABI")
    api = struct.unpack_from("<8I", data)
    if (api[0], api[1], api[3], api[4], api[5], api[6], api[7]) != (
            0x42574e53, 3, 0x20042100, 0x20052000, 0x2005a000, 0x2005c000, 0):
        raise ValueError("Expected signing ABI3")
    if not (api[2] & 1 and 0x20042140 <= api[2] < 0x20052000):
        raise ValueError("Bad NS entry")
    if struct.unpack_from("<I", data, 0x100)[0] != api[6]:
        raise ValueError("Bad NS stack vector")
    code = data[:CODE_LIMIT].rstrip(b"\0")
    if len(code) < 0x140 or any(data[len(code):DATA_OFFSET]):
        raise ValueError("Nonzero omitted NS gap")
    initial_data = data[DATA_OFFSET:]
    rebuilt = code + bytes(DATA_OFFSET-len(code)) + initial_data
    if rebuilt != data:
        raise ValueError("NS reconstruction changed bytes")
    return code, initial_data


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    data = args.binary.read_bytes()
    code, initial_data = compact(data)
    header = args.output / "ns_usb_image.h"
    original = header.read_text(encoding="ascii")
    if "BW_NS_CANDIDATE_COMPACT" in original:
        raise ValueError("Refusing repeated rewrite")
    old = "extern const uint8_t bw_ns_image[BW_NS_IMAGE_SIZE];"
    if old not in original:
        raise ValueError("Expected original embedder header")
    header.write_text(original.replace(old,
        "#define BW_NS_CANDIDATE_COMPACT 1\n"
        f"#define BW_NS_CODE_SOURCE_SIZE {len(code)}u\n"
        f"#define BW_NS_DATA_SOURCE_SIZE {len(initial_data)}u\n"
        f"#define BW_NS_DATA_SOURCE_OFFSET {DATA_OFFSET}u\n"
        "extern const uint8_t bw_ns_image[BW_NS_CODE_SOURCE_SIZE];\n"
        "extern const uint8_t bw_ns_initial_data[BW_NS_DATA_SOURCE_SIZE];"), encoding="ascii")
    def array(name, blob):
        rows = [", ".join(f"0x{x:02x}" for x in blob[i:i+16]) for i in range(0, len(blob), 16)]
        return ('__attribute__((section(".rodata.ns_candidate"),aligned(4),used))\n'
                f'const uint8_t {name}[{len(blob)}] = {{\n' + ',\n'.join(rows) + '\n};\n')
    (args.output / "ns_usb_image.c").write_text(
        '#include "ns_usb_image.h"\n' + array("bw_ns_image", code) +
        array("bw_ns_initial_data", initial_data), encoding="ascii")
    (args.output / "ns-compact-manifest.json").write_text(json.dumps({
        "scope": "candidate only; same reconstructed NS bytes; no hardware proof",
        "flat_sha256": hashlib.sha256(data).hexdigest(), "flat_size": len(data),
        "code_source_size": len(code), "data_source_size": len(initial_data),
        "data_offset": DATA_OFFSET, "zero_gap": [len(code), DATA_OFFSET],
        "reconstruction_byte_equal": True,
    }, indent=2) + "\n", encoding="ascii")

if __name__ == "__main__":
    main()
