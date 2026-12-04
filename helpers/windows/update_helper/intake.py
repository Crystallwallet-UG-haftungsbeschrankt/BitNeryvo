# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Bounded, read-only file intake. No signature or device approval is inferred."""

from __future__ import annotations

from dataclasses import dataclass
import hashlib
from pathlib import Path
import stat
import struct


MAX_BYTES = 4 * 1024 * 1024
UF2_MAGIC = (0x0A324655, 0x9E5D5157, 0x0AB16F30)
RP2350_FAMILY = 0xE48BFF59


@dataclass(frozen=True)
class Intake:
    filename: str
    size: int
    sha256: str
    format: str
    blockers: tuple[str, ...]

    @property
    def installable(self) -> bool:
        return False


TRUST_BLOCKERS = (
    "No public, pinned RC5 firmware signing trust anchor and compatible signature verifier.",
    "No independent live proof that this exact device has Secure Boot enabled and debug locked.",
    "No reviewed public RC5 multi-ID USB installation backend and flash readback gate.",
)


def _plain_file(path: Path) -> None:
    if path.is_symlink():
        raise ValueError("Symbolic links are not accepted")
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_size == 0 or info.st_size > MAX_BYTES:
        raise ValueError("Choose a non-empty regular firmware file up to 4 MiB")
    if getattr(info, "st_file_attributes", 0) & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400):
        raise ValueError("Reparse points are not accepted")


def _format(data: bytes, suffix: str) -> str:
    if suffix == ".uf2":
        if not data or len(data) % 512:
            raise ValueError("Invalid UF2 length")
        total = len(data) // 512
        seen: set[int] = set()
        for offset in range(0, len(data), 512):
            block = data[offset:offset + 512]
            m0, m1, flags, address, size, number, count, family = struct.unpack_from("<8I", block)
            end = struct.unpack_from("<I", block, 508)[0]
            if (m0, m1, end) != UF2_MAGIC or flags != 0x2000 or family != RP2350_FAMILY:
                raise ValueError("Unsupported UF2 header or family")
            if size != 256 or count != total or number >= total or number in seen:
                raise ValueError("Invalid UF2 block numbering or payload")
            if address % 256 or not (0x10002000 <= address < address + size <= 0x10100000):
                raise ValueError("UF2 address outside Legacy wallet region")
            if any(block[288:508]):
                raise ValueError("Unexpected UF2 extension")
            seen.add(number)
        return "RP2350 UF2 structure only — signature unverified"
    if suffix == ".elf":
        if len(data) < 52 or data[:7] != b"\x7fELF\x01\x01\x01":
            raise ValueError("ELF32 little-endian header required")
        return "ELF header only — signature unverified"
    raise ValueError("Only .uf2 or .elf firmware candidates are accepted")


def inspect(path: Path) -> Intake:
    """Never return an install-ready decision; SHA and format are informational."""
    path = Path(path)
    _plain_file(path)
    with path.open("rb") as stream:
        data = stream.read(MAX_BYTES + 1)
    if not data or len(data) > MAX_BYTES or len(data) != path.stat().st_size:
        raise ValueError("File changed during inspection")
    kind = _format(data, path.suffix.lower())
    return Intake(path.name, len(data), hashlib.sha256(data).hexdigest(), kind, TRUST_BLOCKERS)
