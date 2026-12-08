"""Ensure the published hardware plan is not mistaken for test evidence."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_hardware_protocol_records_uncertain_write_without_claiming_validation() -> None:
    protocol = (ROOT / "docs" / "hardware-validation.md").read_text()
    assert "Observed read-only validation" in protocol
    assert "control_enabled: false" in protocol
    assert "delivery uncertain" in protocol
    assert "does not validate power control" in protocol
    assert "separately approved test plan" in protocol
