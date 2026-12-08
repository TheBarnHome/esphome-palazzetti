"""Keep the published future-control contract stricter than upstream retries."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_control_design_prohibits_replay_and_optimistic_state() -> None:
    design = (ROOT / "docs" / "control-design.md").read_text()
    assert "never replay an uncertain delivery" in design
    assert "never optimistic state" in design
    assert "last_command_result" in design
    assert "never optimistic state" in design


def test_power_capability_is_limited_to_observed_identity() -> None:
    design = (ROOT / "docs" / "control-design.md").read_text()
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    assert "model-specific identity gate" in design
    assert "has_power_control_capability_" in source
    assert "POWER_CAPABLE_MODEL" in source


def test_pellet_counter_is_not_claimed_as_a_semantic_total() -> None:
    design = (ROOT / "docs" / "control-design.md").read_text()
    assert "not a kilogram value" in design
    assert "total_increasing" in design
