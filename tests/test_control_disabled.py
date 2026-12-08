"""Control is disabled by default until the user explicitly opts in."""

from __future__ import annotations

from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).parents[1]


def test_control_enabled_true_is_accepted_for_gated_power_transport(tmp_path: Path) -> None:
    config = f"""\
esphome:
  name: controls-disabled-test
esp32:
  board: esp32dev
uart:
  id: stove_uart
  tx_pin: GPIO17
  rx_pin: GPIO16
  baud_rate: 38400
external_components:
  - source:
      type: local
      path: {ROOT / 'components'}
    components: [palazzetti]
palazzetti:
  uart_id: stove_uart
  control_enabled: true
"""
    path = tmp_path / "controls-disabled.yaml"
    path.write_text(config)
    result = subprocess.run(
        [sys.executable, "-m", "esphome", "config", str(path)],
        text=True,
        capture_output=True,
        check=False,
    )
    assert result.returncode == 0, result.stdout + result.stderr
