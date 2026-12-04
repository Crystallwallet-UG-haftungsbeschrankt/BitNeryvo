# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Verify the shipped two-block signed Legacy PT0 with our original partition verifier."""
import hashlib
import re
import struct
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.asymmetric import ec, utils

FAMILY_ABSOLUTE = 0xe48bff57
EXPECTED_POLICY_DIGEST = "954eda4b74915e4f2b456596605dbddb6bbdddeeda7b25eaed81407ae4719f6b"


def need(ok: bool, why: str) -> None:
    if not ok:
        raise ValueError(why)


def verify(data: bytes, expected_public_xy_sha256: str) -> dict:
    need(re.fullmatch(r'[0-9a-fA-F]{64}', expected_public_xy_sha256) is not None,
         'Expected external public-key fingerprint required')
    need(len(data) == 1024, 'Signed PT UF2 must have exactly two blocks')
    payload = bytearray()
    for index in range(2):
        block = data[index*512:(index+1)*512]
        header = struct.unpack_from('<8I', block)
        need(header == (0x0a324655, 0x9e5d5157, 0x2000,
                        0x10000000 + index*256, 256, index, 2,
                        FAMILY_ABSOLUTE), 'Signed PT UF2 header differs')
        need(struct.unpack_from('<I', block, 508)[0] == 0x0ab16f30 and
             not any(block[288:508]), 'Signed PT UF2 footer/padding differs')
        payload.extend(block[32:288])
    # PICOBIN block: exact PT/version/hash-def prefix, then one 132-byte
    # secp256k1 signature, one 36-byte SHA256 value, and the final tail.
    need(hashlib.sha256(payload[:0x68]).hexdigest() == EXPECTED_POLICY_DIGEST,
         'Signed PT policy bytes differ')
    need(struct.unpack_from('<I', payload, 0x68)[0] == 0x01002109 and
         struct.unpack_from('<I', payload, 0xec)[0] == 0x0000094b and
         struct.unpack_from('<I', payload, 0x110)[0] == 0x000043ff and
         struct.unpack_from('<I', payload, 0x114)[0] == 0 and
         struct.unpack_from('<I', payload, 0x118)[0] == 0xab123579 and
         not any(payload[0x11c:]), 'Signed PT metadata shape differs')
    digest = hashlib.sha256(payload[:0x68]).digest()
    need(payload[0xf0:0x110] == digest, 'Signed PT embedded hash differs')
    public = bytes(payload[0x6c:0xac])
    signature = bytes(payload[0xac:0xec])
    fingerprint = hashlib.sha256(public).hexdigest()
    need(fingerprint == expected_public_xy_sha256.lower(),
         'Signed PT uses an unexpected public key')
    key = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256K1(), b'\x04' + public)
    r, s = int.from_bytes(signature[:32], 'big'), int.from_bytes(signature[32:], 'big')
    key.verify(utils.encode_dss_signature(r, s), digest,
               ec.ECDSA(utils.Prehashed(hashes.SHA256())))
    return {'result': 'PASS_FIXED_SIGNED_PT_OFFLINE',
            'uf2_sha256': hashlib.sha256(data).hexdigest(),
            'public_xy_sha256': fingerprint,
            'policy_digest_sha256': EXPECTED_POLICY_DIGEST,
            'uf2_blocks': 2, 'signed': True,
            'device_access': False, 'otp_written': False}
