# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Layout regression tests, with optional --artifact RAW_ELF for real builds."""

import json
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from verify_secure_layout import verify


def fixture():
    """Minimal unstripped ELF32 using the supported RC5 section/symbol structure."""
    data = bytearray(0x100)
    names = bytearray(b"\0")
    sections = [(0,) * 10]

    def section(name, kind, flags, address, payload=b"", size=None, link=0, align=4, entsize=0):
        name_offset = len(names)
        names.extend(name.encode() + b"\0")
        offset = len(data)
        data.extend(payload)
        sections.append((name_offset, kind, flags, address, offset,
                         len(payload) if size is None else size, link, 0, align, entsize))

    section(".text", 1, 6, 0x20000000, b"TEXT")
    section(".rodata", 1, 2, 0x20000004, b"DATA")
    section(".data", 1, 3, 0x20000008, b"INIT")
    section(".secure_state", 8, 3, 0x2003a000, size=0x1760, align=8)
    strings = bytearray(b"\0")
    entries = bytearray(16)
    for name, value, size, info, index in [
        ("ui", 0x2003a000, 0x8a8, 1, 4),
        ("session", 0x2003a8a8, 0x588, 1, 4),
        ("storage", 0x2003ae30, 0x930, 1, 4),
        ("__bw_secure_state_start", 0x2003a000, 0, 16, 4),
        ("__bw_secure_state_end", 0x2003b760, 0, 16, 4),
        ("__StackBottom", 0x2003c000, 0, 16, 0xfff1),
        ("__StackTop", 0x20040000, 0, 16, 0xfff1),
        ("__HeapLimit", 0x2003a000, 0, 16, 0xfff1),
        ("__end__", 0x20037000, 0, 16, 0xfff1),
        ("__scratch_x_start__", 0x2003b760, 0, 16, 0xfff1),
        ("__scratch_x_end__", 0x2003b760, 0, 16, 0xfff1),
    ]:
        entries.extend(struct.pack("<IIIBBH", len(strings), value, size, info, 0, index))
        strings.extend(name.encode() + b"\0")
    section(".symtab", 2, 0, 0, entries, link=6, entsize=16)
    section(".strtab", 3, 0, 0, strings, align=1)
    # Include the section-name table's own name before copying its contents.
    names.extend(b".shstrtab\0")
    name_offset = len(names) - len(b".shstrtab\0")
    sections.append((name_offset, 3, 0, 0, len(data), len(names), 0, 0, 1, 0))
    data.extend(names)
    shoff = len(data)
    for row in sections:
        data.extend(struct.pack("<10I", *row))
    ident = b"\x7fELF\x01\x01\x01" + bytes(9)
    struct.pack_into("<16sHHIIIIIHHHHHH", data, 0, ident, 2, 40, 1,
                     0x20000001, 52, shoff, 0, 52, 32, 2, 40, len(sections), 7)
    struct.pack_into("<8I", data, 52, 1, 0x100, 0x20000000, 0x20000000, 12, 12, 7, 4)
    struct.pack_into("<8I", data, 84, 1, 0, 0x2003a000, 0x2003a000, 0, 0x1760, 6, 8)
    return bytes(data)


def run(original):
    verify(original)
    h = struct.unpack_from("<HHIIIIIHHHHHH", original, 16)
    sections = [struct.unpack_from("<10I", original, h[5] + i * 40)
                for i in range(h[11])]
    strings_section = sections[h[12]]
    names = original[strings_section[4]:strings_section[4] + strings_section[5]]

    def name(table, start):
        return table[start:table.index(b"\0", start)].decode()

    state_i = next(i for i, s in enumerate(sections) if name(names, s[0]) == ".secure_state")
    state_header = h[5] + state_i * 40
    symbols = next(s for s in sections if s[1] == 2)
    string_section = sections[symbols[6]]
    strings = original[string_section[4]:string_section[4] + string_section[5]]
    symbol_offsets = {}
    for off in range(symbols[4], symbols[4] + symbols[5], 16):
        symbol_offsets[name(strings, struct.unpack_from("<I", original, off)[0])] = off
    load = next(h[4] + i * 32 for i in range(h[9])
                if struct.unpack_from("<I", original, h[4] + i * 32)[0] == 1 and
                struct.unpack_from("<I", original, h[4] + i * 32 + 8)[0] == 0x2003a000)
    passed = []

    def rejects(label, offset=None, fmt="I", value=0, data=None):
        changed = bytearray(original) if data is None else data
        if offset is not None:
            struct.pack_into("<" + fmt, changed, offset, value)
        try:
            verify(changed)
        except (ValueError, struct.error):
            passed.append(label)
        else:
            raise AssertionError("accepted invalid fixture: " + label)

    rejects("truncated header", data=original[:40])
    rejects("truncated sections", data=original[:-100])
    rejects("absent symbol table", h[5] + sections.index(symbols) * 40 + 4)
    rejects("file-backed state", state_header + 4, value=1)
    rejects("oversized state", state_header + 20, value=0x1808)
    rejects("executable state", state_header + 8, value=7)
    for item in ("ui", "session", "storage"):
        off = symbol_offsets[item]
        rejects(item + " outside state section", off + 14, fmt="H", value=1)
        rejects(item + " zero size", off + 8)
        rejects(item + " exceeds state end", off + 8, value=0x2000)
    rejects("overlapping objects", symbol_offsets["session"] + 4, value=0x2003a000)
    rejects("clear boundary mismatch", symbol_offsets["__bw_secure_state_end"] + 4,
            value=0x2003b758)
    rejects("stack moved", symbol_offsets["__StackBottom"] + 4, value=0x2003b800)
    rejects("heap reserve reduced", symbol_offsets["__end__"] + 4, value=0x20039000)
    rejects("state LOAD has bytes", load + 16, value=8)
    rejects("state LOAD absent", load, value=0)
    rejects("packaged LMA", load + 12, value=0x20038000)
    return {"status": "PASS", "negative_cases": passed}


class SecureLayoutTests(unittest.TestCase):
    def test_supported_layout(self):
        self.assertEqual(verify(fixture())["status"], "PASS")

    def test_negative_layouts(self):
        self.assertEqual(len(run(fixture())["negative_cases"]), 22)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--artifact":
        print(json.dumps(run(Path(sys.argv[2]).read_bytes()), indent=2))
    else:
        unittest.main()
