"""Ensure the published hardware plan is not mistaken for test evidence."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_hardware_protocol_keeps_observed_work_narrow_and_writes_forbidden() -> None:
    protocol = (ROOT / "docs" / "hardware-validation.md").read_text()
    assert "Observed read-only validation" in protocol
    assert "control_enabled: false" in protocol
    assert "not authorized" in protocol
    assert "not hardware validation" in protocol
