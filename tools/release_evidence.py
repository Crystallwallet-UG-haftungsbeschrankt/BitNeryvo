# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Compare public build outputs and qualify the exact offline-signed release ZIP."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
BUILD_FILES = ("main-build/bitneryvo_wallet_ram_candidate.raw.elf", "ns-build/bitneryvo_ns_usb.bin")
IMAGE = "C-PRODUCTION.signed.uf2"
BUILDER = "firmware/build_windows_pinned.ps1"
LOCK = "firmware/build-lock.json"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def write_json(path, value):
    path.write_bytes((json.dumps(value, indent=2, sort_keys=True) + "\n").encode())


def host_tools():
    host = {"platform": platform.platform(), "python": platform.python_version(),
            "python_binary_sha256": sha(Path(sys.executable).read_bytes()),
            "git": subprocess.check_output(["git", "--version"], text=True).strip()}
    if shell := shutil.which("pwsh"):
        host["powershell"] = subprocess.check_output(
            [shell, "-NoProfile", "-NonInteractive", "-Command", "$PSVersionTable.PSVersion.ToString()"],
            text=True).strip()
    if os.environ.get("ImageVersion"):
        host["runner_image_version"] = os.environ["ImageVersion"]
    return host


def compare_build(build, other=None):
    files = {}
    for name in BUILD_FILES:
        path = build / name
        data = path.read_bytes()
        require(data, f"Empty build file: {name}")
        if other is not None:
            peer = other / name
            require(not path.samefile(peer), f"Both builds point to the same file: {name}")
            require(data == peer.read_bytes(), f"Byte comparison failed: {name}")
        files[name] = {"size": len(data), "sha256": sha(data)}
    return files


def unpack(blob):
    """Return one signed image. No archive member name is used as an extraction path."""
    with ZipFile(blob) as z:
        infos = z.infolist()
        require(0 < len(infos) <= 128 and sum(i.file_size for i in infos) <= 16 * 1024**2,
                "Unexpected ZIP contents or size")
        allowed = re.compile(r"(?:C-PRODUCTION\.signed\.uf2|README-DE-EN\.txt|NOTICE\.txt|SHA256SUMS\.txt|licenses/[\w.-]+\.(?i:txt|md))", re.ASCII)
        names = [i.filename for i in infos]
        require(len(set(n.casefold() for n in names)) == len(names) and all(allowed.fullmatch(n) for n in names),
                "Duplicate or unreviewed archive member")
        expected = {}
        for line in z.read("SHA256SUMS.txt").decode("utf-8-sig").splitlines():
            if not line.strip():
                continue
            m = re.fullmatch(r"([0-9a-f]{64})  (.+)", line)
            require(m and m[2] not in expected, "Invalid archive checksum list")
            expected[m[2]] = m[1]
        require(IMAGE in expected and set(expected) == set(names) - {"SHA256SUMS.txt"},
                "Archive checksum list is incomplete")
        for name, digest in expected.items():
            require(sha(z.read(name)) == digest, f"Archive checksum mismatch: {name}")
        return z.read(IMAGE)


def compare_records(records):
    require(len(records) == 2, "Two runner records required")
    a, b = records
    require(a["commit"] == b["commit"] and a["builder_sha256"] == b["builder_sha256"], "Build inputs differ")
    require(a["builder_sha256"] == sha((ROOT / BUILDER).read_bytes()), "Builder differs from this checkout")
    lock = (ROOT / LOCK).read_bytes()
    require(a["lock_sha256"] == b["lock_sha256"] == sha(lock), "Build lock differs")
    require(a["files"] == b["files"] and set(a["files"]) == set(BUILD_FILES), "Runner outputs differ")
    require(a["arm_load"] == b["arm_load"], "Runner load maps differ")
    layout = a["layout"]
    require(layout == b["layout"] and layout["status"] == "PASS" and
            layout["sha256"] == a["files"][BUILD_FILES[0]]["sha256"], "Secure layout is not bound to both builds")
    require(a["byte_compared"] is True and b["byte_compared"] is False, "Missing independent byte check")
    require(a["commit"] == subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
            "Records do not belong to this checkout")
    return {"source_commit": a["commit"], "builder_path": BUILDER, "builder_sha256": a["builder_sha256"],
            "toolchain_lock": json.loads(lock), "lock_sha256": sha(lock), "files": a["files"], "secure_layout": layout,
            "hosts": [a["host"], b["host"]], "arm_load": a["arm_load"], "byte_comparison": "passed",
            "independent_runner_hash_comparison": "passed"}


