# Fumis transport notes

This document records observed reference behaviour, not a vendor protocol specification.

## Wire format

The audited library identifies a 38400 baud, 8 data bit, no parity, one stop bit, half-duplex bus. The stove is bus master. Frames are 11 bytes:

| Offset | Meaning |
| --- | --- |
| 0 | type |
| 1–8 | data |
| 9 | unused by the reference implementation (zero when sent) |
| 10 | modulo-256 sum of bytes 0–9 |

Observed types: stove poll `0x00`, client write `0x01`, read request and response `0x02`, client set-date-time `0x06`. Words are little-endian. Display traffic (`0x04`, `0x07`, `0x09`) shares the wire.

## Transport policy

A request is sent only after a checksum-valid stove poll. The current implementation emits read-only telemetry after a 2 ms guard, waits asynchronously for a response for at most 80 ms, then enters a 500 ms backoff on timeout. It does not use active wait loops or resend a failed operation automatically. Frame builders for write and date/time frame shapes are host-unit-tested but are not connected to a production command path yet.

The upstream synchronous library has 250 ms poll and 30 ms frame timeouts with retries. This is a useful behavioural reference but is not safe to invoke directly in the ESPHome main loop under loss of communication. Some adapters echo outgoing requests to RX; because a read request has the same type as a read response, the transport retains its exact outbound frame and consumes an identical echo before accepting telemetry.

The scheduler starts with status and follows only telemetry branches requested by configured entities. For example, a configuration with no temperature, power or fan sensors performs only its status read; it does not poll optional diagnostics unnecessarily.
