# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Optional, bounded online version notices for the three Windows helpers."""

from __future__ import annotations

import json
import os
from pathlib import Path
import queue
import re
import tempfile
import threading
import urllib.error
import urllib.request
import webbrowser

from .settings import settings_file


FEED_URL = ("https://raw.githubusercontent.com/"
            "Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/main/releases/windows-updates.json")
RELEASE_BASE = ("https://github.com/"
                "Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/")
APP_VERSION = "0.1.0-rc5"
COMPONENTS = ("firmware", "export", "psbt")
MAX_FEED_BYTES = 16_384
TIMEOUT_SECONDS = 3
_VERSION = re.compile(r"(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-rc(0|[1-9]\d*))?\Z")
_TAG = re.compile(r"v(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-rc(0|[1-9]\d*))?\Z")


class FeedError(ValueError):
    """The remote feed is unavailable or not in the agreed strict format."""


def _no_duplicate_keys(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise FeedError("duplicate JSON key")
        result[key] = value
    return result


def _version_key(value: str) -> tuple[int, int, int, int, int]:
    if not isinstance(value, str) or len(value) > 40 or not (match := _VERSION.fullmatch(value)):
        raise FeedError("invalid version")
    major, minor, patch, rc = match.groups()
    return int(major), int(minor), int(patch), 0 if rc is not None else 1, int(rc or 0)


def parse_feed(raw: bytes) -> dict:
    """Reject unknown fields, URLs, duplicate keys and inconsistent versions."""
    if not isinstance(raw, bytes) or len(raw) > MAX_FEED_BYTES:
        raise FeedError("feed too large")
    try:
        data = json.loads(raw.decode("utf-8"), object_pairs_hook=_no_duplicate_keys)
    except (UnicodeError, json.JSONDecodeError) as exc:
        raise FeedError("invalid JSON") from exc
    if not isinstance(data, dict) or set(data) != {"schema", "components"} or type(data["schema"]) is not int or data["schema"] != 1:
        raise FeedError("invalid feed schema")
    components = data["components"]
    if not isinstance(components, dict) or set(components) != set(COMPONENTS):
        raise FeedError("invalid components")
    for name in COMPONENTS:
        item = components[name]
        if not isinstance(item, dict) or set(item) != {"latest", "minimum_safe", "release_tag"}:
            raise FeedError("invalid component fields")
        latest = _version_key(item["latest"])
        minimum_safe = _version_key(item["minimum_safe"])
        if minimum_safe > latest:
            raise FeedError("safety floor exceeds latest")
        tag = item["release_tag"]
        if not isinstance(tag, str) or len(tag) > 40 or not _TAG.fullmatch(tag):
            raise FeedError("invalid release tag")
    return data


class _NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, request, fp, code, msg, headers, newurl):
        raise FeedError("redirect refused")


def fetch_feed() -> dict:
    """Fetch only the fixed public HTTPS file, with standard TLS validation."""
    request = urllib.request.Request(FEED_URL, headers={"Accept": "application/json",
                                                        "User-Agent": "BitNeryvo-Windows-Update-Notice/0.1.0-rc5"})
    opener = urllib.request.build_opener(_NoRedirect)
    try:
        with opener.open(request, timeout=TIMEOUT_SECONDS) as response:
            if response.status != 200 or response.geturl() != FEED_URL:
                raise FeedError("unexpected response")
            raw = response.read(MAX_FEED_BYTES + 1)
    except (OSError, urllib.error.URLError, ValueError) as exc:
        raise FeedError("feed unavailable") from exc
    return parse_feed(raw)


def preference_file() -> Path:
    return settings_file().with_name("update-notices.json")


def _read_preferences(path: Path | None = None) -> dict:
    try:
        data = json.loads((path or preference_file()).read_text(encoding="utf-8"))
    except (OSError, UnicodeError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def load_online_enabled(path: Path | None = None) -> bool:
    return _read_preferences(path).get("online_update_checks") is True


def save_online_enabled(enabled: bool, path: Path | None = None) -> None:
    if type(enabled) is not bool:
        raise ValueError("enabled must be bool")
    destination = path or preference_file()
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", prefix=".update-notices-",
                                         suffix=".tmp", dir=destination.parent, delete=False) as handle:
            temporary = Path(handle.name)
            json.dump({"online_update_checks": enabled}, handle)
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(temporary, destination)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def classify_notice(component: dict, installed: str = APP_VERSION) -> str:
    current = _version_key(installed)
    if current < _version_key(component["minimum_safe"]):
        return "security"
    if current < _version_key(component["latest"]):
        return "newer"
    return "current"


