# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Check one local RC5 build against recorded loadable components."""

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import struct


ELF = "main-build/bitneryvo_wallet_ram_candidate.raw.elf"
NS = "ns-build/bitneryvo_ns_usb.bin"
REFERENCE = Path(__file__).with_name("rc5_production_components.json")
HISTORICAL_REFERENCE = Path(__file__).with_name("rc5_public_components.json")
HISTORICAL_EVIDENCE = Path(__file__).resolve().parents[1] / "firmware/RC5-SOURCE-EVIDENCE.json"
RELEASES = Path(__file__).resolve().parents[1] / "docs/RELEASES.md"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def elf_components(data):
    if len(data) < 52 or data[:6] != b"\x7fELF\x01\x01":
        raise ValueError("expected a little-endian ELF32 file")
    if struct.unpack_from("<H", data, 18)[0] != 40:
        raise ValueError("expected ARM ELF")
    entry, phoff = struct.unpack_from("<II", data, 24)
    phentsize, phnum = struct.unpack_from("<HH", data, 42)
    if phentsize < 32 or phnum == 0 or phoff + phentsize * phnum > len(data):
        raise ValueError("invalid program header table")
    segments = []
    for index in range(phnum):
        kind, offset, vaddr, paddr, size, memsize, flags, alignment = struct.unpack_from(
            "<8I", data, phoff + index * phentsize)
        if kind != 1:
            continue
        if size > memsize or offset + size > len(data):
            raise ValueError(f"invalid PT_LOAD segment {index}")
        segments.append({
            "index": index, "paddr": f"0x{paddr:08x}", "vaddr": f"0x{vaddr:08x}",
            "filesize": size, "memsize": memsize, "flags": flags, "align": alignment,
            "sha256": digest(data[offset:offset + size]),
        })
    if not segments:
        raise ValueError("ELF has no loadable segments")
    return f"0x{entry:08x}", segments


def uf2_pages(data):
    """Read canonical 256-byte RC5 flash pages; no signing or device operations."""
    if not data or len(data) % 512 or len(data) > 0x200000:
        raise ValueError("invalid UF2 size")
    pages = {}
    count = len(data) // 512
    numbers = set()
    for i in range(count):
        block = data[i * 512:(i + 1) * 512]
        magic0, magic1, flags, address, size, number, total, family = struct.unpack_from("<8I", block)
        if (magic0, magic1, flags, size, total, family,
                struct.unpack_from("<I", block, 508)[0]) != (
                0x0a324655, 0x9e5d5157, 0x2000, 256, count, 0xe48bff59, 0x0ab16f30):
            raise ValueError("unexpected UF2 block header")
        if (number >= count or number in numbers or address in pages or address % 256 or
                not 0x10002000 <= address < 0x10100000 or any(block[288:508])):
            raise ValueError("duplicate or invalid UF2 page")
        numbers.add(number)
        pages[address] = block[32:288]
    return pages


def read_pages(pages, address, size):
    result = bytearray()
    while len(result) < size:
        at = address + len(result)
        base = at & ~255
        if base not in pages:
            raise ValueError(f"UF2 has no page at 0x{base:08x}")
        take = min(size - len(result), 256 - (at - base))
        result.extend(pages[base][at - base:at - base + take])
    return bytes(result)


def compare_release_extents(ns, code, initial, pages, extents):
    if (len(code) != extents["code_size"] or len(initial) != extents["data_size"] or
            len(ns) != extents["data_offset"] + len(initial) or
            code + bytes(extents["data_offset"] - len(code)) + initial != ns):
        raise ValueError("Nonsecure compact reconstruction differs")
    observed_code = read_pages(pages, int(extents["code_address"], 16), len(code))
    observed_data = read_pages(pages, int(extents["initial_data_address"], 16), len(initial))
    return {"code_matches": observed_code == code, "initial_data_matches": observed_data == initial,
            "reconstructed_ns_sha256": digest(ns)}


