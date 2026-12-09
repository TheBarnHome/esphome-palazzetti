"""Static safety regressions for the local dashboard control surface."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
SOURCE = (ROOT / "components" / "palazzetti_web" / "palazzetti_web.cpp").read_text()
CONFIG = (ROOT / "components" / "palazzetti_web" / "__init__.py").read_text()


def test_dashboard_uses_web_server_guard_middleware() -> None:
    """Routes keep the shared origin guard; auth applies when configured."""
    assert "base_->add_handler(this)" in SOURCE
    assert "base_->add_handler_without_auth(" not in SOURCE


def test_dashboard_authentication_is_optional_but_origin_guard_remains() -> None:
    assert "FINAL_VALIDATE_SCHEMA" not in CONFIG
    assert "web_server.auth" not in CONFIG
    assert "base_->add_handler(this)" in SOURCE


def test_custom_dashboard_owns_root_and_keeps_legacy_alias() -> None:
    assert 'static constexpr char ROOT_PATH[] = "/";' in SOURCE
    assert 'static constexpr char DASHBOARD_PATH[] = "/palazzetti";' in SOURCE
    assert "this->is_path_(request, ROOT_PATH)" in SOURCE
    assert "this->is_path_(request, DASHBOARD_PATH)" in SOURCE
    assert "setup_priority::WIFI - 0.5f" in (ROOT / "components" / "palazzetti_web" / "palazzetti_web.h").read_text()


def test_hydro_dashboard_hides_unavailable_room_fan() -> None:
    assert "cv.Optional(CONF_SHOW_ROOM_FAN, default=False)" in CONFIG
    assert "command == 3 && !this->show_room_fan_" in SOURCE
    assert "q('roomFanControl').hidden=!d.roomFanEnabled" in SOURCE
    assert "Informations du poêle" not in SOURCE
    assert "<section class='facts'>" not in SOURCE
    assert "id='temps'" not in SOURCE
    assert "<footer class='foot'>" not in SOURCE
    assert "id='identity'" not in SOURCE
    assert "q('temps')" not in SOURCE
    assert "q('rawStatus')" not in SOURCE


def test_dashboard_language_toggle_persists_across_browser_connections() -> None:
    assert 'cv.one_of("fr", "en", lower=True)' in CONFIG
    assert "localStorage.getItem('palazzetti_dashboard_language')" in SOURCE
    assert "localStorage.setItem('palazzetti_dashboard_language',language)" in SOURCE
    assert ".lang-toggle[data-lang='fr'] .flag" in SOURCE
    assert ".lang-toggle[data-lang='en'] .flag" in SOURCE
    assert "id='languageCode'" in SOURCE
    assert "data.defaultLanguage === 'en'" in SOURCE
    assert "Stopped" in SOURCE and "Out of pellets" in SOURCE


def test_dashboard_emits_status_as_valid_json_string() -> None:
    assert 'stream->print(ESPHOME_F("\\\""));' in SOURCE
    assert 'stream->print(ESPHOME_F("null"));' in SOURCE


def test_dashboard_writes_only_through_bounded_control_allowlist() -> None:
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
