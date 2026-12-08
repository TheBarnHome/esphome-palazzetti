# Safety policy

A Fumis stove is a combustion appliance. This component is an observer/controller of the documented controller interface; it is not a safety system and must never take over combustion safety, alarms, pressure protection, over-temperature protection, or shutdown cycles.

## Current implementation

`control_enabled` defaults to `false`. When enabled, supported native requests require fresh state and the model-specific identity/capability gates, enter a bounded arbiter, expire, and are not replayed after uncertain delivery. Power, setpoint, room-fan, Start/Stop, and clock-sync requests are narrowly defined; hardware evidence and limitations are tracked in [control-design.md](control-design.md) and model-specific validation.

The local Hydro 16 dashboard exposes power 1–5, setpoint 30–80, and Start/Stop; it does not expose a room-fan control. The optional room-fan route is disabled unless explicitly enabled for a model confirmed to have that fan. It registers through `WebServerBase::add_handler()` for the shared same-origin guard; authentication applies only when `web_server.auth` is configured. Without that setting, all web-server endpoints are unauthenticated to every reachable LAN client. `web_server.local: true` embeds assets but does not restrict network reachability. The POST route is rate-limited, validates every value, defers work onto the ESPHome loop, and delegates exclusively to the same guarded requests. Start and Stop require user confirmation in the page. Displayed state changes only after controller read-back; stale telemetry disables controls. HTTP is plaintext: use an isolated trusted LAN/VLAN, block Internet forwarding, or configure web-server authentication.

## Invariants

- Require fresh, confirmed capability and state data; reject rather than clamp invalid input. The cache becomes stale after 30 seconds without a confirmed status response.
- Serialize requests, bound their queue, expire stale requests, and rate-limit dashboard submissions.
- Distinguish request acknowledgement, register read-back, and confirmed effective state.
- Never retry or replay an uncertain start request. Never start on ESP boot, Wi-Fi/API reconnect, UART reconnect, or state restore.
- Request normal controller shutdown only; never emulate or override safety actions.
- A clock change can enter a Chrono heating window and needs an explicit user-facing warning.
- Write access to manufacturer parameters, hidden parameters, Chrono schedules, Silent mode, and raw memory is excluded from normal entities and the dashboard. No generic write endpoint exists.
