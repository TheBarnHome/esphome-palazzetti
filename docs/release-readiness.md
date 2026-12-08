# Release-readiness gates

This repository is **not release-ready**. The checklist records evidence that must exist before a public stable release; checking a build locally does not satisfy it.

| Gate | Current status | Required evidence |
| --- | --- | --- |
| License and provenance | **Partially resolved** | GPL-3.0-or-later selected for original project material. Still require explicit upstream permission/license clarification or documented independent clean-room review. See [LICENSE-STATUS.md](LICENSE-STATUS.md). |
| Hardware read-only validation | **Pending** | Completed controlled procedure for at least one identified stove/adapter, with commit, board/framework, captured timing/frames, logs, and measured outcomes. |
| Capability discovery | **Partial** | Model-specific capability map verified against physical controllers; unsupported features remain hidden/rejected. |
| Commands | **Implemented; bounded Hydro 16 tests** | Keep the supported-model/capability matrix explicit and retain no-replay, expiry, read-back and appliance-risk evidence. |
| Web controls | **Deployed; HTTP auth optional** | Fixed allowlist, same-origin guard, rate limit, confirmation and server-side validation. Any unauthenticated deployment must document its trusted network boundary; ESPHome does not enforce LAN isolation. |
| Compatibility | **Partial** | CI matrix must remain green for ESP8266/ESP32 Arduino/ESP-IDF; resource budgets and supported ESPHome version policy documented. |
| Documentation | **Partial** | Verified wiring/model matrix, supported capability table, migration/versioning policy, and operator troubleshooting evidence. |

Pre-alpha source and documentation may be shared for review only under the repository's current licensing status. They must not be presented as an appliance-control release.
