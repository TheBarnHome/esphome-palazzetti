"""Deterministic model of the read-only transport safety contract.

This is deliberately a test oracle, not firmware. It lets failure and collision
policy be checked without claiming electrical or controller validation.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from fumis_simulator import FRAME_SIZE, is_valid, make_frame

POLL = 0x00
RESPONSE = 0x02
STATUS_ADDRESS = 0x201C
RESPONSE_TIMEOUT_MS = 80
RETRY_BACKOFF_MS = 500


def read_request(address: int) -> bytes:
    return make_frame(RESPONSE, address.to_bytes(2, "little"))


@dataclass
class ReadTransportModel:
    """Minimal mirror of the transport's bounded read transaction policy."""

    state: str = "idle"
    active: bool = False
    deadline: int = 0
    errors: int = 0
    loopback_seen: bool = False
    last_status: int | None = None
    outgoing: list[bytes] = field(default_factory=list)
    _buffer: bytearray = field(default_factory=bytearray)
    _request: bytes | None = None

    def schedule_status(self) -> None:
        if self.state == "idle" and not self.active:
            self.active = True

    def advance(self, now: int) -> None:
        if self.state == "waiting" and now >= self.deadline:
            self._fail(now)
        elif self.state == "backoff" and now >= self.deadline:
            self.state = "idle"

    def feed(self, data: bytes, now: int) -> None:
        for byte in data:
            self._buffer.append(byte)
            while len(self._buffer) >= FRAME_SIZE:
                candidate = bytes(self._buffer[:FRAME_SIZE])
                if is_valid(candidate):
                    del self._buffer[:FRAME_SIZE]
                    self._handle_frame(candidate, now)
                else:
                    del self._buffer[0]

    def _handle_frame(self, frame: bytes, now: int) -> None:
        if frame[0] == POLL and self.state == "idle" and self.active:
            self._request = read_request(STATUS_ADDRESS)
            self.outgoing.append(self._request)
            self.state = "waiting"
            self.deadline = now + RESPONSE_TIMEOUT_MS
            return
        if frame[0] != RESPONSE or self.state != "waiting":
            return
        if frame == self._request:
            self.loopback_seen = True
            return
        self.last_status = int.from_bytes(frame[1:3], "little")
        self.state = "idle"
        self.active = False
        self._request = None

    def _fail(self, now: int) -> None:
        self.errors += 1
        self.state = "backoff"
        self.active = False
        self._request = None
        self.deadline = now + RETRY_BACKOFF_MS
