"""Offline source-material boundary tests; no network or device access."""
import importlib.util
import io
from pathlib import Path
import tempfile
import unittest
import zipfile
spec=importlib.util.spec_from_file_location('prepare_materials',Path(__file__).resolve().parents[1]/'prepare_materials.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class MaterialTests(unittest.TestCase):
    def test_archive_path_traversal_is_rejected(self):
        data=io.BytesIO()
        with zipfile.ZipFile(data,'w') as z:z.writestr('../outside','x')
        with self.assertRaisesRegex(ValueError,'Archive path'):m.checked_zip(data.getvalue())
    def test_unpinned_native_archive_is_rejected_before_probe(self):
        with tempfile.TemporaryDirectory() as tmp:
            archive=Path(tmp)/'untrusted.zip'
            with zipfile.ZipFile(archive,'w') as z:z.writestr('BitNeryvo-Firmware-Update/sources/BitNeryvo-Native-Relink-Windows-x64.zip',b'not approved')
            with self.assertRaisesRegex(ValueError,'differs from reviewed'):m.prepare(archive,Path(tmp)/'absent-probe')
    def test_corrupt_archive_is_rejected(self):
        with self.assertRaises(zipfile.BadZipFile):m.checked_zip(b'not a zip')
