# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Bounded publication checks. Heuristics are not a complete secret audit."""
import argparse
import hashlib
import json
import re
import subprocess
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
SECRET_PATTERNS = {
    "private-key-material": re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH |ENCRYPTED )?PRIVATE KEY-----"),
    "provider-token": re.compile(r"\b(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}|AKIA[A-Z0-9]{16})\b"),
    "bitcoin-private-extended-key": re.compile(r"\b(?:xprv|tprv|yprv|zprv)[1-9A-HJ-NP-Za-km-z]{70,}\b"),
    "bitcoin-wif": re.compile(r"\b(?:5[HJK][1-9A-HJ-NP-Za-km-z]{49}|[KL][1-9A-HJ-NP-Za-km-z]{51})\b"),
    "public-wallet-export": re.compile(r"\b(?:xpub|ypub|zpub|tpub)[1-9A-HJ-NP-Za-km-z]{70,}\b"),
    "local-user-path": re.compile(r"(?i)(?:[A-Z]:[\\/](?:Users|Benutzer)[\\/]|[/](?:home|Users)/)"),
}
BANNED_SUFFIXES = {".pem", ".key", ".p12", ".pfx", ".hc", ".uf2", ".bin", ".elf", ".3mf", ".zip", ".png", ".ttf"}
APPROVED_ARTWORK_SHA256 = {
    "artwork/gallery/bitneryvo-rc4.png": "ce1e6d807584ee1c3a515db0a0fefc2727070b9018889d94aab80895b00fd514",
    "artwork/interface/boot.png": "3966240de16a769f0f26f659f008495d722defdf1f97139ace6237db45d16400",
    "artwork/interface/portrait.png": "3da3def0f2c38aaa9c57d831c23d03fc3e247d62ebcb643c425e6a7f8876346e",
    "artwork/interface/emblem.png": "8a34917d8f1c974e93ec84bad366e5719cbad16bd3d57a1fd10e2752e9d65fb2",
}
APPROVED_FONTS_SHA256 = {
    # notofonts/noto-fonts commit ffebf8c1ee449e544955a7e813c54f9b73848eac,
    # hinted/ttf/NotoSans; hashes checked against the official GitHub blobs.
    "firmware/source/assets/premium/NotoSans-Regular.ttf": "b85c38ecea8a7cfb39c24e395a4007474fa5a4fc864f6ee33309eb4948d232d5",
    "firmware/source/assets/premium/NotoSans-Bold.ttf": "c976e4b1b99edc88775377fcc21692ca4bfa46b6d6ca6522bfda505b28ff9d6a",
}
ALLOWED_ADDRESSES = {
    "bc1qpxhvfcplw4zgph9xplev63yuy7ltax73l72a5x",
    "bc1qvdusfsxhyqvvurs0vgmltnf8p3gxr22r2vegva",
    "bc1qm6lufpx3wa8ac6vgpjk4lry93dyn5stv0wfn7h",
}
CASE_MODEL_PATHS = {
    "models/frame-r9.stl",
    "models/rear-cover-r4.stl",
    "models/frame-r9.py",
    "models/rear-cover-r4.scad",
}
CASE_PACKAGE_PATHS = (CASE_MODEL_PATHS |
                      {name + ".license" for name in CASE_MODEL_PATHS if name.endswith(".stl")} |
                      {"LICENSING.md", "MANIFEST.json", "README.md", "SHA256SUMS"})

def content_issues(text):
    issues = [name for name, regex in SECRET_PATTERNS.items() if regex.search(text)]
    for address in re.findall(r"\bbc1[ac-hj-np-z02-9]{11,87}\b", text):
        if address not in ALLOWED_ADDRESSES:
            issues.append("unapproved-bitcoin-address")
    return sorted(set(issues))

def path_issues(path):
    p = Path(path)
    return (p.suffix.lower() in BANNED_SUFFIXES or p.name == ".env"
            or p.name.startswith(".env.") and p.name != ".env.example"
            or any(part.lower() in {"private", "secrets"} for part in p.parts))


def approved_artwork(name, data):
    digest = APPROVED_ARTWORK_SHA256.get(name)
    return digest is not None and hashlib.sha256(data).hexdigest() == digest

def approved_font(name, data):
    digest = APPROVED_FONTS_SHA256.get(name)
    return digest is not None and hashlib.sha256(data).hexdigest() == digest

def missing_links(text, source, root):
    result = []
    # Exclude inline/code-fenced examples; validate document target paths.
    text = re.sub(r"```.*?```", "", text, flags=re.S)
    for target in re.findall(r"\[[^\]\n]+\]\(([^)]+)\)", text):
        target = target.strip().split(' "', 1)[0].strip("<>")
        parsed = urlsplit(target)
        if parsed.scheme or parsed.netloc or not parsed.path:
            continue
        dest = (source.parent / unquote(parsed.path)).resolve()
        if not dest.is_relative_to(root.resolve()) or not dest.exists():
            result.append(target)
    return result

