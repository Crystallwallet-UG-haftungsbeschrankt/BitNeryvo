# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Build unsigned RC5 on Linux x86_64 with hash-pinned host tools.

Requires the exact CPython version in build-lock.json and Git. Shared source,
Python/package versions, SDK/TinyUSB commits and Sparrow pins come from that
lock; build-linux-lock.json contains only Linux archive/wheel selections.
The two linked ARM target libraries use the reviewed Windows distribution's
exact bytes and archive order. Compiler and linker executables remain native
Linux binaries; no Windows programs are installed or executed.
No signing, device access, system package installation or publishing occurs.
"""

import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile


HERE = Path(__file__).resolve().parent
REPO = HERE.parent


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def run(*arguments, **kwargs):
    print("+", " ".join(map(str, arguments)), flush=True)
    return subprocess.run(list(map(str, arguments)), check=True, **kwargs)


def output(*arguments):
    return subprocess.check_output(list(map(str, arguments)), text=True).strip()


def download(cache, item):
    path = cache / item["filename"]
    if path.exists():
        if not path.is_file() or sha(path) != item["sha256"]:
            raise ValueError(f"Cached input differs from its pin: {path}")
        return path
    print("Download:", item["filename"], flush=True)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=cache, prefix="download-", delete=False) as target:
            temporary = Path(target.name)
            with urllib.request.urlopen(item["url"], timeout=120) as source:
                shutil.copyfileobj(source, target)
        if sha(temporary) != item["sha256"]:
            raise ValueError(f"Downloaded input differs from its pin: {item['filename']}")
        temporary.replace(path)
        return path
    finally:
        if temporary is not None and temporary.exists():
            temporary.unlink()


def overlap(a, b):
    return a == b or a in b.parents or b in a.parents


def install_target_libraries(arm, archive, entries):
    """Use only the two pinned ARM archives, not Windows host executables.

    Arm's host distributions order Newlib archive members differently. Preserve
    the existing Windows reference without changing linker policy or firmware.
    Validate every native and replacement input before replacing either file.
    """
    replacements = []
    with zipfile.ZipFile(archive) as source:
        for item in entries:
            target = (arm / item["target"]).resolve()
            if not target.is_relative_to(arm.resolve()) or sha(target) != item["native_sha256"]:
                raise ValueError("Unexpected native ARM target library: " + item["target"])
            data = source.read(item["member"])
            if not data.startswith(b"!<arch>\n") or hashlib.sha256(data).hexdigest() != item["sha256"]:
                raise ValueError("Canonical ARM target library hash mismatch: " + item["member"])
            replacements.append((target, data))
    for target, data in replacements:
        target.write_bytes(data)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out-dir", required=True, type=Path, help="new, empty build directory")
    parser.add_argument("--cache-dir", type=Path,
                        default=Path.home() / ".cache/bitneryvo-rc5-linux",
                        help="verified download cache; default: ~/.cache/bitneryvo-rc5-linux")
    args = parser.parse_args(argv)
    common = json.loads((HERE / "build-lock.json").read_text(encoding="utf-8"))
    linux = json.loads((HERE / "build-linux-lock.json").read_text(encoding="utf-8"))
    if (common["schema"] != "bitneryvo-rc5-public-build-lock-v1" or
            linux["schema"] != "bitneryvo-rc5-linux-build-lock-v1" or
            linux["platform"] != "linux-x86_64"):
        parser.error("Unsupported build lock")
    if (sys.platform != "linux" or platform.machine() != "x86_64" or
            platform.python_implementation() != "CPython" or
            platform.python_version() != common["python"]):
        parser.error(f"Linux x86_64 with CPython {common['python']} is required")
    if not shutil.which("git"):
        parser.error("Git is required")
    build = args.out_dir.resolve()
    cache = args.cache_dir.resolve()
    tools = Path(str(build) + ".tools")
    if any(overlap(a, b) for a, b in ((build, cache), (tools, cache), (build, tools))):
        parser.error("Build, tools and cache directories must not overlap")
    if overlap(build, HERE / "source") or overlap(build, HERE / "sd-export"):
        parser.error("Build output must not overlap firmware inputs")
    if build.exists() and (not build.is_dir() or any(build.iterdir())):
        parser.error(f"Output must be an empty directory: {build}")
    if tools.exists():
        parser.error(f"Sibling tools directory must not exist: {tools}")
    cache.mkdir(parents=True, exist_ok=True)
    tools.mkdir(parents=True)
    venv = tools / "venv-cp313"
    run(sys.executable, "-m", "venv", venv)
    python = venv / "bin/python"
    versions = {wheel["name"]: wheel["version"] for wheel in common["wheels"]}
    requirements = tools / "requirements-linux.txt"
    requirements.write_text("".join(
        f"{item['name']}=={versions[item['name']]} --hash=sha256:{item['sha256']}\n"
        for item in linux["wheels"]), encoding="ascii")
    wheels = cache / "wheels"
    run(python, "-m", "pip", "download", "--only-binary=:all:", "--no-deps",
        "--require-hashes", "-r", requirements, "--dest", wheels)
    for wheel in linux["wheels"]:
        if sha(wheels / wheel["filename"]) != wheel["sha256"]:
            raise ValueError("Pinned wheel verification failed: " + wheel["filename"])
    run(python, "-m", "pip", "install", "--no-index", "--find-links", wheels,
        "--no-deps", "--require-hashes", "-r", requirements)

    arm_archive = download(cache, linux["archives"]["arm_gnu"])
    canonical_archive = download(cache, common["archives"]["arm_gnu"])
    pico_archives = [download(cache, linux["archives"][name]) for name in ("picotool", "pioasm")]
    sparrow = download(cache, common["archives"]["sparrow_icon"])
    arm_root, pico_root = tools / "arm", tools / "pico-tools"
    for archive, destination in [(arm_archive, arm_root), *[(a, pico_root) for a in pico_archives]]:
        destination.mkdir(exist_ok=True)
        with tarfile.open(archive) as source:
            source.extractall(destination, filter="data")
    arm = arm_root / linux["archives"]["arm_gnu"]["directory"]
    install_target_libraries(arm, canonical_archive, linux["canonical_target_libraries"])
    run(arm / "bin/arm-none-eabi-gcc", "--version")
    run(pico_root / "picotool/picotool", "version")
    run(pico_root / "pioasm/pioasm", "--version")

    sdk = tools / "pico-sdk"
    sdk_pin, tiny_pin = common["git"]["pico_sdk"], common["git"]["tinyusb"]
    run("git", "clone", "--depth", "1", "--branch", sdk_pin["tag"], "--no-checkout", sdk_pin["url"], sdk)
    run("git", "-C", sdk, "checkout", "--detach", sdk_pin["commit"])
    run("git", "-C", sdk, "submodule", "update", "--init", "--depth", "1", tiny_pin["path"])
    for directory, commit in ((sdk, sdk_pin["commit"]), (sdk / tiny_pin["path"], tiny_pin["commit"])):
        if (output("git", "-C", directory, "rev-parse", "HEAD") != commit or
                output("git", "-C", directory, "status", "--porcelain", "--untracked-files=all")):
            raise ValueError("Dependency is not at the expected clean commit: " + str(directory))
    run(python, HERE / "build_diy.py", "--out-dir", build, "--sdk", sdk,
        "--toolchain-dir", arm, "--cmake", venv / "bin/cmake", "--ninja", venv / "bin/ninja",
        "--picotool-dir", pico_root / "picotool", "--pioasm-dir", pico_root / "pioasm",
        "--sparrow-png", sparrow, "--source-date-epoch", common["source_date_epoch"])

    spec = importlib.util.spec_from_file_location("compare_rc5_builds", REPO / "tools/compare_rc5_builds.py")
    compare = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(compare)
    elf = (build / compare.ELF).read_bytes()
    entry, segments = compare.elf_components(elf)
    report = {
        "schema": "bitneryvo-linux-build-report-v2", "status": "BUILT_UNSIGNED",
        "platform": platform.platform(), "python": platform.python_version(),
        "source_commit": output("git", "-C", REPO, "rev-parse", "HEAD"),
        "source_worktree_dirty": bool(output("git", "-C", REPO, "status", "--porcelain")),
        "build_lock_sha256": sha(HERE / "build-lock.json"),
        "linux_lock_sha256": sha(HERE / "build-linux-lock.json"),
        "canonical_target_libraries": linux["canonical_target_libraries"],
        "raw_elf_sha256": compare.digest(elf), "nonsecure_sha256": sha(build / compare.NS),
        "elf_entry": entry, "pt_load_segments": segments,
        "production_load_reference_comparison": compare.check(build),
        "signed_uf2_checked_in_this_job": False, "device_operations": False,
    }
    (build / "linux-build-report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2), flush=True)
    if not report["production_load_reference_comparison"]["loadable_components_match"]:
        raise ValueError("Linux build differs from archived RC5 production load reference")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
