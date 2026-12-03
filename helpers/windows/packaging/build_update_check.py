# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Build the separate Windows x64 GUI with the fail-closed RC4 update backend."""

from __future__ import annotations

import argparse
import importlib.metadata as metadata
import json
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import sys
import tempfile
import zipfile

from build_desktop import (check_archive_launchers, check_gui_executable,
                           check_runtime, remove_windows_system_dlls, sha256)

HERE = Path(__file__).resolve().parent
HELPER = HERE.parent
REPO = HERE.parents[2]
NAME = "BitNeryvo-Firmware-Update"
CRYPTO_PACKAGES = ("cryptography", "cffi", "pycparser")
NATIVE_PINS = {
    "picotool-reader.exe": "cc6024ab4b75279c2079f74cab2a351df75659ecf7e605cc136f0ec14351ca19",
    "picotool-protected-writer.exe": "875c9407e2b2cdddd77573fcc85bb6f5996fecf238fcf377bb4a98df942d33f5",
}


def check_crypto_runtime() -> None:
    requirements = HELPER / "requirements-update-runtime.txt"
    pins = {
        line.split()[0] for line in requirements.read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    }
    installed = {f"{name}=={metadata.version(name)}" for name in CRYPTO_PACKAGES}
    if installed != pins:
        raise RuntimeError(f"Installed updater dependencies differ from {requirements.name}")


def build(output: Path, *, local_reader: Path | None = None,
          local_writer: Path | None = None) -> None:
    check_runtime()
    check_crypto_runtime()
    if output.exists() and any(output.iterdir()):
        raise RuntimeError("Output directory must be new or empty")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="bitneryvo-update-check-") as temp:
        work = Path(temp)
        stage = work / "source"
        for folder in ("update_helper",):
            for source in (HELPER / folder).rglob("*.py"):
                if source.is_symlink() or not source.resolve().is_relative_to((HELPER / folder).resolve()):
                    raise RuntimeError("Unsafe source path")
                target = stage / folder / source.relative_to(HELPER / folder)
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(source, target)
        for filename in ("__init__.py", "notice.py", "window.py",
                         "settings.py", "update_notices.py"):
            target = stage / "app" / filename
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(HELPER / "app" / filename, target)
        entry = stage / "update_check_launcher.py"
        shutil.copyfile(HERE / entry.name, entry)
        if (local_reader is None) != (local_writer is None):
            raise RuntimeError("Both pinned native tools are required together")
        native_source = HELPER / "update_helper" / "native"
        if local_reader is None and native_source.exists() and any(native_source.iterdir()):
            raise RuntimeError("Do not package native tools from public source implicitly")
        native_files = []
        if local_reader is not None:
            for name, path in (("picotool-reader.exe", local_reader),
                               ("picotool-protected-writer.exe", local_writer)):
                path = Path(path)
                if path.is_symlink() or not path.is_file() or sha256(path) != NATIVE_PINS[name]:
                    raise RuntimeError("Native updater pin mismatch: " + name)
                staged_native = stage / "native" / name
                staged_native.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(path, staged_native)
                if sha256(staged_native) != NATIVE_PINS[name]:
                    raise RuntimeError("Native updater staging changed: " + name)
                native_files.append((name, staged_native))
        dist = work / "dist"
        command = [sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean",
                   "--onedir", "--windowed", "--name", NAME,
                   "--paths", str(stage), "--distpath", str(dist),
                   "--workpath", str(work / "pyinstaller-work"),
                   "--specpath", str(work)]
        for name, path in native_files:
            command.extend(("--add-data", f"{path};update_helper/native"))
        command.append(str(entry))
        with (output / "build.log").open("w", encoding="utf-8") as log:
            subprocess.run(command, cwd=stage, stdout=log, stderr=subprocess.STDOUT, check=True)
        package = output / NAME
        shutil.copytree(dist / NAME, package)
        removed = remove_windows_system_dlls(package)
        check_gui_executable(package / f"{NAME}.exe")
        for filename in ("LICENSE", "NOTICE"):
            shutil.copy2(REPO / filename, package / filename)
        sys.path.insert(0, str(HERE / "notices"))
        from bundle import bundle_notices
        bundle_notices(package / "licenses")
        from license_bundle import copy_distribution_licenses
        for package_name in CRYPTO_PACKAGES:
            copied = copy_distribution_licenses(
                metadata.distribution(package_name), package / "licenses", package_name)
            if not copied:
                raise RuntimeError("Missing cryptographic runtime licence: " + package_name)
        (package / "BUILD-INFO.json").write_text(json.dumps({
            "name": NAME, "version": "0.1.0-rc3", "published": False,
            "codesigned": False, "native_updater_bundled": bool(native_files),
            "local_only_redistribution_review_required": bool(native_files),
            "update_requires_signed_release_and_live_device_checks": True,
            "target": "Windows 10/11 x64", "omitted_os_dlls": removed,
        }, indent=2) + "\n", encoding="utf-8")
        archive = output / f"{NAME}-Windows-x64.zip"
        with zipfile.ZipFile(archive, "x", compression=zipfile.ZIP_DEFLATED) as zipped:
            for path in sorted(package.rglob("*")):
                if path.is_file():
                    zipped.write(path, f"{NAME}/{path.relative_to(package).as_posix()}")
        if native_files:
            with zipfile.ZipFile(archive) as zipped:
                executables = sorted(entry.filename for entry in zipped.infolist()
                                     if not entry.is_dir() and
                                     PurePosixPath(entry.filename).suffix.lower() in
                                     {".exe", ".com", ".cmd", ".bat", ".ps1"})
            expected = sorted([f"{NAME}/{NAME}.exe", *(
                f"{NAME}/_internal/update_helper/native/{name}" for name, _ in native_files)])
            if executables != expected:
                raise RuntimeError("Unexpected executable inventory in local ZIP")
        else:
            check_archive_launchers(archive, NAME)
        unpacked = work / "unpacked"
        with zipfile.ZipFile(archive) as zipped:
            zipped.extractall(unpacked)
        exe = unpacked / NAME / f"{NAME}.exe"
        check_gui_executable(exe)
        subprocess.run([str(exe), "--self-test"], cwd=exe.parent, timeout=120, check=True)
        (output / "build-report.json").write_text(json.dumps({
            "archive": archive.name, "sha256": sha256(archive),
            "frozen_self_test": "PASS", "published": False,
            "codesigned": False, "native_updater_bundled": bool(native_files),
            "local_only_redistribution_review_required": bool(native_files),
        }, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--local-reader", type=Path)
    parser.add_argument("--local-writer", type=Path)
    args = parser.parse_args()
    build(args.out.resolve(), local_reader=args.local_reader, local_writer=args.local_writer)
