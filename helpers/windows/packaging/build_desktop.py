# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Build two separate portable Windows x64 desktop ZIPs from public helper code."""

from __future__ import annotations

import argparse
import hashlib
import importlib.metadata as metadata
import json
from pathlib import Path
from pathlib import PurePosixPath
import platform
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile


HERE = Path(__file__).resolve().parent
HELPER = HERE.parent
APP = HELPER / "app"
REPO = HERE.parents[2]
VERSION = "0.1.0-rc3"
APPS = (
    ("BitNeryvo-Sparrow-Export", "export_launcher.py"),
    ("BitNeryvo-PSBT-Signer", "sign_launcher.py"),
)
VERSIONS = {
    "PyInstaller": "6.22.3", "pyinstaller-hooks-contrib": "2026.10",
    "altgraph": "0.17.5", "pefile": "2024.8.26",
    "pywin32-ctypes": "0.2.3", "packaging": "26.3",
    "embit": "0.8.0", "pyserial": "3.5", "setuptools": "84.2.1",
}
HIDDEN_IMPORTS = (
    "app.transport.watch_bitneryvo_exports",
    "app.transport.bitneryvo_protocol",
    "app.transport.receive_sparrow_export",
    "app.transport.bitneryvo_sign",
    "serial.tools.list_ports_windows",
    "embit.util.py_secp256k1",
)


