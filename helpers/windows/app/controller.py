# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Threaded local orchestration of the reviewed BNV1 and BNV2 host scripts."""

from __future__ import annotations

import json
from datetime import datetime
from pathlib import Path
from queue import Empty, Queue
import threading
import uuid

from . import backend


STATUS_FILE = ".bitneryvo-watch-status.json"


class Cancelled(Exception):
    """Local GUI cancellation; never sent as a device approval or retry."""


def error_text(exc: Exception) -> str:
    """Only stable classes reach the UI, never serial payloads or PSBT contents."""
    if isinstance(exc, Cancelled):
        return "Vorgang abgebrochen."
    if isinstance(exc, TimeoutError):
        return "Zeitlimit erreicht. Gerät und lokale Freigabe prüfen."
    if isinstance(exc, PermissionError):
        return "Zugriff verweigert. Ausgabeordner und Gerät prüfen."
    if isinstance(exc, FileExistsError):
        return "Die Ergebnisdatei existiert bereits. Es wurde nichts überschrieben."
    if isinstance(exc, ValueError):
        return "Datei oder Gerätedaten ungültig; kein verifiziertes Ergebnis gespeichert."
    if isinstance(exc, RuntimeError):
        return "Gerät nicht eindeutig verfügbar oder bereits anderweitig verwendet."
    if isinstance(exc, OSError):
        return "Gerät oder Datei nicht verfügbar. Verbindung und Ordner prüfen."
    return "Vorgang fehlgeschlagen."


