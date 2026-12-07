"""Small deterministic Fumis frame generator for transport tests.

This is a test fixture, not a controller protocol implementation.
"""

from __future__ import annotations

FRAME_SIZE = 11


def make_frame(frame_type: int, data: bytes = b"") -> bytes:
    """Create one checksum-valid fixed-size frame."""
    if not 0 <= frame_type <= 0xFF:
        raise ValueError("frame_type must fit in one byte")
    if len(data) > 8:
        raise ValueError("data must contain at most eight bytes")
    frame = bytearray(FRAME_SIZE)
    frame[0] = frame_type
    frame[1 : 1 + len(data)] = data
    frame[-1] = sum(frame[:-1]) & 0xFF
    return bytes(frame)


def is_valid(frame: bytes) -> bool:
    """Validate an exact frame without accepting partial/trailing bytes."""
    return len(frame) == FRAME_SIZE and (sum(frame[:-1]) & 0xFF) == frame[-1]


def status_response(status: int) -> bytes:
    """Build the known little-endian response shape for a status word."""
    if not 0 <= status <= 0xFFFF:
        raise ValueError("status must fit in one word")
    return make_frame(0x02, status.to_bytes(2, "little"))
