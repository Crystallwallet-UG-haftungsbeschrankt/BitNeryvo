# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline Linux bootstrap input-boundary tests; no downloads or firmware build."""

import contextlib
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile


ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("linux_bootstrap", ROOT / "firmware/build_linux_pinned.py")
bootstrap = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bootstrap)


class LinuxBootstrapTests(unittest.TestCase):
    def test_hash_verified_download_and_cache(self):
        blob = b"synthetic pinned package"
        item = {"filename": "package.tar", "sha256": hashlib.sha256(blob).hexdigest(),
                "url": "https://example.invalid/package.tar"}
        with tempfile.TemporaryDirectory() as temporary, contextlib.redirect_stdout(io.StringIO()):
            cache = Path(temporary)
            with patch.object(bootstrap.urllib.request, "urlopen", return_value=io.BytesIO(blob)) as opened:
                result = bootstrap.download(cache, item)
                self.assertEqual(result.read_bytes(), blob)
                self.assertEqual(bootstrap.download(cache, item), result)
                self.assertEqual(opened.call_count, 1)
            result.write_bytes(b"corrupt existing package")
            with patch.object(bootstrap.urllib.request, "urlopen") as opened:
                with self.assertRaisesRegex(ValueError, "Cached input differs"):
                    bootstrap.download(cache, item)
                opened.assert_not_called()

    def test_bad_download_never_becomes_cached_input(self):
        item = {"filename": "package.tar", "sha256": "0" * 64,
                "url": "https://example.invalid/package.tar"}
        with tempfile.TemporaryDirectory() as temporary, contextlib.redirect_stdout(io.StringIO()):
            cache = Path(temporary)
            with patch.object(bootstrap.urllib.request, "urlopen", return_value=io.BytesIO(b"corrupt")):
                with self.assertRaisesRegex(ValueError, "Downloaded input differs"):
                    bootstrap.download(cache, item)
            self.assertEqual(list(cache.iterdir()), [])

    def test_linux_wheels_follow_shared_versions(self):
        common = json.loads((ROOT / "firmware/build-lock.json").read_text())
        linux = json.loads((ROOT / "firmware/build-linux-lock.json").read_text())
        versions = {entry["name"]: entry["version"] for entry in common["wheels"]}
        self.assertEqual(set(versions), {entry["name"] for entry in linux["wheels"]})
        for item in linux["wheels"]:
            self.assertTrue(item["filename"].startswith(item["name"] + "-" + versions[item["name"]] + "-"))
            self.assertIn("x86_64", item["filename"])
            self.assertRegex(item["sha256"], "^[0-9a-f]{64}$")
        self.assertNotIn("git", linux)
        self.assertNotIn("sparrow_icon", linux["archives"])

    def test_nonempty_output_rejected_before_tools_or_network(self):
        with tempfile.TemporaryDirectory() as temporary:
            build = Path(temporary) / "build"
            build.mkdir()
            (build / "keep.txt").write_text("user data")
            common = json.loads((ROOT / "firmware/build-lock.json").read_text())
            with patch.object(bootstrap.sys, "platform", "linux"), \
                 patch.object(bootstrap.platform, "machine", return_value="x86_64"), \
                 patch.object(bootstrap.platform, "python_version", return_value=common["python"]), \
                 patch.object(bootstrap.shutil, "which", return_value="/usr/bin/git"), \
                 patch.object(bootstrap, "run") as run, contextlib.redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as caught:
                    bootstrap.main(["--out-dir", str(build), "--cache-dir", str(Path(temporary) / "cache")])
                self.assertEqual(caught.exception.code, 2)
                run.assert_not_called()
            self.assertEqual((build / "keep.txt").read_text(), "user data")
            self.assertFalse(Path(str(build) + ".tools").exists())

    def test_only_pinned_target_libraries_are_installed(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            arm = root / "arm"
            arm.mkdir()
            archive = root / "reviewed.zip"
            native, canonical = b"!<arch>\nnative fixture", b"!<arch>\ncanonical fixture"
            entries = []
            with zipfile.ZipFile(archive, "w") as source:
                for name in ("libg.a", "libgcc.a"):
                    (arm / name).write_bytes(native)
                    source.writestr("target/" + name, canonical)
                    entries.append({"target": name, "member": "target/" + name,
                        "native_sha256": hashlib.sha256(native).hexdigest(),
                        "sha256": hashlib.sha256(canonical).hexdigest()})
                source.writestr("bin/compiler.exe", b"must never be extracted")
            with self.assertRaisesRegex(ValueError, "hash mismatch"):
                bootstrap.install_target_libraries(arm, archive,
                    [entries[0], dict(entries[1], sha256="0" * 64)])
            self.assertEqual((arm / "libg.a").read_bytes(), native)
            with self.assertRaisesRegex(ValueError, "native ARM"):
                bootstrap.install_target_libraries(arm, archive, [dict(entries[0], target="../outside")])
            bootstrap.install_target_libraries(arm, archive, entries)
            self.assertEqual({p.name for p in arm.iterdir()}, {"libg.a", "libgcc.a"})
            self.assertTrue(all(p.read_bytes() == canonical for p in arm.iterdir()))


if __name__ == "__main__":
    unittest.main()
