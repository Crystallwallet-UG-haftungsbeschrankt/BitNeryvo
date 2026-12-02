# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0 AND BSD-2-Clause
"""Validate a mainnet account export and write the Sparrow descriptors.

The descriptor checksum implementation follows BIP380's reference algorithm:
https://github.com/bitcoin/bips/blob/ef01e3fa98f1458137752aae9f7715bd7431defc/bip-0380.mediawiki

BIP 380 authors: Pieter Wuille and Ava Chow. Its reference checksum
algorithm is BSD-2-Clause licensed. This file translates the reference
algorithm into _polymod, _expand, descriptor_checksum_ok and
descriptor_with_checksum, and integrates it with BitNeryvo's public export
parser. See LICENSES/BSD-2-Clause.txt in the public repository.
"""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import re

MAX_PACKET = 1024
CHARSET = "0123456789()[],'/*abcdefgh@:$%{}IJKLMNOPQRSTUVWXYZ&+-.;<=>?!^_|~ijklmnopqrstuvwxyzABCDEFGH`#\"\\ "
CHECKSUM_CHARSET = "qpzry9x8gf2tvdw0s3jn54khce6mua7l"
GENERATOR = (0xF5DEE51989, 0xA9FDCA3312, 0x1BAB10E32D, 0x3706B1677A, 0x644D626FFD)
BASE58 = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz"
XPUB_VERSION = bytes.fromhex("0488b21e")


def _polymod(symbols: list[int]) -> int:
    chk = 1
    for value in symbols:
        top = chk >> 35
        chk = ((chk & 0x7FFFFFFFF) << 5) ^ value
        for i, generator in enumerate(GENERATOR):
            if (top >> i) & 1:
                chk ^= generator
    return chk


def _expand(body: str) -> list[int]:
    symbols: list[int] = []
    groups: list[int] = []
    for char in body:
        position = CHARSET.find(char)
        if position < 0:
            raise ValueError("descriptor character")
        symbols.append(position & 31)
        groups.append(position >> 5)
        if len(groups) == 3:
            symbols.append(groups[0] * 9 + groups[1] * 3 + groups[2])
            groups.clear()
    if len(groups) == 1:
        symbols.append(groups[0])
    elif len(groups) == 2:
        symbols.append(groups[0] * 3 + groups[1])
    return symbols


def descriptor_checksum_ok(descriptor: str) -> bool:
    if len(descriptor) < 10 or descriptor[-9] != "#":
        return False
    body, checksum = descriptor[:-9], descriptor[-8:]
    if any(char not in CHECKSUM_CHARSET for char in checksum):
        return False
    try:
        symbols = _expand(body)
    except ValueError:
        return False
    symbols.extend(CHECKSUM_CHARSET.index(char) for char in checksum)
    return _polymod(symbols) == 1


def descriptor_with_checksum(body: str) -> str:
    """Add the BIP380 checksum, including for a BIP389 multipath descriptor."""
    checksum = _polymod(_expand(body) + [0] * 8) ^ 1
    return body + "#" + "".join(
        CHECKSUM_CHARSET[(checksum >> (5 * (7 - i))) & 31] for i in range(8)
    )