def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)

def case_package_issues(root):
    """Check the bounded case download without executing CAD or scripts."""
    case = root / "hardware/case"
    if not case.exists():
        return []
    try:
        manifest = json.loads((case / "MANIFEST.json").read_text(encoding="utf-8"))
        assert manifest["geometry_licence"] == "CC-BY-4.0"
        assert manifest["script_licence"] == "Apache-2.0"
        files = manifest["files"]
        assert len(files) == len(CASE_MODEL_PATHS)
        assert {item["path"] for item in files} == CASE_MODEL_PATHS
        assert {p.relative_to(case).as_posix() for p in case.rglob("*") if p.is_file()} == CASE_PACKAGE_PATHS
        for item in files:
            path = (case / item["path"]).resolve()
            assert path.is_relative_to(case.resolve()) and path.is_file()
            assert hashlib.sha256(path.read_bytes()).hexdigest() == item["sha256"]
            if path.suffix == ".stl":
                assert item["licence"] == "CC-BY-4.0"
                assert "SPDX-License-Identifier: CC-BY-4.0" in Path(str(path)+".license").read_text(encoding="utf-8")
            elif path.suffix in {".scad", ".py"}:
                assert item["licence"] == "Apache-2.0"
                text = path.read_text(encoding="utf-8")
                assert "SPDX-License-Identifier: Apache-2.0" in text
                if path.suffix == ".py":
                    continue
                for imported in re.findall(r'import\("([^"]+)"', text):
                    dest = (path.parent / imported).resolve()
                    assert dest.is_relative_to(case.resolve()) and dest.is_file()
            else:
                return ["unexpected-case-artifact-type"]
        sums = case / "SHA256SUMS"
        seen = set()
        for line in sums.read_text(encoding="utf-8").splitlines():
            digest, name = line.split("  ", 1)
            path = (root / name).resolve()
            assert name not in seen and path.is_relative_to(root.resolve()) and path.is_file()
            assert hashlib.sha256(path.read_bytes()).hexdigest() == digest
            seen.add(name)
        expected = {p.relative_to(root).as_posix() for p in case.rglob("*") if p.is_file() and p != sums}
        expected.update({"LICENSE", "LICENSES/CC-BY-4.0.txt"})
        assert seen == expected
        return []
    except (OSError, ValueError, KeyError, TypeError, AssertionError):
        return ["case-manifest-licence-or-checksum-mismatch"]

def run(history=False):
    failures = []
    failures.extend(("hardware/case", issue) for issue in case_package_issues(ROOT))
    files = sorted(set(git("ls-files", "-z", "--cached", "--others", "--exclude-standard").decode().split("\0")) - {""})
    for name in files:
        p = ROOT / name
        if not p.is_file():
            failures.append((name, "missing-file"))
            continue
        if (name in APPROVED_ARTWORK_SHA256 and approved_artwork(name, p.read_bytes())
                or name in APPROVED_FONTS_SHA256 and approved_font(name, p.read_bytes())):
            continue
        if path_issues(name):
            failures.append((name, "blocked-file-type-or-path"))
            continue
        try:
            text = p.read_text(encoding="utf-8-sig")
        except UnicodeError:
            failures.append((name, "non-text-content"))
            continue
        failures.extend((name, issue) for issue in content_issues(text))
        if p.suffix == ".md":
            failures.extend((name, "broken-local-link: " + link) for link in missing_links(text, p, ROOT))
    historical = 0
    if history:
        seen = set()
        seen_oids = set()
        for rev in git("rev-list", "--all").decode().splitlines():
            for record in git("ls-tree", "-r", "-z", rev).decode().split("\0"):
                if not record: continue
                metadata, name = record.split("\t", 1)
                mode, kind, oid = metadata.split()
                if kind != "blob" or (oid, name) in seen: continue
                seen.add((oid, name))
                if oid not in seen_oids:
                    seen_oids.add(oid)
                    historical += 1
                data = git("cat-file", "blob", oid)
                if approved_artwork(name, data) or approved_font(name, data):
                    continue
                if path_issues(name):
                    failures.append(("history:" + name, "blocked-file-type-or-path"))
                try:
                    text = data.decode("utf-8-sig")
                except UnicodeError:
                    failures.append(("history:" + name, "non-text-content"))
                    continue
                failures.extend(("history:" + name, issue) for issue in content_issues(text))
    for path, issue in failures:
        # Never print matched secret values or matching source lines.
        print("FAIL", path, issue)
    print(f"Checked {len(files)} current files and {historical} unique historical blobs; {len(failures)} findings.")
    return 1 if failures else 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--history", action="store_true")
    raise SystemExit(run(parser.parse_args().history))
