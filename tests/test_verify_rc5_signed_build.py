# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline synthetic-key tests: no production keys, files, tools or devices."""

import contextlib
import importlib.util
import io
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, utils


spec = importlib.util.spec_from_file_location("verify_rc5_signed_build",
    Path(__file__).resolve().parents[1] / "tools/verify_rc5_signed_build.py")
verify = importlib.util.module_from_spec(spec)
spec.loader.exec_module(verify)
s = verify.signed_image


def elf(regions, trailer=b""):
    data = bytearray(52 + 32 * len(regions))
    data[:52] = b"\x7fELF\x01\x01\x01" + bytes(9) + struct.pack(
        "<HHIIIIIHHHHHH", 2, 40, 1, s.RAM_START + 129, 52, 0, 0,
        52, 32, len(regions), 0, 0, 0)
    for i, (address, payload) in enumerate(regions):
        struct.pack_into("<8I", data, 52 + i * 32, 1, len(data), address, address,
                         len(payload), len(payload), 7, 4)
        data.extend(payload)
    return bytes(data) + trailer


def uf2(regions):
    pages = {}
    for address, payload in regions:
        for i, byte in enumerate(payload):
            at = address + i
            pages.setdefault(at & ~255, bytearray(256))[at & 255] = byte
    result = bytearray()
    for number, (address, payload) in enumerate(sorted(pages.items())):
        block = bytearray(512)
        struct.pack_into("<8I", block, 0, 0x0a324655, 0x9e5d5157, 0x2000,
                         address, 256, number, len(pages), s.FAMILY)
        block[32:288] = payload
        struct.pack_into("<I", block, 508, 0x0ab16f30)
        result.extend(block)
    return bytes(result)


