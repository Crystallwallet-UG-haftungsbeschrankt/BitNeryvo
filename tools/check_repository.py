# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Bounded publication checks. Heuristics are not a complete secret audit."""
import argparse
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
BANNED_SUFFIXES = {".pem", ".key", ".p12", ".pfx", ".hc", ".uf2", ".bin", ".elf", ".3mf", ".zip"}
ALLOWED_ADDRESSES = {
    "bc1qpxhvfcplw4zgph9xplev63yuy7ltax73l72a5x",
    "bc1qvdusfsxhyqvvurs0vgmltnf8p3gxr22r2vegva",
    "bc1qm6lufpx3wa8ac6vgpjk4lry93dyn5stv0wfn7h",
}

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

def run(history=False):
    failures = []
    files = sorted(set(git("ls-files", "-z", "--cached", "--others", "--exclude-standard").decode().split("\0")) - {""})
    for name in files:
        p = ROOT / name
        if not p.is_file():
            failures.append((name, "missing-file"))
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
        for rev in git("rev-list", "--all").decode().splitlines():
            for record in git("ls-tree", "-r", "-z", rev).decode().split("\0"):
                if not record: continue
                metadata, name = record.split("\t", 1)
                mode, kind, oid = metadata.split()
                if kind != "blob" or oid in seen: continue
                seen.add(oid)
                historical += 1
                if path_issues(name):
                    failures.append(("history:" + name, "blocked-file-type-or-path"))
                try:
                    text = git("cat-file", "blob", oid).decode("utf-8-sig")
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
