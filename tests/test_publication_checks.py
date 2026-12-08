# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
import tempfile
import hashlib
import io
import json
import shutil
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock
from tools.check_repository import (content_issues, path_issues, missing_links,
                                    ALLOWED_ADDRESSES, APPROVED_ARTWORK_SHA256,
                                    APPROVED_FONTS_SHA256, approved_artwork,
                                    approved_font, case_package_issues, ROOT, run)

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

    def test_only_exact_artwork_paths_and_hashes_allowed(self):
        names = ["artwork/interface/boot.png", "artwork/interface/portrait.png",
                 "artwork/interface/emblem.png", "artwork/gallery/bitneryvo-rc4.png"]
        self.assertEqual(set(names), set(APPROVED_ARTWORK_SHA256))
        for name in names:
            self.assertTrue(approved_artwork(name, (ROOT / name).read_bytes()), name)
        images = {name: b"\x89PNG\r\n\x1a\n" + bytes([i]) for i, name in enumerate(names)}
        digests = {name: hashlib.sha256(data).hexdigest() for name, data in images.items()}
        with mock.patch.dict(APPROVED_ARTWORK_SHA256, digests, clear=True):
            for name, data in images.items():
                self.assertTrue(path_issues(name))
                self.assertTrue(approved_artwork(name, data))
                self.assertFalse(approved_artwork(name, data + b"changed"))
                self.assertFalse(approved_artwork("private/" + Path(name).name, data))
                self.assertFalse(approved_artwork("artwork/interface/copy.png", data))
            for name, other in zip(names, names[1:] + names[:1]):
                self.assertFalse(approved_artwork(name, images[other]))
        self.assertTrue(path_issues("artwork/interface/other.png"))
        self.assertTrue(path_issues("firmware.bin"))

    def test_history_checks_same_blob_at_each_path(self):
        name = "artwork/interface/boot.png"
        data = b"\x89PNG\r\n\x1a\nsynthetic"
        tree = ("100644 blob 1234\t" + name + "\0"
                "100644 blob 1234\tartwork/interface/copy.png\0").encode()
        def fake_git(*args):
            if args == ("ls-files", "-z", "--cached", "--others", "--exclude-standard"):
                return b""
            if args == ("rev-list", "--all"):
                return b"abcd\n"
            if args == ("ls-tree", "-r", "-z", "abcd"):
                return tree
            if args == ("cat-file", "blob", "1234"):
                return data
            raise AssertionError(args)
        output = io.StringIO()
        with mock.patch.dict(APPROVED_ARTWORK_SHA256, {name: hashlib.sha256(data).hexdigest()}, clear=True), \
             mock.patch("tools.check_repository.git", side_effect=fake_git), \
             mock.patch("tools.check_repository.case_package_issues", return_value=[]), \
             redirect_stdout(output):
            self.assertEqual(1, run(history=True))
        self.assertIn("history:artwork/interface/copy.png", output.getvalue())
        self.assertNotIn("FAIL history:" + name, output.getvalue())

    def test_only_exact_noto_font_paths_and_upstream_hashes_allowed(self):
        names = {
            "firmware/source/assets/premium/NotoSans-Regular.ttf",
            "firmware/source/assets/premium/NotoSans-Bold.ttf",
        }
        self.assertEqual(names, set(APPROVED_FONTS_SHA256))
        for name in names:
            data = (ROOT / name).read_bytes()
            self.assertTrue(path_issues(name))
            self.assertTrue(approved_font(name, data))
            self.assertFalse(approved_font(name, data + b"changed"))
            self.assertFalse(approved_font("private/" + Path(name).name, data))
            self.assertFalse(approved_font("firmware/source/assets/premium/copy.ttf", data))
        self.assertTrue(path_issues("firmware/source/assets/premium/other.ttf"))

    def test_history_rejects_same_font_blob_at_other_path(self):
        name = "firmware/source/assets/premium/NotoSans-Regular.ttf"
        data = (ROOT / name).read_bytes()
        tree = ("100644 blob 1234\t" + name + "\0"
                "100644 blob 1234\tfirmware/source/assets/premium/copy.ttf\0").encode()
        def fake_git(*args):
            if args == ("ls-files", "-z", "--cached", "--others", "--exclude-standard"):
                return b""
            if args == ("rev-list", "--all"):
                return b"abcd\n"
            if args == ("ls-tree", "-r", "-z", "abcd"):
                return tree
            if args == ("cat-file", "blob", "1234"):
                return data
            raise AssertionError(args)
        output = io.StringIO()
        with mock.patch("tools.check_repository.git", side_effect=fake_git), \
             mock.patch("tools.check_repository.case_package_issues", return_value=[]), \
             redirect_stdout(output):
            self.assertEqual(1, run(history=True))
        self.assertIn("history:firmware/source/assets/premium/copy.ttf", output.getvalue())
        self.assertNotIn("FAIL history:" + name, output.getvalue())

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
        path = self.root / "hardware/case/models/frame-r9.stl"
        path.write_text(path.read_text(encoding="utf-8") + "unexpected trailer\n", encoding="utf-8")
        self.assertTrue(case_package_issues(self.root))

    def test_missing_licence_notice_is_rejected(self):
        (self.root / "hardware/case/models/frame-r9.stl.license").unlink()
        self.assertTrue(case_package_issues(self.root))

    def test_unlisted_file_is_rejected(self):
        (self.root / "hardware/case/unreviewed.txt").write_text("Unreviewed addition")
        self.assertTrue(case_package_issues(self.root))

    def test_old_stl_rejected_even_with_updated_checksums(self):
        case = self.root / "hardware/case"
        old = case / "extracted/rahmen-original.stl"
        old.parent.mkdir()
        shutil.copyfile(case / "models/frame-r9.stl", old)
        shutil.copyfile(case / "models/frame-r9.stl.license", Path(str(old) + ".license"))
        sums = case / "SHA256SUMS"
        with sums.open("a", encoding="utf-8") as stream:
            for path in (old, Path(str(old) + ".license")):
                digest = hashlib.sha256(path.read_bytes()).hexdigest()
                stream.write(f"{digest}  {path.relative_to(self.root).as_posix()}\n")
        self.assertTrue(case_package_issues(self.root))

    def test_manifest_escape_is_rejected(self):
        path = self.root / "hardware/case/MANIFEST.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        data["files"][0]["path"] = "../../../outside.stl"
        path.write_text(json.dumps(data), encoding="utf-8")
        self.assertTrue(case_package_issues(self.root))

if __name__ == "__main__":
    unittest.main()
