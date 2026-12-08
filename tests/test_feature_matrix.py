"""Regression checks for the audited public API inventory."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
MATRIX = (ROOT / "docs" / "feature-matrix.md").read_text()


def test_all_public_mutating_methods_are_accounted_for() -> None:
    """Sensitive upstream methods must stay visible in the safety review."""
    for method in (
        "switchOn",
        "switchOff",
        "setParameter",
        "setHiddenParameter",
        "writeData",
        "setChronoPrg",
        "setDateTime",
    ):
        assert method in MATRIX


def test_feature_matrix_never_claims_hardware_validation() -> None:
    assert "Hardware tested | Not tested" in (ROOT / "README.md").read_text()
    assert "not protocol/electrical/hardware validation" in (ROOT / "PROGRESS.md").read_text()


def test_identity_discovery_remains_one_shot_per_boot() -> None:
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    assert "identity_text_sensor_ != nullptr && !this->has_identity_" in source
    assert "this->has_identity_ = true;" in source


def test_differential_pressure_preserves_signed_actual_word() -> None:
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    assert "dpress_target_sensor_->publish_state(frame.word_at(1))" in source
    assert "dpress_actual_sensor_->publish_state(static_cast<int16_t>(frame.word_at(1)))" in source


def test_power_write_accepts_esp8266_assumed_uart_flush() -> None:
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    assert "UART_FLUSH_RESULT_ASSUMED_SUCCESS" in source
    assert "power write flush failure" in source


def test_pellet_counter_is_unsigned_word_with_verified_kg_metadata() -> None:
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    header = (ROOT / "components" / "palazzetti" / "palazzetti.h").read_text()
    schema = (ROOT / "components" / "palazzetti" / "sensor.py").read_text()
    assert "PELLET_QUANTITY_USED_ADDRESS = 0x2002" in header
    assert "pellet_quantity_used_raw_sensor_->publish_state(frame.word_at(1))" in source
    assert '"pellet_quantity_used_raw"' in schema
    assert 'unit_of_measurement="kg"' in schema
    assert 'state_class="total_increasing"' in schema
