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

`update_interval` defaults to `15s`; current pre-alpha code schedules only one read-only status transaction per update. `control_enabled` defaults to `false` and has no control effect until the centralized validated command arbiter is implemented.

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

`connected` changes only after a checksum-valid response to the implemented status transaction. `status` is a raw `0xNNNN` controller status word. No semantic mapping is claimed yet. `communication_errors` is the consecutive transaction failure count; it is reset by a successful status response.

`temperature_1` through `temperature_5` are read-only raw controller probe values in °C. The component reads T1–T4 together from `0x200A` and T5 from `0x2012`; it publishes the set only after both reads confirm, so it never presents a partial sample as fresh. Their physical meanings vary by stove model and are intentionally not labelled as room, water, or exhaust temperature.

`power` is the confirmed raw PWR level read from `0x202A`; it is telemetry, not a writable control yet. `fan_1_value`, `fan_2_value`, and `fan_1_rpm` are confirmed values from `0x2024`. The first two have no established physical unit/role and remain diagnostic raw values. `fan_1_rpm` retains the unit used by the audited reference source, but is not labelled as the exhaust fan because that mapping is not yet proven for every model.

## Explicitly unavailable

No `climate`, `number`, `switch`, `select`, `button`, automation action, clock, Chrono, parameter, hidden-parameter, raw read/write, or dashboard configuration exists in this pre-alpha release. Do not write YAML for planned options before they are documented and compiled.
