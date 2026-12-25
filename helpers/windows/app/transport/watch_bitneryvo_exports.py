# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Wait for local BNV1 approval and save public mainnet Sparrow exports.

No host approval, signing, secret input, or network access is provided. A
physical port must disappear before this watcher will open it again.
"""
from __future__ import annotations

from contextlib import contextmanager, nullcontext
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import tempfile
import time
import uuid

from .bitneryvo_protocol import ACCOUNT, ARM_STATES, Client, DeviceError, SERIAL, STATUS, VID, PID
from .receive_sparrow_export import parse_packet, write_export

POLL_SECONDS = 0.75
STATUS_SECONDS = 0.5
SESSION_SECONDS = 55.0
OPEN_ATTEMPTS = 5
OPEN_RETRY_SECONDS = 1.0
STATUS_FILE = ".bitneryvo-watch-status.json"
STOP_FILE = ".bitneryvo-watch-stop-request.json"
LOCK_FILE = ".bitneryvo-watch.lock"


class StopRequested(Exception):
    pass


class SessionFinished(Exception):
    pass


class _StopAwarePort:
    """Check cooperative stop between bounded serial calls (at most 0.2 s)."""

    def __init__(self, port, should_stop):
        self.port, self.should_stop = port, should_stop

    @property
    def timeout(self):
        return self.port.timeout

    @timeout.setter
    def timeout(self, value):
        self.port.timeout = value

    @property
    def write_timeout(self):
        return self.port.write_timeout

    @write_timeout.setter
    def write_timeout(self, value):
        self.port.write_timeout = value

    @property
    def is_open(self):
        return self.port.is_open

    def read(self, size):
        if self.should_stop is not None and self.should_stop():
            raise StopRequested()
        return self.port.read(size)

    def write(self, data):
        if self.should_stop is not None and self.should_stop():
            raise StopRequested()
        return self.port.write(data)


@contextmanager
def single_instance(out_dir: Path):
    with (out_dir / LOCK_FILE).open("a+b") as handle:
        handle.seek(0, os.SEEK_END)
        if handle.tell() == 0:
            handle.write(b"\0")
            handle.flush()
        handle.seek(0)
        if os.name == "nt":
            import msvcrt
            try:
                msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
            except OSError as exc:
                raise RuntimeError("BNV1 watcher already running for this directory") from exc
            try:
                yield
            finally:
                handle.seek(0)
                msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
        else:
            import fcntl
            try:
                fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError as exc:
                raise RuntimeError("BNV1 watcher already running for this directory") from exc
            try:
                yield
            finally:
                fcntl.flock(handle.fileno(), fcntl.LOCK_UN)


def _atomic_json(path: Path, value: dict) -> None:
    temporary = None
    try:
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", newline="\n",
                                         prefix=".bnv1-", suffix=".tmp", dir=path.parent,
                                         delete=False) as handle:
            temporary = Path(handle.name)
            json.dump(value, handle, indent=2)
            handle.write("\n")
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(temporary, path)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def _matches(comports) -> list:
    return [p for p in comports() if p.vid == VID and p.pid == PID
            and p.serial_number == SERIAL]


def receive_session(device: str, serial_factory, monotonic=time.monotonic,
                    sleep=time.sleep, should_stop=None, opened_port=None) -> bytes:
    """INFO, poll STATUS, then exactly one ACCOUNT after device approval."""
    deadline = monotonic() + SESSION_SECONDS
    with (nullcontext(opened_port) if opened_port is not None else
          serial_factory(device, 115200, timeout=0.2, write_timeout=0.2)) as port:
        client = Client(_StopAwarePort(port, should_stop), deadline, monotonic,
                        allow_multiple_actions=True)
        client.info()
        while True:
            if should_stop is not None and should_stop():
                raise StopRequested()
            state = client.action(STATUS)[0]
            if state == ARM_STATES.index("ARMED"):
                if should_stop is not None and should_stop():
                    raise StopRequested()
                packet = client.action(ACCOUNT)
                parse_packet(packet)
                return packet
            if state != ARM_STATES.index("UNARMED"):
                raise SessionFinished(ARM_STATES[state])
            remaining = deadline - monotonic()
            if remaining <= 0:
                raise TimeoutError("BNV1 session expired")
            sleep(min(STATUS_SECONDS, remaining))


def _paste_file(out_dir: Path, fields: dict[str, str]) -> None:
    content = (
        "BitNeryvo · Sparrow · Bitcoin Mainnet\n\n"
        "Deutsch\n"
        "In Sparrow wähle ich für das Watch-only-Wallet Bitcoin Mainnet und Native Segwit "
        "(P2WPKH). Im Keystore trage ich die drei Werte unten einzeln ein. "
        "In das xpub-Feld kommt nur der öffentliche Kontoschlüssel, ohne wpkh(...), "
        "Ableitungspfad, /0/*, /1/* oder Prüfsumme.\n"
        "Für den Deskriptor-Import nutze ich stattdessen sparrow-descriptor.txt. "
        "Diese Datei gehört niemals in das xpub-Feld. "
        "Ich halte die Kontodaten privat und gebe keine Seed-Wörter oder privaten Schlüssel ein.\n"
        "Ich vergleiche packet_sha256 in manifest.json mit dem Paket-Hash am Gerät. "
        "Diesen Abgleich und den Import in Sparrow prüfe ich selbst.\n\n"
        "English\n"
        "In Sparrow I select Bitcoin Mainnet and Native Segwit (P2WPKH) for the watch-only "
        "wallet. I enter the three values below separately in the keystore. "
        "In the xpub field I enter only the public account key, without wpkh(...), "
        "a derivation path, /0/*, /1/* or a checksum.\n"
        "For descriptor import I use sparrow-descriptor.txt instead. "
        "I never paste this file into the xpub field. I keep account data private "
        "and never enter recovery words or private keys.\n"
        "I compare packet_sha256 in manifest.json with the package hash on the wallet. "
        "I check this match and the Sparrow import myself.\n\n"
        f"Master fingerprint:\n{fields['FPR']}\n\n"
        f"Derivation:\nm/84'/0'/0'\n\n"
        f"xpub:\n{fields['XPUB']}\n"
    )
    (out_dir / "Sparrow-Einfuegen.txt").write_text(content, encoding="utf-8", newline="\n")


def watch(out_dir: Path, *, comports=None, serial_factory=None,
          monotonic=time.monotonic, sleep=time.sleep, should_stop=None) -> None:
    if comports is None or serial_factory is None:
        import serial
        from serial.tools import list_ports
        comports = comports or list_ports.comports
        serial_factory = serial_factory or serial.Serial
    out_dir = out_dir.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    with single_instance(out_dir):
        try:
            previous = json.loads((out_dir / STATUS_FILE).read_text(encoding="utf-8"))
        except FileNotFoundError:
            previous = {}
        except (json.JSONDecodeError, UnicodeError) as exc:
            raise ValueError("invalid previous watcher status") from exc
        if not isinstance(previous, dict):
            raise ValueError("invalid previous watcher status")
        instance_id = uuid.uuid4().hex

        def stop_now() -> bool:
            if should_stop is not None and should_stop():
                return True
            try:
                request = json.loads((out_dir / STOP_FILE).read_text(encoding="utf-8"))
            except FileNotFoundError:
                return False
            except (json.JSONDecodeError, UnicodeError):
                return False
            return isinstance(request, dict) and request.get("instance_id") == instance_id

        status = {"pid": os.getpid(), "instance_id": instance_id,
                  "state": "waiting", "last_success": previous.get("last_success"),
                  "import_path": previous.get("import_path"),
                  "packet_sha256": previous.get("packet_sha256"),
                  "error_class": None, "device_sha256_compared": False,
                  "sparrow_import_verified": False}

        def publish(state: str, error_class: str | None = None) -> None:
            if status["state"] != state or status["error_class"] != error_class:
                status["state"], status["error_class"] = state, error_class
                _atomic_json(out_dir / STATUS_FILE, status)

        _atomic_json(out_dir / STATUS_FILE, status)
        awaiting_unplug = False
        while not stop_now():
            matches = _matches(comports)
            if awaiting_unplug:
                if not matches:
                    awaiting_unplug = False
                    publish("waiting")
                else:
                    publish("waiting_for_unplug", status["error_class"])
                sleep(POLL_SECONDS)
                continue
            if len(matches) > 1:
                publish("multiple_matching_devices", "MultipleMatchingDevices")
                sleep(POLL_SECONDS)
                continue
            if not matches:
                publish("waiting")
                sleep(POLL_SECONDS)
                continue
            device = matches[0].device
            opened_port = None
            open_error = None
            for attempt in range(OPEN_ATTEMPTS):
                if stop_now():
                    break
                fresh = _matches(comports)
                if len(fresh) != 1 or fresh[0].device != device:
                    break
                try:
                    opened_port = serial_factory(device, 115200, timeout=0.2,
                                                 write_timeout=0.2)
                except OSError as exc:
                    # Only constructor failures precede every protocol byte.
                    open_error = type(exc).__name__
                    if attempt + 1 < OPEN_ATTEMPTS:
                        publish("waiting_for_port", open_error)
                        sleep(OPEN_RETRY_SECONDS)
                else:
                    break
            if opened_port is None:
                if stop_now():
                    break
                fresh = _matches(comports)
                if not fresh:
                    publish("waiting")
                else:
                    awaiting_unplug = True
                    if len(fresh) > 1:
                        publish("waiting_for_unplug", "MultipleMatchingDevices")
                    else:
                        publish("waiting_for_unplug", open_error)
                sleep(POLL_SECONDS)
                continue
            awaiting_unplug = True
            try:
                with opened_port as port:
                    if stop_now():
                        break
                    publish("receiving")
                    packet = receive_session(device, serial_factory, monotonic,
                                             sleep, stop_now, port)
                fields = parse_packet(packet)  # Nothing is created before validation.
                if stop_now():
                    break
            except StopRequested:
                break
            except (OSError, EOFError, TimeoutError, ValueError, SessionFinished, DeviceError) as exc:
                publish("waiting_for_unplug", type(exc).__name__)
                sleep(POLL_SECONDS)
                continue
            export_dir = out_dir / (datetime.now(timezone.utc).strftime("export-%Y%m%dT%H%M%SZ-")
                                    + uuid.uuid4().hex)
            try:
                manifest = write_export(packet, export_dir)
                _paste_file(export_dir, fields)
            except OSError as exc:
                # Preserve any partial files for diagnosis; do not report success.
                publish("waiting_for_unplug", type(exc).__name__)
                sleep(POLL_SECONDS)
                continue
            status["last_success"] = datetime.now(timezone.utc).isoformat()
            status["import_path"] = str((export_dir / manifest["sparrow_import_file"]).resolve())
            status["packet_sha256"] = manifest["packet_sha256"]
            publish("waiting_for_unplug")
            sleep(POLL_SECONDS)
        publish("stopped", status["error_class"])