def release_check(ns, uf2_path, expected):
    release_hash = expected["release_uf2_sha256"]
    releases = RELEASES.read_text(encoding="utf-8")
    match = re.search(r"C-PRODUCTION\.signed\.uf2[^\n]*?SHA-256 `([0-9a-f]{64})`", releases)
    if not match or match.group(1) != release_hash:
        raise ValueError("release UF2 pin differs from docs/RELEASES.md")
    data = uf2_path.read_bytes()
    if digest(data) != release_hash:
        raise ValueError("release UF2 SHA-256 differs from published pin")
    embed = Path(__file__).resolve().parents[1] / "firmware/source/src/ns_usb/embed_ram_candidate.py"
    spec = importlib.util.spec_from_file_location("embed_ram_candidate", embed)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    code, initial = module.compact(ns)
    result = compare_release_extents(ns, code, initial, uf2_pages(data), expected["release_ns_extents"])
    return {"uf2_sha256": release_hash, "code_address": expected["release_ns_extents"]["code_address"],
            "initial_data_address": expected["release_ns_extents"]["initial_data_address"], **result}


def check(build, reference=REFERENCE, evidence=None):
    expected = json.loads(reference.read_text(encoding="utf-8"))
    if len(expected["pt_load_segments"]) != 7:
        raise ValueError("reference must contain all seven PT_LOAD segments")
    if evidence is not None:
        published = json.loads(evidence.read_text(encoding="utf-8"))
        if (expected.get("baseline_raw_elf_sha256") != published["public_rebuild_raw_elf_sha256"] or
                expected["nonsecure_sha256"] != published["nonsecure_sha256"]):
            raise ValueError("component reference does not match public evidence hashes")
    ns = (build / NS).read_bytes()
    elf = (build / ELF).read_bytes()
    entry, segments = elf_components(elf)
    checks = {
        "nonsecure_binary": digest(ns) == expected["nonsecure_sha256"],
        "elf_entry": entry == expected["elf_entry"],
        "pt_load_segments": segments == expected["pt_load_segments"],
    }
    baseline = expected.get("baseline_raw_elf_sha256")
    return {
        "reference_profile": expected.get("schema", "custom"),
        "reference_raw_elf_sha256": baseline,
        "candidate_raw_elf_sha256": digest(elf),
        "complete_elf_byte_equal": digest(elf) == baseline if baseline is not None else None,
        "candidate_nonsecure_sha256": digest(ns),
        "candidate_elf_entry": entry,
        "checks": checks,
        "loadable_components_match": all(checks.values()),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="one fresh RC5 build output")
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--reference", type=Path, help="custom component reference")
    selection.add_argument("--historical", action="store_true",
                           help="check against the historical public DIY baseline")
    parser.add_argument("--evidence", type=Path,
                        help="historical public build evidence for --historical or a compatible custom reference")
    parser.add_argument("--release-uf2", type=Path,
                        help="optional published, hash-pinned RC5 C-PRODUCTION.signed.uf2")
    args = parser.parse_args()
    try:
        reference = args.reference or (HISTORICAL_REFERENCE if args.historical else REFERENCE)
        evidence = args.evidence or (HISTORICAL_EVIDENCE if args.historical else None)
        result = check(args.build, reference, evidence)
        if args.release_uf2:
            release_reference = args.reference or HISTORICAL_REFERENCE
            expected = json.loads(release_reference.read_text(encoding="utf-8"))
            result["signed_release_ns_extents"] = release_check(
                (args.build / NS).read_bytes(), args.release_uf2, expected)
    except (OSError, ValueError, KeyError, json.JSONDecodeError) as exc:
        parser.exit(2, f"comparison unavailable: {exc}\n")
    print(json.dumps(result, indent=2), flush=True)
    if not result["loadable_components_match"]:
        parser.exit(1, "public loadable component mismatch\n")
    if args.release_uf2 and not all(result["signed_release_ns_extents"][key] for key in (
            "code_matches", "initial_data_matches")):
        parser.exit(1, "signed release Nonsecure extent mismatch\n")


if __name__ == "__main__":
    main()
