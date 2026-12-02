# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""One non-secret setting: where locally created output folders are stored."""

from __future__ import annotations

import ctypes
import json
import os
from pathlib import Path
import sys
import tempfile
import uuid


_DOWNLOADS_ID = uuid.UUID("374de290-123f-4565-9164-39c4925e467b")


def downloads_folder() -> Path:
    """Use the Windows Downloads known folder, including folder redirection."""
    if sys.platform == "win32":
        from ctypes import wintypes

        class GUID(ctypes.Structure):
            _fields_ = [("Data1", wintypes.DWORD), ("Data2", wintypes.WORD),
                        ("Data3", wintypes.WORD), ("Data4", ctypes.c_ubyte * 8)]

        raw = _DOWNLOADS_ID.bytes_le
        folder_id = GUID.from_buffer_copy(raw)
        result = ctypes.c_void_p()
        shell = ctypes.windll.shell32
        shell.SHGetKnownFolderPath.argtypes = (ctypes.POINTER(GUID), wintypes.DWORD,
                                               wintypes.HANDLE, ctypes.POINTER(ctypes.c_void_p))
        shell.SHGetKnownFolderPath.restype = ctypes.HRESULT
        if shell.SHGetKnownFolderPath(ctypes.byref(folder_id), 0, None,
                                      ctypes.byref(result)) == 0 and result.value:
            try:
                return Path(ctypes.wstring_at(result.value))
            finally:
                ctypes.windll.ole32.CoTaskMemFree(result)
    return Path.home() / "Downloads"


def settings_file() -> Path:
    base = os.environ.get("LOCALAPPDATA") if sys.platform == "win32" else None
    return Path(base) / "BitNeryvo" / "PC-Helfer" / "settings.json" if base else (
        Path.home() / ".config" / "bitneryvo-pc-helpers" / "settings.json")


def default_output_root() -> Path:
    return downloads_folder() / "BitNeryvo"


def load_output_root(path: Path | None = None) -> Path:
    file = path or settings_file()
    try:
        value = json.loads(file.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return default_output_root()
    except (OSError, ValueError, UnicodeError):
        return default_output_root()
    saved = value.get("output_root") if isinstance(value, dict) else None
    return Path(saved).expanduser().resolve() if isinstance(saved, str) and Path(saved).is_absolute() else default_output_root()


def save_output_root(root: Path, path: Path | None = None) -> None:
    if not root.is_absolute():
        raise ValueError("output root must be absolute")
    file = path or settings_file()
    file.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", prefix=".settings-",
                                         suffix=".tmp", dir=file.parent, delete=False) as handle:
            temporary = Path(handle.name)
            json.dump({"output_root": str(root.resolve())}, handle, ensure_ascii=False)
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(temporary, file)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
