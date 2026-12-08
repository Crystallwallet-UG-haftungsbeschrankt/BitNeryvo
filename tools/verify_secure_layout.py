# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline RC5 raw ELF layout gate; no claim about physical security or boot.

Requires an unstripped ELF32 ARM executable before SDK LMA squashing. Object
sizes may evolve; all three actual symbols must remain wholly in the bounded
NOLOAD state window. No historical binary/hash is used as an acceptance oracle.
"""

import argparse
import hashlib
import json
from pathlib import Path
import struct

from compare_rc5_builds import elf_components


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(data):
    require(len(data) >= 52 and data[:7] == b"\x7fELF\x01\x01\x01",
            "ELF32 little-endian version 1 required")
    h = struct.unpack_from("<HHIIIIIHHHHHH", data, 16)
    require(h[:3] == (2, 40, 1) and h[7] == 52 and h[8] == 32,
            "unsupported ELF executable/program header")
    _, segments = elf_components(data)
    shoff, shsize, shnum, shnames = h[5], h[10], h[11], h[12]
    require(shsize == 40 and 0 < shnames < shnum and
            shoff >= 52 and shoff + shsize * shnum <= len(data),
            "missing, extended or truncated section headers")
    sections = [struct.unpack_from("<10I", data, shoff + i * shsize)
                for i in range(shnum)]

    def contents(section):
        off, size = section[4:6]
        require(off + size <= len(data), "truncated section data")
        return data[off:off + size]

    def string(table, offset):
        require(offset < len(table), "invalid string offset")
        end = table.find(b"\0", offset)
        require(end >= 0, "unterminated ELF string")
        return table[offset:end].decode("utf-8", errors="strict")

    require(sections[shnames][1] == 3, "invalid section name table")
    names = contents(sections[shnames])
    named = {}
    for i, section in enumerate(sections):
        name = string(names, section[0])
        if name:
            require(name not in named, "duplicate section name: " + name)
            named[name] = (i, section)
        require(section[3] + section[5] <= 0x100000000, "section address overflow")
        if section[1] != 8:
            contents(section)
    require(".secure_state" in named, "missing .secure_state")
    state_index, state = named[".secure_state"]
    base, size = state[3], state[5]
    end = base + size
    require(state[1] == 8 and state[2] == 3 and state[8] >= 8,
            ".secure_state must be aligned writable allocated NOBITS (NOLOAD)")
    require(base == 0x2003a000 and 0 < size <= 0x1800 and end % 8 == 0,
            "Secure state window outside fixed 6 KiB bounds")
    for name, (i, section) in named.items():
        if i != state_index and section[2] & 2 and section[5]:
            require(section[3] + section[5] <= base or section[3] >= end,
                    "allocated section overlaps Secure state: " + name)

    tables = [s for s in sections if s[1] == 2]
    require(len(tables) == 1, "exactly one full symbol table required")
    table = tables[0]
    require(table[9] == 16 and table[5] % 16 == 0 and table[6] < shnum,
            "invalid symbol table")
    require(sections[table[6]][1] == 3, "invalid symbol string table")
    strings = contents(sections[table[6]])
    entries = contents(table)
    symbols = {}
    for offset in range(0, table[5], 16):
        name, value, length, info, other, index = struct.unpack_from(
            "<IIIBBH", entries, offset)
        name = string(strings, name)
        if name:
            symbols.setdefault(name, []).append((value, length, info, index))

    def symbol(name):
        matches = symbols.get(name, [])
        require(len(matches) == 1 and matches[0][3] != 0,
                "missing, undefined or ambiguous symbol: " + name)
        return matches[0]

    objects = []
    for name in ("ui", "session", "storage"):
        value, length, info, index = symbol(name)
        require(info & 15 == 1 and index == state_index and length > 0 and
                base <= value < value + length <= end,
                "object missing from bounded Secure state: " + name)
        objects.append({"name": name, "address": value, "size": length})
    ordered = sorted(objects, key=lambda x: x["address"])
    for left, right in zip(ordered, ordered[1:]):
        require(left["address"] + left["size"] <= right["address"],
                "Secure state objects overlap")
    require(symbol("__bw_secure_state_start")[0] == base and
            symbol("__bw_secure_state_end")[0] == end,
            "Secure state clearing boundaries mismatch")
    bottom, top = symbol("__StackBottom")[0], symbol("__StackTop")[0]
    require(bottom == 0x2003c000 and top == 0x20040000 and bottom - end >= 0x800,
            "Secure stack bounds/reserve changed")
    heap, used = symbol("__HeapLimit")[0], symbol("__end__")[0]
    require(0x20000000 <= used <= heap <= base and heap - used >= 0x2000,
            "Secure heap reserve below 8 KiB or overlaps state")
    require(symbol("__scratch_x_start__")[0] == symbol("__scratch_x_end__")[0],
            "unexpected scratch-X payload")
    require(".stack1_dummy" not in named or named[".stack1_dummy"][1][5] == 0,
            "Core1 stack is not empty")

    covering = []
    for segment in segments:
        va, pa = int(segment["vaddr"], 16), int(segment["paddr"], 16)
        fs, ms = segment["filesize"], segment["memsize"]
        require(va + ms <= 0x100000000 and pa + ms <= 0x100000000,
                "segment address overflow")
        require(va == pa, "raw ELF requires VMA=LMA; packaged ELF is unsupported")
        if va < end and base < va + ms:
            require(fs == 0 and va == base and ms == size and segment["flags"] == 6,
                    "Secure state must have its own zero-file-size RW LOAD")
            covering.append(segment)
    require(len(covering) == 1, "missing or ambiguous Secure state LOAD")
    for name in (".text", ".rodata", ".data"):
        require(name in named, "missing " + name)
        s = named[name][1]
        require(s[1] == 1 and s[5] > 0, "expected file-backed " + name)
        require(any(int(p["vaddr"], 16) <= s[3] and
                    s[3] + s[5] <= int(p["vaddr"], 16) + p["filesize"]
                    for p in segments), "unbacked " + name)
    return {"status": "PASS", "scope": "offline_raw_elf_layout_only",
            "sha256": hashlib.sha256(data).hexdigest(),
            "secure_state": {"start": base, "end": end, "size": size,
                             "objects": objects},
            "stack_gap": bottom - end, "heap_reserve": heap - used,
            "raw_vma_equals_lma": True}


def check(elf_path: Path) -> dict:
    """Return layout evidence; raise ValueError/OSError for unverifiable input."""
    return verify(Path(elf_path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    args = parser.parse_args()
    try:
        result = check(args.elf)
    except (OSError, ValueError, struct.error) as error:
        print(json.dumps({"status": "FAIL", "error": str(error)}))
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
