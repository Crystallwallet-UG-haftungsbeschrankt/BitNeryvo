# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Check compact NS reconstruction and rejection of malformed inputs."""
import importlib.util
from pathlib import Path
import sys

module_path = Path(__file__).with_name("embed_ram_candidate.py")
spec = importlib.util.spec_from_file_location("embed_ram_candidate", module_path)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


def must_reject(blob, label):
    try:
        module.compact(blob)
    except (ValueError, IndexError):
        return
    raise AssertionError(f"accepted malformed {label}")


def main(path):
    data = Path(path).read_bytes()
    code, initial = module.compact(data)
    assert code + bytes(module.DATA_OFFSET - len(code)) + initial == data
    must_reject(b"", "empty image")
    must_reject(data[:module.DATA_OFFSET], "truncated image")
    must_reject(data + bytes(module.MAX_IMAGE + 1 - len(data)), "oversized image")
    bad = bytearray(data)
    bad[4] ^= 1
    must_reject(bad, "ABI version")
    bad = bytearray(data)
    bad[module.CODE_LIMIT] = 1
    must_reject(bad, "nonzero omitted gap")
    bad = bytearray(data)
    bad[0x100] ^= 1
    must_reject(bad, "stack vector")
    print("compact NS: PASS; exact reconstruction and six malformed cases")


if __name__ == "__main__":
    main(sys.argv[1])