def fixture(key, signed_payload_change=False, extra_load=False, short_load=False):
    initial = bytearray(512)
    struct.pack_into("<2I", initial, 0, 0x20040000, s.RAM_START + 145)
    struct.pack_into("<7I", initial, 32, s.START, 0x10210142, 0x203,
                     s.RAM_START, 0x3ff, 0, s.END)
    initial[128:160] = bytes(range(32))
    raw_regions = [(s.RAM_START, bytes(initial)), (0x20040000, bytes(4096))]
    raw = elf(raw_regions)
    final_ram = 0x20041000
    initial[36] = 0x7e
    struct.pack_into("<I", initial, 52, final_ram - s.RAM_START - 32)
    if signed_payload_change:
        initial[192] ^= 1
    regions = [(s.RAM_START, bytes(initial[:-4] if short_load else initial)), raw_regions[1]]
    if extra_load:
        regions.append((0x20042000, bytes(256)))
    delta = s.FLASH_START - s.RAM_START
    meta = bytearray(struct.pack("<4I", s.START, 0x18210142, 0x203, s.RAM_START))
    meta += struct.pack("<4I", 0x02000448, 0x00010002, 0x004e000b, 0x51)
    meta += struct.pack("<3I", 0x344, s.RAM_START + 145, 0x20040000)
    lm = final_ram + delta + len(meta)
    count = 1 + len(regions)
    meta += struct.pack("<I", count << 24 | (1 + 3 * count) << 8 | 6)
    meta += struct.pack("<3I", 0, s.RAM_START, s.RAM_END - s.RAM_START)
    for address, payload in regions:
        meta += struct.pack("<3I", (address + delta - lm) & 0xffffffff, address, len(payload))
    meta += struct.pack("<2I", 0x01000247, (len(meta) + 8) // 4)
    hashed = struct.pack("<I", s.RAM_END - s.RAM_START) + b"".join(p for _, p in regions) + meta
    digest = bytes.fromhex(s.sha(hashed))
    signature = key.sign(digest, ec.ECDSA(utils.Prehashed(hashes.SHA256())))
    r, ss = utils.decode_dss_signature(signature)
    public = key.public_key().public_bytes(serialization.Encoding.X962,
        serialization.PublicFormat.UncompressedPoint)[1:]
    meta += struct.pack("<I", 0x01002109) + public + r.to_bytes(32, "big") + ss.to_bytes(32, "big")
    meta += struct.pack("<I", 0x94b) + digest
    meta += struct.pack("<3I", ((len(meta) - 4) // 4) << 8 | 255,
                        (s.RAM_START + 32 - final_ram) & 0xffffffff, s.END)
    flash = [(a + delta, p) for a, p in regions] + [(final_ram + delta, bytes(meta))]
    return raw, uf2(flash), s.sha(public), flash


class SignedBuildComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.key = ec.generate_private_key(ec.SECP256K1())
        cls.raw, cls.packed, cls.fingerprint, cls.flash = fixture(cls.key)

    def compare(self, raw=None, packed=None):
        with patch.object(s, "TRUSTED_KEY_FP", self.fingerprint):
            return verify.compare_content(self.raw if raw is None else raw,
                                          self.packed if packed is None else packed)

    def test_complete_match_and_nonload_debug_data(self):
        for raw in (self.raw, self.raw + b"different non-loadable debug bytes"):
            result = self.compare(raw=raw)
            self.assertTrue(result["complete_content_match"])
            self.assertEqual(result["coverage"]["equal_load_bytes_after_seal"], 4608)
            self.assertFalse(result["source_provenance_proven"])

    def test_candidate_code_difference_fails(self):
        changed = bytearray(self.raw)
        changed[52 + 64 + 192] ^= 1
        result = self.compare(raw=bytes(changed))
        self.assertFalse(result["complete_content_match"])
        self.assertEqual(result["coverage"]["different_load_bytes"], 1)

    def test_valid_signature_does_not_prove_build_match(self):
        for option in ("signed_payload_change", "extra_load", "short_load"):
            with self.subTest(option=option):
                _, packed, _, _ = fixture(self.key, **{option: True})
                self.assertFalse(self.compare(packed=packed)["complete_content_match"])

    def test_original_metadata_not_blindly_ignored(self):
        for offset in (36, 52):
            changed = bytearray(self.raw)
            changed[52 + 64 + offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                self.compare(raw=bytes(changed))

    def test_signature_key_payload_and_padding_rejected(self):
        with patch.object(s, "TRUSTED_KEY_FP", "0" * 64), self.assertRaises(ValueError):
            verify.compare_content(self.raw, self.packed)
        changed = bytearray(self.packed)
        changed[32 + 192] ^= 1
        with self.assertRaises(ValueError):
            self.compare(packed=bytes(changed))
        regions = [(a, bytearray(data)) for a, data in s.uf2(self.packed).regions]
        regions[-1][1][-1] = 1
        with self.assertRaisesRegex(ValueError, "padding"):
            self.compare(packed=uf2(regions))
        regions = [(a, bytearray(data)) for a, data in self.flash]
        signature_item = s.one(s.chain(s.uf2(self.packed))[-1], 9)
        regions[-1][1][signature_item["address"] - regions[-1][0] + 68] ^= 1
        with self.assertRaises((ValueError, InvalidSignature)):
            self.compare(packed=uf2(regions))

    def test_extra_missing_duplicate_and_bad_uf2_blocks_rejected(self):
        variants = [uf2(self.flash + [(0x10050000, bytes(256))]),
                    self.packed[:-512], self.packed + self.packed[:512]]
        malformed = bytearray(self.packed)
        malformed[8] ^= 1
        variants.append(bytes(malformed))
        for packed in variants:
            with self.subTest(length=len(packed)), self.assertRaises(ValueError):
                self.compare(packed=packed)

    def test_overlap_and_truncated_elf_rejected(self):
        changed = bytearray(self.raw)
        struct.pack_into("<II", changed, 52 + 32 + 8, s.RAM_START, s.RAM_START)
        for raw in (bytes(changed), self.raw[:80]):
            with self.assertRaises(ValueError):
                self.compare(raw=raw)

    def test_reserved_unsigned_signature_header_bits_fail_closed(self):
        regions = [(a, bytearray(data)) for a, data in self.flash]
        item = s.one(s.chain(s.uf2(self.packed))[-1], 9)
        # These bits are outside the hashed prefix and do not change ECDSA.
        offset = item["address"] - regions[-1][0]
        regions[-1][1][offset + 2] ^= 1
        result = self.compare(packed=uf2(regions))
        self.assertTrue(result["signature_verified"])
        self.assertFalse(result["complete_content_match"])
        self.assertFalse(result["checks"]["signature_and_hash_item_headers"])

    def test_cli_json_exit_codes_and_release_pin(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            raw, packed, report = root / "raw.elf", root / "release.uf2", root / "report.json"
            raw.write_bytes(self.raw)
            packed.write_bytes(self.packed)
            for output in (raw, packed):
                with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as caught:
                    verify.main([str(raw), "--release-uf2", str(packed), "--output", str(output)])
                self.assertEqual(caught.exception.code, 2)
            self.assertEqual(raw.read_bytes(), self.raw)
            self.assertEqual(packed.read_bytes(), self.packed)
            args = [str(raw), "--release-uf2", str(packed), "--output", str(report)]
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(verify.main(args), 2)
            self.assertFalse(json.loads(report.read_text())["complete_content_match"])
            digest = self.compare()["independent_image_digest"]
            with patch.object(verify, "RELEASE_SHA256", s.sha(self.packed)), \
                 patch.object(verify, "RELEASE_IMAGE_DIGEST", digest), \
                 patch.object(s, "TRUSTED_KEY_FP", self.fingerprint), \
                 contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(verify.main(args), 0)
                changed = bytearray(self.raw)
                changed[52 + 64 + 192] ^= 1
                raw.write_bytes(changed)
                self.assertEqual(verify.main(args), 1)
                raw.write_bytes(b"not an ELF")
                self.assertEqual(verify.main(args), 2)

    def test_candidate_approval_is_source_bound_and_separate_from_historical_pin(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            raw, packed = root / "raw.elf", root / "candidate.uf2"
            raw.write_bytes(self.raw)
            packed.write_bytes(self.packed)
            digest = self.compare()["independent_image_digest"]
            policy_path = root / "helpers/windows/update_helper/backend_core.py"
            policy_path.parent.mkdir(parents=True)
            def policy(approved=digest, epoch=11):
                policy_path.write_text(f"EPOCH = {epoch}\nRELEASE = '1.2.3-RC5'\n"
                    f"APPROVED_IMAGE_DIGESTS = frozenset({{{approved!r}}})\n", encoding="utf-8")
            policy()
            with patch.object(verify, "ROOT", root), patch.object(s, "TRUSTED_KEY_FP", self.fingerprint):
                result = verify.check_candidate(raw, packed)
                self.assertTrue(result["complete_content_match"])
                self.assertTrue(result["approved_image_digest_verified"])
                self.assertFalse(result["release_archive_verified"])
                self.assertEqual(result["approval_source_sha256"], s.sha(policy_path.read_bytes()))
                self.assertNotEqual(result["uf2_sha256"], verify.RELEASE_SHA256)
                changed = bytearray(self.raw)
                changed[52 + 64 + 192] ^= 1
                raw.write_bytes(changed)
                self.assertFalse(verify.check_candidate(raw, packed)["complete_content_match"])
                policy(epoch=12)
                with self.assertRaisesRegex(ValueError, "rollback epoch"):
                    verify.check_candidate(raw, packed)
                policy(approved="0" * 64)
                # An adjacent package approval is not accepted as source policy.
                (root / "approval.json").write_text(json.dumps({"APPROVED_IMAGE_DIGESTS": [digest]}))
                with self.assertRaisesRegex(ValueError, "not approved"):
                    verify.check_candidate(raw, packed)

    def test_source_approval_policy_rejects_missing_ambiguous_or_dynamic_values(self):
        path = verify.ROOT / "helpers/windows/update_helper/backend_core.py"
        actual, _ = verify._read_approval_policy(path)
        self.assertEqual(len(actual["APPROVED_IMAGE_DIGESTS"]), 1)
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "policy.py"
            valid = "EPOCH = 11\nRELEASE = '1.2.3-RC5'\nAPPROVED_IMAGE_DIGESTS = frozenset({'" + "0" * 64 + "'})\n"
            for source in ("", "broken syntax !", valid + "EPOCH = 11\n", valid.replace("EPOCH = 11", "EPOCH = 10 + 1"),
                           valid.replace("frozenset", "load_approval"),
                           valid.replace("0" * 64, "not-a-hash")):
                path.write_text(source, encoding="utf-8")
                with self.subTest(source=source), self.assertRaises(ValueError):
                    verify._read_approval_policy(path)


if __name__ == "__main__":
    unittest.main()
