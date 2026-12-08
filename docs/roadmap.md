# Hydro 16 control roadmap

## Two complementary native interfaces

| Interface | Use | Strength | Limit |
| --- | --- | --- | --- |
| Individual entities (`number`, `button`) | Commissioning, diagnostics, exact operations | One clear Fumis operation per entity; direct read-back evidence; exposes Power, setpoint, room-fan command, clock, Start and Stop independently | More entities in Home Assistant; a user must combine them manually |
| `climate` | Daily heat control | One standard Home Assistant card; Heat/Off and target temperature reuse the same bounded Start, Stop and setpoint arbiter paths | It cannot honestly expose a current temperature until a Hydro temperature source is validated; it must not absorb Power/fan/Chrono controls with different semantics |

The Climate entity is a facade, never a second transport. It must not write registers directly or restore/replay commands after reboot/reconnect.

## Ordered next functions

1. **Climate acceptance test** — use the Climate card/API to set the already-current target temperature, capture one Fumis write, independent setpoint read-back, and ordinary-cycle stability. Then test Heat only during an explicitly requested real start. No automatic Stop.
2. **Validate Climate temperature source** — audit the Hydro temperature frame/meaning and compare the candidate against the stove display or another known thermometer before publishing it as `current_temperature`. Until then Climate reports no current temperature.
3. **Power and room-fan Climate presentation** — keep them as individual Numbers initially. Add Climate presets/fan modes only after their effects and reversible mappings are proven; do not map room-fan register levels to HVAC fan modes by assumption.
4. **Chrono discovery** — read all programme/day fields first and document their Hydro meanings. Do not expose activation or schedule writes until a full read/validate/write/read transaction can guarantee safe recovery from partial writes.
5. **F3/F4 capabilities** — discover `F2TYPE` and `BLEMBMODE` read-only, then validate each fan/setpoint register separately on this Hydro before exposing an entity.

## Permanently excluded

Generic/raw memory writes, public/hidden parameter writes, and generic dashboard write endpoints remain unavailable. Silent mode remains excluded because WPalaControl implements it as three non-atomic writes with no truthful restore operation.
