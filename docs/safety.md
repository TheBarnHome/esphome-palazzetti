# Safety policy

A Fumis stove is a combustion appliance. This component is an observer/controller of the documented controller interface; it is not a safety system and must never take over combustion safety, alarms, pressure protection, over-temperature protection or shutdown cycles.

## Current implementation

`control_enabled` defaults to `false`. The current source contains an opt-in native power-control transport foundation: admission requires fresh state and identity discovery, emits one write, then reads power back at the next stove poll. It is not deployed or hardware-validated; all other controls remain absent.

## Rules for future command support

- Require fresh, confirmed capability and state data; reject rather than clamp invalid input. The current read cache declares itself stale after 30 seconds without a confirmed status response; retained values are not fresh state.
- Serialize requests, bound their queue, expire stale requests and rate-limit transport use.
- Separate request acknowledgement, register read-back and confirmed effective state.
- Never retry or replay an uncertain start request. Never start on ESP boot, Wi-Fi/API reconnect, UART reconnect or state restore.
- Request normal controller shutdown only; never emulate/override safety actions.
- Schedule and clock changes must reread controller state. A clock change can enter a Chrono heating window and needs an explicit user-facing warning.
- Write access to manufacturer parameters, hidden parameters and raw memory is excluded from normal entities and the dashboard. Any future maintenance workflow requires an explicit compile-time opt-in, model-aware semantic validation, physical/local access policy and a separate security review.

## Web security target

The future dashboard requires authentication for control, CSRF-resistant state-changing requests, server-side validation, request rate limiting, confirmations for start/stop, read-only mode, no optimistic display, stale-data indication, and no dangerous generic endpoints. HTTP is plaintext; do not expose it directly to the Internet.
