"""Regression checks for the public CI build-evidence contract."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
COMPILE_WORKFLOW = (ROOT / ".github" / "workflows" / "compile.yml").read_text()


def test_compile_ci_covers_all_supported_examples() -> None:
    for example in (
        "examples/minimal.yaml",
        "examples/esp32-idf-minimal.yaml",
        "examples/wpalacontrol-esp8266.yaml",
        "examples/standalone-dashboard.yaml",
    ):
        assert example in COMPILE_WORKFLOW


def test_compile_ci_retains_logs_and_firmware_on_failure() -> None:
    assert "set -o pipefail" in COMPILE_WORKFLOW
    assert "if: always()" in COMPILE_WORKFLOW
    assert "actions/upload-artifact@v4" in COMPILE_WORKFLOW
    assert "compile-${{ matrix.name }}.log" in COMPILE_WORKFLOW
    assert "examples/.esphome/build/**/firmware.*" in COMPILE_WORKFLOW
