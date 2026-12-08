# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Verify that release evidence is bound to the compared files and tagged sources."""

import copy
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import release_evidence as evidence


def package(files, manifest=None):
    buffer = io.BytesIO()
    if manifest is None:
        manifest = "".join(f"{evidence.sha(data)}  {name}\n" for name, data in files)
    with ZipFile(buffer, "w") as archive:
        for name, data in files:
            archive.writestr(name, data)
        archive.writestr("SHA256SUMS.txt", manifest)
    buffer.seek(0)
    return buffer


class ReleaseEvidenceTests(unittest.TestCase):
    def test_compare_every_output_and_refuse_same_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            a, b = [Path(tmp) / n for n in ("first", "second")]
            for root in (a, b):
                for name in evidence.BUILD_FILES:
                    f = root / name
                    f.parent.mkdir(parents=True)
                    f.write_bytes(name.encode())
            self.assertEqual(set(evidence.compare_build(a, b)), set(evidence.BUILD_FILES))
            with self.assertRaisesRegex(ValueError, "same file"):
                evidence.compare_build(a, a)
            (b / evidence.BUILD_FILES[-1]).write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "comparison failed"):
                evidence.compare_build(a, b)

    def test_signed_archive_and_licences(self):
        files = [(evidence.IMAGE, b"firmware"), ("licenses/FatFs-LICENSE.TXT", b"notice")]
        self.assertEqual(evidence.unpack(package(files)), b"firmware")
        for invalid in ("../C-PRODUCTION.signed.uf2", "tool.exe", "licenses/../../new.txt"):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                evidence.unpack(package(files + [(invalid, b"extra")]))
        with self.assertRaises(ValueError):
            evidence.unpack(package(files + [("licenses/fatfs-license.txt", b"alias")]))

    def test_reject_incomplete_or_wrong_internal_checksum(self):
        files = [(evidence.IMAGE, b"firmware"), ("NOTICE.txt", b"notice")]
        with self.assertRaisesRegex(ValueError, "incomplete"):
            evidence.unpack(package(files, f"{evidence.sha(b'firmware')}  {evidence.IMAGE}\n"))
        with self.assertRaisesRegex(ValueError, "mismatch"):
            evidence.unpack(package(files, f"{'0'*64}  {evidence.IMAGE}\n{evidence.sha(b'notice')}  NOTICE.txt\n"))

    def test_runner_and_checkout_identity_enforced(self):
        a = {
            "commit": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=evidence.ROOT, text=True).strip(),
            "builder_sha256": evidence.sha((evidence.ROOT / evidence.BUILDER).read_bytes()),
            "lock_sha256": evidence.sha((evidence.ROOT / evidence.LOCK).read_bytes()),
            "byte_compared": True,
            "layout": {"status": "PASS", "sha256": evidence.sha(b"x")},
            "host": {"platform": "test runner"},
            "arm_load": {"entry": "0x20000179", "segments": []},
            "files": {name: {"size": 1, "sha256": evidence.sha(b"x")} for name in evidence.BUILD_FILES},
        }
        b = copy.deepcopy(a)
        b["byte_compared"] = False
        self.assertEqual(evidence.compare_records([a, b])["byte_comparison"], "passed")
        for key in ("commit", "builder_sha256", "lock_sha256", "files", "byte_compared"):
            with self.subTest(key=key), self.assertRaises(ValueError):
                evidence.compare_records([a, {**b, key: "changed"}])

    def test_every_firmware_download_is_bound_to_the_verified_image(self):
        blob, image = evidence.sha(b"zip"), evidence.sha(b"uf2")
        name = "BitNeryvo-FW1.2.3-test.zip"
        inventory = [{"name": name, "digest": "sha256:" + blob}]
        other = {"name": evidence.IMAGE, "digest": "sha256:" + image}
        self.assertEqual(evidence.draft_assets(inventory + [other], name, blob, image),
                         {name: blob, evidence.IMAGE: image})
        for item in ({**other, "digest": "sha256:" + blob}, {**other, "name": "second.uf2"},
                     {**other, "name": "BitNeryvo-FWother.zip"}, {**other, "digest": None}, inventory[0]):
            with self.subTest(item=item), self.assertRaises(ValueError):
                evidence.draft_assets(inventory + [item], name, blob, image)

    def test_linux_gate_checks_loaded_code_even_with_matching_usb(self):
        fw, usb = evidence.BUILD_FILES
        win = {"source_commit": "tagged", "files": {fw: {"sha256": "full"}, usb: {"sha256": "usb"}},
               "lock_sha256": "common", "arm_load": {"entry": "entry", "segments": [{"sha256": "loaded"}]}}
        linux = {"status": "BUILT_UNSIGNED", "source_commit": "tagged", "source_worktree_dirty": False,
                 "linux_lock_sha256": evidence.sha((evidence.ROOT / "firmware/build-linux-lock.json").read_bytes()),
                 "build_lock_sha256": "common", "nonsecure_sha256": "usb", "raw_elf_sha256": "debug-differs",
                 "platform": "test runner", "elf_entry": "entry", "pt_load_segments": [{"sha256": "loaded"}]}
        self.assertFalse(evidence.compare_linux(win, linux)["complete_elf_byte_equal"])
        with self.assertRaisesRegex(ValueError, "different ARM"):
            evidence.compare_linux(win, {**linux, "pt_load_segments": [{"sha256": "different"}]})