def compare_linux(result, linux):
    require(linux["status"] == "BUILT_UNSIGNED" and linux["source_commit"] == result["source_commit"]
            and linux["source_worktree_dirty"] is False, "Linux build is not from the same clean checkout")
    lock = (ROOT / "firmware/build-linux-lock.json").read_bytes()
    require(linux["linux_lock_sha256"] == sha(lock) and linux["build_lock_sha256"] == result["lock_sha256"],
            "Linux build inputs differ from this checkout")
    require(linux["nonsecure_sha256"] == result["files"][BUILD_FILES[1]]["sha256"] and
            linux["elf_entry"] == result["arm_load"]["entry"] and
            linux["pt_load_segments"] == result["arm_load"]["segments"],
            "Linux and Windows produced different ARM load images")
    return {"arm_load_comparison": "passed", "raw_elf_sha256": linux["raw_elf_sha256"],
            "complete_elf_byte_equal": linux["raw_elf_sha256"] == result["files"][BUILD_FILES[0]]["sha256"],
            "platform": linux["platform"], "linux_toolchain_lock": json.loads(lock), "linux_lock_sha256": sha(lock)}


def draft_assets(inventory, archive_name, archive_digest, image_digest):
    """Bind the draft inventory to GitHub's file digests and the locally verified firmware."""
    assets = {}
    seen = set()
    helpers = re.compile(r"BitNeryvo-(?:Firmware-Update|PSBT-Signer|Sparrow-Export)(?:-[A-Za-z0-9._-]+)?-Windows-x64\.zip")
    for item in inventory:
        name, digest = item["name"], item["digest"]
        require(re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]{0,180}", name) and name.casefold() not in seen,
                "Unsafe or duplicate draft asset name")
        require(isinstance(digest, str) and re.fullmatch(r"sha256:[a-f0-9]{64}", digest),
                "Draft asset has no GitHub SHA-256 digest")
        require(name in {archive_name, IMAGE, "SHA256SUMS.txt"} or helpers.fullmatch(name),
                "Additional release asset needs an explicit verification policy")
        seen.add(name.casefold())
        assets[name] = digest.removeprefix("sha256:")
    require(assets.get(archive_name) == archive_digest, "Draft and downloaded ZIP differ")
    require(IMAGE not in assets or assets[IMAGE] == image_digest, "Standalone firmware differs from verified ZIP")
    return assets


