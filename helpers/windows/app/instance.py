# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""One local helper process, independent of the selected output directory."""

from __future__ import annotations

from contextlib import contextmanager
import os
from pathlib import Path

from .settings import settings_file


class AlreadyRunning(RuntimeError):
    pass


@contextmanager
def single_instance(path: Path | None = None):
    lock_path = path or settings_file().with_name("helper.lock")
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    descriptor = os.open(lock_path, os.O_RDWR | os.O_CREAT | getattr(os, "O_BINARY", 0), 0o600)
    with os.fdopen(descriptor, "r+b") as handle:
        handle.seek(0)
        if os.name == "nt":
            import msvcrt
            try:
                msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
            except OSError as exc:
                raise AlreadyRunning("helper already running") from exc
            try:
                if handle.seek(0, os.SEEK_END) == 0:
                    handle.write(b"\0")
                    handle.flush()
                yield
            finally:
                handle.seek(0)
                msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
        else:
            import fcntl
            try:
                fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError as exc:
                raise AlreadyRunning("helper already running") from exc
            try:
                if handle.seek(0, os.SEEK_END) == 0:
                    handle.write(b"\0")
                    handle.flush()
                yield
            finally:
                fcntl.flock(handle.fileno(), fcntl.LOCK_UN)
