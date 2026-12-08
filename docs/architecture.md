# Architecture

## Boundaries

1. **UART/Fumis transport** — native ESPHome UART parser, fixed-size frames, a serialized transaction state machine, bounded timers and metrics. It is the only layer that reads or writes UART.
2. **Protocol adapter** — clean-room decoders/encoders after licensing review. It must not call the synchronous upstream Arduino library from the ESPHome loop.
3. **Capability discovery** — reads static data, records only confirmed model/capability facts, and never dynamically creates ESPHome entities.
4. **State cache** — timestamped, confirmed controller observations. Failed reads never overwrite confirmed values. Entities display stale/unavailable data explicitly.
5. **Command arbiter** — one bounded queue for every origin (entity, automation, dashboard). It validates capability, confirmed freshness, controller state and request expiry before enqueueing. Start is never automatically retried after an uncertain result. A fixed-capacity host-tested admission primitive exists; it is not wired to UART or any public action yet.
6. **ESPHome entities/actions** — thin adapters to cache and arbiter; no optimistic state.
7. **Optional `palazzetti_web`** — presentation/API layer only. It must use the arbiter and cache, never UART or protocol calls.

The detailed command evidence gates are in [control-design.md](control-design.md).

## Verified transport facts

The audited library identifies Fumis as a 38400 8N1 half-duplex bus where the stove is master. A valid frame is 11 bytes: type byte, eight data bytes, an unused byte, and the modulo-256 sum of bytes 0–9. The stove sends a poll (`0x00`); one request may be sent afterwards. Read requests and read responses use `0x02`; write uses `0x01`; date/time uses `0x06`. Display traffic shares the bus and must be ignored unless a transaction expects a response.

The implementation deliberately works one UART byte/frame per ESPHome loop pass and uses timeout state rather than `available()` spin loops. At present it reads only the verified status address `0x201C` after a valid poll; it is not an implementation of the full protocol yet.

## Safety invariants

- No command is restored from persistent state.
- A connection/restart/reconnect queues only read operations.
- A command is executed once or reported uncertain; it is not replayed.
- A transport acknowledgement is not represented as effective stove-state confirmation.
- Parameter/hidden-parameter/raw-memory writes have no normal API, dashboard API or generic remote endpoint.
- The optional read-only dashboard is implemented at `/palazzetti`; it consumes cache getters only and is registered through WebServerBase authentication/origin middleware. Any future write route must use the command arbiter and cannot bypass server validation.
