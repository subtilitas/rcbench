# Telemetry sensor on a programming port

<sub>**English** · [Deutsch](LinkTelemetry-de.md)</sub>

This page describes the link pages that read the telemetry sensor of a model on
a programming port. [The link](Link.md) covers the wiring, frame format, page
map and other pages. GPIO means general-purpose input/output, PIO programmable
input/output, DMA direct memory access and PWM pulse-width modulation.

From protocol 4.63, `BUSTEL_CTL` (0x4C) and `BUSTEL_DATA` (0x4D) poll one
sensor and hold its current and voltage. An IOmcu that serves them reports
`LINK_CAP_BUSTEL` (bit 12). Boards 1 and 2 serve them. Boards 3 and 4 and an
IOmcu before 4.63 refuse both with `BAD_PAGE`, and the panel does not ask them.

| Part | Code |
|---|---|
| The rules of the pages | `shared/outputs/bustel_port.c` |
| Values, ages and intervals | `shared/outputs/bustel_read.c` |
| S.Port | [`protocols/sport`](../protocols/sport/README.md) |
| The wire | [`protocols/btline`](../protocols/btline/README.md) |

Bus 0 is FrSky S.Port: one wire, 57,600 baud, inverted. There is no other bus.

The pages measure. They hold neither ARM nor the SUPPLY page and switch no
supply. No value of them feeds a limit, a trip or an error.

## The way in and back

| Command | What happens |
|---|---|
| OPEN (1) | The port's PWM ends in this frame. The page takes the pin and polls the sensor `ID` every 12ms. On the port held it changes the sensor; the pin stays. |
| CLOSE (2) | The pin goes back to its port. A port that does not take it ends `NOT_BACK`; another CLOSE tries again. |
| SEARCH (3) | The page takes the pin, or keeps it, and asks IDs 0 to 27 once: 336ms. `FOUND` lists the ones that answered. The page then reads `IDLE`, holds the port and sends nothing. |
| STOP (4) | The polling ends at once. |
| RESUME (5) | A `STOPPED` page polls its sensor again. |

- The port has to have its pin and a FUNC other than DShot, as for the other
  wire pages.
- KST, HITEC, ESC_WIRE, YGE_PROG, RX_CTL and a firmware update keep the page
  out, and the page keeps them out. The 5V of the programming ports is common
  to all of them.
- While the page holds a port, a write of the PROG page that changes that
  port's PIN or FUNC is refused with `BUSY`.
- OPEN and ARM do not exclude each other.
- The line takes 12 PIO words, 1 state machine and 2 DMA channels. Beside the
  PD mini they are missing with 5 bidirectional DShot outputs, and with 3 of
  them and the phase tap. The result is then `NO_ROOM`, the pin goes back, and
  no output is taken away.

## Stops

STOP, a lost heartbeat, a silent link (200ms), a firmware update and the stop of
the bank end the polling in the pass that sees them. The pin is an input before
the pass goes on. The page reads `STOPPED`, holds the port, and every value is
unknown. Nothing starts again by itself: the panel sends RESUME once the stop is
released. A search that was cut has no sensor, and RESUME is refused with
`NOT_OPEN`.

A wrong check byte, a cut answer and a silent sensor are counted. They stop
nothing and switch nothing off.

## Values

- One answer of S.Port carries one value. A reading is a current and a voltage
  that both came since the reading before it. A sensor that sends the two in
  turn gives a reading every 24ms.
- A value is measured while it is 300ms old or younger. After that its flag is
  clear, its register reads 0 and its age 65535: it is unknown, not 0.
- An answer without a new value leaves the age running.
- A sensor can send several currents or voltages. The one with the lowest data
  ID counts.
- The interval registers cover the last 5s. The longest one includes the time
  since the newest reading.
- No source names a data ID for a charge in mAh. `MAH` reads 0 and its flag is
  clear.

## Registers

`BUSTEL_CTL`, read. Counts and times stop at 65535.

| Register | Name | Meaning |
|---|---|---|
| 0 | `STATE` | 0 free, 1 polls one sensor, 2 search, 3 `IDLE`, 4 `STOPPED`, 5 `NOT_BACK` |
| 1 | `SEQ` | the last `SEQ` taken |
| 2 | `OP` | the last operation that started |
| 3 | `RESULT` | low byte the result of that operation, high byte why the last command started nothing |
| 4 | `PIN` | the GPIO held; 0xFF for none |
| 5 | `PORT` | the programming port held; 0xFF for none |
| 6 | `BUS` | the bus; 0xFF for none |
| 7 | `ID` | the sensor polled; 0xFF for none |
| 8, 9 | `FOUND` | the last search: bit n for ID n, low word first |
| 10 | `POLLS` | polls since OPEN, SEARCH or RESUME |
| 11 | `ANSWERS` | whole answers with a right check byte |
| 12 | `BAD` | answers with a wrong check byte, stop bit, stuffing or length |
| 13 | `SILENT` | polls nothing answered |
| 14 | `T_MS` | ms in this state |
| 15 | `ERR_PPM` | the line's bit time error |

Results: 1 done, 2 `NO_ROOM`, 3 cut by a stop, 4 `NOT_BACK`. Refusals: 1 `BUSY`,
2 `TARGET`, 3 `HELD`, 4 `UNSAFE`, 5 `NOT_OPEN`, 6 `NO_PIN`, 7 `BUS`, 8 `ID`.

`BUSTEL_CTL`, write: registers 0 to 3 in one frame, `CMD`, `SEQ`, `PORT` and
`SENSOR`, with the bus in its high byte and the ID in its low byte. `SEQ` is the last one plus 1. The frame last taken, sent again, is
acknowledged and done once. Another `SEQ` is refused with `BAD_VALUE`.

`BUSTEL_DATA`, read only:

| Register | Name | Meaning |
|---|---|---|
| 0 | `SEQ` | readings, modulo 65536 |
| 1 | `FLAGS` | bit 0 `VOLT` is measured, bit 1 `CURR`, bit 2 `MAH` |
| 2 | `VOLT` | 10mV |
| 3 | `CURR` | 10mA, signed |
| 4 | `V_AGE` | age of the voltage, ms; 65535 unknown |
| 5 | `A_AGE` | age of the current, ms; 65535 unknown |
| 6 | `IV_MIN` | shortest interval between readings, ms |
| 7 | `IV_MEAN` | mean interval, ms |
| 8 | `IV_MAX` | longest interval, ms |
| 9 | `IV_N` | intervals the three stand for |
| 10 | `ID` | the sensor; 0xFF for none |
| 11 | `MAH` | the sensor's own charge count |
| 12 to 15 | | read 0 |

## The panel's side

SETUP > SENSORS > BUS SENSOR sets the port and the sensor
([the screen](Screens-setup.md#sensors-the-bus-sensor)). The panel reads the
state every 200ms and the values every 50ms, one exchange in a pass of 5ms at
most. It adds the time since the read to an age: a value is unknown over 300ms
with the link down as well. A stop on the panel writes STOP; once no stop is
latched, the panel writes RESUME. A refusal and NO ROOM are tried again every
1000ms. An IOmcu without the capability bit is asked nothing.

## Not measured

- The delay from a poll to the answer, and the level of the wire while nobody
  sends.
- Whether a sensor sends its values in turn, and how often it measures.
- The current PROG 5V gives a sensor.
