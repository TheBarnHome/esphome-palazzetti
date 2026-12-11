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


def test_start_stop_predicates_reject_alarm_status_as_confirmation() -> None:
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    assert "this->last_status_ != 0 && this->last_status_ != 1" in source
    assert "status >= 2 && status <= 9" in source
    assert "status == 0 || status == 1 || (status >= 10 && status <= 12)" in source
    assert "0xF1 is the" in source


def test_climate_reuses_only_gated_native_commands() -> None:
    source = (ROOT / "components" / "palazzetti" / "climate" / "climate.cpp").read_text()
    assert "request_setpoint" in source
    assert "request_start" in source
    assert "request_stop" in source
    assert "write" not in source.lower()


def test_pellet_counter_is_a_verified_read_only_kg_total() -> None:
    design = (ROOT / "docs" / "control-design.md").read_text()
    source = (ROOT / "components" / "palazzetti" / "sensor" / "__init__.py").read_text()
    assert "directly kilograms" in design
    assert 'unit_of_measurement="kg"' in source
    assert 'state_class="total_increasing"' in source
