# Control design and evidence gates

The deployed Hydro 16 uses `control_enabled: true` for the single native Power entity. Its constrained 5-to-4 path has been hardware-validated for the discovered identity; see model-specific validation. No other control entity or action is implemented.

## Why upstream write behaviour is not reusable

The audited legacy implementation sends an ordinary Fumis write, reads the target register back, and retries the whole sequence twice. A response/read-back loss after the controller accepted a command can therefore replay the command. That is not safe delivery semantics for an appliance control and is not reused here.

A register read-back only proves a register value. It does not prove the controller accepted or completed an effective appliance-state change.

## Excluded interfaces

The component will not expose arbitrary memory writes, parameter or hidden-parameter writes, maintenance writes, generic dashboard writes, Chrono scheduling, clock changes, ignition, or shutdown under the current evidence level.

## Required command path

Every future command origin (ESPHome entity, automation or web route) must follow one path:

1. validate an explicitly discovered capability and a model/firmware allow-list;
2. require fresh controller status and reject alarm, maintenance, unknown or unsupported states;
3. require a bounded, expiring command-arbiter admission slot;
4. show an explicit human confirmation for state-changing appliance actions;
5. transmit once after a checksum-valid stove poll; never replay an uncertain delivery;
6. wait for a separate read-only status cycle and compare a model-specific effective-state predicate;
7. publish one of `confirmed`, `rejected`, `timed_out`, or `uncertain` — never optimistic state. The optional diagnostic `last_command_result` text sensor publishes the terminal Power outcome currently implemented (`confirmed`, `rejected`, or `uncertain`).

No command survives boot, Wi-Fi/API reconnect, UART reconnect, or a queue timeout.

## Candidate progression

Power is the first implemented candidate. Its command path is statically restricted to the exact controller identity observed on the reviewed Hydro 16: `model-specific identity gate`. This identity allow-list prevents the Power entity from admitting writes to any other model/firmware/core combination. One attended 5-to-4 write and independent read-back is confirmed; the allow-list remains an admission boundary rather than proof for values other than that tested transition. Setpoint and fan writes remain unproven; start/stop and Chrono are higher risk and have no implementation target.

## Pellet counter

`pellet_quantity_used_raw` is a read-only unsigned word from `0x2002`. It is not a kilogram value, energy measurement, or `total_increasing` statistic. Field observation must establish unit, resolution, reset/refill behaviour, and wrap behaviour before a semantic consumption entity can be considered.
