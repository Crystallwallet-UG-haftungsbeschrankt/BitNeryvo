# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Exercise offline component comparison and mismatch detection."""

import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest


SCRIPT = Path(__file__).resolve().parents[1] / "tools/compare_rc5_builds.py"
spec = importlib.util.spec_from_file_location("compare_rc5_builds", SCRIPT)
compare = importlib.util.module_from_spec(spec)
spec.loader.exec_module(compare)


def elf(payload, trailer=b""):
    data = bytearray(0x204)
    data[:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<H", data, 18, 40)
    struct.pack_into("<II", data, 24, 0x20000101, 52)
    struct.pack_into("<HH", data, 42, 32, 7)
    struct.pack_into("<8I", data, 52, 1, 0x200, 0x20000000, 0x20000000,
                     4, 8, 7, 0x1000)
    for index in range(1, 7):
        address = 0x20000000 + index * 0x1000
        struct.pack_into("<8I", data, 52 + index * 32, 1, 0, address, address,
                         0, 16, 6, 0x1000)
    data[0x200:] = payload
    return bytes(data) + trailer


class BuildComparison(unittest.TestCase):
    def test_signed_uf2_extents_and_rejections(self):
        code = b"CODE"
        initial = b"XY"
        ns = code + bytes(8 - len(code)) + initial
        extents = {"code_size": 4, "data_size": 2, "data_offset": 8,
                   "code_address": "0x10002020", "initial_data_address": "0x100021ff"}
        blocks = []
        for number, address in enumerate((0x10002000, 0x10002100, 0x10002200)):
            block = bytearray(512)
            struct.pack_into("<8I", block, 0, 0x0a324655, 0x9e5d5157, 0x2000,
                             address, 256, number, 3, 0xe48bff59)
            struct.pack_into("<I", block, 508, 0x0ab16f30)
            blocks.append(block)
        blocks[0][32 + 0x20:32 + 0x24] = code
        blocks[1][32 + 0xff] = initial[0]
        blocks[2][32] = initial[1]
        data = b"".join(blocks)
        pages = compare.uf2_pages(data)
        result = compare.compare_release_extents(ns, code, initial, pages, extents)
        self.assertTrue(result["code_matches"] and result["initial_data_matches"])
        altered = bytearray(data)
        altered[32 + 0x20] ^= 1
        self.assertFalse(compare.compare_release_extents(
            ns, code, initial, compare.uf2_pages(altered), extents)["code_matches"])
        altered = bytearray(data)
        altered[512 + 32 + 0xff] ^= 1
        self.assertFalse(compare.compare_release_extents(
            ns, code, initial, compare.uf2_pages(altered), extents)["initial_data_matches"])
        with self.assertRaisesRegex(ValueError, "no page"):
            compare.compare_release_extents(ns, code, initial,
                                            {k: v for k, v in pages.items() if k != 0x10002200},
                                            extents)
        altered = bytearray(data)
        altered[8] ^= 1
        with self.assertRaisesRegex(ValueError, "UF2 block header"):
            compare.uf2_pages(altered)
        with self.assertRaisesRegex(ValueError, "reconstruction"):
            compare.compare_release_extents(ns[:-1] + b"Z", code, initial, pages, extents)

    def test_components_and_mismatches(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            for name, blob in ((compare.NS, b"nonsecure"), (compare.ELF, elf(b"ABCD"))):
                path = build / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(blob)
            entry, segments = compare.elf_components(elf(b"ABCD"))
            reference = root / "reference.json"
            reference.write_text(json.dumps({
                "baseline_raw_elf_sha256": compare.digest(elf(b"ABCD")),
                "nonsecure_sha256": compare.digest(b"nonsecure"),
                "elf_entry": entry, "pt_load_segments": segments,
            }), encoding="utf-8")
            self.assertTrue(compare.check(build, reference)["loadable_components_match"])
            without_debug_pin = json.loads(reference.read_text(encoding="utf-8"))
            del without_debug_pin["baseline_raw_elf_sha256"]
            reference.write_text(json.dumps(without_debug_pin), encoding="utf-8")
            self.assertIsNone(compare.check(build, reference)["complete_elf_byte_equal"])
            without_debug_pin["baseline_raw_elf_sha256"] = compare.digest(elf(b"ABCD"))
            reference.write_text(json.dumps(without_debug_pin), encoding="utf-8")
            (build / compare.ELF).write_bytes(elf(b"ABCD", b"different debug data"))
            result = compare.check(build, reference)
            self.assertTrue(result["loadable_components_match"])
            self.assertFalse(result["complete_elf_byte_equal"])
            (build / compare.ELF).write_bytes(elf(b"ABCE"))
            self.assertFalse(compare.check(build, reference)["loadable_components_match"])
            for offset, field, value, check in (
                    (24, "<I", 0x20000103, "elf_entry"),
                    (52 + 24, "<I", 5, "pt_load_segments")):
                with self.subTest(check=check):
                    changed = bytearray(elf(b"ABCD"))
                    struct.pack_into(field, changed, offset, value)
                    (build / compare.ELF).write_bytes(changed)
                    self.assertFalse(compare.check(build, reference)["checks"][check])
            (build / compare.ELF).write_bytes(elf(b"ABCD"))
            (build / compare.NS).write_bytes(b"nonsecure changed")
            self.assertFalse(compare.check(build, reference)["loadable_components_match"])
            (build / compare.NS).write_bytes(b"nonsecure")
            (build / compare.ELF).write_bytes(elf(b"ABCD").replace(b"\x01\x01", b"\x02\x01", 1))
            with self.assertRaisesRegex(ValueError, "ELF32"):
                compare.check(build, reference)

    def test_reference_selection_and_full_segment_requirement(self):
        production = json.loads(compare.REFERENCE.read_text(encoding="utf-8"))
        historical = json.loads(compare.HISTORICAL_REFERENCE.read_text(encoding="utf-8"))
        self.assertEqual(len(production["pt_load_segments"]), 7)
        self.assertEqual(len(historical["pt_load_segments"]), 7)
        self.assertNotEqual(production["pt_load_segments"], historical["pt_load_segments"])
        self.assertNotIn("baseline_raw_elf_sha256", production)
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            build = root / "build"
            for name, blob in ((compare.NS, b"nonsecure"), (compare.ELF, elf(b"ABCD"))):
                path = build / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(blob)
            for flags, schema in (([], production["schema"]),
                                  (["--historical"], historical["schema"])):
                result = subprocess.run([sys.executable, str(SCRIPT), str(build), *flags],
                                        capture_output=True, text=True, check=False)
                self.assertEqual(result.returncode, 1)
                self.assertEqual(json.loads(result.stdout)["reference_profile"], schema)
            short_reference = root / "short.json"
            short_reference.write_text(json.dumps({**production,
                "pt_load_segments": production["pt_load_segments"][:-1]}), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "seven PT_LOAD"):
                compare.check(build, short_reference)


if __name__ == "__main__":
    unittest.main()
