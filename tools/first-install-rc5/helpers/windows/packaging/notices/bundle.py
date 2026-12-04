# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Collect notices from the exact pinned Windows build environment (Apache-2.0)."""
from __future__ import annotations

import argparse
import hashlib
from importlib import metadata
import json
from pathlib import Path
import platform
import shutil
import ssl
import sys
import zipfile

from license_bundle import copy_distribution_licenses, has_license_text

ROOT = Path(__file__).resolve().parent


def bundle_notices(destination: Path) -> dict:
    """Write a new notices directory; fail closed on missing/pin-mismatched inputs.

    Call with the same interpreter used to run PyInstaller, before hashing/ZIP.
    These notices cover the approved dependency set, not arbitrary future imports.
    """
    destination = Path(destination)
    if sys.platform != "win32" or platform.python_version() != "3.14.10" or platform.machine().lower() not in ("amd64", "x86_64"):
        raise RuntimeError("Notices profile requires Windows x64 CPython 3.14.10")
    if not ssl.OPENSSL_VERSION.startswith("OpenSSL 3.5.9 "):
        raise RuntimeError("OpenSSL changed; review native notices before packaging")
    dependencies = json.loads((ROOT / "dependencies.json").read_text(encoding="utf-8"))
    for dependency in dependencies:
        if metadata.version(dependency["name"]) != dependency["version"]:
            raise RuntimeError(f"Dependency version changed: {dependency['name']}")
    native = json.loads((ROOT / "texts/SOURCES.json").read_text(encoding="utf-8"))
    for name in native:
        if not (ROOT / "texts" / name).is_file() or not (ROOT / "texts" / name).stat().st_size:
            raise RuntimeError(f"Missing third-party license: {name}")
    destination.mkdir(parents=True, exist_ok=False)
    python_license = Path(sys.base_prefix) / "LICENSE.txt"
    if not python_license.is_file() or not python_license.stat().st_size:
        raise RuntimeError("Build interpreter LICENSE.txt missing")
    shutil.copy2(python_license, destination / "Python-LICENSE.txt")
    for component in ("tcl", "tk"):
        archive_name = f"lib{component}9.0.4.zip"
        with zipfile.ZipFile(Path(sys.base_prefix) / "tcl" / archive_name) as archive:
            matches = [name for name in archive.namelist() if Path(name).name == "license.terms"]
            if len(matches) != 1:
                raise RuntimeError(f"Expected exactly one license in {archive_name}")
            terms = archive.read(matches[0])
            if not terms.strip():
                raise RuntimeError(f"Empty license in {archive_name}")
            (destination / f"{component}-9.0.4-license.terms").write_bytes(terms)
    for dependency in dependencies:
        name = dependency["name"]
        copied = copy_distribution_licenses(metadata.distribution(name), destination, name)
        if not has_license_text(copied) and name != "pyserial":
            raise RuntimeError(f"Required installed license missing: {name}")
    shutil.copytree(ROOT / "texts", destination / "additional")
    shutil.copy2(ROOT / "dependencies.json", destination / "dependency-sources.json")
    shutil.copy2(ROOT / "THIRD-PARTY-NOTICES.txt", destination / "THIRD-PARTY-NOTICES.txt")
    files = [{"path": path.relative_to(destination).as_posix(),
              "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
             for path in sorted(destination.rglob("*")) if path.is_file()]
    manifest = {"schema": 1, "python": platform.python_version(),
                "openssl": ssl.OPENSSL_VERSION, "dependencies": dependencies,
                "files": files}
    (destination / "notice-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    print(json.dumps(bundle_notices(args.destination), indent=2))
