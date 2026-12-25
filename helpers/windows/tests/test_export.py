# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Public descriptor file checks without a device or wallet data."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from app.transport.watch_bitneryvo_exports import _paste_file
from app.transport.receive_sparrow_export import (
    descriptor_checksum_ok, descriptor_with_checksum, write_export,
)


def synthetic_xpub() -> str:
    # Public secp256k1 generator point, dummy chain code and account metadata.
    public_key = bytes.fromhex(
        "0279be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798"
    )
    raw = (bytes.fromhex("0488b21e") + b"\x03" + b"\x00" * 4
           + bytes.fromhex("80000000") + b"\x11" * 32 + public_key)
    payload = raw + hashlib.sha256(hashlib.sha256(raw).digest()).digest()[:4]
    alphabet = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz"
    value = int.from_bytes(payload, "big")
    encoded = ""
    while value:
        value, digit = divmod(value, 58)
        encoded = alphabet[digit] + encoded
    return encoded


def synthetic_packet(*, bad_checksum: bool = False) -> bytes:
    xpub = synthetic_xpub()
    prefix = f"wpkh([00000000/84h/0h/0h]{xpub}"
    receive = descriptor_with_checksum(prefix + "/0/*)")
    change = descriptor_with_checksum(prefix + "/1/*)")
    if bad_checksum:
        receive = receive[:-1] + ("q" if receive[-1] != "q" else "p")
    return (f"BWT-PUB-2\nFPR=00000000\nXPUB={xpub}\n"
            f"RECEIVE={receive}\nCHANGE={change}\nEND\n").encode("ascii")


class PublicExportTests(unittest.TestCase):
    def test_bip380_reference_checksum(self):
        self.assertTrue(descriptor_checksum_ok("raw(deadbeef)#89f8spxm"))
        self.assertEqual(descriptor_with_checksum("raw(deadbeef)"),
                         "raw(deadbeef)#89f8spxm")

    def test_creates_sparrow_multipath_descriptor(self):
        with tempfile.TemporaryDirectory() as temporary:
            out_dir = Path(temporary) / "export"
            manifest = write_export(synthetic_packet(), out_dir)
            sparrow = (out_dir / "sparrow-descriptor.txt").read_text(encoding="ascii")
            self.assertEqual(manifest["sparrow_import_file"], "sparrow-descriptor.txt")
            self.assertTrue(descriptor_checksum_ok(sparrow.strip()))
            self.assertIn("/<0;1>/*)", sparrow)
            self.assertEqual(manifest["sparrow_descriptor_sha256"],
                             hashlib.sha256(sparrow.strip().encode("ascii")).hexdigest())
            self.assertEqual((out_dir / "descriptors.txt").read_text(encoding="ascii").count("\n\n"), 1)
            self.assertEqual(json.loads((out_dir / "manifest.json").read_text(encoding="utf-8"))["format"],
                             "BWT-PUB-2")

    def test_sparrow_instructions_share_one_set_of_fields_in_both_languages(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            _paste_file(folder, {"FPR": "demo-fingerprint", "XPUB": "demo-account-key"})
            text = (folder / "Sparrow-Einfuegen.txt").read_text(encoding="utf-8")
            german, english = text.split("\nEnglish\n")
            for part in (german, english):
                for term in ("Native Segwit", "sparrow-descriptor.txt", "packet_sha256",
                             "manifest.json", "xpub"):
                    self.assertIn(term, part)
            self.assertIn("privaten Schlüssel", german)
            self.assertIn("private keys", english)
            for value in ("demo-fingerprint", "demo-account-key", "m/84'/0'/0'"):
                self.assertEqual(text.count(value), 1)

    def test_bad_checksum_creates_no_export_directory(self):
        with tempfile.TemporaryDirectory() as temporary:
            out_dir = Path(temporary) / "export"
            with self.assertRaises(ValueError):
                write_export(synthetic_packet(bad_checksum=True), out_dir)
            self.assertFalse(out_dir.exists())


if __name__ == "__main__":
    unittest.main()
