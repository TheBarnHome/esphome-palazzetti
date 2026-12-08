# Embedded dashboard

`palazzetti_web` serves a self-contained, mobile-friendly local control page at `/palazzetti` and a cached state JSON document at `/palazzetti/state`. The UI presents the stove status, setpoint thermostat, power 1–5, room-fan level 0–7, start/normal-stop controls, identity, UI profile, fan RPM, and probes T1–T5. It has no CDN or remote asset dependency.

The page polls state every five seconds, disables controls when the telemetry is stale or required values are missing, and never optimistically changes the displayed effective setting. A submitted request is shown as queued; only controller read-back updates the displayed setpoint/power/fan. Start and stop require a browser confirmation.

## Command boundary

The only write route is `POST /palazzetti/control`, registered through `WebServerBase::add_handler()` so configured ESPHome authentication and origin checks apply. The handler accepts only these action/value pairs:

- `power`: integer 1–5 → `request_power()`
- `setpoint`: integer 30–80 °C → `request_setpoint()`
- `room_fan`: integer 0–7 → `request_room_fan()`
- `start` / `stop`: no value → guarded `request_start()` / normal `request_stop()`

Unknown actions, malformed/out-of-range values and requests faster than one per second are rejected. Calls are deferred onto the ESPHome loop, expire after five seconds, and pass through the same freshness, identity/capability checks and bounded arbiter as the native entities. There is no generic register, parameter, Chrono, or raw-memory write endpoint. HTTP is plaintext: keep the dashboard on a trusted LAN and do not expose it directly to the Internet.

## Configuration

```yaml
web_server:
  auth:
    username: !secret stove_web_username
    password: !secret stove_web_password
    type: digest
  local: true

palazzetti_web:
  palazzetti_id: stove
  language: fr
```

The web-server authentication is mandatory for control. `web_server` owns the listening port and credentials. The frontend is a read-back display, not a safety system. The UI/command route is compiled and verified on ESP32 and ESP8266; hardware testing of the browser-originated controls is tracked separately from tests of the underlying native commands.