def _decode_xpub(xpub: str) -> None:
    if not 100 <= len(xpub) <= 112 or not xpub.startswith("xpub"):
        raise ValueError("mainnet xpub length/prefix")
    n = 0
    for char in xpub:
        position = BASE58.find(char)
        if position < 0:
            raise ValueError("xpub base58 character")
        n = n * 58 + position
    raw = n.to_bytes((n.bit_length() + 7) // 8, "big")
    raw = b"\0" * (len(xpub) - len(xpub.lstrip("1"))) + raw
    if len(raw) != 82 or raw[:4] != XPUB_VERSION:
        raise ValueError("xpub version/size")
    if hashlib.sha256(hashlib.sha256(raw[:-4]).digest()).digest()[:4] != raw[-4:]:
        raise ValueError("xpub checksum")
    if raw[4] != 3 or raw[9:13] != bytes.fromhex("80000000"):
        raise ValueError("xpub account depth/index")
    if raw[45] not in (2, 3):
        raise ValueError("xpub public-key marker")
    # SEC1 compressed secp256k1: reject out-of-field coordinates and non-points.
    prime = 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F
    x = int.from_bytes(raw[46:78], "big")
    if x >= prime:
        raise ValueError("xpub public-key coordinate")
    rhs = (pow(x, 3, prime) + 7) % prime
    y = pow(rhs, (prime + 1) // 4, prime)
    if y * y % prime != rhs:
        raise ValueError("xpub public-key curve point")


def parse_packet(packet: bytes) -> dict[str, str]:
    if not 1 <= len(packet) <= MAX_PACKET or b"\r" in packet or b"\0" in packet:
        raise ValueError("packet size or control byte")
    try:
        text = packet.decode("ascii")
    except UnicodeDecodeError as exc:
        raise ValueError("packet must be ASCII") from exc
    lines = text.split("\n")
    if len(lines) != 7 or lines[0] != "BWT-PUB-2" or lines[-2:] != ["END", ""]:
        raise ValueError("public packet framing")
    labels = ("FPR", "XPUB", "RECEIVE", "CHANGE")
    fields: dict[str, str] = {}
    for label, line in zip(labels, lines[1:5], strict=True):
        prefix = label + "="
        if not line.startswith(prefix):
            raise ValueError("public field order")
        fields[label] = line[len(prefix):]
    fpr, xpub = fields["FPR"], fields["XPUB"]
    if not re.fullmatch(r"[0-9a-f]{8}", fpr):
        raise ValueError("fingerprint")
    _decode_xpub(xpub)
    for label, branch in (("RECEIVE", 0), ("CHANGE", 1)):
        descriptor = fields[label]
        if len(descriptor) > 191:
            raise ValueError("descriptor length")
        expected = f"wpkh([{fpr}/84h/0h/0h]{xpub}/{branch}/*)"
        if descriptor[:-9] != expected or not descriptor_checksum_ok(descriptor):
            raise ValueError(f"{label.lower()} descriptor")
    if fields["RECEIVE"] == fields["CHANGE"]:
        raise ValueError("duplicate branches")
    return fields


def write_export(packet: bytes, out_dir: Path) -> dict[str, str | int]:
    fields = parse_packet(packet)
    # A new directory prevents silent replacement of an earlier watch-only export.
    out_dir.mkdir(parents=True, exist_ok=False)
    receive = fields["RECEIVE"] + "\n"
    change = fields["CHANGE"] + "\n"
    # Sparrow joins consecutive nonempty lines into one descriptor paragraph.
    # Keep individual descriptors in distinct paragraphs, and provide a single
    # BIP389 descriptor that explicitly includes receive and change for import.
    (out_dir / "descriptors.txt").write_text(receive + "\n" + change, encoding="ascii", newline="\n")
    sparrow = descriptor_with_checksum(
        f"wpkh([{fields['FPR']}/84h/0h/0h]{fields['XPUB']}/<0;1>/*)"
    )
    (out_dir / "sparrow-descriptor.txt").write_text(sparrow + "\n", encoding="ascii", newline="\n")
    (out_dir / "receive-descriptor.txt").write_text(receive, encoding="ascii", newline="\n")
    (out_dir / "change-descriptor.txt").write_text(change, encoding="ascii", newline="\n")
    (out_dir / "account-xpub.txt").write_text(fields["XPUB"] + "\n", encoding="ascii", newline="\n")
    manifest: dict[str, str | int] = {
        "format": "BWT-PUB-2", "network": "mainnet", "account_path": "m/84h/0h/0h",
        "master_fingerprint": fields["FPR"],
        "packet_sha256": hashlib.sha256(packet).hexdigest(), "packet_bytes": len(packet),
        "sparrow_import_file": "sparrow-descriptor.txt",
        "sparrow_descriptor_sha256": hashlib.sha256(sparrow.encode("ascii")).hexdigest(),
        "scope": "public watch-only; no Sparrow import or firmware attestation proven",
    }
    (out_dir / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return manifest
