# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Select and copy legal text files from installed distributions."""
from __future__ import annotations

from pathlib import Path, PurePosixPath
import re
import shutil


LEGAL_NAME = re.compile(r"^(?:licen[cs]e|copying|notice)(?:[._-].*)?$", re.I)
TEXT_SUFFIXES = {"", ".txt", ".md", ".rst", ".terms", ".html", ".rtf",
                 ".apache", ".bsd", ".mit", ".gpl", ".lgpl", ".lesser",
                 ".mpl", ".ofl", ".isc", ".0", ".1", ".2", ".3"}


def _legal_relative_path(entry) -> Path | None:
    raw = str(entry).replace("\\", "/")
    path = PurePosixPath(raw)
    if (not raw or path.is_absolute() or ":" in raw or
            any(part in ("", ".", "..") for part in raw.split("/"))):
        if LEGAL_NAME.match(path.name):
            raise RuntimeError(f"Unsafe license metadata path: {raw}")
        return None
    if not LEGAL_NAME.match(path.name) or path.suffix.lower() not in TEXT_SUFFIXES:
        return None
    return Path(*path.parts)


def copy_distribution_licenses(dist, destination: Path, name: str) -> list[Path]:
    """Copy legal texts without flattening paths or following paths outside dist root."""
    root = Path(dist.locate_file("")).resolve()
    selected = []
    targets = set()
    for entry in dist.files or ():
        relative = _legal_relative_path(entry)
        if relative is None:
            continue
        source = Path(dist.locate_file(entry)).resolve()
        if not source.is_relative_to(root):
            raise RuntimeError(f"License source outside distribution root: {entry}")
        if not source.is_file():
            continue
        if not source.stat().st_size:
            raise RuntimeError(f"Empty license text: {entry}")
        target = destination / name / relative
        key = str(target).casefold()
        if key in targets or target.exists():
            raise RuntimeError(f"Duplicate license destination: {target}")
        targets.add(key)
        selected.append((source, target))
    for source, target in selected:
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
    return [target for _, target in selected]


def has_license_text(paths: list[Path]) -> bool:
    return any(path.name.lower().startswith(("license", "licence", "copying")) for path in paths)
