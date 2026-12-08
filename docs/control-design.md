# Control design and evidence gates

The deployed Hydro 16 uses `control_enabled: true` only behind the exact observed identity/profile gate (`model-specific identity gate`, UI profile 4). Native Power, main setpoint, manual clock sync, and Start/Stop are implemented for the Hydro 16. The generic room-fan register command is retained for other confirmed models, but the Hydro 16 has no room-fan control and it is not exposed in its YAML/dashboard. Each supported request is constrained separately and described in the model-specific validation.

## Why upstream write behaviour is not reusable

The audited legacy implementation sends an ordinary Fumis write, reads the target register back, and retries the whole sequence twice. A response/read-back loss after the controller accepted a command can therefore replay the command. That is not safe delivery semantics for an appliance control and is not reused here.

A register read-back only proves a register value. It does not prove the controller accepted or completed an effective appliance-state change.

## Excluded interfaces

The component will not expose arbitrary memory writes, parameter or hidden-parameter writes, maintenance writes, or generic dashboard writes. Chrono schedule writes and Silent mode remain excluded. Clock sync and Start/Stop are narrowly implemented native actions, not generic writes.

## Required command path

Every future command origin (ESPHome entity, automation or web route) must follow one path:

1. validate an explicitly discovered capability and a model/firmware allow-list;
2. require fresh controller status; Start additionally requires confirmed off Status `0` or `1`;
3. require a bounded, expiring command-arbiter admission slot;
4. transmit once after a checksum-valid stove poll; never replay an uncertain delivery;
5. wait for a separate read-only status cycle and compare a model-specific effective-state predicate;
6. publish `confirmed`, `rejected`, or `uncertain` — never optimistic state. The diagnostic `last_command_result` publishes the terminal result.

For Start/Stop, a changed Status is not sufficient: Start accepts only `2..9`; Stop accepts only `0`, `1`, or `10..12`. Alarm `0xF1` is never confirmation.

No command survives boot, Wi-Fi/API reconnect, UART reconnect, or a queue timeout.

## Candidate progression

Every control path is statically restricted to the exact controller identity observed on the reviewed Hydro 16: `model-specific identity gate`, plus UI profile 4. Hardware-confirmed paths are Power 5→4, setpoint 60→59, room fan command 0→1, clock sync, and Stop to off. The Start transport exists but still lacks captured dispatch/terminal evidence; Chrono is diagnostic read-only. The allow-list is an admission boundary, not proof for other models or untested values.

## Pellet counter

`pellet_quantity_used_raw` is a read-only unsigned counter from `0x2002`. Historical-data cross-check on the deployed Hydro established that it is directly kilograms; it is therefore exposed as a `kg` `total_increasing` sensor. It remains read-only: refill/reset/wrap behaviour must still be observed, and no write/reset control is exposed.
