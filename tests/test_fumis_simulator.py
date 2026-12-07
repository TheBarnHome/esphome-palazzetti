"""Test the simulator fixtures used by future transport tests."""

from fumis_simulator import FRAME_SIZE, is_valid, make_frame, status_response


def test_valid_frame_has_checksum_and_fixed_size() -> None:
    frame = make_frame(0x00)
    assert len(frame) == FRAME_SIZE
    assert is_valid(frame)


def test_corrupted_and_partial_frames_are_rejected() -> None:
    frame = bytearray(status_response(0x1234))
    frame[2] ^= 0x01
    assert not is_valid(bytes(frame))
    assert not is_valid(bytes(frame[:-1]))


def test_status_fixture_is_little_endian() -> None:
    frame = status_response(0x1234)
    assert frame[0] == 0x02
    assert frame[1:3] == b"\x34\x12"
    assert is_valid(frame)
