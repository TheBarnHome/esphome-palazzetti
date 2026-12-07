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

## Explicitly unavailable

No `climate`, `number`, `switch`, `select`, `button`, automation action, clock, Chrono, parameter, hidden-parameter, raw read/write, or dashboard configuration exists in this pre-alpha release. Do not write YAML for planned options before they are documented and compiled.
