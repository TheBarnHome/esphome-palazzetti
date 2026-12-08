"""End-to-end negative tests for the hub's UART safety contract."""

from __future__ import annotations

from pathlib import Path
import subprocess
import sys

import pytest


ROOT = Path(__file__).parents[1]


@pytest.mark.parametrize(
    ("uart_lines", "expected"),
    [
        ("tx_pin: GPIO17\nrx_pin: GPIO16\nbaud_rate: 9600", "baud_rate"),
        ("rx_pin: GPIO16\nbaud_rate: 38400", "tx_pin"),
        ("tx_pin: GPIO17\nbaud_rate: 38400", "rx_pin"),
    ],
)
def test_palazzetti_rejects_unsafe_uart_configuration(
    tmp_path: Path, uart_lines: str, expected: str
) -> None:
    config = f"""\
esphome:
  name: uart-contract-test
esp32:
  board: esp32dev
uart:
  id: stove_uart
  {uart_lines.replace(chr(10), chr(10) + '  ')}
external_components:
  - source:
      type: local
      path: {ROOT / 'components'}
    components: [palazzetti]
palazzetti:
  uart_id: stove_uart
"""
    path = tmp_path / "invalid.yaml"
    path.write_text(config)
    result = subprocess.run(
        [sys.executable, "-m", "esphome", "config", str(path)],
        text=True,
        capture_output=True,
        check=False,
    )
    assert result.returncode != 0
    assert expected in (result.stdout + result.stderr)
