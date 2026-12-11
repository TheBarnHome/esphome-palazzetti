"""Exercise ESPHome's external-platform loader, including optional control entities."""

from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]


def test_control_platforms_are_packaged_for_compilation(tmp_path):
    config = (ROOT / 'examples/minimal.yaml').read_text().replace(
        'path: ../components', f'path: {ROOT / "components"}'
    ).replace('    refresh_identity:', '    start: {name: Start}\n    stop: {name: Stop}\n    sync_clock: {name: Sync clock}\n    refresh_identity:')
    config += '''
number:
  - platform: palazzetti
    power_control: {name: Power control}
    setpoint_control: {name: Setpoint control}
    room_fan_control: {name: Room fan control}
climate:
  - platform: palazzetti
    name: Stove climate
'''
    yaml = tmp_path / 'all-platforms.yaml'
    yaml.write_text(config)
    subprocess.run([sys.executable, '-m', 'esphome', 'compile', '--only-generate', str(yaml)], check=True)
    src = tmp_path / '.esphome/build/palazzetti-minimal/src/esphome/components/palazzetti'
    for platform, implementation in [('number', 'power_control.cpp'), ('button', 'start_stop_button.cpp'), ('climate', 'climate.cpp')]:
        assert (src / platform / implementation).is_file(), f'{platform} sources not packaged'
