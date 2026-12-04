# Copyright 2026 Crystallwallet UG (haftungsbeschrÃ¤nkt) Â· TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Authenticate both RC5 first-install inputs and construct a fixed flash image offline."""

import hashlib
import re
import struct
from dataclasses import dataclass
from pathlib import Path

from update_helper import backend_core as release
from update_helper.signed_image import TRUSTED_KEY_FP

from . import partition

BASE = 0x10000000
SECTOR_SIZE = 4096
TABLE_NAME = "B-PARTITION.signed.uf2"
TABLE_SHA256 = "3b73c0b79115f59ac543a692c93bf584eac9e2a59bf90b6f9e726472baab232a"
FIRMWARE_SHA256 = "a9207f7183507e09251e4f8ca865096479401a8f638bf86ee0a7bb9f7a89ba04"


@dataclass(frozen=True)
class InstallPlan:
    fingerprint: str
    firmware_sha256: str
    partition_sha256: str
    sectors: tuple[tuple[int, bytes], ...]


def verify_set(directory):
    release.need(re.fullmatch("[0-9a-f]{64}", FIRMWARE_SHA256) is not None,
                 "Final signed RC5 UF2 hash is not pinned; offline package build required")
    directory = Path(directory)
    pt = release.regular_bytes(directory / TABLE_NAME, 1024)
    partition.verify(pt, TRUSTED_KEY_FP)
    pt_hash = hashlib.sha256(pt).hexdigest()
    release.need(pt_hash == TABLE_SHA256, "Partition file differs from the RC5 first-install set")
    firmware = release.verify_package(directory)
    firmware_hash = hashlib.sha256(firmware.uf2).hexdigest()
    release.need(firmware_hash == FIRMWARE_SHA256, "Firmware differs from the shipped RC5/E11 file")

    # Each input supplied its addresses, lengths and page contents to the verifiers.
    # Fill every other byte in the boot area with erased flash, including sector 1.
    # This image ends before RESERVED and never includes VAULT.
    contents = bytearray(b"\xff" * (release.END - BASE))
    for offset in range(0, len(pt), 512):
        relative = struct.unpack_from("<I", pt, offset + 12)[0] - BASE
        contents[relative:relative + 256] = pt[offset + 32:offset + 288]
    for address, payload in firmware.pages:
        relative = address - BASE
        contents[relative:relative + len(payload)] = payload

    # Include the target interval and exact authenticated input files in the ID
    # used to bind operator confirmation and device readback to this plan.
    digest = hashlib.sha256(b"BitNeryvo:RC5/E11:Legacy-PT0:first-install:v1\0")
    digest.update(bytes.fromhex(pt_hash) + bytes.fromhex(firmware_hash))
    digest.update(struct.pack("<III", BASE, release.END, SECTOR_SIZE))
    digest.update(contents)
    sectors = tuple(
        (BASE + offset, bytes(contents[offset:offset + SECTOR_SIZE]))
        for offset in range(0, len(contents), SECTOR_SIZE)
    )
    return InstallPlan(digest.hexdigest(), firmware_hash, pt_hash, sectors)
