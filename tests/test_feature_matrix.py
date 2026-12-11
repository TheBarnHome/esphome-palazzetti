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


def test_readme_keeps_hardware_evidence_aggregated_and_registers_unvalidated() -> None:
    readme = (ROOT / "README.md").read_text()
    assert "Hardware validation | Limited, authorized checks on one Hydro 16 only" in readme
    assert "Raw-register diagnostics have unknown semantics and are not validated." in readme
    assert "MOD=18" not in readme
    assert "0x203C" not in readme


def test_auxiliary_registers_are_read_only_diagnostics() -> None:
    header = (ROOT / "components" / "palazzetti" / "palazzetti.h").read_text()
    source = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    readme = (ROOT / "README.md").read_text()
    for address in ("0x2066", "0x206E", "0x2076", "0x2082", "0x203C"):
        assert address in header
        assert address not in readme
    assert "TRANSACTION_READ_AUX_" in source
    assert "Raw-register diagnostics have unknown semantics and are not validated." in readme


def test_climate_power_presets_delegate_to_guarded_power_control() -> None:
    climate = (ROOT / "components" / "palazzetti" / "climate" / "climate.cpp").read_text()
    climate_header = (ROOT / "components" / "palazzetti" / "climate" / "climate.h").read_text()
    hub = (ROOT / "components" / "palazzetti" / "palazzetti.cpp").read_text()
    for power in range(1, 6):
        assert f'"Power {power}"' in climate_header
        assert f'"Power {power}"' in climate
    assert "request_power(static_cast<uint8_t>(preset.c_str()[6] - '0'), expiry)" in climate
    assert "this->climate_->update_power(this->power_)" in hub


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
    schema = (ROOT / "components" / "palazzetti" / "sensor" / "__init__.py").read_text()
    assert "PELLET_QUANTITY_USED_ADDRESS = 0x2002" in header
    assert "pellet_quantity_used_raw_sensor_->publish_state(frame.word_at(1))" in source
    assert '"pellet_quantity_used_raw"' in schema
    assert 'unit_of_measurement="kg"' in schema
    assert 'state_class="total_increasing"' in schema
