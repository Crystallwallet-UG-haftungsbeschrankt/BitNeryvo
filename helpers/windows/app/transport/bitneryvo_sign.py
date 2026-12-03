# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline BNV2 PSBT transfer and independent public-key signature verification.

No seed, PIN, private key, network connection, or broadcast facility exists here.
"""
from __future__ import annotations

import copy
from dataclasses import dataclass
import hashlib
import io
import os
from pathlib import Path
import struct
import tempfile
import time

from embit import ec, networks, psbt, script

MAGIC, VERSION = b"BNV2", 2
HEADER = struct.Struct("<4sBBBBIIHH")
VID, PID, SERIAL = 0xCAFE, 0x4010, "BNV-SIGN-01"
INFO, STATUS, CANCEL, BEGIN, CHUNK, COMMIT, READ = 1, 2, 4, 16, 17, 18, 19
OK, NOT_AUTHORIZED, BAD_REQUEST, BAD_SESSION, REPLAY, UNSUPPORTED = range(6)
MAX_REQUEST_PAYLOAD, MAX_RESPONSE_PAYLOAD = 256, 1024
MAX_UPLOAD, MAX_RESULT = 16384, 16816
MAX_OPEN_ATTEMPTS, OPEN_RETRY_SECONDS = 5, 1.0
MAX_REQUEST_ID = 0xFFFFFFFE
INFO_PAYLOAD = (b"device=BitNeryvo\nprotocol=2\nnetwork=mainnet\nsigning=true\n"
                b"max_request_payload=256\nmax_response_payload=1024\n"
                b"commands=1,2,4,16,17,18,19\n")
OUTPUT_NAME = "SIGNED-VERIFIED.psbt"
CURVE_N = 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141
ACCOUNT_PATH = (0x80000054, 0x80000000, 0x80000000)


class ProtocolError(ValueError):
    pass


class Cancelled(Exception):
    """Local host stop; no device CANCEL command is sent."""


def _check_stop(should_stop) -> None:
    if should_stop is not None and should_stop():
        raise Cancelled("BNV2 local operation cancelled")


class DeviceError(RuntimeError):
    def __init__(self, code: int):
        self.code = code
        super().__init__(f"BNV2 device status {code}")


@dataclass(frozen=True)
class DeviceStatus:
    state: int
    total: int
    original_sha256: bytes


def _read_exact(port, count: int, deadline: float, clock, should_stop=None) -> bytes:
    result = bytearray()
    while len(result) < count:
        _check_stop(should_stop)
        remaining = deadline - clock()
        if remaining <= 0:
            raise TimeoutError("BNV2 read deadline")
        port.timeout = min(0.2, remaining)
        chunk = port.read(count - len(result))
        _check_stop(should_stop)
        if clock() >= deadline:
            raise TimeoutError("BNV2 late read")
        if not chunk:
            if getattr(port, "is_open", True) is False:
                raise EOFError("BNV2 disconnected")
            continue
        if len(chunk) > count - len(result):
            raise ProtocolError("BNV2 excess transport bytes")
        result.extend(chunk)
    return bytes(result)


def _write_all(port, data: bytes, deadline: float, clock, should_stop=None) -> None:
    offset = 0
    while offset < len(data):
        _check_stop(should_stop)
        remaining = deadline - clock()
        if remaining <= 0:
            raise TimeoutError("BNV2 write deadline")
        port.write_timeout = min(0.2, remaining)
        count = port.write(data[offset:])
        _check_stop(should_stop)
        if clock() >= deadline:
            raise TimeoutError("BNV2 late write")
        if not isinstance(count, int) or not 1 <= count <= len(data) - offset:
            raise EOFError("BNV2 disconnected during write")
        offset += count


class Client:
    def __init__(self, port, deadline: float, clock=time.monotonic, should_stop=None):
        self.port, self.deadline, self.clock = port, deadline, clock
        self.should_stop = should_stop
        self.session_id = 0
        self.next_id = 1
        self.failed = False

    def exchange(self, opcode: int, payload: bytes = b"") -> bytes:
        _check_stop(self.should_stop)
        if self.failed or self.next_id > MAX_REQUEST_ID:
            raise RuntimeError("BNV2 connection cannot be reused")
        if opcode not in (INFO, STATUS, CANCEL, BEGIN, CHUNK, COMMIT, READ):
            raise ValueError("invalid BNV2 opcode")
        if len(payload) > MAX_REQUEST_PAYLOAD:
            raise ValueError("BNV2 request oversized")
        if (opcode == INFO) != (self.next_id == 1):
            raise ValueError("BNV2 INFO must be first")
        request_id = self.next_id
        self.next_id += 1  # Never replay or resend after any failure.
        session_id = 0 if opcode == INFO else self.session_id
        frame = HEADER.pack(MAGIC, VERSION, opcode, 0, 0, request_id,
                            session_id, len(payload), 0) + payload
        deadline = min(self.deadline, self.clock() + 2.0)
        try:
            _write_all(self.port, frame, deadline, self.clock, self.should_stop)
            header = _read_exact(self.port, HEADER.size, deadline, self.clock, self.should_stop)
            magic, version, got_op, flags, status, got_id, got_session, length, reserved = HEADER.unpack(header)
            if (magic != MAGIC or version != VERSION or got_op != opcode or flags != 1
                    or reserved or got_id != request_id or status > UNSUPPORTED
                    or length > MAX_RESPONSE_PAYLOAD):
                raise ProtocolError("invalid BNV2 response header")
            body = _read_exact(self.port, length, deadline, self.clock, self.should_stop)
            if opcode == INFO:
                if got_session in (0, 0xFFFFFFFF):
                    raise ProtocolError("invalid BNV2 session")
            elif got_session != session_id:
                raise ProtocolError("BNV2 session mismatch")
            if status != OK:
                if body:
                    raise ProtocolError("BNV2 error with payload")
                raise DeviceError(status)
            if self.clock() >= deadline:
                raise TimeoutError("BNV2 exchange deadline")
            _check_stop(self.should_stop)
            if opcode == INFO:
                if body != INFO_PAYLOAD:
                    raise ProtocolError("unexpected BNV2 INFO")
                self.session_id = got_session
            return body
        except (OSError, EOFError, TimeoutError, ValueError, DeviceError, Cancelled):
            self.failed = True
            raise

    def info(self) -> None:
        self.exchange(INFO)

    def status(self) -> DeviceStatus:
        body = self.exchange(STATUS)
        if len(body) != 37 or body[0] > 5:
            self.failed = True
            raise ProtocolError("invalid BNV2 status")
        total = int.from_bytes(body[1:5], "little")
        digest = body[5:]
        if body[0] not in (2, 3) and (total or any(digest)):
            self.failed = True
            raise ProtocolError("unexpected BNV2 status metadata")
        return DeviceStatus(body[0], total, digest)

    def upload(self, unsigned: bytes) -> bytes:
        if not 1 <= len(unsigned) <= MAX_UPLOAD:
            raise ValueError("BNV2 upload size")
        digest = hashlib.sha256(unsigned).digest()
        if self.status().state != 0:
            self.failed = True
            raise ProtocolError("BNV2 device is not idle")
        if self.exchange(BEGIN, struct.pack("<I", len(unsigned)) + digest):
            self.failed = True
            raise ProtocolError("BNV2 BEGIN payload")
        for offset in range(0, len(unsigned), 252):
            if self.exchange(CHUNK, struct.pack("<I", offset) + unsigned[offset:offset + 252]):
                self.failed = True
                raise ProtocolError("BNV2 CHUNK payload")
        if self.exchange(COMMIT):
            self.failed = True
            raise ProtocolError("BNV2 COMMIT payload")
        self.failed = True  # Physical disconnect and a new session are mandatory.
        return digest

    def download(self, expected_sha256: bytes) -> bytes:
        status = self.status()
        if (status.state != 3 or not 1 <= status.total <= MAX_RESULT
                or status.original_sha256 != expected_sha256):
            self.failed = True
            raise ProtocolError("BNV2 result metadata mismatch")
        result = bytearray()
        while len(result) < status.total:
            requested = min(1024, status.total - len(result))
            chunk = self.exchange(READ, struct.pack("<IH", len(result), requested))
            if not 1 <= len(chunk) <= requested:
                self.failed = True
                raise ProtocolError("invalid BNV2 result chunk")
            result.extend(chunk)
        return bytes(result)


def _strict_der(signature: bytes) -> ec.Signature:
    if not 9 <= len(signature) <= 73 or signature[-1] != 1:
        raise ValueError("signature must be DER plus SIGHASH_ALL")
    der = signature[:-1]
    if len(der) < 8 or der[0] != 0x30 or der[1] != len(der) - 2 or der[2] != 2:
        raise ValueError("invalid DER sequence")
    rlen = der[3]
    if rlen == 0 or 4 + rlen + 2 > len(der) or der[4 + rlen] != 2:
        raise ValueError("invalid DER R")
    slen = der[5 + rlen]
    if slen == 0 or 6 + rlen + slen != len(der):
        raise ValueError("invalid DER S")
    rbytes, sbytes = der[4:4 + rlen], der[6 + rlen:]
    for integer in (rbytes, sbytes):
        if integer[0] & 0x80 or (len(integer) > 1 and integer[0] == 0 and not integer[1] & 0x80):
            raise ValueError("noncanonical DER integer")
    r, s = int.from_bytes(rbytes, "big"), int.from_bytes(sbytes, "big")
    if not 1 <= r < CURVE_N or not 1 <= s <= CURVE_N // 2:
        raise ValueError("invalid or high-S signature")
    parsed = ec.Signature.parse(der)
    if parsed.serialize() != der:
        raise ValueError("noncanonical DER encoding")
    return parsed


def _compact_size(data: bytes, offset: int) -> tuple[int, int]:
    if offset >= len(data):
        raise ValueError("truncated PSBT global map")
    first = data[offset]
    offset += 1
    sizes = {0xFD: (2, 0xFD), 0xFE: (4, 0x10000), 0xFF: (8, 0x100000000)}
    if first not in sizes:
        return first, offset
    width, minimum = sizes[first]
    if width > len(data) - offset:
        raise ValueError("truncated PSBT compact size")
    result = int.from_bytes(data[offset:offset + width], "little")
    if result < minimum:
        raise ValueError("noncanonical PSBT compact size")
    return result, offset + width


def _global_xpub_records(data: bytes) -> tuple[tuple[bytes, bytes], ...]:
    # Inspect raw records independently of embit's HDKey dictionary semantics.
    # Two serialized global keys must never be accepted as one account xpub.
    if not data.startswith(psbt.PSBT.MAGIC):
        raise ValueError("invalid PSBT magic")
    offset = len(psbt.PSBT.MAGIC)
    records = []
    while True:
        key_length, offset = _compact_size(data, offset)
        if key_length == 0:
            return tuple(records)
        if key_length > len(data) - offset:
            raise ValueError("truncated PSBT global key")
        key = data[offset:offset + key_length]
        offset += key_length
        value_length, offset = _compact_size(data, offset)
        if value_length > len(data) - offset:
            raise ValueError("truncated PSBT global value")
        value = data[offset:offset + value_length]
        offset += value_length
        if key[0] == 1:
            records.append((key, value))
            if len(records) > 1:
                raise ValueError("multiple global account xpubs")


def _parse_exact(data: bytes) -> psbt.PSBT:
    raw_xpub_count = len(_global_xpub_records(data))
    stream = io.BytesIO(data)
    parsed = psbt.PSBT.read_from(stream)
    if stream.read(1):
        raise ValueError("trailing PSBT data")
    if len(parsed.xpubs) != raw_xpub_count:
        raise ValueError("global account xpub map collision")
    return parsed


def _validate_global_xpub(unsigned: psbt.PSBT) -> None:
    """Permit one public mainnet account xpub only if every input derives from it."""
    if len(unsigned.xpubs) > 1:
        raise ValueError("multiple global account xpubs")
    if not unsigned.xpubs:
        return
    account, origin = next(iter(unsigned.xpubs.items()))
    if (account.is_private or account.version != networks.NETWORKS["main"]["xpub"]
            or account.depth != 3 or account.child_number != 0x80000000
            or len(origin.fingerprint) != 4
            or tuple(origin.derivation) != ACCOUNT_PATH or not unsigned.inputs):
        raise ValueError("unsupported global account xpub")
    for inp in unsigned.inputs:
        if len(inp.bip32_derivations) != 1:
            raise ValueError("global xpub requires one own input derivation")
        pub, derivation = next(iter(inp.bip32_derivations.items()))
        path = tuple(derivation.derivation)
        if (derivation.fingerprint != origin.fingerprint
                or len(path) != 5 or path[:3] != ACCOUNT_PATH
                or path[3] not in (0, 1) or path[4] > 999999
                or account.derive(path[3:]).key.sec() != pub.sec()):
            raise ValueError("global xpub does not match input")


def verify_signed_psbt(unsigned: bytes, signed: bytes) -> None:
    """Allow only one valid own BIP84 partial signature per unchanged input."""
    if not 1 <= len(unsigned) <= MAX_UPLOAD or not 1 <= len(signed) <= MAX_RESULT:
        raise ValueError("PSBT size")
    original, returned = _parse_exact(unsigned), _parse_exact(signed)
    if _global_xpub_records(unsigned) != _global_xpub_records(signed):
        raise ValueError("PSBT global xpub record changed")
    if (original.version not in (None, 0) or returned.version != original.version
            or original.unknown or returned.unknown
            or original.tx.serialize() != returned.tx.serialize()
            or len(original.inputs) == 0 or len(original.inputs) != len(returned.inputs)):
        raise ValueError("PSBT global map or transaction changed")
    _validate_global_xpub(original)
    clean = copy.deepcopy(returned)
    for index, (before, after) in enumerate(zip(original.inputs, returned.inputs, strict=True)):
        if (before.partial_sigs or before.final_scriptsig or before.final_scriptwitness
                or len(after.partial_sigs) != 1 or before.sighash_type != 1
                or before.non_witness_utxo is None or before.witness_utxo is None):
            raise ValueError("unsupported or unsigned PSBT input")
        pub, signature = next(iter(after.partial_sigs.items()))
        if pub not in before.bip32_derivations:
            raise ValueError("signature key is not an expected own key")
        path = before.bip32_derivations[pub].derivation
        if (len(path) != 5 or tuple(path[:3]) != ACCOUNT_PATH
                or path[3] not in (0, 1) or path[4] > 999999):
            raise ValueError("unexpected BIP84 key origin")
        prev_index = original.tx.vin[index].vout
        if (prev_index >= len(before.non_witness_utxo.vout)
                or before.non_witness_utxo.txid() != original.tx.vin[index].txid
                or before.non_witness_utxo.vout[prev_index].serialize()
                != before.witness_utxo.serialize()
                or before.witness_utxo.script_pubkey != script.p2wpkh(pub)):
            raise ValueError("input UTXO or script mismatch")
        digest = original.tx.sighash_segwit(index, script.p2pkh(pub),
                                            before.witness_utxo.value, 1)
        if not pub.verify(_strict_der(signature), digest):
            raise ValueError("invalid input signature")
        clean.inputs[index].partial_sigs.clear()
    if clean.serialize() != original.serialize():
        raise ValueError("PSBT fields changed beyond expected partial signatures")


def discover(comports) -> str | None:
    matches = [p for p in comports()
               if p.vid == VID and p.pid == PID and p.serial_number == SERIAL]
    if len(matches) > 1:
        raise RuntimeError("multiple matching BNV2 devices")
    return matches[0].device if matches else None


def _wait_port(comports, deadline: float, clock, sleep, *, absent: bool,
               should_stop=None) -> str | None:
    while clock() < deadline:
        _check_stop(should_stop)
        device = discover(comports)
        if (device is None) == absent:
            return device
        sleep(min(0.5, max(0.0, deadline - clock())))
    _check_stop(should_stop)
    raise TimeoutError("BNV2 device transition deadline")


def _open_matching_port(comports, serial_factory, deadline: float, clock, sleep,
                        should_stop=None):
    """Retry only a pre-protocol COM constructor failure on the same exact device ID."""
    for attempt in range(MAX_OPEN_ATTEMPTS):
        device = _wait_port(comports, deadline, clock, sleep, absent=False,
                            should_stop=should_stop)
        _check_stop(should_stop)
        if clock() >= deadline:
            raise TimeoutError("BNV2 port open deadline")
        try:
            port = serial_factory(device, 115200, timeout=0.2, write_timeout=0.2)
        except OSError:
            _check_stop(should_stop)
            if attempt + 1 == MAX_OPEN_ATTEMPTS:
                raise TimeoutError("BNV2 port open retry limit") from None
            remaining = deadline - clock()
            if remaining <= 0:
                raise TimeoutError("BNV2 port open deadline") from None
            sleep(min(OPEN_RETRY_SECONDS, remaining))
            continue
        try:
            _check_stop(should_stop)
        except Cancelled:
            port.close()
            raise
        if clock() >= deadline:
            port.close()
            raise TimeoutError("BNV2 port open deadline")
        return port
    raise AssertionError("unreachable BNV2 port open state")


def _atomic_new(path: Path, data: bytes, should_stop=None) -> None:
    _check_stop(should_stop)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile("wb", prefix=".bnv2-", suffix=".tmp",
                                         dir=path.parent, delete=False) as handle:
            temporary = Path(handle.name)
            handle.write(data)
            handle.flush()
            os.fsync(handle.fileno())
        _check_stop(should_stop)
        os.link(temporary, path)  # Atomic create-new; never replace an existing result.
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def run(unsigned_path: Path, out_dir: Path, *, comports=None, serial_factory=None,
        clock=time.monotonic, sleep=time.sleep, should_stop=None) -> Path:
    _check_stop(should_stop)
    if comports is None or serial_factory is None:
        import serial
        from serial.tools import list_ports
        comports = comports or list_ports.comports
        serial_factory = serial_factory or serial.Serial
    with unsigned_path.open("rb") as handle:
        unsigned = handle.read(MAX_UPLOAD + 1)
    if not 1 <= len(unsigned) <= MAX_UPLOAD:
        raise ValueError("unsigned PSBT size")
    original = _parse_exact(unsigned)
    if original.version not in (None, 0) or any(i.partial_sigs for i in original.inputs):
        raise ValueError("unsigned PSBT must be v0 without signatures")
    _validate_global_xpub(original)
    _check_stop(should_stop)
    first_deadline = clock() + 60
    with _open_matching_port(comports, serial_factory, first_deadline, clock, sleep,
                             should_stop) as port:
        _check_stop(should_stop)
        client = Client(port, clock() + 60, clock, should_stop)
        client.info()
        digest = client.upload(unsigned)
    deadline = clock() + 360
    _wait_port(comports, deadline, clock, sleep, absent=True, should_stop=should_stop)
    with _open_matching_port(comports, serial_factory, deadline, clock, sleep,
                             should_stop) as port:
        _check_stop(should_stop)
        client = Client(port, clock() + 60, clock, should_stop)
        client.info()
        signed = client.download(digest)
    verify_signed_psbt(unsigned, signed)
    _check_stop(should_stop)
    destination = out_dir / OUTPUT_NAME
    _atomic_new(destination, signed, should_stop)
    return destination
