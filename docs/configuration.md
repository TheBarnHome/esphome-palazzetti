# Configuration

## Minimum diagnostic configuration

```yaml
uart:
  id: stove_uart
  tx_pin: GPIO15
  rx_pin: GPIO13
  baud_rate: 38400
  data_bits: 8
  parity: NONE
  stop_bits: 1

palazzetti:
  id: stove
  uart_id: stove_uart
  update_interval: 15s
  control_enabled: false
```

`palazzetti` requires one dedicated UART with RX and TX at **38400 8N1**. The component refuses a mismatched configuration at ESPHome final validation.

`update_interval` defaults to `15s`. The component polls status and only the telemetry needed by configured entities. `control_enabled` defaults to `false`; when enabled, supported native requests pass through the centralized capability/freshness checks and command arbiter. Enable it only for a model whose control paths have been validated.

## Current diagnostic entities

```yaml
binary_sensor:
  - platform: palazzetti
    palazzetti_id: stove
    connected:
      name: Stove communication

text_sensor:
  - platform: palazzetti
    palazzetti_id: stove
    status:
      name: Stove raw status

sensor:
  - platform: palazzetti
    palazzetti_id: stove
    communication_errors:
      name: Stove communication errors
```

`connected` changes only after a checksum-valid controller response. `status` is the raw `0xNNNN` controller status word; `status_detail` provides the decoded labels implemented from the audited controller mapping. `communication_errors` is the consecutive transaction failure count; it is reset by a successful status response.

`temperature_1` through `temperature_5` are read-only raw controller probe values in °C. The component reads T1–T4 together from `0x200A` and T5 from `0x2012`; it publishes the set only after both reads confirm, so it never presents a partial sample as fresh. Their physical meanings vary by stove model and are intentionally not labelled as room, water, or exhaust temperature.

`power` is confirmed telemetry; when `control_enabled` and the device capability gates allow it, the guarded Number and Climate power presets can request levels 1–5. `setpoint_control` exposes the validated 30–80 °C setpoint request. `room_fan_control` is for models with a confirmed room fan; do not configure it on the Hydro 16, which has no room-fan control. `fan_1_value` and `fan_2_value` remain diagnostic raw values. `fan_1_rpm` retains the audited source unit and is not assumed to be the exhaust fan on every model.

## Explicitly unavailable

Climate and Number entities are available for the supported guarded controls; the optional dashboard configuration is documented in [dashboard.md](dashboard.md). Start/Stop and clock sync are narrow actions, not generic writes. Chrono schedule writes, Silent mode, public/hidden parameter writes, and generic raw-memory access remain unavailable.
