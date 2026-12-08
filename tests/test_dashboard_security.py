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


def test_dashboard_has_no_write_route() -> None:
    """The pre-alpha dashboard is deliberately GET-only and command-free."""
    assert "request->method() == HTTP_GET" in SOURCE
    assert "HTTP_POST" not in SOURCE
    assert "write_array" not in SOURCE
