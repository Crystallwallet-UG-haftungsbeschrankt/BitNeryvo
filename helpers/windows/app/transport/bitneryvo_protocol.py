# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Bounded host reference client for the public BitNeryvo BNV1 USB protocol.

Only the device can authorize an account export. No signing, secret input,
network access, retries, or automatic rearming are implemented here.
"""
from __future__ import annotations

from dataclasses import dataclass
import struct
import time

from .receive_sparrow_export import parse_packet

MAGIC = b"BNV1"
VERSION = 1
HEADER = struct.Struct("<4sBBBBIIHH")
MAX_PAYLOAD = 1024
MAX_REQUEST_ID = 0xFFFFFFFE
VID, PID = 0xCAFE, 0x4010
SERIAL = "BNV-PROTO-01"
INFO, STATUS, ACCOUNT, CANCEL = 1, 2, 3, 4
OPCODES = {INFO, STATUS, ACCOUNT, CANCEL}
OK, NOT_AUTHORIZED, BAD_REQUEST, BAD_SESSION, REPLAY, UNSUPPORTED = range(6)
STATUS_NAMES = ("OK", "NOT_AUTHORIZED", "BAD_REQUEST", "BAD_SESSION", "REPLAY", "UNSUPPORTED")
ARM_STATES = ("UNARMED", "ARMED", "CONSUMED", "EXPIRED")
INFO_PAYLOAD = (b"device=BitNeryvo\nprotocol=1\nnetwork=mainnet\n"
                b"signing=false\nmax_payload=1024\ncommands=1,2,3,4\n")


class ProtocolError(ValueError):
    """Malformed, mismatched, or unsupported wire frame."""


class DeviceError(RuntimeError):
    def __init__(self, code: int):
        self.code = code
        super().__init__(STATUS_NAMES[code])


@dataclass(frozen=True)
class Frame:
    opcode: int
    status: int
    request_id: int
    session_id: int
    payload: bytes


def request_bytes(opcode: int, request_id: int, session_id: int) -> bytes:
    if opcode not in OPCODES or not 1 <= request_id <= MAX_REQUEST_ID or not 0 <= session_id <= 0xFFFFFFFF:
        raise ValueError("invalid request header")
    if (opcode == INFO) != (session_id == 0):
        raise ValueError("INFO needs session zero; actions need an INFO session")
    return HEADER.pack(MAGIC, VERSION, opcode, 0, 0, request_id, session_id, 0, 0)


def decode_response(header: bytes, payload: bytes, *, opcode: int,
                    request_id: int, session_id: int) -> Frame:
    if len(header) != HEADER.size:
        raise ProtocolError("response header length")
    magic, version, got_opcode, flags, status, got_id, got_session, size, reserved = HEADER.unpack(header)
    if magic != MAGIC or version != VERSION or flags != 1 or reserved != 0:
        raise ProtocolError("response header signature")
    if got_opcode != opcode or got_id != request_id:
        raise ProtocolError("response does not match request")
    if status >= len(STATUS_NAMES) or size > MAX_PAYLOAD or size != len(payload):
        raise ProtocolError("response status or length")
    if opcode == INFO:
        if session_id != 0 or got_session in (0, 0xFFFFFFFF):
            raise ProtocolError("invalid INFO session")
    elif got_session != session_id:
        raise ProtocolError("response session mismatch")
    if status != OK and payload:
        raise ProtocolError("error response must have no payload")
    return Frame(got_opcode, status, got_id, got_session, payload)


def _read_exact(port, size: int, deadline: float, monotonic) -> bytes:
    data = bytearray()
    while len(data) < size:
        remaining = deadline - monotonic()
        if remaining <= 0:
            raise TimeoutError("BNV1 response incomplete")
        port.timeout = min(0.2, remaining)
        chunk = port.read(size - len(data))
        if monotonic() >= deadline:
            raise TimeoutError("BNV1 response arrived after deadline")
        if not chunk:
            if getattr(port, "is_open", True) is False:
                raise EOFError("BNV1 device disconnected")
            continue
        if len(chunk) > size - len(data):
            raise ProtocolError("transport returned too many bytes")
        data.extend(chunk)
    return bytes(data)


def _write_all(port, data: bytes, deadline: float, monotonic) -> None:
    sent = 0
    while sent < len(data):
        remaining = deadline - monotonic()
        if remaining <= 0:
            raise TimeoutError("BNV1 request incomplete")
        port.write_timeout = min(0.2, remaining)
        count = port.write(data[sent:])
        if monotonic() >= deadline:
            raise TimeoutError("BNV1 request finished after deadline")
        if not isinstance(count, int) or not 1 <= count <= len(data) - sent:
            raise EOFError("BNV1 device disconnected during request")
        sent += count


class Client:
    """One connection: INFO once; optional sequential actions for a waiting host."""

    def __init__(self, port, deadline: float, monotonic=time.monotonic,
                 allow_multiple_actions: bool = False):
        self.port = port
        self.deadline = deadline
        self.monotonic = monotonic
        self.session_id = 0
        self.next_request_id = 1
        self.action_sent = False
        self.allow_multiple_actions = allow_multiple_actions
        self.failed = False

    def _exchange(self, opcode: int, session_id: int) -> Frame:
        if self.failed or self.next_request_id > MAX_REQUEST_ID:
            raise RuntimeError("connection cannot be reused")
        request_id = self.next_request_id
        self.next_request_id += 1  # Never resend a used ID, even on transport failure.
        deadline = min(self.deadline, self.monotonic() + 2.0)
        try:
            _write_all(self.port, request_bytes(opcode, request_id, session_id),
                       deadline, self.monotonic)
            header = _read_exact(self.port, HEADER.size, deadline, self.monotonic)
            size = HEADER.unpack(header)[-2]
            if size > MAX_PAYLOAD:
                raise ProtocolError("response payload oversized")
            payload = _read_exact(self.port, size, deadline, self.monotonic)
            frame = decode_response(header, payload, opcode=opcode,
                                    request_id=request_id, session_id=session_id)
            if self.monotonic() >= deadline:
                raise TimeoutError("BNV1 exchange expired")
            if frame.status != OK:
                raise DeviceError(frame.status)
            return frame
        except (OSError, EOFError, TimeoutError, ValueError, DeviceError):
            self.failed = True
            raise

    def info(self) -> bytes:
        if self.next_request_id != 1:
            raise RuntimeError("INFO already requested")
        frame = self._exchange(INFO, 0)
        if frame.payload != INFO_PAYLOAD:
            self.failed = True
            raise ProtocolError("unexpected device INFO")
        self.session_id = frame.session_id
        return frame.payload

    def action(self, opcode: int) -> bytes:
        if opcode not in (STATUS, ACCOUNT, CANCEL) or self.session_id == 0:
            raise ValueError("INFO required before one action")
        if self.action_sent and not self.allow_multiple_actions:
            raise RuntimeError("one action per connection")
        self.action_sent = True
        frame = self._exchange(opcode, self.session_id)
        try:
            if opcode == STATUS:
                if len(frame.payload) != 1 or frame.payload[0] >= len(ARM_STATES):
                    raise ProtocolError("invalid device arm state")
            elif opcode == ACCOUNT:
                parse_packet(frame.payload)  # No files or logs before public-data validation.
            elif frame.payload:
                raise ProtocolError("CANCEL response must be empty")
            if self.monotonic() >= self.deadline:
                raise TimeoutError("BNV1 session expired")
        except (ValueError, TimeoutError):
            self.failed = True
            raise
        return frame.payload