def sha256(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def check_gui_executable(path: Path) -> None:
    """Require an AMD64 PE32+ executable with the Windows GUI subsystem."""
    data = path.read_bytes()
    if len(data) < 0x40 or data[:2] != b"MZ":
        raise RuntimeError(f"Not a DOS/PE executable: {path}")
    pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
    if pe_offset + 24 > len(data) or data[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise RuntimeError(f"Invalid PE header: {path}")
    machine, _, _, _, _, optional_size, _ = struct.unpack_from(
        "<HHIIIHH", data, pe_offset + 4)
    optional_offset = pe_offset + 24
    if machine != 0x8664 or optional_size < 70 or optional_offset + optional_size > len(data):
        raise RuntimeError(f"Not an AMD64 PE32+ executable: {path}")
    magic = struct.unpack_from("<H", data, optional_offset)[0]
    subsystem = struct.unpack_from("<H", data, optional_offset + 68)[0]
    if magic != 0x20B or subsystem != 2:
        raise RuntimeError(f"Expected AMD64 PE32+ GUI subsystem 2: {path}")


def check_archive_launchers(archive_path: Path, name: str) -> None:
    """The ZIP must expose only its intended GUI executable as a launcher."""
    extensions = {".exe", ".com", ".cmd", ".bat", ".ps1"}
    with zipfile.ZipFile(archive_path) as archive:
        launchers = [entry.filename for entry in archive.infolist()
                     if not entry.is_dir() and
                     PurePosixPath(entry.filename).suffix.lower() in extensions]
    expected = f"{name}/{name}.exe"
    if launchers != [expected]:
        raise RuntimeError(f"Unexpected launchers in {archive_path.name}: {launchers}")


def check_runtime() -> None:
    if sys.platform != "win32" or platform.machine().lower() not in ("amd64", "x86_64"):
        raise RuntimeError("Windows x64 is required")
    if sys.version_info[:3] != (3, 14, 10):
        raise RuntimeError("Python 3.14.10 is required")
    for name, version in VERSIONS.items():
        if metadata.version(name) != version:
            raise RuntimeError(f"Expected {name}=={version}")


def stage_public_sources(stage: Path, launcher: str) -> Path:
    """Give PyInstaller only the allowlisted app sources and one launcher."""
    if APP.is_symlink():
        raise RuntimeError("App source directory must not be a symlink")
    files = sorted(APP.rglob("*.py"))
    if not files or not (APP / "main.py").is_file():
        raise RuntimeError("Public app sources missing")
    for source in files:
        if source.is_symlink() or not source.resolve().is_relative_to(APP.resolve()):
            raise RuntimeError(f"Unsafe app source: {source}")
        target = stage / "app" / source.relative_to(APP)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
    entry = stage / launcher
    shutil.copyfile(HERE / launcher, entry)
    return entry


def remove_windows_system_dlls(package: Path) -> list[str]:
    """Use the supported Windows 10/11 API set and UCRT from the target OS."""
    removed = []
    for path in (package / "_internal").rglob("*.dll"):
        name = path.name.lower()
        if name.startswith(("api-ms-win-", "ext-ms-win-")) or name == "ucrtbase.dll":
            removed.append(path.relative_to(package).as_posix())
            path.unlink()
    return sorted(removed)


def build_one(name: str, launcher: str, output: Path, work: Path) -> dict:
    stage = work / name / "source"
    stage.mkdir(parents=True)
    entry = stage_public_sources(stage, launcher)
    dist = work / name / "dist"
    command = [
        sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean",
        "--onedir", "--windowed", "--name", name,
        "--exclude-module", "embit.util.ctypes_secp256k1",
        "--paths", str(stage), "--distpath", str(dist),
        "--workpath", str(work / name / "pyinstaller-work"),
        "--specpath", str(work / name),
    ]
    for module in HIDDEN_IMPORTS:
        command.extend(("--hidden-import", module))
    command.append(str(entry))
    log_path = output / f"{name}-build.log"
    with log_path.open("w", encoding="utf-8") as log:
        subprocess.run(command, cwd=stage, stdout=log, stderr=subprocess.STDOUT, check=True)
    runtime = dist / name
    exe = runtime / f"{name}.exe"
    if not exe.is_file():
        raise RuntimeError(f"PyInstaller did not create {exe}")

    package = output / name
    shutil.copytree(runtime, package)
    removed_system_dlls = remove_windows_system_dlls(package)
    for legal_name in ("LICENSE", "NOTICE"):
        legal_source = REPO / legal_name
        if not legal_source.is_file() or not legal_source.stat().st_size:
            raise RuntimeError(f"Required project notice missing: {legal_name}")
        shutil.copy2(legal_source, package / legal_name)
    sys.path.insert(0, str(HERE / "notices"))
    from bundle import bundle_notices
    license_report = bundle_notices(package / "licenses")
    bip_license = REPO / "LICENSES" / "BSD-2-Clause.txt"
    if not bip_license.is_file() or not bip_license.stat().st_size:
        raise RuntimeError("Required BIP 380 licence missing")
    shutil.copy2(bip_license, package / "licenses" / "BIP-380-BSD-2-Clause.txt")
    (package / "BUILD-INFO.json").write_text(json.dumps({
        "name": name, "version": VERSION, "python": "3.14.10",
        "pyinstaller": "6.22.3", "sources": "helpers/windows/app/*.py (recursive)",
        "target": "Windows 10/11 x64", "omitted_os_dlls": removed_system_dlls,
        "license_report": license_report,
    }, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    archive_path = output / f"{name}-Windows-x64.zip"
    with zipfile.ZipFile(archive_path, "x", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(package.rglob("*")):
            if path.is_file():
                archive.write(path, f"{name}/{path.relative_to(package).as_posix()}")
    check_archive_launchers(archive_path, name)

    # Verify the downloadable archive, not just PyInstaller's build directory.
    unpacked = work / name / "unpacked"
    with zipfile.ZipFile(archive_path) as archive:
        archive.extractall(unpacked)
    test_exe = unpacked / name / f"{name}.exe"
    check_gui_executable(test_exe)
    result = subprocess.run([str(test_exe), "--self-test"], cwd=test_exe.parent,
                            timeout=120, check=False)
    if result.returncode:
        raise RuntimeError(f"Frozen self-test failed for {name}: exit {result.returncode}")
    return {"archive": archive_path.name, "sha256": sha256(archive_path),
            "size": archive_path.stat().st_size, "pe_gui_amd64": True,
            "single_launcher": True, "frozen_self_test_exit": result.returncode}


def build(output: Path) -> None:
    check_runtime()
    if output.exists() and any(output.iterdir()):
        raise RuntimeError("Output directory must be new or empty")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="bitneryvo-desktop-build-") as temp:
        work = Path(temp)
        results = [build_one(name, launcher, output, work) for name, launcher in APPS]
    (output / "build-report.json").write_text(json.dumps({
        "version": VERSION, "published": False, "codesigned": False,
        "packages": results,
    }, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(results, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path, help="new or empty output directory")
    build(parser.parse_args().out.resolve())
