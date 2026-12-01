# Serial Communication Protocol — v1

Source: `protocol/wt_protocol.h` / `wt_protocol.c` — **the firmware and the PC core use the same files.**
Command handling on the device: `firmware-app/App.cpp` (`kCommands` table).
If this document and the code disagree, the code is authoritative.

## Physical layer

| Parameter | Value |
|---|---|
| Interface | UART0 (Mega USB port) |
| Speed | 115200 baud |
| Format | 8N1, no flow control |

> The Arduino Mega is reset through DTR when the port is opened; the bootloader takes ~1–2 s. The PC side waits for the device with keep-alive pings.

## Frame

```
+------+-----+------+-----+-------------+--------+--------+
| SOF  | LEN | TYPE | SEQ | PAYLOAD ... | CRC_LO | CRC_HI |
| 0xA5 |  n  |      |     |   n bytes   |        |        |
+------+-----+------+-----+-------------+--------+--------+
```

| Field | Description |
|---|---|
| SOF | Constant `0xA5` |
| LEN | Payload length, 0–32 |
| TYPE | Message type |
| SEQ | Sequence number. In the ACK the device echoes the command's SEQ unchanged |
| CRC | CRC-16/CCITT-FALSE (poly `0x1021`, init `0xFFFF`) **from LEN to the end of the payload**. Little-endian |

- All multi-byte fields are **little-endian**.
- `float` = IEEE-754 32 bit.
- Percentages are transported as integers **×10** (57.5 % → `575`).
- On a bad CRC or an invalid LEN the receiver drops the frame and searches for the next `0xA5`.

## Commands (PC → device)

Every command is answered with an `ACK`. If the answer does not arrive within 500 ms the PC counts it as a timeout.

| Code | Name | Payload | Additional reply |
|---|---|---|---|
| `0x01` | PING | — | — |
| `0x02` | GET_INFO | — | `INFO` |
| `0x10` | START_TEST | `u8 mode` | `STATE` |
| `0x11` | STOP_TEST | — | `STATE` |
| `0x12` | SET_TARGET | `i16 target_x10` (200–950) | — |
| `0x13` | SET_PID | `f32 kp, f32 ki, f32 kd` | — |
| `0x14` | GET_PID | — | `PID` |
| `0x15` | SET_TELEMETRY | `u16 period_ms` (0 = off, 10–1000) | — |

### Rules

| Command | Rejected when | ACK status |
|---|---|---|
| START_TEST | Device is not `IDLE` | `BAD_STATE` |
| START_TEST | mode outside 1–3 | `BAD_VALUE` |
| SET_TARGET | No test running, or mode is automatic | `BAD_STATE` |
| SET_TARGET | Outside 200–950 | `BAD_VALUE` |
| SET_PID | Negative / NaN | `BAD_VALUE` |
| STOP_TEST | Device already `IDLE` | `OK` (no effect) |

## Messages (device → PC)

| Code | Name | Payload |
|---|---|---|
| `0x80` | ACK | `u8 cmd, u8 status` |
| `0x81` | INFO | `u8 protocolVersion, u8 fwMajor, u8 fwMinor, u16 fwBuild, u8 pwmFreqKHz` |
| `0x82` | TELEMETRY | see below (16 bytes) |
| `0x83` | STATE | `u8 state, u8 mode` — on every state change |
| `0x84` | PID | `f32 kp, f32 ki, f32 kd` |
| `0x85` | ERROR | `u8 code` |

### TELEMETRY (16 bytes, every 50 ms by default)

| Offset | Type | Field | Unit |
|---|---|---|---|
| 0 | u32 | timeMs | device time, ms |
| 4 | i16 | targetX10 | % ×10 |
| 6 | i16 | positionX10 | % ×10 (clamped to 5.0–95.0) |
| 8 | u16 | adcRaw | 0–1023 |
| 10 | u16 | sensorMilliVolt | mV |
| 12 | u8 | pwmPercent | 0–100 |
| 13 | u8 | drive | see enums |
| 14 | u8 | state | see enums |
| 15 | u8 | mode | see enums |

## Enums

| mode | | state | | drive | | ACK status | |
|---|---|---|---|---|---|---|---|
| 0 | NONE | 0 | IDLE | 0 | COAST | 0 | OK |
| 1 | MANUAL | 1 | RUNNING | 1 | CW (position increases) | 1 | UNKNOWN_CMD |
| 2 | AUTO | 2 | PARKING | 2 | CCW (position decreases) | 2 | BAD_LENGTH |
| 3 | SENSOR | 3 | FAULT | 3 | BRAKE | 3 | BAD_STATE |
| | | | | | | 4 | BAD_VALUE |

| ERROR code | |
|---|---|
| 1 | SENSOR_RANGE |
| 2 | TRACKING |
| 3 | RX_OVERFLOW |

## Example

PING, SEQ = 7:

```
A5 00 01 07 <CRC_LO> <CRC_HI>
```

Reply — ACK(cmd=0x01, OK), SEQ = 7:

```
A5 02 80 07 01 00 <CRC_LO> <CRC_HI>
```

## Versioning

If `WT_PROTOCOL_VERSION` differs, the PC application shows a warning when it connects.
Increase the version for every backward-incompatible change and update this document.
