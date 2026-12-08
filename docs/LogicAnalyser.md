# The bench logic analyser

<sub>**English** · [Deutsch](LogicAnalyser-de.md)</sub>

The bench logic analyser (LA) records up to 4 signal lines on the IOmcu,
the RP2350 board. It sits passively on a line, for example between a
vendor's servo programmer and the servo, and drives none of its pins.

The core of the LA is the module `protocols/la/`
([README](https://github.com/subtilitas/rcbench/blob/main/protocols/la/README.md)).
It checks a capture request, defines the capture formats, and evaluates
the trigger. Its PIO (programmable input/output) programs for edge and
raw mode are in `protocols/la/rp2350/`. All of it runs in the host suite
(`test_la_cfg`, `test_la_trig`, `test_la_pio`). The images of boards 1
and 2 assemble the programs, and no driver loads them: no firmware image
runs a capture, and no console command or screen starts one.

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

## PIO programs

Boards 1 and 2 run a capture on one PIO state machine. The span is the
state machine's IN pin group: IN_BASE is the lowest pin, and the
RP2350's IN_COUNT is the span's width, so pins above the span read 0.
No program drives a pin or sets a pin direction.

| Program | Mode | Words | DMA (direct memory access) channels |
|---|---|---|---|
| `la_edge` (`la_edge.pio`) | edge | 9 | 2: the state, then the stamp chained to it |
| `la_raw4` (`la_raw.pio`) | raw, span of 1 to 4 pins | 8 | 1 |
| `la_raw8` (`la_raw.pio`) | raw, span of 5 to 8 pins | 8 | 1 |

The entry point names the trigger:

| Entry | Edge mode | Raw mode |
|---|---|---|
| `start` | no trigger and first edge: event 0 is pushed at once, then every change | no trigger: sample 0 at once |
| `high`, `low` | level: `wait jmppin` holds every push until the JMP pin, the trigger's pin, is at the level | level: sample 0 one divided cycle after the wait ends (`high` 2 cycles, a jump between) |
| `edge` | none | first edge: the span is read every 3 divided cycles until it differs from the start |

Edge mode:

- The loop reads the span every 2 cycles (13.3ns at 150MHz). A pulse of 2
  cycles or more is seen. A pulse of 1 cycle (6.7ns) is seen at every
  second phase.
- A change is pushed 2 to 3 cycles after the pin moves, the input
  synchroniser's 2 cycles included. The push takes 3 more cycles; a pin
  that moves again inside those 5 cycles is seen at the next read, in the
  state it has then.
- The first-edge trigger needs no wait in the program: the CPU finds the
  first change of a selected pin in the stream. A change of an
  unselected pin in the span is recorded before it.
- The RX FIFO (first in, first out) holds 4 states, 8 when joined. When
  it is full a state is dropped and FDEBUG.RXSTALL is set.

Raw mode:

- `in pins` runs once every n cycles, n the whole clock divider from 6 to
  65,535 (25MHz to 2,289Hz). The input shift register shifts right and
  pushes at 32 bits, so a word in memory holds the samples in the order
  of the raw layout above.
- The first-edge trigger reads the whole span at the divided rate: a
  level that lasts less than 3 sample periods can be missed, and a change
  of an unselected pin in the span starts the record.

## Stamps

Edge stamps count TIMER0's 1us. The chained DMA channel reads the timer
after the state, so a stamp lags its edge by the push path and the DMA:

| Path | Cycles at 150MHz |
|---|---|
| synchroniser and read | 2 to 3 |
| push | 4 |
| DMA chain, per event | not measured (station measurement S3) |
| events queued ahead in the RX FIFO | up to 3 x the DMA chain |

In the host model a DMA chain of up to 32 cycles an event keeps every
stamp within 1 tick (1us) of its edge, bursts that fill the FIFO
included. TIMER1 counting clk_ref (12MHz) would give 83.3ns ticks; a
16-cycle DMA chain already puts an isolated edge's stamp 2 ticks late, so
the finer tick does not hold until S3 measures the chain. At 1us the
stamps wrap after 4,295s, above the longest timeout of 600s.

## PIO and DMA budget

`tools/pio_budget.py` places the LA beside each board's boot drivers. In
SAFE with no output slot, boards 1 and 2 hold the PD mini UART (12 words,
2 state machines) and the phase tap (22 words, 1 state machine). The LA
program joins the UART in PIO2: 21 or 20 words and 3 state machines.
PIO0 stays free. Beside each programming session the LA fits as well,
with at most 6 of the 16 DMA channels in use. With 6 bidirectional DShot
slots every block is full, and the LA is refused.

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