class Controller:
    def __init__(self, output_root: Path, *, watcher=None, signer=None,
                 comports=None, serial_factory=None):
        self.output_root = output_root.expanduser().resolve()
        self.watcher, self.signer = watcher, signer
        self.comports, self.serial_factory = comports, serial_factory
        self.events: Queue[tuple[str, str]] = Queue()
        self._export_stop = threading.Event()
        self._sign_stop = threading.Event()
        self._export_thread: threading.Thread | None = None
        self._sign_thread: threading.Thread | None = None
        self._last_status = None
        self._previous_export: str | None = None
        self._closing = False

    @property
    def export_dir(self) -> Path:
        return self.output_root / "Exporte"

    @property
    def sign_dir(self) -> Path:
        return self.output_root / "Signaturen"

    @property
    def exporting(self) -> bool:
        return self._export_thread is not None and self._export_thread.is_alive()

    @property
    def signing(self) -> bool:
        return self._sign_thread is not None and self._sign_thread.is_alive()

    def start_export(self) -> bool:
        if self._closing or self.exporting or self.signing:
            return False
        self._export_stop = threading.Event()
        if self._last_status is not None:
            self._previous_export = self._last_status[1]
        self._last_status = None
        self.events.put(("export", "Empfang wird gestartet …"))

        def work():
            try:
                watcher = self.watcher or backend.export_backend()
                watcher.watch(self.export_dir, should_stop=self._export_stop.is_set)
            except Exception as exc:
                self.events.put(("export", error_text(exc)))
            else:
                self.events.put(("export", "Empfang gestoppt."))

        self._export_thread = threading.Thread(target=work, name="BNV1-Empfang", daemon=True)
        self._export_thread.start()
        return True

    def stop_export(self) -> None:
        self._export_stop.set()

    def _watch_status(self) -> None:
        path = self.export_dir / STATUS_FILE
        try:
            with path.open("r", encoding="utf-8") as handle:
                raw = handle.read(16385)
            if len(raw) > 16384:
                return
            status = json.loads(raw)
        except (OSError, ValueError, UnicodeError):
            return
        if not isinstance(status, dict):
            return
        state = status.get("state")
        if not isinstance(state, str):
            return
        safe_state = {
            "waiting": "Warte auf lokale XPub-Freigabe am Gerät.",
            "waiting_for_port": "Gerät erkannt; COM-Port wird bereitgestellt.",
            "receiving": "Öffentliche Kontodaten werden empfangen.",
            "waiting_for_unplug": "Export gespeichert. Vor dem nächsten Export das Gerät neu verbinden.",
            "multiple_matching_devices": "Mehrere passende Geräte: Empfang pausiert.",
            "stopped": "Empfang gestoppt.",
        }.get(state)
        if safe_state is None:
            return
        import_path = status.get("import_path")
        last_success = None
        if isinstance(status.get("last_success"), str):
            try:
                last_success = datetime.fromisoformat(status["last_success"]).strftime(
                    "%d.%m.%Y %H:%M")
            except ValueError:
                pass
        safe_path = None
        if isinstance(import_path, str):
            try:
                candidate = Path(import_path).resolve()
                if (candidate.name == "sparrow-descriptor.txt"
                        and candidate.is_relative_to(self.export_dir.resolve())
                        and candidate.is_file()):
                    safe_path = str(candidate.parent)
            except (OSError, ValueError):
                pass
        # The watcher retains the previous successful path even after a failure
        # and clears error_class on unplug. Each new export has its own folder.
        pending = state in ("waiting_for_port", "receiving", "multiple_matching_devices")
        # A saved idle status may predate this watcher or output folder. During
        # a session a new result may already be idle by the next GUI poll.
        source = (path, status.get("instance_id"))
        idle = state in ("waiting", "stopped")
        first_observation = self._last_status is None or self._last_status[-1] != source
        if safe_path and (status.get("error_class") is not None or pending
                          or (idle and first_observation)):
            self._previous_export = safe_path
        available = bool(safe_path and last_success and safe_path != self._previous_export)
        if state == "waiting_for_unplug" and not available:
            safe_state = "Kein neuer Export verfügbar. Gerät abziehen und erneut verbinden."
        marker = (safe_state, safe_path, last_success, available, source)
        if marker != self._last_status:
            self._last_status = marker
            self.events.put(("export", safe_state))
            if available:
                self.events.put(("export_folder", safe_path))
                self.events.put(("last_export", last_success))
            else:
                self.events.put(("clear_export", ""))

    def poll(self) -> list[tuple[str, str]]:
        self._watch_status()
        result = []
        while True:
            try:
                result.append(self.events.get_nowait())
            except Empty:
                return result

    def start_sign(self, unsigned_path: Path) -> bool:
        if self._closing or self.signing:
            return False
        if not unsigned_path.is_file():
            self.events.put(("sign", "PSBT-Datei nicht gefunden."))
            return False
        self._sign_stop = threading.Event()
        self.events.put(("sign", "Warte auf Signiergerät; lokale Prüfung folgt am Gerät …"))

        def work():
            try:
                # Never run BNV1 and BNV2 jobs concurrently from this app.
                self.stop_export()
                if self._export_thread is not None:
                    self._export_thread.join(timeout=3.0)
                    if self._export_thread.is_alive():
                        raise RuntimeError("BNV1 watcher did not stop")
                if self._sign_stop.is_set():
                    raise Cancelled()
                signer = self.signer or backend.sign_backend()
                if self.comports is None or self.serial_factory is None:
                    import serial
                    from serial.tools import list_ports
                    comports = self.comports or list_ports.comports
                    serial_factory = self.serial_factory or serial.Serial
                else:
                    comports, serial_factory = self.comports, self.serial_factory

                def open_port(*args, **kwargs):
                    if self._sign_stop.is_set():
                        raise Cancelled()
                    port = serial_factory(*args, **kwargs)
                    if self._sign_stop.is_set():
                        port.close()  # Same worker thread; never reopen via __enter__.
                        raise Cancelled()
                    return port

                def wait(seconds):
                    if self._sign_stop.wait(seconds):
                        raise Cancelled()

                # Each attempt has a private folder. sign.run creates the result
                # only after its independent PSBT signature verification.
                output = self.sign_dir / ("signatur-" + uuid.uuid4().hex)
                output.mkdir(parents=True, exist_ok=False)
                result = signer.run(unsigned_path, output, comports=comports,
                                    serial_factory=open_port, sleep=wait,
                                    should_stop=self._sign_stop.is_set)
            except Exception as exc:
                self.events.put(("sign", "PC-Vorgang beendet. Gegebenenfalls am Gerät abbrechen."
                                 if self._sign_stop.is_set()
                                 else error_text(exc)))
            else:
                self.events.put(("sign", "Signatur unabhängig geprüft und lokal gespeichert."))
                self.events.put(("sign_folder", str(result.parent.resolve())))

        self._sign_thread = threading.Thread(target=work, name="BNV2-Signierung", daemon=True)
        self._sign_thread.start()
        return True

    def cancel_sign(self) -> None:
        self._sign_stop.set()

    def shutdown(self) -> None:
        self._closing = True
        self.stop_export()
        self.cancel_sign()
