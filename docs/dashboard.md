# Embedded dashboard

`palazzetti_web` serves a self-contained, mobile-friendly local control page at `/`, replacing the normal ESPHome web-server landing page. `/palazzetti` remains an alias, and cached state JSON remains at `/palazzetti/state`. The UI presents the stove status, setpoint thermostat, power 1–5, start/normal-stop controls, T1, controller fan-1 RPM, and the pellet counter. Detailed raw status, identity/profile, T2–T5 and the diagnostics footer are intentionally omitted from the page. Room-fan controls are hidden and rejected by default; only enable them for a model confirmed to have a room fan. The dashboard is available in French and English; its flag button changes the language and saves the choice in browser `localStorage`, so it survives reloads and reconnects on that same browser/origin. A different browser or hostname has separate storage. `language` (`fr` or `en`) sets the default before a browser has saved a choice. It has no CDN or remote asset dependency.

The page polls state every five seconds, disables controls when the telemetry is stale or required values are missing, and never optimistically changes the displayed effective setting. A submitted request is shown as queued; only controller read-back updates the displayed setpoint/power/fan. Start and stop require a browser confirmation.

## Command boundary

The only write route is `POST /palazzetti/control`, registered through `WebServerBase::add_handler()`. Its same-origin browser guard always applies; ESPHome authentication is enforced only if `web_server.auth` is configured. With auth omitted, dashboard reads and controls are unauthenticated. The handler accepts only these action/value pairs:

- `power`: integer 1–5 → `request_power()`
- `setpoint`: integer 30–80 °C → `request_setpoint()`
- `room_fan`: integer 0–7 → `request_room_fan()` only when `show_room_fan: true`
- `start` / `stop`: no value → guarded `request_start()` / normal `request_stop()`

Room-fan requests return 403 unless `show_room_fan: true`; Hydro 16 has no room-fan control. Unknown actions, malformed/out-of-range values and requests faster than one per second are rejected. Calls are deferred onto the ESPHome loop, expire after five seconds, and pass through the same freshness, identity/capability checks and bounded arbiter as the native entities. There is no generic register, parameter, Chrono, or raw-memory write endpoint. HTTP is plaintext: keep the dashboard on a trusted LAN and do not expose it directly to the Internet.

## Configuration

```yaml
web_server:
  port: 80
  local: true  # embeds the ESPHome web assets; this is not a network-access restriction

palazzetti_web:
  palazzetti_id: stove
  language: fr
  show_room_fan: false
```

Authentication is optional. If `web_server.auth` is omitted, every ESPHome web-server endpoint on that listener—including the built-in page and dashboard controls—is reachable without credentials by any client that can reach the device. `local: true` embeds frontend assets; it does not bind the server to a local interface or isolate the network. Use only on a trusted, firewalled LAN/VLAN and do not forward the port to the Internet. The origin guard reduces browser-based cross-site requests but does not stop another LAN client or a direct HTTP client. Adding `web_server.auth` restores the shared web-server authentication middleware. The frontend is a read-back display, not a safety system. The ESP8266/ESP32 firmware builds and live Hydro 16 state are verified; one same-value setpoint request through the dashboard route returned `confirmed`, with power remaining at 4.
