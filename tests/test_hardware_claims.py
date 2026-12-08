"""Ensure the published hardware plan is not mistaken for test evidence."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_hardware_protocol_is_explicitly_unexecuted() -> None:
    protocol = (ROOT / "docs" / "hardware-validation.md").read_text()
    assert "No step in this document has been performed" in protocol
    assert "not authorized" in protocol
    assert "not hardware validation" in protocol
