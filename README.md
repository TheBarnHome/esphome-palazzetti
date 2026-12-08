# ESPHome Palazzetti

> **Pre-alpha — do not use to control a combustion appliance.**

An open-source ESPHome external component for Fumis-controller stoves (including Palazzetti models). It is designed to be local-first and independent of Home Assistant, MQTT and cloud services.

## Current state

The current implementation is a **read-only transport foundation**. It validates a 38400 8N1 UART, parses checksum-protected Fumis frames without busy-waiting, sends read transactions only after a stove poll, has bounded response/backoff timers, and exposes confirmed diagnostic telemetry. It has **no production control action** and no automatic start/replay. An optional, authenticated-when-configured **read-only** embedded dashboard is available at `/palazzetti`; it has no command endpoint.

| Validation level | Status |
| --- | --- |
| Implemented | Non-blocking read-only telemetry and read-only dashboard foundation |
| Unit tested | Host C++ frame/parser test plus Python fixture and transport-state policy tests; see test scope |
| Firmware compiled | ESP8266 Arduino, ESP32 Arduino and ESP32 ESP-IDF; see build report |
| Hardware tested | Not tested |

See project progress, [architecture](docs/architecture.md), [safety policy](docs/safety.md), [control-design.md](docs/control-design.md), the unexecuted [hardware-validation protocol](docs/hardware-validation.md), the [WPalaControl ESP8266 migration procedure](docs/wpalacontrol-migration.md), [test scope](docs/testing.md), CI, and the audited [feature matrix](docs/feature-matrix.md).

## Installation for development only

```yaml
external_components:
  - source:
      type: local
      path: components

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
```

The ESP8266 GPIO15 TX / GPIO13 RX example is specific to the documented WPalaControl ESP8266 implementation. It is **not a universal wiring diagram**. WPalaControl ESP32 source uses RX GPIO23 / TX GPIO5. Confirm electrical compatibility, isolation, cable revision and pinout for the exact adapter before connecting anything.

## Safety

A stove controller remains solely responsible for combustion, alarms, interlocks and shutdown cycles. This project will never bypass those controls. Never expose an ESPHome web server directly to the Internet. No hardware has been tested by this repository yet.

## Release readiness

This is not a release candidate. The evidence gates and current blockers are tracked in [release readiness](docs/release-readiness.md).

## Upstream attribution and licensing blocker

The audited upstream commits are `Domochip/Palazzetti@4eb022a` and `Domochip/WPalaControl@3225541`. Both were used as behavioural references. Neither audited tree contains an explicit license or copyright/reuse notice. Consequently, this project does **not** vendor or redistribute either project's code, assets, schematic, or protocol captures. The repository's original material is GPL-3.0-or-later, compatible with ESPHome's C++ runtime. Release preparation nevertheless remains blocked until upstream licensing/permission or a clean-room review resolves third-party provenance; see [LICENSE-STATUS.md](docs/LICENSE-STATUS.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Contributions must include tests and must not claim hardware validation without an actual controlled hardware test. English is used for code, comments and documentation.
