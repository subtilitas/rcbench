# The bench logic analyser

<sub>**English** · [Deutsch](LogicAnalyser-de.md)</sub>

The bench logic analyser (LA) records up to 4 signal lines on the IOmcu,
the RP2350 board. It sits passively on a line, for example between a
vendor's servo programmer and the servo, and drives none of its pins.

The core of the LA is the module `protocols/la/`
([README](https://github.com/subtilitas/rcbench/blob/main/protocols/la/README.md)).
It checks a capture request, defines the capture formats, and evaluates
the trigger. It runs in the host suite (`test_la_cfg`, `test_la_trig`). No
firmware image runs a capture, and no console command or screen starts
one.

## The request and its check

A request names 1 to 4 GPIO pins, a mode, a trigger, the share of the
capture before the trigger, a pull and a timeout.

| Field | Values | Default |
|---|---|---|
| Mode | edge: a stamp for every change; raw: every sample at a fixed rate | edge |
| Rate (raw) | 150MHz / n, n from 6 to 65,535: 25MHz to 2,289Hz | none |
| Trigger | none, the first edge of a selected pin, a level on one pin, a UART byte pattern | first edge |
| Pre-trigger share | 0 to 90% | 10% |
| Pull | none, up, down | none |
| Timeout | 1 to 600,000ms | 10,000ms |

A pin the bench holds, such as a programming port during a KST session or
the PD mini's UART, is allowed. The LA watches it and the bench keeps
driving it. The check names these pins as watched.

The check refuses:

- a pin the board does not bring out, an ADC (analog-to-digital
  converter) pin, and on the rbmod carrier a pin without a connector;
- the CAN (Controller Area Network) controller's SPI (Serial Peripheral
  Interface) and INT on GPIO 8 to 12, the sensor bus, and a bus the
  firmware names busy at arming: their edges would flood the buffer;
- a pin whose input is off, such as a plain DShot or PPM pad, which reads
  0;
- a span wider than 8 pins, and a span that holds a pin of the line
  above.

The span is the run of pins from the lowest selected pin to the highest.
The capture reads every pin in it. Unselected pins in the span, such as
the heartbeat on GPIO 3, are recorded as well.

## Pins per board

| Board | Selectable | Refused |
|---|---|---|
| 1, RP2350-CAN module | GPIO 0 to 7, 13 to 22 | 8 to 12 CAN SPI; 23 to 25 not on the header; 26 to 29 ADC |
| 2, rbmod carrier | J1 GPIO 13, 14, 15, 0; J2 GPIO 2, 4, 5, 1; J3 GPIO 3; J4 GPIO 18, 19; J6 GPIO 7, 6; J9 GPIO 22 | 20, 21 no connector; 8 to 12 CAN SPI; 16, 17 sensor bus; 26 to 29 ADC |
| 3, remote servo node | GPIO 16 to 33, the pass-through capture's pins | 4, 5 sensor bus; 40 to 47 ADC; every other pin |

The remote servo node has no LA program of its own. It reads the
pass-through capture's ring and takes edge mode only.

## Capacity

Boards 1 and 2 hold 96KiB (98,304B) for a capture.

| Mode | Unit | Capacity |
|---|---|---|
| Edge | 5B an event: a 32-bit stamp, an 8-bit state | 19,660 events |
| Edge with a UART trigger | 5B an event, in a ring of a power of two | 8,192 events |
| Raw, span of 1 to 4 pins | 4 bits a sample | 196,608 samples |
| Raw, span of 5 to 8 pins | 1B a sample | 98,304 samples |

The remote servo node holds 4,096 events of 8B (32KiB). Stamps count 1us.

## Formats

- Edge layout: n stamps (32 bits each) at offset 0, then n states (8 bits
  each) at offset 4n. Bit k of a state is pin span_base + k.
- Event 0 holds the state of the span at the start. Every further event
  holds the state after a change.
- Raw layout, span of 1 to 4 pins: sample k is in byte k / 2, in the low
  nibble for even k and the high nibble for odd k. Span of 5 to 8 pins: 1
  byte a sample.

The header `protocols/la/include/la_fmt.h` defines these layouts for
every reader.

## Triggers

| Trigger | Fires on |
|---|---|
| none | event 0 |
| first edge | the first event in which a selected pin differs from event 0 |
| level | the first event with the pin at the level, event 0 included |
| UART pattern | the last byte of 1 to 8 bytes, 8N1, at 300 baud up to a bit of 4 stamp ticks (250,000 baud at 1us) |

The UART trigger names the fall of the first pattern byte's start bit as
its event. A byte with a low stop bit is a framing error: the byte is
dropped and no pattern runs through it. The decoder samples each bit in
its middle. A sender 3% off decodes; at 6% the stop bit's or data bit 7's
sample falls into the neighbouring bit.

The share before the trigger applies when the capture runs as a ring
until the CPU sees the trigger: the UART trigger, and every trigger on the
remote servo node. Otherwise the record starts at the trigger.

## The capture file

`shared/la_sr` writes a capture as a sigrok session file (`.sr`, srzip
version 2). PulseView opens it, and sigrok-cli reads it with `-i`. No
panel code calls the writer.

| Entry | Content |
|---|---|
| `version` | `2` |
| `metadata` | sample rate, the probes and their names, `unitsize=1` |
| `logic-1-1`, `logic-1-2`, ... | the samples, 1 byte each, 4MiB a chunk; bit 0 is probe 1, bit 7 is probe 8 |

- Probes: 1 to 8. A probe name is 1 to 31 printable ASCII characters: no
  backslash, no leading or trailing space. Example: `GP13 J1.2`.
- The chunks are deflated through a compressor callback, or stored.
  `version` and `metadata` are stored.
- Raw mode writes every sample as captured. With 1 to 4 pins, each 4-bit
  sample becomes 1 byte.
- Edge mode expands its stamps to samples at the stamp rate: 1MHz for 1us
  stamps, 12MHz for 83.3ns stamps. Sample i holds the levels after every
  edge up to and including that sample's tick.
- A file holds at most 64MiB of samples: 67.1s at 1MHz, 5.59s at 12MHz. A
  longer edge capture is written at the stamp rate divided by the smallest
  divisor of the rate that fits within 64MiB and keeps every edge on its
  own sample (`la_sr_edge_divisor()`): 6MHz for a 12MHz capture of up to
  11.2s. A capture whose edges are too close for any such divisor is
  refused.
- A capture with no samples writes a file with one empty chunk.
  sigrok-cli reads it as 0 samples.

```bash
sigrok-cli -i LA001.SR -P uart:rx=GP13:baudrate=19200 -A uart=rx-data
```

Code: `shared/la_sr/include/la_sr.h`. Tests: `test/host/test_la_sr.c`,
`test/host/check_la_sr.py`.
