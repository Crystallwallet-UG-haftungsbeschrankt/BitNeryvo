# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
import tempfile
import unittest
from pathlib import Path
from tools.check_repository import content_issues, path_issues, missing_links, ALLOWED_ADDRESSES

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

if __name__ == "__main__":
    unittest.main()
