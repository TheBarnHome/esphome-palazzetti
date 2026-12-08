# Palazzetti library feature matrix

## Audit scope and status

This is an exhaustive audit of public methods declared by `Domochip/Palazzetti@4eb022a984cbecc0a66bedc74cd683efe65f3811`, `src/Palazzetti.h` (library version 4.1.1). The implementation state applies to this repository, not the upstream library.

`CR` below is `Palazzetti::CommandResult`: `OK`, `COMMUNICATION_ERROR`, `BUSY`, `UNSUPPORTED`, `PARSER_ERROR`, or `ERROR`. The enum's source numeric comments are unreliable: its underlying unsigned enum values are sequential. `Fresh cache` means a future command arbiter must have confirmed capability/state data within its configured TTL. Power, Setpoint, and Room fan have constrained native command paths; each is exact-Hydro-gated, single-write, independently read back, and not replayed.

| Public method / signature | Function / returned data | Valid inputs or capability | Risk and required validation | ESPHome / dashboard plan | Status / tests |
| --- | --- | --- | --- | --- | --- |
| `Palazzetti()` | Constructs library | — | None | Internal only | Audited; not used |
| `static BAUDRATE`; `using LoopBack` | 38400 baud; Fumis loopback type | 8N1 bus | Compile-time UART contract | Hub diagnostic | Partial: 38400/8N1 enforced; compile test pending |
| `initialize()`; `initialize(Stream &)` | Reads initial status/static data; `CR` | Serial required | Synchronous upstream operation is unsafe; use incremental discovery | Hub setup | Planned async discovery |
| `isInitialized()`; `getLoopBack()` | Initialization/loopback state | — | Diagnostic only; loopback must be measured | Diagnostic text | Planned |
| `getAllStatus(bool, AllStatusData&)` | Bulk cached/refresh telemetry | Initialized | Cache must have timestamps; reject partial/stale data | Sensors/text/climate | Planned |
| `getAllTemps(AllTempsData&)` | T1…T5 | Controller response | Do not assign probe semantics generically | `sensor` raw probes | Implemented incrementally as confirmed T1–T5 read transaction; host protocol tests + firmware compiled, no hardware test |
| `getStatus(StatusData&)` | STATUS/LSTATUS/FSTATUS | Controller response | Status code mapping model-specific | Text/raw diagnostic | Status word read is partial implementation |
| `getSetPoint(SetPointData&)` | SETP, SECO, BECO | Controller response | Exact Hydro profile only | Native Number + raw diagnostics | Native 30–80 Number on `0x1C54`; tested 60→59 with independent read-back. Unit/effective heating semantics remain unproven. |
| `getPower(PowerData&)` | PWR, FDR | Controller response | Confirmed telemetry only | Number/sensors | Implemented for PWR: native number with exact-identity gate, single write/read-back; one Hydro 5→4 transition hardware-confirmed |
| `getFanData(FanData&)` | F1/F2/F3/F4 values/levels | Fan capability | Feature-gate F3/F4 | Numbers/sensors | Partial: confirmed F1V/F2V/F1RPM diagnostics; levels and F3/F4 await capability discovery |
| `getDPressData(DPressData&)` | target/actual delta pressure | Controller response | Sign/unit preserved; diagnostic | Sensors | Partial: raw target unsigned word and actual signed word, no unit/model claim and no hardware test |
| `getIO(IOData&)` | 4 inputs, 7 outputs | Controller response | No control mapping; raw word only | Sensor | Partial: `0x203C` raw IO word implemented; not hardware tested or decoded. |
| `getCounters(CountersData&)` | ignitions, time counters, pellet total | Controller response | Do not invent unknown counter meanings | Sensors/text | Partial: raw words `0x2066`, `0x206E`, `0x2076`, `0x2082` implemented; not hardware tested or semantically decoded. |
| `getDateTime(DateTimeData&)` | stove datetime/week day | Controller response | Validate received calendar before publishing | Text/sensor | Partial: validated raw ISO-like clock text; weekday is not yet exposed; no hardware test |
| `getChronoData(ChronoData&)` | 6 programs, 7×3 assignments, Chrono flag | Chrono capability | Treat schedule write as transaction; reread after any failure | Schedule dashboard/API | Planned |
| `getStaticData(StaticData&)` | model/config/capabilities/limits | Initialization | Confirm actual capability only | Diagnostics/capability resolver | Planned |
| `getModelVersion(ModelVersionData&)` | MOD/VER/CORE/FW date | Controller response | Read-only diagnostic | Text sensors + diagnostic refresh button | Partial: `identity` reads raw MOD/VER/CORE over two poll-gated frames once per boot; the read-only refresh button schedules another discovery; FW date remains unimplemented and no hardware evidence exists |
| `getSN(char (*)[28])` | serial number | Controller response | Upstream checksum logic is suspect; independently validate | Diagnostic text | Planned |
| `getPelletQtUsed(uint16_t *)` | pellet counter | `0x2002` unsigned word | Historical Hydro cross-check establishes kilograms; reset/refill/rollover still uncharacterized | Read-only kg sensor | Hardware-correlated on Hydro 16; total-increasing metadata configured, but reset/rollover behavior is untested. |
| `getParameter(uint8_t,uint8_t *)` | one public parameter | `0..0x69` | Read-only maintenance; model meaning required | Compile-gated diagnostic | Deferred |
| `getAllParameters(uint8_t (*)[0x6A])` | all public parameters | destination non-null | Read-only; no arbitrary remote dump by default | Local maintenance export | Deferred |
| `getHiddenParameter(uint8_t,uint16_t *)` | one hidden parameter | `0..0x6e` | Read-only maintenance; unknown semantics | Compile-gated diagnostic | Deferred |
| `getAllHiddenParameters(uint16_t (*)[0x6F])` | all hidden parameters | destination non-null | Read-only maintenance; unknown semantics | Local maintenance export | Deferred |
| `readData(uint16_t,bool,uint16_t *)` | arbitrary raw read | all addresses | Dangerous diagnostic surface; no public generic endpoint | No normal exposure | Deferred/restricted |
| `setPower(uint8_t, SetPowerResult *=nullptr)` | set PWR | exact Hydro profile; `1..5` | Single write and independent read-back | Native Number; Climate custom presets Power 1–5 | Implemented; Number path hardware-confirmed once; Climate preset path compiled but not hardware tested. |
| `setPowerUp(SetPowerResult *=nullptr)` | increase power | existing `<5` | Reject boundary; no silent fallback | Action | Planned |
| `setPowerDown(SetPowerResult *=nullptr)` | decrease power | existing `>1` | Reject boundary; fresh state | Action | Planned |
| `setSetpoint(uint8_t,float *=nullptr)` | set main setpoint | exact Hydro profile; `30..80` | Single write to validated `0x1C54` and independent read-back; rejects out of range | Native Number | Implemented; 60→59 hardware-confirmed. |
| `setSetpoint(float,float *=nullptr)` | fine main setpoint | controller FLUID/limits | Native component deliberately exposes only the validated integer path | None | Excluded pending distinct precision semantics. |
| `setSetPointUp(float *=nullptr)` | increase setpoint | fresh current setpoint/limit | Reject at maximum | Action | Planned |
| `setSetPointDown(float *=nullptr)` | decrease setpoint | fresh current setpoint/limit | Reject at minimum | Action | Planned |
| `setRoomFan(uint8_t,SetRoomFanResult *=nullptr)` | set room fan | exact Hydro profile; `0..7` | Single write plus independent read-back; mechanical effect remains required | Native Number | 0→1 at `0x2036` hardware-confirmed; levels 2–7 and mechanical airflow remain unproven. |
| `setRoomFanUp(SetRoomFanResult *=nullptr)` | increase room fan | fresh fan range | Reject boundary/capability | Action | Planned |
| `setRoomFanDown(SetRoomFanResult *=nullptr)` | decrease room fan | fresh fan range | Reject boundary/capability | Action | Planned |
| `setRoomFan3(uint8_t,uint16_t *=nullptr)` | set fan 3 | `0..5`, F2TYPE `4/5` | Capability-gated | Number/action | Planned |
| `setRoomFan4(uint8_t,uint16_t *=nullptr)` | set fan 4 | `0..5`, F2TYPE `3/4/5` | Capability-gated | Number/action | Planned |
| `setSetPointFan3(uint8_t,float *=nullptr)` | set fan 3 zone setpoint | BLEMBMODE `>=13` | `0` has special meaning upstream; validate semantic input | Number/action | Planned |
| `setSetPointFan4(uint8_t,float *=nullptr)` | set fan 4 zone setpoint | BLEMBMODE `>=13` | `0` has special meaning upstream; validate semantic input | Number/action | Planned |
| `setSilentMode(uint8_t,SetSilentModeResult *=nullptr)` | quiet mode | any nonzero enables | Upstream performs three writes (room fan 7, F3 0, F4 0); disable has no restore path. This violates the single-write guarantee. | None | Excluded: not a truthful atomic control; F3/F4 are unvalidated on Hydro 16. |
| `switchOn(StatusData *=nullptr)` | normal on command | exact Hydro profile; fresh confirmed Status `0`/`1` | One `0x2044=0x02` write; independent status predicate; never retry/replay | Native Button | Implemented, but dispatch/terminal evidence still required. |
| `switchOff(StatusData *=nullptr)` | normal controller shutdown | exact Hydro profile; fresh state | One `0x2044=0x01` write; confirms only Status `0/1/10..12`, never an alarm | Native Button | Hardware-confirmed: F1/alarm state to `0x0000`, then stable zero fan/target pressure. |
| `setDateTime(uint16_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,DateTimeData *=nullptr)` | set stove clock | valid Home Assistant time; `2000..2099` | One Fumis `0x06` write; 500 ms settling delay then independent date read-back | Native config Button | Hardware-confirmed. |
| `setChronoStatus(bool,uint8_t *=nullptr)` | enable/disable Chrono | Chrono capability | Fresh schedule/state; reread confirmation | Switch/action/dashboard | Planned |
| `setChronoPrg(uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t)` | whole program write | program `1..6`, hour `0..23`, minute `0..59`, discovered setpoint limits | Five writes can partially apply; reread full schedule after any error | Controlled schedule transaction | Planned |
| `setChronoSetpoint(uint8_t,uint8_t)` | program setpoint | program `1..6`, discovered limits | Upstream clamps; reject instead | Schedule transaction | Planned |
| `setChronoStartHH(uint8_t,uint8_t)` / `setChronoStopHH(uint8_t,uint8_t)` | program start/stop hour | program `1..6`, hour `0..23` | Transaction + reread | Schedule transaction | Planned |
| `setChronoStartMM(uint8_t,uint8_t)` / `setChronoStopMM(uint8_t,uint8_t)` | program start/stop minute | program `1..6`, minute `0..59` | Transaction + reread | Schedule transaction | Planned |
| `setChronoDay(uint8_t,uint8_t,uint8_t)` | assign program to day/slot | day `1..7`, slot `1..3`, program `0..6` | Transaction + reread | Schedule transaction | Planned |
| `setParameter(uint8_t,uint8_t)` | writes public parameter | parameter `0..0x69` | Unknown semantic/model risk; no normal remote write | Explicitly unavailable | Restricted permanently |
| `setHiddenParameter(uint8_t,uint16_t)` | writes hidden parameter | parameter `0..0x6e` | High risk; no normal remote write | Explicitly unavailable | Restricted permanently |
| `writeData(uint16_t,uint16_t,bool)` | arbitrary raw memory write | arbitrary address/data | Header warns it may arm stove; never remote/generic | Explicitly unavailable | Restricted permanently |

## FumisLink public API inventory

| Method | Function / validation / current treatment |
| --- | --- |
| `setSerial(Stream &)`, `hasSerial()` | Arduino stream binding; not used because ESPHome uses `uart::UARTDevice`. |
| `read(uint16_t,uint8_t (&)[8])`, `readByte(uint16_t,uint16_t &)`, `readWord(uint16_t,uint16_t &)` | Upstream sync reads retry three times. Replaced by planned serialized non-blocking read transactions. |
| `writeByte(uint16_t,uint8_t,uint8_t)`, `writeWord(uint16_t,uint16_t)` | Upstream sync writes/readback retry twice. Future arbiter will issue non-blocking steps and distinguish write acknowledgement from effect. |
| `setDateTime(uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t)` | Upstream sync date write/retry. Future clock flow adds source validity and post-write reread. |
| `loopBack()` and `LoopBack` | V1/V2 echo detection. Planned diagnostic only; it must never alter command safety. |

## Protocol facts used by the current implementation

The native frame parser was written from the independently documented wire facts in the audited source: 11 bytes, sum checksum, little-endian words, poll before request, and shared display traffic. No upstream source file was copied or vendored. This provenance still needs legal review before release because the upstream projects have no stated licenses.
