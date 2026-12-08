# Embedded dashboard

## Current pre-alpha scope

`palazzetti_web` provides a small **read-only** local page at `/palazzetti` and state JSON at `/palazzetti/state`. It displays only cached, controller-confirmed status, raw MOD/VER/CORE identity, power, Fan 1 RPM and T1–T5 values. The response includes `fresh`; it becomes false after 30 seconds without a confirmed status response, while retained values are visibly labelled stale. It sends no command and cannot access the UART or protocol layer.

It is intentionally not presented as the requested final dashboard. Chrono, clock, diagnostics, statistics, command confirmations, SSE and write endpoints are not implemented yet.

## Authentication and origin policy

The component registers routes using `WebServerBase::add_handler()`, never `add_handler_without_auth()`. Therefore ESPHome web-server authentication and origin checks apply when `web_server` is configured with `auth`. The supplied [standalone dashboard example](../examples/standalone-dashboard.yaml) uses digest authentication.

The current dashboard is read-only; when control endpoints are introduced, authentication and server-side CSRF/command validation will be mandatory, with no compatibility bypass. HTTP is plaintext unless the ESPHome platform/configuration provides TLS. Do not expose the device directly to the Internet.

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
  language: fr  # en or fr
```

`web_server` owns the listening port and credentials. The page uses no CDN or hosted resource. On ESP8266, enable it only after measuring the final firmware footprint; the dashboard currently has no ESP8266 hardware validation.
