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

The capture runs in an IOmcu image of its own, the LA image
`rcbench-iomcu-la`, on boards 1 and 2
([The LA image](#the-la-image)). The normal IOmcu images hold no LA
code. The LA image's console build (`IOMCU_CONSOLE`) starts a capture
with `la arm` ([Console commands](#console-commands)). The panel installs
the LA image, starts a capture and saves it to the card on SETUP > IOMCU
([The panel](#the-panel)).

## The LA image

The LA image carries the link, the IOmcu's firmware update and the LA.
It has no output, no programming port, no supply, no sensor bus and no
phase tap. Every pin stays in its reset state until a capture takes it as
an input. Its RAM goes to the capture buffer: 408KiB.

| Board | Image | `.bin` | Buffer | RAM free (heap aside) |
|---|---|---|---|---|
| 1, RP2350-CAN module | `rcbench-iomcu-la` | 65,404B | 408KiB (417,792B) | 11,216B |
| 2, rbmod carrier | `rcbench-iomcu-rbmod-la` | 65,404B | 408KiB (417,792B) | 11,216B |
| 1, console build | `rcbench-iomcu-la` (`IOMCU_CONSOLE=ON`) | 85,476B | 384KiB (393,216B) | 11,516B |
| 3, servo node | none | | | |

The sizes are those of ARM GNU Toolchain 14.2 with pico-sdk 2.3.0. The
build of boards 1 and 2 (`firmware/iomcu/cmake/la_image.cmake`) makes the
LA image beside the normal one, with the same board, link, flash layout
and version. Board 3 has no LA image: its normal image's pass-through
capture holds the pins an LA would watch there.

On the link the LA image answers IDENTITY, STATUS, CONTROL, the two
update pages, LA_CTL and LA_DATA ([The link pages](#the-link-pages)), and
in the console build CONSOLE:

- IDENTITY: the capabilities bitmap is `LINK_CAP_LA_IMAGE` (bit 10)
  alone. The board register names the board as the normal image does,
  so the panel knows which normal image goes back.
- STATUS: state IDLE, or FAILSAFE after the link went silent; the faults
  LINK_SILENT and WATCHDOG.
- CONTROL: CLEAR leaves the failsafe. Every non-zero ARM is refused with
  NOT_ARMED, and it ends a running capture with `end=armed`.
- Every other page is refused with BAD_PAGE.

The panel installs the LA image through the IOmcu update pages like any
IOmcu image ([Firmware update over the link](Link.md#firmware-update-over-the-link)),
and goes back to the normal image the same way. It embeds both LA
images, 65,404B each, as it embeds the normal ones, and the release
builds them into the panel image. SETUP > IOMCU holds the 2s holds that
switch, and while the LA image runs the panel offers no output screen
([The panel](#the-panel)).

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

A pin with another function or its output on is allowed. The LA watches
it and does not touch it. The check names these pins as watched. In the
LA image nothing else holds a pin, apart from the link's TX and RX in a
build with the UART transport, which the check refuses as busy.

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
| 2, rbmod carrier | J1 GPIO 0, 13, 14, 15 (V1: 15, 0, 13, 14); J2 GPIO 5, 4, 2, 1; J3 GPIO 3; J4 GPIO 18, 19; J6 GPIO 7, 6; J9 GPIO 22 | 20, 21 no connector; 8 to 12 CAN SPI; 16, 17 sensor bus; 26 to 29 ADC |
| 3, servo node | no LA image | |

The rbmod carrier's sensor bus (J5, GPIO 16 and 17) stays refused in the
LA image, which does not run the bus. The pin table also has a row for
the servo node, which reads the pass-through capture's ring
(GPIO 16 to 33, edge mode only); no image uses it.

## Capacity

The board tables of boards 1 and 2 give 408KiB (417,792B,
`LA_BUF_MODULE` in `la_cfg.h`), the LA image's buffer. The console build
gives 384KiB; the session plans with the buffer it is given.

| Image | Buffer | Edge | Edge with a UART trigger | Raw, 1 to 4 pins | Raw, 5 to 8 pins |
|---|---|---|---|---|---|
| LA image | 408KiB (417,792B) | 83,558 events | 8,192 events | 835,584 samples | 417,792 samples |
| LA image, console build | 384KiB (393,216B) | 78,643 events | 8,192 events | 786,432 samples | 393,216 samples |

- Edge: 5B an event, a 32-bit stamp and an 8-bit state.
- A UART trigger runs the capture in a ring of a power of two, at most
  8,192 events.
- Raw: 4 bits a sample for a span of 1 to 4 pins, 1B for 5 to 8 pins. At
  25MHz the LA image's buffer holds 33.4ms of 1 to 4 pins and 16.7ms of
  5 to 8 pins.
- Stamps count 1us.
- The edge mode's staging ring takes 8KiB beside the buffer
  ([The capture on the IOmcu](#the-capture-on-the-iomcu)).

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
until the CPU sees the trigger: the UART trigger. Otherwise the record starts at the trigger.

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

In the LA image the LA is the only user of the 3 PIO blocks and the 16
DMA channels: one state machine, its program of 8 or 9 words, and 1 or 2
channels. `tools/pio_budget.py` holds each mode to that: in its model
the program lands in PIO2 (9 or 8 of 32 words, 1 state machine) with 1
or 2 of the 16 DMA channels.

## The link pages

From link protocol 4.43 the LA image serves two pages for the LA
([The logic analyser pages](Link.md#the-logic-analyser-pages)). The
normal images do not have them and refuse both with BAD_PAGE.

| Page | Does |
|---|---|
| LA_CTL (0x46) | the capture's state, format, span, rate, count, trigger, length, CRC-32 and number; ARM, STOP and CLEAR as a numbered command, ARM with the request staged beside it |
| LA_DATA (0x47) | the capture held, 62B a block: a 408KiB capture is 6,739 blocks |

- ARM is refused while CONTROL's ARM is non-zero and during an update
  session or a trial image.
- A non-zero ARM on CONTROL ends a capture at once. The data up to that
  point is kept, and the end reason reads ARMED.
- STOP ends a capture and keeps its data. CLEAR drops it. The data stays
  in the IOmcu's RAM until the next ARM, a CLEAR or a restart.
- The panel fetches a capture a block at a time and checks it against its
  CRC-32 (`shared/outputs/la_xfer.c`). A lost transaction is asked for
  again; a lost link resumes from the last good block.

The pages talk to the capture through `la_src_t`
(`shared/outputs/include/la_page.h`): its state, a read of the capture's
bytes at an offset, and arm, stop and clear. In the LA image
`firmware/iomcu/src/iomcu_la.c` connects them to the session that
`la_hw.c` runs. The upload's rate is not measured; the estimate is 15.5
to 45kB/s, 9.3 to 27s for 408KiB.

## The capture on the IOmcu

`firmware/iomcu/src/la_hw.c` runs the session of
`protocols/la/la_run.c` once a pass of the LA image's main loop
(`firmware/iomcu/src/la_main.c`).

`la arm` is refused:

- while a capture runs;
- during an update session or a trial image;
- on every refusal of the check above;
- when no PIO block has a free state machine and room for the program,
  or no DMA (direct memory access) channel is free. In the LA image
  nothing else takes them.

Pins:

- A held pin is watched. The LA neither takes nor writes it, and the
  `pull` option does not apply to it. A pin is held when its function is
  neither SIO nor none, or its direction is output.
- Every other selected pin is taken: its pad becomes a plain SIO input
  with the pull asked for.
- Each pass checks every taken pin. A pin found with another function,
  its output enable on or its output enable overridden ends the capture
  with `end=pin`. That pin is not set back: it has another owner.
- At the end every other taken pin returns to its IO_BANK0 control word,
  its PADS_BANK0 word and its output latch as saved at `la arm`. An
  isolated pad is isolated again.

The end:

| End | Cause |
|---|---|
| `full` | the buffer is full; with a trigger the CPU evaluates, the share after the trigger is recorded |
| `stop` | `la stop` |
| `armed` | a non-zero ARM written to CONTROL: the capture ends in the same pass and its data is kept |
| `timeout` | the timeout from `la arm` |
| `pin` | a taken pin found driving |

The link's failsafe leaves the capture running: the LA drives nothing.
The capture counts it (`offs`).

Edge mode writes into a staging ring of 1,024 events,
8KiB, and each pass copies it into the buffer. The ring covers a
pass of 250us at 4.1 million edges a second and a 42ms flash window at
24,381 edges a second. A copy that falls a whole ring behind counts one
`overflow` and goes on at the newest event; the events in between are
lost. A pass that finds a state lost, dropped by the program on a full
FIFO or behind a DMA channel's bus error, counts one `dropped`.

Every loss, a lap or a drop, ends the same way for a UART trigger: it
drops the byte it was decoding and the pattern bytes it had seen, and
decodes on from the newest state's level. A trigger that fired on the
events of a copy that lapped is taken back. After a drop the gap can lie
anywhere in the events of that pass and the next, so the trigger only
counts those events and does not decode them. The other triggers need
none of this: a lost state hides a change and cannot make a first edge
or a level that was not there.

A UART trigger fires at the last byte's stop bit. The events from the
first byte's start bit to that stop bit count against the share after the
trigger, so a share after the trigger smaller than those events keeps
fewer events before it.

The data stays in IOmcu RAM until the next `la arm`, `la clear` or a
restart. `la_run_read()` gives it as one byte stream, oldest event first:

- edge mode: the stamps, 32 bits little-endian each, then the states, 8
  bits each;
- raw mode: the samples as the raw layout above packs them.

After the end the IOmcu computes the CRC-32 (IEEE 802.3) of the stream,
512B a pass, and then reports the end.

## Console commands

The words are in the LA image's console build only (`IOMCU_CONSOLE`), on
USB or through the panel's CONSOLE page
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
la armed mode=edge pins=13,14 span=13-14 buf=393216B max_events=78643 res=1us trig=edge pre=0% pull=none timeout=10000ms
la trig t=4020 event=2
la done end=full events=78643 dur_us=2840112 dropped=0 overflow=0 offs=0 crc=0x1C2D3E4F
la running mode=raw pins=13,14 samples=64 dur_us=830 trig=0
la pin 9 reserved CAN SPI
la dump 000000 0403020105030201060302010703020108030201090302010A0302010B030201
la dump end bytes=393215
err la: an update or a trial image holds the bank
err la: span 7-13 holds gpio 8 on the CAN SPI
err la: no PIO block free
```

- `pre=` in `la armed` is the share before the trigger the capture keeps:
  0% unless the CPU evaluates the trigger in a ring (a UART trigger).
- `watch=` names the selected pins that are held.
- `la trig` gives the trigger's stamp less the stamp at `la arm` in
  microseconds, and its event in the record. In raw mode it is the pass
  that saw the first sample.
- `la done` follows the end once the CRC is computed. `lost=` names a pin
  found driving.

## The capture file

`shared/la_sr` writes a capture as a sigrok session file (`.sr`, srzip
version 2). PulseView opens it, and sigrok-cli reads it with `-i`. The
panel writes it through `shared/la_sr/la_sr_cap.c`, which turns a capture's
edge or raw layout into the file's samples ([The panel](#the-panel)).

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

## The panel

The panel carries the LA images of both boards, `rcbench-iomcu-la` and
`rcbench-iomcu-rbmod-la`, 65,404B each, beside the normal ones. SETUP >
IOMCU switches between them through the IOmcu update, and starts, stops
and saves a capture
([IOMCU](https://github.com/subtilitas/rcbench/blob/main/help/content/en/setup.md#iomcu)).

![IOMCU on the LA image, a capture saved](img/iomcu-la.png)

While the LA image answers (IDENTITY's `LINK_CAP_LA_IMAGE`):

- the poll reads LA_CTL every 50ms in place of the bench page;
- the link-up edge asks nothing of the output, sensor, supply and
  programmer pages;
- MOTOR & ESC, SERVO, OUTPUTS, SUPPLY and the instruments stay shut, and
  the band's mode chip reads `LA`.

ARM on IOMCU arms one pin in edge mode or raw mode at 1MHz, with `la arm`'s
other defaults. Every other setting needs the LA image's console.

### Saving a capture

SAVE TO CARD, or `la get` on the console of a panel built with
`RCBENCH_PANEL_CONSOLE`, saves the capture held:

1. The control task fetches it into PSRAM (pseudo-static RAM), 15ms of
   each pass (`shared/la_sr/la_get.c`). A link that goes down holds the
   fetch; it resumes from the last good block. A wait over 15,000ms or a
   9th loss ends it. ARM ends it.
2. The task `lasave` writes `BENCH/LA/LAnnn.SR` and `BENCH/LA/LAnnn.TXT`
   (`shared/la_sr/la_save.c`), deflated with the ROM's miniz `tdefl`. nnn
   is the highest number in the folder plus 1, 001 to 999. Each file is
   written as `.NEW` and renamed; a sidecar that fails deletes its `.SR`.
3. The probes are named `GP<gpio>`. Edge mode writes at the stamp rate or
   a divisor of it ([The capture file](#the-capture-file)). A change of
   unselected pins only is dropped; changes on one stamp are merged, the
   later level standing.

| Refusal on the screen | Cause |
|---|---|
| `NO CARD` | no card is mounted |
| `NO CAPTURE HELD: START ONE FIRST` | LA_CTL reports no capture held |
| `CARD OR BENCH/LA FULL: DELETE FILES IN FILES` | the card is full, or LA999 exists |
| `IOMCU LOST: CHECK THE CAN CABLE, SAVE AGAIN` | the wait or the 9th loss above |
| `THE CAPTURE CHANGED ON THE WAY: SAVE AGAIN` | the capture changed during the fetch, or its CRC-32 differs |
| `NO MEMORY ON THE PANEL: RESTART IT` | PSRAM for the capture, its edges or the deflate's 160KiB |
| `ENDED BY ARM` | ARM during the fetch |

The sidecar, edge mode:

```
file: LA007.SR
board: rbmod carrier
iomcu: 0.24.0
layout: edge
pins: GP13
stamp clock: 1000000Hz
events: 19660
trigger: event 1811
end: full
overflow: no
capture: 98300 bytes, CRC-32 0x1C2D3E4F, checked
file rate: 1000000Hz, divisor 1, samples 2840113
changes: 19660 kept, 0 of unselected pins dropped, 0 on a shared stamp
fetch: 1586 blocks, 0 asked again, 0 links lost
```

Raw mode writes `sample rate` and `samples` and no `changes` line.

The console build prints the fetch's progress and its end:

```
la get: 1586 blocks
la get: 200/1586
la saved BENCH/LA/LA007.SR bytes=412233 samples=2840113 rate=1000000Hz crc=ok
la get: refused, the card is missing
```

The fetch's and the save's times on a panel and the deflate's ratio are
not measured.

Code: `firmware/panel/main/panel_la.c`, `shared/la_sr/include/la_get.h`,
`shared/la_sr/include/la_save.h`, `shared/la_sr/include/la_sr_cap.h`.
Tests: `test/host/test_la_fetch.c`, `test/host/test_la_fmt_sr.c`,
`test/host/test_iomcu_screen.c`.
