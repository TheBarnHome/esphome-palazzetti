# Supported hardware

## Validation status

No stove, WPalaControl board, ESP8266, ESP32 or isolated adapter has been hardware-tested by this project. The only verified statement is configuration validation against a local ESPHome checkout; compilation is pending.

## Evidence from WPalaControl source

The audited WPalaControl project describes an adapter for Fumis controllers and documents cable orientation by board revision:

- V1.x board: crossed cable.
- V2.x board: straight cable.

It describes an ESP8266 D1 Mini application using RX GPIO13 and TX GPIO15, and an ESP32 application using Serial2 RX GPIO23/TX GPIO5. These are **board-specific examples**, not component defaults and not an electrical compatibility guarantee.

WPalaControl's schematic identifies a Si8621 galvanic isolator. This project does not reproduce its schematic or assign connector pinout/voltage from labels alone. Users must verify their exact board revision, cable, isolation, connector and stove controller with qualified electrical information before connection.

## Target scope

The intended protocol scope is Fumis-controller stoves supported by the audited reference library. This must not be read as model certification. Model-specific feature discovery and hardware validation remain required for air, hydro and ducted stoves.
