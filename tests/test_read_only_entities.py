"""Regression checks for entities that must not introduce a write path."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_identity_refresh_button_only_schedules_a_read() -> None:
    header = (ROOT / "components" / "palazzetti" / "button" / "button.h").read_text()
    component = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    assert "request_identity_refresh" in header
    assert "TRANSACTION_READ_STATUS" in component
    assert "write_array" not in component.split("void PalazzettiComponent::request_identity_refresh()", 1)[1].split(
        "void PalazzettiComponent::setup()", 1
    )[0]
