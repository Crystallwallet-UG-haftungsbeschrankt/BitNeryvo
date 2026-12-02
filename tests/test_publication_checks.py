# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
import tempfile
import json
import shutil
import unittest
from pathlib import Path
from tools.check_repository import content_issues, path_issues, missing_links, ALLOWED_ADDRESSES, case_package_issues, ROOT

class PublicationTests(unittest.TestCase):
    def test_detects_private_key_without_echo(self):
        value = "-----BEGIN " + "PRIVATE KEY-----"
        self.assertIn("private-key-material", content_issues(value))
        self.assertNotIn(value, content_issues(value))

    def test_detects_synthetic_token(self):
        self.assertIn("provider-token", content_issues("gh" + "p_" + "Z" * 36))

    def test_public_donation_addresses_allowed(self):
        for addr in ALLOWED_ADDRESSES:
            self.assertEqual([], content_issues(addr))

    def test_private_artifacts_blocked(self):
        for path in ["private/file.txt", "signing.key", "wallet.bin", ".env", "release.uf2"]:
            self.assertTrue(path_issues(path), path)

    def test_safe_paths_allowed(self):
        self.assertFalse(path_issues("docs/SECURITY_ARCHITECTURE.md"))
        self.assertFalse(path_issues(".env.example"))

    def test_links_and_escape(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/"target.md").write_text("ok")
            source = root/"README.md"
            self.assertEqual([], missing_links("[ok](target.md) [web](https://example.com/) [anchor](#x)", source, root))
            self.assertEqual(["missing.md", "../outside.md"], missing_links("[bad](missing.md) [out](../outside.md)", source, root))

class CasePublicationTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        shutil.copytree(ROOT / "hardware/case", self.root / "hardware/case")
        shutil.copytree(ROOT / "LICENSES", self.root / "LICENSES")
        shutil.copyfile(ROOT / "LICENSE", self.root / "LICENSE")

    def test_exact_package_passes(self):
        self.assertEqual([], case_package_issues(self.root))

    def test_changed_mesh_is_rejected(self):
        path = self.root / "hardware/case/extracted/rahmen-original.stl"
        path.write_text(path.read_text(encoding="utf-8") + "unexpected trailer\n", encoding="utf-8")
        self.assertTrue(case_package_issues(self.root))

    def test_missing_licence_notice_is_rejected(self):
        (self.root / "hardware/case/extracted/rahmen-original.stl.license").unlink()
        self.assertTrue(case_package_issues(self.root))

    def test_unlisted_file_is_rejected(self):
        (self.root / "hardware/case/unreviewed.txt").write_text("Unreviewed addition")
        self.assertTrue(case_package_issues(self.root))

    def test_manifest_escape_is_rejected(self):
        path = self.root / "hardware/case/MANIFEST.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        data["files"][0]["path"] = "../../../outside.stl"
        path.write_text(json.dumps(data), encoding="utf-8")
        self.assertTrue(case_package_issues(self.root))

if __name__ == "__main__":
    unittest.main()
