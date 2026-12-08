# The bench logic analyser

<sub>**English** · [Deutsch](LogicAnalyser-de.md)</sub>

The bench logic analyser (LA) records up to 4 signal lines on the IOmcu,
the RP2350 board. It sits passively on a line, for example between a
vendor's servo programmer and the servo, and drives none of its pins.

The core of the LA is the module `protocols/la/`
([README](https://github.com/subtilitas/rcbench/blob/main/protocols/la/README.md)).
It checks a capture request, defines the capture formats, and evaluates
the trigger. Its PIO (programmable input/output) programs for edge and
raw mode and their driver are in `protocols/la/rp2350/`. The core, the
programs, the capture session and the console words run in the host suite
(`test_la_cfg`, `test_la_trig`, `test_la_pio`, `test_la_console`).

Every IOmcu image, released ones included, holds the capture session:
boards 1 and 2 load the PIO programs, board 3 reads the pass-through
capture's ring. The bench console build (`IOMCU_CONSOLE`) starts a
capture with `la arm` ([Console commands](#console-commands)). In a
released image no screen and no link page starts one.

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

The board tables allow 96KiB (98,304B) on boards 1 and 2 and 32KiB on
board 3. Each image gives the capture a block of RAM it shares with the
phase tap's ring ([Shared RAM](#shared-ram)), sized to leave room for the
heap and for the next step of the `.bss` section's alignment (16KiB on
boards 1 and 2, 32KiB on board 3):

| Image | Buffer | Edge | Edge with a UART trigger | Raw, 1 to 4 pins | Raw, 5 to 8 pins | RAM free after the 2KiB heap |
|---|---|---|---|---|---|---|
| Boards 1 and 2, released | 80KiB (81,920B) | 16,384 events | 8,192 events | 163,840 samples | 81,920 samples | 42,276B |
| Boards 1 and 2, console build | 64KiB (65,536B) | 13,107 events | 8,192 events | 131,072 samples | 65,536 samples | 16,204B |
| Board 3, released | 24KiB (24,576B) | 3,072 events | 3,072 events | none | none | 6,196B |

- Edge: 5B an event, a 32-bit stamp and an 8-bit state; on board 3 8B,
  a 32-bit state.
- A UART trigger runs the capture in a ring of a power of two, at most
  8,192 events. Board 3 copies its events into its 24KiB buffer as a ring
  of 3,072.
- Raw: 4 bits a sample for a span of 1 to 4 pins, 1B for 5 to 8 pins.
- Stamps count 1us.
- The edge mode's staging ring on boards 1 and 2 takes 8KiB of the same
  block, after the buffer
  ([The capture on the IOmcu](#the-capture-on-the-iomcu)).
- Before the LA the released images of boards 1 and 2 had 132,924B free and
  board 3 47,684B.
- The console build of board 3 does not link: before the LA its RAM had
  5,444B free, and the LA's code moves `.bss` up one 32KiB step.

## Shared RAM

The capture buffer is one block of RAM (`firmware/iomcu/src/ram_arena.c`)
that the LA and the phase tap's capture lease, one at a time
(`shared/outputs/ram_lease.c`). The phase tap's 16KiB ring sits at the
block's start, on its 16KiB boundary.

- The LA takes the block at `la arm` and keeps it, the data of a finished
  capture included, until `la clear`.
- While the phase tap's capture runs, `la arm` is refused with
  `err la: RAM in use by TONE`. A TONE set-up saved with the tap enabled
  starts the capture at boot and takes the block first.
- While the LA holds the block, a write to the TONE page that starts the
  capture is refused with BUSY and the page keeps its old set-up; the
  console build also says `err tone: RAM in use by LA`. `la clear` gives
  the block back.
- No other buffer shares the block. The programming sessions' line
  buffers are live while the LA watches their pins. The update's state
  and the BUY work space are needed on a trial image whatever else runs,
  since a phase tap started from a saved set-up could otherwise hold the
  block when BUY is due. Board 3's pass-through rings run in every state
  and are the LA's source there.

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

## The capture on the IOmcu

`firmware/iomcu/src/iomcu_la.c` runs the session of
`protocols/la/la_run.c` once a main-loop pass, after the arming decision.

`la arm` is refused:

- while a capture runs;
- while the bank is ARMED, while an ARM request waits, and during an
  update session or a trial image;
- on every refusal of the check above;
- while the phase tap's capture holds the shared RAM
  (`err la: RAM in use by TONE`, [Shared RAM](#shared-ram));
- when no PIO block has a free state machine and room for the program,
  or no DMA (direct memory access) channel is free. A programming session
  or bound DShot slots can fill every block.

Pins:

- A pin the bench holds is watched. The LA neither takes nor writes it,
  and the `pull` option does not apply to it. A pin is held when a page
  reserves it, a slot names it, its function is neither SIO nor none, or
  its direction is output.
- Every other selected pin on boards 1 and 2 is taken: its pad becomes a
  plain SIO input with the pull asked for, and the pages refuse it until
  the capture ends.
- Each pass checks every taken pin. A pin found with another function,
  its output enable on or its output enable overridden ends the capture
  with `end=pin`. That pin is not set back: it has another owner.
- At the end every other taken pin returns to its IO_BANK0 control word,
  its PADS_BANK0 word and its output latch as saved at `la arm`. An
  isolated pad is isolated again.
- Board 3 takes no pin. The pass-through capture reads every pin of
  GPIO 16 to 33 in every state.

The end:

| End | Cause |
|---|---|
| `full` | the buffer is full; with a trigger the CPU evaluates, the share after the trigger is recorded |
| `stop` | `la stop` |
| `armed` | an ARM request: the capture ends in the same pass and its data is kept |
| `timeout` | the timeout from `la arm` |
| `pin` | a taken pin found driving |

STOP and the failsafe leave the capture running: the LA drives nothing.
The capture counts them (`offs`).

Edge mode on boards 1 and 2 writes into a staging ring of 1,024 events,
8KiB, and each pass copies it into the buffer. The ring covers a
pass of 250us at 4.1 million edges a second and a 42ms flash window at
24,381 edges a second. A copy that falls a whole ring behind counts one
`overflow` and goes on at the newest event; the events in between are
lost. A state the program drops on a full FIFO counts one `dropped` for
the pass that sees it. Board 3 copies the pass-through ring's 8,192
events into its buffer the same way; its FIFO's stall flag belongs
to the pass-through and is not counted.

A UART trigger fires at the last byte's stop bit. The events from the
first byte's start bit to that stop bit count against the share after the
trigger, so a share after the trigger smaller than those events keeps
fewer events before it.

The data stays in IOmcu RAM until the next `la arm`, `la clear` or a
restart. `la_run_read()` gives it as one byte stream, oldest event first:

- edge mode: the stamps, 32 bits little-endian each, then the states, 8
  bits each, 32 bits little-endian on board 3;
- raw mode: the samples as the raw layout above packs them.

After the end the IOmcu computes the CRC-32 (IEEE 802.3) of the stream,
512B a pass, and then reports the end.

## Console commands

The words are in the bench console build only (`IOMCU_CONSOLE`), on USB
or through the panel's CONSOLE page
([The bench console](BenchConsole.md#the-logic-analyser)).

| Command | Does |
|---|---|
| `la` | the state: idle, running or done, with its counts |
| `la pins` | every pin of the board's table: `free`, `held <owner>`, `blind <owner>` (input off), `busy <owner>` (a bus in use), `reserved <why>`, `adc` |
| `la arm <gpio>[,<gpio>...] [edge\|raw] [rate=<Hz>] [trig=none\|edge\|level:<gpio>:0\|1\|uart:<gpio>:<baud>:<hex>] [pre=<0..90>%] [pull=none\|up\|down] [timeout=<ms>]` | checks, takes the pins, starts |
| `la stop` | ends the capture and keeps its data |
| `la clear` | drops the data |
| `la dump [<first> <count>]` | the byte stream in hex, 32B a line with its offset; `<first>` and `<count>` in bytes |

`la arm` takes decimal numbers or hexadecimal after `0x`. Its defaults are
edge mode, the first-edge trigger, 10% before the trigger, no pull and
10,000ms. `la pins` and `la dump` write their lines while the console's
output has 100B free, at most 8 a pass.

```
la armed mode=edge pins=13,14 span=13-14 buf=65536B max_events=13107 res=1us trig=edge pre=0% pull=none timeout=10000ms watch=13
la trig t=4020 event=2
la done end=full events=13107 dur_us=2840112 dropped=0 overflow=0 offs=0 crc=0x1C2D3E4F
la running mode=raw pins=13,14 samples=64 dur_us=830 trig=0
la pin 13 held PROG port
la dump 000000 0403020105030201060302010703020108030201090302010A0302010B030201
la dump end bytes=65535
err la: the bank is ARMED
err la: span 7-13 holds gpio 8 on the CAN SPI
err la: no PIO block free
```

- `pre=` in `la armed` is the share before the trigger the capture keeps:
  0% unless the CPU evaluates the trigger in a ring (a UART trigger, or
  any trigger on board 3).
- `watch=` names the selected pins the bench holds.
- `la trig` gives the trigger's stamp less the stamp at `la arm` in
  microseconds, and its event in the record. In raw mode it is the pass
  that saw the first sample.
- `la done` follows the end once the CRC is computed. `lost=` names a pin
  found driving.

