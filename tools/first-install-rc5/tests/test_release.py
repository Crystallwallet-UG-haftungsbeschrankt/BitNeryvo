"""Offline cryptographic fixture tests; synthetic keys never accepted in production."""
import tempfile
from pathlib import Path
import unittest
from unittest.mock import patch
from cryptography.hazmat.primitives.asymmetric import ec
from update_helper import backend_core as b, signed_image as image
from first_install_package import TABLE_SHA256, verify_set
from signed_fixture import make_package

class ReleaseTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.directory=Path(self.tmp.name)
        self.fp=make_package(self.directory,ec.generate_private_key(ec.SECP256K1()))
        self.uf2=(self.directory/b.FIRMWARE_NAME).read_bytes()

    def test_synthetic_key_rejected_with_production_anchor(self):
        with patch.object(b,'APPROVED_IMAGE_DIGESTS',frozenset({'0'*64})):
            with self.assertRaises(b.UpdateError): b.verify_package(self.directory)

    def test_signature_and_exact_digest_both_required(self):
        with patch.object(image,'TRUSTED_KEY_FP',self.fp):
            good=image.verify_uf2(self.uf2)
            self.assertEqual(good['rollback_epoch'],11)
            for pins in (frozenset(),frozenset({'0'*64})):
                with patch.object(b,'APPROVED_IMAGE_DIGESTS',pins):
                    with self.assertRaises(b.UpdateError): b.verify_package(self.directory)
            with patch.object(b,'APPROVED_IMAGE_DIGESTS',frozenset({good['independent_image_digest']})):
                self.assertEqual(b.verify_package(self.directory).image_digest,good['independent_image_digest'])
                damaged=bytearray(self.uf2);damaged[32+130]^=1
                (self.directory/b.FIRMWARE_NAME).write_bytes(damaged)
                with self.assertRaises(b.UpdateError): b.verify_package(self.directory)

    def test_e10_cannot_pass_e11_metadata_gate(self):
        import signed_fixture
        # Create a valid E10 signature using the same tested fixture generator.
        source=Path(signed_fixture.__file__).read_text().replace('0x004e000b','0x004e000a')
        scope={'__file__':signed_fixture.__file__};exec(compile(source,'e10_fixture','exec'),scope)
        fp=scope['make_package'](self.directory,ec.generate_private_key(ec.SECP256K1()))
        with patch.object(image,'TRUSTED_KEY_FP',fp):
            with self.assertRaisesRegex(ValueError,'rollback 11'):
                image.verify_uf2((self.directory/b.FIRMWARE_NAME).read_bytes())

    def test_missing_full_pin_blocks_before_read(self):
        with patch('first_install_package.FIRMWARE_SHA256',''), patch.object(b,'regular_bytes') as read:
            with self.assertRaisesRegex(b.UpdateError,'not pinned'): verify_set(self.directory)
            read.assert_not_called()

    def test_b_pin_unchanged(self):
        self.assertEqual(TABLE_SHA256,'3b73c0b79115f59ac543a692c93bf584eac9e2a59bf90b6f9e726472baab232a')

if __name__=='__main__': unittest.main()
