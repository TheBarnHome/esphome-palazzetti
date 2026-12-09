# ESPHome Palazzetti

> **Pre-alpha — do not use to control a combustion appliance.**

An open-source ESPHome external component for Fumis-controller stoves (including Palazzetti models). It is designed to be local-first and independent of Home Assistant, MQTT and cloud services.

## Current state

This is **pre-alpha**. It now includes model-gated native controls, Climate facade with Power 1–5 presets, read-only telemetry and decoded controller Status. Transactions are bounded, scheduled after a stove poll, and never replayed after uncertain delivery. Do not treat untested entity paths as safe or production-ready. Hardware results below apply only to one Palazzetti Hydro 16 (model-specific identity/profile gate); all newly added raw counters/IO registers and any feature explicitly labelled untested remain unverified.

| Validation level | Status |
| --- | --- |
| Implemented | Non-blocking Fumis transport; guarded Power, setpoint, generic room-fan register request, Start/Stop, clock sync; Climate facade; raw diagnostics |
| Unit tested | Host C++ frame/parser and command arbiter plus Python contract/simulator tests; see test scope |
| Firmware compiled | ESP8266 Arduino, ESP32 Arduino and ESP32 ESP-IDF; see build report |
| Hardware tested | One Hydro 16 only: limited, model-specific hardware checks. No other model or unlisted register/function has been tested. |

Climate's Power presets call the same guarded power request as the Number entity; the Climate-preset path is **not hardware tested**. The redesigned local dashboard presents a thermostat-style setpoint, power controls and combustion-fan RPM telemetry, start/normal-stop, and live status/telemetry. The UI supports French and English; the flag toggle saves the preference in browser localStorage for the same browser/origin. Its fixed POST allowlist delegates to the existing guarded requests; the page never writes optimistically. HTTP authentication is optional and follows `web_server.auth`; without it, all web-server routes are open to reachable LAN clients. The origin guard is not a network boundary; isolate/firewall the LAN or keep authentication enabled. The live page and a same-value setpoint control/read-back were verified on the Hydro 16; the full browser-click flow and long-term ESP8266 web-server footprint have not had a soak test. Raw-register diagnostics have unknown semantics and are not validated. Chrono schedule writes, F3/F4 controls, Silent mode, public/hidden parameter writes, and generic memory writes are not exposed. See project progress, [architecture](docs/architecture.md), [safety policy](docs/safety.md), [control-design.md](docs/control-design.md), hardware-validation evidence, the [WPalaControl ESP8266 migration procedure](docs/wpalacontrol-migration.md), [test scope](docs/testing.md), CI, and [feature matrix](docs/feature-matrix.md).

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
