# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Fail-closed, offline comparison of every RC5 load byte with a signed UF2.

This verifies artifact content, not source provenance, signer custody, hardware,
OTP, or a full-ELF byte identity. No signing tool, key, device, or network is used.
Only picotool 2.3.1's no-squash SRAM profile is supported: seal --sign --hash
--clear --no-squash --major 1 --minor 2 --rollback 11, then uf2 convert -o
0x10002000. See upstream picotool/2.3.1/bintool/bintool.cpp functions
set_block_ignored, set_next_block, place_new_block and get_lm_hash_data.
The original IMAGE_DEF type byte and next-block offset are reconstructed, never
masked. Missing/different code has no normalization or caller-supplied override.
"""

import argparse
import ast
import importlib.util
import json
from pathlib import Path
import re
import struct

from cryptography.exceptions import InvalidSignature


ROOT = Path(__file__).resolve().parents[1]
RAW_ELF = "main-build/bitneryvo_wallet_ram_candidate.raw.elf"
RELEASE_SHA256 = "a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04"
RELEASE_IMAGE_DIGEST = "a7fec38967df1ab733a92140123b48cbfdf4593dca0616e114126cbd9d1f4038"
spec = importlib.util.spec_from_file_location(
    "rc5_signed_image", ROOT / "helpers/windows/update_helper/signed_image.py")
signed_image = importlib.util.module_from_spec(spec)
spec.loader.exec_module(signed_image)


def need(condition, reason):
    if not condition:
        raise ValueError(reason)


def span(first, size):
    return {"address": f"0x{first:08x}", "bytes": size}


def compare_content(raw_bytes, uf2_bytes):
    """Verify the trusted signature and compare the entire supported raw image.

    Release pinning is performed by check(); this function also permits synthetic
    unit fixtures, with a test-only in-memory trusted-key patch. There is no CLI
    key or release-pin override.
    """
    s = signed_image
    authenticated = s.verify_uf2(uf2_bytes)
    packed = s.uf2(uf2_bytes)
    final = s.chain(packed)[-1]
    entries = s.signature(packed, s.TRUSTED_KEY_FP)[1]
    raw, debugger_entry, segments = s.elf(raw_bytes)
    need(all(s.RAM_START <= x["va"] < x["va"] + x["mem"] <= s.RAM_END
             and x["pa"] == x["va"] for x in segments), "Expected no-flash SRAM ELF")
    ordered = sorted((x["va"], x["va"] + x["mem"]) for x in segments)
    need(all(a[1] <= b[0] for a, b in zip(ordered, ordered[1:])),
         "Overlapping ELF runtime segments")
    need(debugger_entry & 1, "Thumb debugger entry required")
    raw.read(debugger_entry & ~1, 2)
    old_blocks = s.chain(raw)
    need(len(old_blocks) == 1, "Only one original PICOBIN block is supported")
    old = old_blocks[0]
    need([x["type"] for x in old["items"]] == [0x42, 3],
         "Unsupported original PICOBIN items")
    need(old["items"][0]["data"] == struct.pack("<I", 0x10210142),
         "Unexpected original IMAGE_DEF")
    need(old["items"][1]["data"] == struct.pack("<2I", 0x203, s.RAM_START),
         "Unexpected original vector table")
    need(raw.word(old["tail"] + 4) == 0, "Original metadata must be self-linked")

    delta = s.FLASH_START - s.RAM_START
    expected_final_ram = max(a + len(data) for a, data in raw.regions)
    expected_final = expected_final_ram + delta
    need(expected_final_ram % 4 == 0, "Unaligned final metadata location")
    patched = {a + i: byte for a, data in raw.regions for i, byte in enumerate(data)}
    replacements = [(old["address"] + 4, b"\x7e"),
                    (old["tail"] + 4, struct.pack("<I", expected_final_ram - old["address"]))]
    for address, data in replacements:
        for i, byte in enumerate(data):
            need(address + i in patched, "Unbacked metadata transformation")
            patched[address + i] = byte

    expected_loads = [(a + delta, a, len(data)) for a, data in raw.regions]
    # Rebuild the generated metadata prefix, including version and load-map.
    # Signature and hash are separately authenticated by the existing verifier.
    sp, reset = struct.unpack("<2I", raw.read(s.RAM_START, 8))
    prefix = bytearray(struct.pack("<4I", s.START, 0x18210142, 0x203, s.RAM_START))
    prefix += struct.pack("<4I", 0x02000448, 0x00010002, 0x004e000b, 0x51)
    prefix += struct.pack("<3I", 0x344, reset, sp)
    lm_address = expected_final + len(prefix)
    expected_entries = [(0, s.RAM_START, s.RAM_END - s.RAM_START), *expected_loads]
    need(len(expected_entries) < 128, "Excessive load-map entries")
    prefix += struct.pack("<I", len(expected_entries) << 24 |
                          (1 + 3 * len(expected_entries)) << 8 | 6)
    for source, target, size in expected_entries:
        prefix += struct.pack("<3I", (source - lm_address) & 0xffffffff if source else 0,
                              target, size)
    prefix += struct.pack("<2I", 0x01000247, (len(prefix) + 8) // 4)
    observed_prefix = packed.read(final["address"], s.one(final, 0x47)["address"] +
                                  8 - final["address"])
    expected_tail = struct.pack("<3I", ((len(prefix) + 132 + 36 - 4) // 4) << 8 | 255,
                                (old["address"] + delta - expected_final) & 0xffffffff, s.END)
    observed = {target + i: byte for source, target, size in entries[1:]
                for i, byte in enumerate(packed.read(source, size))}
    common = patched.keys() & observed.keys()
    unequal = sorted(a for a in common if patched[a] != observed[a])
    missing = patched.keys() - observed.keys()
    extra = observed.keys() - patched.keys()
    checks = {
        "exact_load_map": entries == expected_entries,
        "all_original_load_bytes_equal_after_seal": not unequal and not missing and not extra,
        "generated_metadata_address": final["address"] == expected_final,
        "generated_metadata_prefix": observed_prefix == bytes(prefix),
        "signature_and_hash_item_headers": s.one(final, 9)["header"] == 0x01002109 and
                                           s.one(final, 0x4b)["header"] == 0x94b,
        "generated_metadata_tail": packed.read(final["tail"], 12) == expected_tail,
        "reset_vector": authenticated["entry"] == reset and sp == 0x20040000,
        "original_metadata_chain": [b["address"] for b in s.chain(packed)] ==
                                   [old["address"] + delta, expected_final],
    }
    matched = all(checks.values())
    return {
        "schema": "rc5-signed-build-content-v1",
        "status": "PASS_BUILD_CONTENT_MATCH" if matched else "FAIL_BUILD_CONTENT_MISMATCH",
        "complete_content_match": matched,
        "raw_elf_sha256": s.sha(raw_bytes), "uf2_sha256": s.sha(uf2_bytes),
        "independent_image_digest": authenticated["independent_image_digest"],
        "signature_verified": True, "signing_key_fingerprint": s.TRUSTED_KEY_FP,
        "rollback_epoch": authenticated["rollback_epoch"],
        "checks": checks,
        "coverage": {
            "raw_load_bytes": len(patched), "signed_load_bytes": len(observed),
            "equal_load_bytes_after_seal": len(common) - len(unequal),
            "different_load_bytes": len(unequal), "raw_bytes_without_signed_load": len(missing),
            "signed_bytes_without_raw_load": len(extra),
            "first_different_ram_addresses": [f"0x{a:08x}" for a in unequal[:16]],
            "signed_metadata_bytes": final["end"] - final["address"],
            "uf2_payload_bytes": sum(len(data) for _, data in packed.regions),
            "all_uf2_pages_and_zero_padding_checked": True,
        },
        "seal_transformations": [span(a, len(data)) | {"expected_hex": data.hex()}
                                 for a, data in replacements],
        "source_provenance_proven": False, "hardware_operations": False,
        "scope": "Complete load content plus reconstructed/authenticated metadata and UF2 padding; "
                 "not source provenance, full ELF identity, hardware acceptance, or OTP enforcement.",
    }


def check(build, release_uf2):
    raw_path = build / RAW_ELF if build.is_dir() else build
    uf2_bytes = release_uf2.read_bytes()
    need(signed_image.sha(uf2_bytes) == RELEASE_SHA256, "UF2 differs from pinned public RC5 release")
    result = compare_content(raw_path.read_bytes(), uf2_bytes)
    need(result["independent_image_digest"] == RELEASE_IMAGE_DIGEST,
         "Authenticated image digest differs from public RC5 evidence")
    result["published_release_pin_verified"] = True
    return result


def _read_approval_policy(path):
    """Read fixed source constants without importing an executable update backend.

    Restrict the syntax to the backend's current literal declarations. A changed
    or ambiguous policy fails closed instead of silently evaluating expressions.
    This path is fixed by check_candidate(), never supplied by a release archive.
    """
    source = path.read_bytes()
    try:
        tree = ast.parse(source, filename=str(path))
    except SyntaxError as exc:
        raise ValueError("Invalid source approval policy syntax") from exc
    values = {}
    for name in ("EPOCH", "RELEASE", "APPROVED_IMAGE_DIGESTS"):
        bindings = [node for node in ast.walk(tree) if isinstance(node, ast.Name) and
                    isinstance(node.ctx, ast.Store) and node.id == name]
        assignments = [node for node in tree.body if isinstance(node, ast.Assign) and
                       len(node.targets) == 1 and isinstance(node.targets[0], ast.Name) and
                       node.targets[0].id == name]
        need(len(bindings) == len(assignments) == 1, "Ambiguous source approval policy: " + name)
        value = assignments[0].value
        if name == "APPROVED_IMAGE_DIGESTS":
            need(isinstance(value, ast.Call) and isinstance(value.func, ast.Name) and
                 value.func.id == "frozenset" and len(value.args) == 1 and not value.keywords,
                 "Expected fixed source approval digest set")
            value = ast.literal_eval(value.args[0])
            need(isinstance(value, set) and len(value) == 1 and
                 all(isinstance(digest, str) and re.fullmatch("[0-9a-f]{64}", digest)
                     for digest in value), "Exactly one reviewed source image digest required")
            values[name] = frozenset(value)
        else:
            values[name] = ast.literal_eval(value)
    need(type(values["EPOCH"]) is int and 1 <= values["EPOCH"] <= 65535,
         "Invalid source rollback epoch")
    need(isinstance(values["RELEASE"], str) and bool(values["RELEASE"]),
         "Invalid source release identifier")
    return values, signed_image.sha(source)


def check_candidate(raw_path, uf2_path):
    """Release-gate API for a separately downloaded/pinned candidate archive.

    The caller must independently verify its ZIP pin and the trusted source tag.
    Approval comes only from this checkout's backend_core.APPROVED_IMAGE_DIGESTS
    and EPOCH, never from the archive, adjacent JSON, or caller-supplied digests.
    This does not impose the historical RC5 exact-file hash. The fixed signing
    key and supported RC5/E11 format still apply; a new epoch needs an explicitly
    reviewed verifier update. A signed but unapproved image raises ValueError;
    approved images with different build content return complete_content_match=False.
    """
    policy_path = ROOT / "helpers/windows/update_helper/backend_core.py"
    policy, policy_hash = _read_approval_policy(policy_path)
    result = compare_content(Path(raw_path).read_bytes(), Path(uf2_path).read_bytes())
    need(result["rollback_epoch"] == policy["EPOCH"],
         "Signed rollback epoch differs from trusted source approval")
    need(result["independent_image_digest"] in policy["APPROVED_IMAGE_DIGESTS"],
         "Valid signature, but image is not approved by trusted source")
    result.update({
        "approved_image_digest_verified": True,
        "approval_source": "helpers/windows/update_helper/backend_core.py",
        "approval_source_sha256": policy_hash,
        "approval_release": policy["RELEASE"], "approval_epoch": policy["EPOCH"],
        "release_archive_verified": False,
    })
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="public build directory or unsigned raw ELF file")
    parser.add_argument("--release-uf2", type=Path, required=True)
    parser.add_argument("--output", type=Path, help="write the same machine-readable JSON report")
    args = parser.parse_args(argv)
    raw_path = args.build / RAW_ELF if args.build.is_dir() else args.build
    if args.output:
        for source in (raw_path, args.release_uf2):
            if (args.output.resolve() == source.resolve() or
                    args.output.exists() and source.exists() and args.output.samefile(source)):
                parser.error("report output must not overwrite an input artifact")
    try:
        result = check(args.build, args.release_uf2)
        code = 0 if result["complete_content_match"] else 1
    except (OSError, ValueError, InvalidSignature, struct.error) as exc:
        result = {"schema": "rc5-signed-build-content-v1", "status": "ERROR_UNVERIFIABLE",
                  "complete_content_match": False, "reason": str(exc) or type(exc).__name__}
        code = 2
    text = json.dumps(result, indent=2) + "\n"
    if args.output:
        try:
            args.output.write_text(text, encoding="utf-8")
        except OSError as exc:
            parser.exit(2, f"report output unavailable: {exc}\n")
    print(text, end="", flush=True)
    return code


if __name__ == "__main__":
    raise SystemExit(main())