class UpdateNotice:
    """A nonmodal Tk panel. Only `.start()` after opt-in can fetch."""

    _COPY = {
        "de": {"title": "Versions- und Sicherheitshinweise", "allow": "Online bei GitHub nach Updates suchen",
               "offline": "Online-Prüfung aus. Die Anwendung bleibt vollständig nutzbar.",
               "checking": "Öffentliche Versionshinweise werden geprüft …",
               "error": "Online-Prüfung nicht möglich. Der Versionsstand ist unbekannt.",
               "current": "Laut öffentlichem Versionsfeed ist diese Helfer-App aktuell.",
               "newer": "Eine neue Helfer-Version ist verfügbar: {version}.",
               "security": "Sicherheitsupdate erforderlich: mindestens {minimum_safe} verwenden. Neueste Version: {version}.",
               "open": "Offizielle GitHub-Veröffentlichung öffnen", "check": "Jetzt prüfen"},
        "en": {"title": "Version and security notices", "allow": "Check for updates online at GitHub",
               "offline": "Online checks are off. The app remains fully usable.",
               "checking": "Checking public version notices …",
               "error": "Online check unavailable. Current update status is unknown.",
               "current": "This helper app is current according to the public version feed.",
               "newer": "A newer helper version is available: {version}.",
               "security": "Security update required: use at least {minimum_safe}. Latest version: {version}.",
               "open": "Open official GitHub release", "check": "Check now"},
    }

    def __init__(self, parent, component: str, language: str = "de"):
        import tkinter as tk
        from tkinter import ttk

        if component not in COMPONENTS:
            raise ValueError("unknown component")
        self.component = component
        self.language = language if language in self._COPY else "de"
        self.online_enabled = load_online_enabled()
        self._result = None
        self._status = "offline"
        self._pending: queue.Queue = queue.Queue(maxsize=1)
        self._running = False
        self.frame = ttk.Frame(parent)
        self._title = ttk.Label(self.frame)
        self._title.pack(anchor="w")
        self._status_var = tk.StringVar(master=self.frame)
        self._status_label = ttk.Label(self.frame, textvariable=self._status_var, wraplength=560)
        self._status_label.pack(anchor="w", pady=(2, 4))
        self._enabled_var = tk.BooleanVar(master=self.frame, value=self.online_enabled)
        self._enable = ttk.Checkbutton(self.frame, variable=self._enabled_var,
                                       command=lambda: self.set_online_enabled(self._enabled_var.get()))
        self._enable.pack(anchor="w")
        self._buttons = ttk.Frame(self.frame)
        self._buttons.pack(anchor="w", pady=(4, 0))
        self._check = ttk.Button(self._buttons, command=self.start)
        self._check.pack(side="left")
        self._open = ttk.Button(self._buttons, command=self.open_release)
        self._open.pack(side="left", padx=(8, 0))
        self._render()

    def set_language(self, language: str) -> None:
        if language not in self._COPY:
            raise ValueError("language must be de or en")
        self.language = language
        self._render()

    def set_online_enabled(self, enabled: bool) -> None:
        save_online_enabled(bool(enabled))
        self.online_enabled = bool(enabled)
        self._enabled_var.set(self.online_enabled)
        if not self.online_enabled:
            self._result = None
            self._status = "offline"
        else:
            self.start()
        self._render()

    def start(self) -> None:
        if not self.online_enabled or self._running:
            return
        self._running = True
        self._status = "checking"
        self._result = None
        self._render()

        def worker():
            try:
                result = fetch_feed()
            except FeedError:
                result = None
            self._pending.put(result)

        threading.Thread(target=worker, daemon=True).start()
        self.frame.after(100, self._poll)

    def _poll(self) -> None:
        try:
            result = self._pending.get_nowait()
        except queue.Empty:
            self.frame.after(100, self._poll)
            return
        self._running = False
        if not self.online_enabled:
            self._status = "offline"
        elif result is None:
            self._status = "error"
        else:
            self._result = result["components"][self.component]
            self._status = classify_notice(self._result)
        self._render()

    def _render(self) -> None:
        t = self._COPY[self.language]
        self._title.configure(text=t["title"])
        self._enable.configure(text=t["allow"])
        self._check.configure(text=t["check"], state="normal" if self.online_enabled else "disabled")
        if self._result:
            self._status_var.set(t[self._status].format(version=self._result["latest"],
                                                       minimum_safe=self._result["minimum_safe"]))
        else:
            self._status_var.set(t[self._status])
        self._open.configure(text=t["open"], state="normal" if self._result and
                             self._status in ("security", "newer") else "disabled")

    def open_release(self) -> None:
        if self._result and self._status in ("security", "newer"):
            webbrowser.open(RELEASE_BASE + self._result["release_tag"])


def install_update_notice(parent, component: str, language: str = "de") -> UpdateNotice:
    """Create a notice panel; caller packs `.frame`, then calls `.start()`."""
    return UpdateNotice(parent, component, language)
