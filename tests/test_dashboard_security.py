"""Static security regressions for the read-only dashboard foundation."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
SOURCE = (ROOT / "components" / "palazzetti_web" / "palazzetti_web.cpp").read_text()


def test_dashboard_uses_web_server_guard_middleware() -> None:
    """Routes must remain behind ESPHome auth/origin middleware."""
    assert "base_->add_handler(this)" in SOURCE
    assert "base_->add_handler_without_auth(" not in SOURCE


def test_dashboard_emits_status_as_valid_json_string() -> None:
    assert 'stream->print(ESPHOME_F("\\\""));' in SOURCE
    assert 'stream->print(ESPHOME_F("null"));' in SOURCE


def test_dashboard_writes_only_through_authenticated_control_allowlist() -> None:
    """Dashboard commands are POST-only, bounded, and routed through safe component requests."""
    assert "base_->add_handler(this)" in SOURCE
    assert "base_->add_handler_without_auth(" not in SOURCE
    assert "request->method() == HTTP_POST && this->is_path_(request, CONTROL_PATH)" in SOURCE
    for action in ('"power"', '"setpoint"', '"room_fan"', '"start"', '"stop"'):
        assert f"action == {action}" in SOURCE
    assert "this->stove_->request_power(value, expires_at)" in SOURCE
    assert "this->stove_->request_setpoint(value, expires_at)" in SOURCE
    assert "this->stove_->request_room_fan(value, expires_at)" in SOURCE
    assert "request->send(429" in SOURCE
    assert "write_array" not in SOURCE
