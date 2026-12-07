"""State-machine safety regression tests for the read-only transport contract."""

from fumis_simulator import make_frame, status_response
from transport_model import (
    RESPONSE_TIMEOUT_MS,
    RETRY_BACKOFF_MS,
    STATUS_ADDRESS,
    ReadTransportModel,
    read_request,
)


def test_loopback_echo_is_not_published_as_status() -> None:
    model = ReadTransportModel()
    model.schedule_status()
    model.feed(make_frame(0x00), now=10)
    assert model.outgoing == [read_request(STATUS_ADDRESS)]

    model.feed(model.outgoing[0], now=11)
    assert model.loopback_seen
    assert model.last_status is None
    assert model.state == "waiting"

    model.feed(status_response(0x1234), now=12)
    assert model.last_status == 0x1234
    assert model.state == "idle"


def test_incomplete_or_corrupt_response_cannot_complete_transaction() -> None:
    model = ReadTransportModel()
    model.schedule_status()
    model.feed(make_frame(0x00), now=0)
    response = status_response(0x1234)
    model.feed(response[:8], now=1)
    assert model.last_status is None
    assert model.state == "waiting"

    corrupt = bytearray(response)
    corrupt[1] ^= 0x01
    model.feed(bytes(corrupt), now=2)
    assert model.last_status is None
    assert model.state == "waiting"


def test_collision_frame_is_ignored_while_waiting() -> None:
    model = ReadTransportModel()
    model.schedule_status()
    model.feed(make_frame(0x00), now=0)
    model.feed(make_frame(0x00), now=1)
    assert len(model.outgoing) == 1
    assert model.state == "waiting"


def test_timeout_enters_bounded_backoff_without_replay() -> None:
    model = ReadTransportModel()
    model.schedule_status()
    model.feed(make_frame(0x00), now=100)
    model.advance(100 + RESPONSE_TIMEOUT_MS)
    assert model.errors == 1
    assert model.state == "backoff"
    assert len(model.outgoing) == 1

    model.advance(100 + RESPONSE_TIMEOUT_MS + RETRY_BACKOFF_MS)
    model.feed(make_frame(0x00), now=999)
    assert model.state == "idle"
    assert len(model.outgoing) == 1  # No automatic/replayed transaction.


def test_new_explicit_update_can_start_after_backoff() -> None:
    model = ReadTransportModel()
    model.schedule_status()
    model.feed(make_frame(0x00), now=0)
    model.advance(RESPONSE_TIMEOUT_MS)
    model.advance(RESPONSE_TIMEOUT_MS + RETRY_BACKOFF_MS)
    model.schedule_status()
    model.feed(make_frame(0x00), now=1000)
    assert len(model.outgoing) == 2