def qualify(args):
    from verify_rc5_signed_build import check_candidate
    require(re.fullmatch(r"BitNeryvo-FW[0-9A-Za-z._-]+\.zip", args.package.name), "Unexpected firmware ZIP name")
    require(0 < args.package.stat().st_size <= 16 * 1024**2, "Unexpected firmware ZIP size")
    archive_digest = sha(args.package.read_bytes())
    require(re.fullmatch(r"[a-f0-9]{64}", args.sha256) and archive_digest == args.sha256, "Offline ZIP pin mismatch")
    firmware = unpack(args.package)
    args.dest.mkdir(exist_ok=False, parents=True)
    # Work in a fresh directory. Only the JSON evidence leaves this runner.
    uf2 = args.dest / IMAGE
    uf2.write_bytes(firmware)
    proof = check_candidate(args.build / BUILD_FILES[0], uf2)
    require(proof["complete_content_match"] and proof["signature_verified"] and proof["approved_image_digest_verified"],
            "Signed image differs from the public build or approved release")
    require(args.tag == "v" + proof["approval_release"].lower(), "Tag does not match the candidate firmware version")
    assets = (draft_assets(json.loads(args.inventory.read_bytes()), args.package.name, archive_digest, sha(firmware))
              if args.inventory else {})
    write_json(args.dest / "candidate.json", {
        "version": proof["approval_release"], "epoch": proof["approval_epoch"], "tag": args.tag,
        "offline_archive_pin_verified": True,
        "draft_asset_digests": assets,
        "assets": {args.package.name: archive_digest, IMAGE: sha(firmware)}, "signed_image": proof,
    })


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subs = parser.add_subparsers(dest="command", required=True)
    record = subs.add_parser("record")
    record.add_argument("build", type=Path)
    record.add_argument("--against", type=Path)
    record.add_argument("--out", type=Path, required=True)
    candidate = subs.add_parser("candidate")
    candidate.add_argument("--inventory", type=Path, help="GitHub draft asset inventory (required for release evidence)")
    for field in ("build", "package", "dest"):
        candidate.add_argument("--" + field, type=Path, required=True)
    for field in ("sha256", "tag"):
        candidate.add_argument("--" + field, required=True)
    collect = subs.add_parser("collect")
    collect.add_argument("records", nargs=2, type=Path)
    collect.add_argument("--linux", type=Path, required=True)
    collect.add_argument("--candidate", type=Path)
    collect.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if args.command == "record":
        from verify_secure_layout import check as verify_layout
        from compare_rc5_builds import elf_components
        entry, segments = elf_components((args.build / BUILD_FILES[0]).read_bytes())
        write_json(args.out, {
            "commit": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
            "builder_sha256": sha((ROOT / BUILDER).read_bytes()), "byte_compared": args.against is not None,
            "lock_sha256": sha((ROOT / LOCK).read_bytes()),
            "files": compare_build(args.build, args.against),
            "layout": verify_layout(args.build / BUILD_FILES[0]),
            "arm_load": {"entry": entry, "segments": segments},
            "host": host_tools(),
        })
    elif args.command == "candidate":
        qualify(args)
    else:
        result = compare_records([json.loads(p.read_bytes()) for p in args.records])
        result["linux"] = compare_linux(result, json.loads(args.linux.read_bytes()))
        args.out.mkdir(exist_ok=False, parents=True)
        manifest = args.out / "firmware-verification.json"
        if args.candidate:
            signed = json.loads(args.candidate.read_bytes())
            proof = signed["signed_image"]
            require(bool(signed["draft_asset_digests"]), "No draft asset inventory")
            require(proof["complete_content_match"] and proof["signature_verified"] and
                    proof["approved_image_digest_verified"] and signed["offline_archive_pin_verified"] and
                    proof["raw_elf_sha256"] == result["files"][BUILD_FILES[0]]["sha256"] and
                    proof["uf2_sha256"] == signed["assets"][IMAGE], "Candidate proof does not match runner outputs")
            result.update(signed)
        write_json(manifest, result)
        if args.candidate:
            subjects = result["assets"] | {manifest.name: sha(manifest.read_bytes())}
            (args.out / "firmware-SHA256SUMS.txt").write_bytes(
                "".join(f"{h}  {n}\n" for n, h in sorted(subjects.items())).encode())
            downloads = result["draft_asset_digests"] | {
                manifest.name: sha(manifest.read_bytes()),
                "firmware-SHA256SUMS.txt": sha((args.out / "firmware-SHA256SUMS.txt").read_bytes()),
            }
            (args.out / "release-SHA256SUMS.txt").write_bytes(
                "".join(f"{h}  {n}\n" for n, h in sorted(downloads.items())).encode())


if __name__ == "__main__":
    main()
