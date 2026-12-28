# hitec

This module implements Hitec servo programming over the signal wire.
The core provides frames for both protocol families, transactions, reply
decoders and timing calculations for the PIO (programmable input/output)
pin driver. It also provides:

- a [register model](#register-model) with parameter encodings and write
  plans;
- a [session](#session) that presents entry, read, write, move and leave
  operations to the caller one step at a time;
- a [live loop](#live-loop) with position calculations and stop detection
  for a D series servo horn moved within a session.

The pin driver uses one RP2350 pin. The IOmcu's HITEC link page runs the
transactions on a programming port (`shared/outputs/hitec_port.c`; see
[The programming port for Hitec servos](../../docs/LinkHitec.md)).

| Part | Files | Depends on |
|---|---|---|
| Core | `hitec_wire.c`, `hitec_pio.c`, `hitec_pre.c`, `hitec_reg.c`, `hitec_session.c`, `hitec_live.c`, 6 headers under `include/` | C11 standard headers |
| RP2350 pin driver | `rp2350/hitec_line.pio`, `rp2350/hitec_line.c`, `rp2350/hitec_line.h` | the core; pico-sdk `hardware_pio`, `hardware_dma`, `hardware_gpio`, `hardware_clocks`, `hardware_timer` |

The wire timings below are measured on an HS-5645MG, an HS-7955TG and a
D485HW with the HPP-21 Plus and HFP-30 programmers, at a 1.4V threshold.
The documented IOmcu runs include D485HW reads and selected register
writes, and classic servo reads. The model and parameter tables below
identify the evidence for each operation. D series receive measurements
cover both the pull-up under [Line levels](#line-levels) and
[precharge sampling](#receive-by-precharge-and-sample). These observations
do not establish that every session operation or write plan works on
hardware.

## Constraints

- Plain C11. Every header has `extern "C"` guards and compiles by itself as
  C11 and as C++17 (`tools/check_protocols.py`).
  `test/host/hitec_headers.cpp` calls both parts, the precharge receiver,
  the register model and the session included, from C++11 and links
  against the C library.
- Includes `<stdint.h>`, `<stdbool.h>`, `<stddef.h>` and `<string.h>` and
  no other file outside this folder.
- No heap, no floating point, no global or static mutable state. Two lines
  on two drivers run side by side.
- A transaction (`hitec_xfer_t`) is 28 bytes, a capture
  (`hitec_capture_t`) 140 bytes, a clock 16 bytes and a run 20 bytes, with
  arm-none-eabi-gcc 14.2 (`-mcpu=cortex-m33 -mthumb -Os`) and with gcc on
  x86-64. A line (`hitec_line_t`) is 4,100 bytes with arm-none-eabi-gcc
  14.2, 3,712 of them the precharge sampler's sample buffer. An image
  (`hitec_image_t`) is 291 bytes and a plan (`hitec_plan_t`) 338 bytes on
  both; `hitec_param_set()` holds one image on its stack. A session
  (`hitec_session_t`) is 1,068 bytes, a step (`hitec_ses_step_t`) 40 bytes
  on both; `hitec_session.c` is 3,108 bytes of code with
  arm-none-eabi-gcc 14.2 at `-Os`. A judge (`hitec_live_judge_t`) is 20
  bytes and a FIND STOP search (`hitec_live_find_t`) 36 bytes on both;
  `hitec_live.c` is 1,276 bytes of code.
- Non-blocking: `start()` and `poll()` return at once. Nothing waits.

## Wire

| | Classic: HS-5xxx, HS-7xxx | D series |
|---|---|---|
| Bit rate | 19,200bit/s, 52.08us a bit | 115,200bit/s, 8.68us a bit |
| Format | 8N1, least significant bit first | 8N1, least significant bit first |
| Polarity | normal: the line idles high, a start bit is low | inverted: inside a frame the line rests low, a start bit is high |
| High level | made by the servo; with no servo the line is low | made by a pull-up; the servo has a 3kΩ pull-down (reported with another programmer, not measured here) |
| Master frame | 4 bytes `cmd p1 p2 sum`; the 4 bytes sum to 0 modulo 256 | write 7 bytes `96 ID addr 02 lo hi sum`, read 5 bytes `96 ID addr 00 sum`; `sum` is the low byte of the sum of every byte after the header |
| Reply | 2 bytes: value and `+`, `+ +`, or position high and low | 7 bytes `69 ID addr 02 lo hi sum`; a write is not answered |
| Reply start | 508 to 517us after the start of the master's last byte after reads, up to 614us after writes and after the first read of a session: inside the master's stop bit | 5.9 to 6.5ms after the end of the request (HFP-30); 5.93 to 6.52ms over 153 reads by PRECHARGE (D485HW, 2026-10-20) |
| Reply bytes | 516 to 528us start to start (10 bits are 520.8us) | back to back, 86 to 87us start to start (86.8us) |
| Master bytes | 572us start to start (HPP-21 Plus), 521us (HFP-30) | back to back |

Classic command bytes: `0x61` read EEPROM (address; value, `+`), `0x62`
write EEPROM (address, value; `+ +`), `0x64` write data memory (`+ +`),
`0x65` read position (high, low), `0x66` move (target high, low; `+ +`),
`0x67` the first command of a session (value, `+`). `0x63`, read data
memory, and the reply `-` (0x2D) to a bad sum are described for the
HS-5xxx and not seen on the wire.

On the D485HW the line also shows:

- After a request the line is high for 0.02 to 0.49ms, then low until the
  answer starts.
- In 37 of 37 answers checked in 3 captures a byte 0x00 follows the 7
  bytes of the answer back to back. The line then stays low for 110 to
  190us and goes high.
- From a high line the HFP-30 drives the line low 88us before the first
  start bit of a request.

## Transactions

A driver runs one `hitec_xfer_t` at a time:

| Kind | What the driver does |
|---|---|
| `HITEC_XFER_SEND` | the line at its idle level for `lead_us`, 1 to 8 bytes with `gap_bits` (0 to 6) idle bit times between two of them, then the receiver |
| `HITEC_XFER_LISTEN` | the receiver at once; with `answer` set, `answer_byte` goes out at the end of the stop bit of the first byte received |
| `HITEC_XFER_LEVEL` | the line held low, or high on a push-pull line, for `level_us`, then released |

The receiver runs until `window_us` of waiting for a start bit have passed
or `max_rx` bytes have come. Time inside bytes and in the answer does not
count against the window. Windows, leads and levels are 4s or shorter.

| Builder | Bytes | Gap | Lead | Window | Bytes received |
|---|---|---|---|---|---|
| `hitec_c_xfer()` | 4 | 1 bit time: 572.9us start to start | none | 1.5ms | 2 |
| `hitec_d_read_xfer()` | 5 | 0 | 88us driven low, at least (RP2350: 117.2us) | 25ms | 8: the answer and the byte 0x00 |
| `hitec_d_write_xfer()` | 7 | 0 | 88us driven low, at least (RP2350: 89.0us) | none | none |
| `hitec_listen_xfer()` | none | | | as given | as given |
| `hitec_level_xfer()` | none | | | | |

Where the receiver starts, which is time 0 of a capture:

- Classic SEND: the start of the last byte's stop bit, 9 bit times
  (468.75us) after the start of that byte. The servo's first start bit
  falls inside this stop bit, so the master does not send it.
- D series SEND: the last stop bit is sent, then one released bit time
  (`HITEC_D_SETTLE_BITS`), then the receiver starts.
- LISTEN: the start of the transaction.

A capture holds up to 16 bytes, each with its start bit's time in ns from
time 0 and a flag for a stop bit sampled at the start level. It also says
whether the count was reached, the answer went out, a stamp was not
consistent or the driver ended a stuck receiver (`overflow`), and whether
the transaction was cut (`aborted`).

## Decoders

`hitec_c_decode()` takes a classic reply with one of 3 expectations
(`hitec_c_expect_of()` gives the one of a command byte),
`hitec_d_decode()` a D series answer to a read of one address,
`hitec_listen_decode()` a listen for one byte, such as the `+` of the
classic entry, `hitec_entry_decode()` a listen for both `+` of the classic
entry in one capture. Every failed check has its own code:

| Code | Name | Condition |
|---|---|---|
| 1 | `HITEC_RX_ERR_ARG` | NULL, a capture of another family, an unknown expectation |
| 2 | `HITEC_RX_ERR_ABORTED` | the transaction was cut |
| 3 | `HITEC_RX_ERR_OVERFLOW` | the capture is not whole |
| 4 | `HITEC_RX_ERR_SILENT` | no byte |
| 5 | `HITEC_RX_ERR_EARLY` | first byte before the accept window |
| 6 | `HITEC_RX_ERR_LATE` | first byte after it |
| 7 | `HITEC_RX_ERR_NAK` | classic: `-` and nothing after it |
| 8 | `HITEC_RX_ERR_LENGTH` | fewer bytes than the reply has; classic, listen and entry: also more |
| 9 | `HITEC_RX_ERR_FRAMING` | a byte of the reply with a bad stop bit |
| 10 | `HITEC_RX_ERR_GAP` | a byte of the reply less than 9.5 or more than 15 bit times after the start of the one before |
| 11 | `HITEC_RX_ERR_ACK` | classic: no `+` where the reply has one; listen: a first byte other than the one asked for; entry: either byte |
| 12 | `HITEC_RX_ERR_HEADER` | D: not 0x69, or a length byte other than 2 |
| 13 | `HITEC_RX_ERR_ADDRESS` | D: the answer of another register |
| 14 | `HITEC_RX_ERR_SUM` | D: the sum does not fit |

| Accept window of the first byte | From | Accepted | Measured |
|---|---|---|---|
| Classic | the start of the master's last byte | 494.8us (the middle of the master's stop bit) to 1ms | 508 to 614us |
| D series | the end of the request's last stop bit | 2ms to 20ms | 5.9 to 6.5ms (HFP-30); 5.93 to 6.52ms over 153 reads by PRECHARGE (D485HW, 2026-10-20); 15.2ms is reported with another programmer |
| Classic entry, the second `+` | the start bit of the first `+` | 125ms (half the shortest measured) to 1000ms (the window a separate LISTEN gives it); `EARLY` and `LATE` outside | 250 to 267ms |

The entry decoder reports the second `+`'s distance from the first in
`value`, in whole ms, and the first byte's time in `delay_ns`.

The D decoder checks the first 7 bytes and no byte after them: the byte
0x00 the D485HW sends after its answer, and the release of the line,
which reads as a byte with a bad stop bit. It reports the ID byte and does
not check it: it reads 0x00 in every answer on the bench, and 0xFF and
0xFE are reported from a servo with ID 0.

## Register model

`hitec_reg.h` describes both register models: the servo image, parameter
table, encodings, model identification and write plans. It runs no
transactions. A session reads into an image, edits a copy called the
draft, and sends the writes in a plan. `hitec_image_forget()` marks a cell
or register as unknown when the servo may have changed its value since
the last read.

| | Classic: HS-5xxx, HS-7xxx | D series |
|---|---|---|
| Memory | 256 EEPROM cells of 8 bits; a 2-cell value high byte first | 16-bit registers at even addresses 0x00 to 0xFE, low byte first |
| Checksum | cells 0x00 to 0x1C sum to 0 modulo 256; 0x1C is the balance | none in memory |
| Full read | 100 cells: 0x00 to 0x23, the factory block 0x30 to 0x53, the name 0x60 to 0x6F, the date 0x70 to 0x73, the serial 0x80 to 0x87 (`hitec_c_read_ranges()`) | 21 registers (`hitec_d_read_list()`) |
| A write takes effect | at once; the servo answers `+ +` | in RAM; save `0x70 = 0xFFFF`, then reboot `0x46 = 1` |

### Models

`hitec_identify()` reads register 0x00 (D series) or the name cells 0x60
to 0x6F up to the first 0x00 (classic). A model not in the table takes its
series' layout.

| Model | Identified by | Layout | Source |
|---|---|---|---|
| D485HW | 0x00 = 34485 | D | read and written through the IOmcu; every HFP-30 setting captured |
| D645MW | 0x00 = 34645 | D | third-party observation only |
| other D series | any other number | D | documentation only |
| HS-5645MG | `HS5645MG` | HS-5xxx | every HPP-21 Plus setting captured |
| HS-7955TG | `HS7955` | HS-7xxx | every HPP-21 Plus setting captured |
| HS-5955TG | `HS5955TG` | HS-5xxx | all 256 cells read through the IOmcu; no write recorded |
| other `HS5...`, other `HS7...` | the name's first 3 characters | HS-5xxx, HS-7xxx | documentation only |
| any other name | | HS-5xxx | documentation only |

### Parameters

Every row of the table names its registers or cells, its encoding, its
limits, its layouts and its source (`hitec_src_t`): RCBENCH, written
through the IOmcu and read back; CAPTURED, a vendor programmer's writes
captured on the wire; READ, read from a servo with no write recorded; DOC,
documentation only. A mark refers to the measured servo of the layout: the
D485HW, the HS-5645MG, the HS-7955TG. The implementation permits writes
for every model; the interface displays the source mark to distinguish
observed behaviour from documentation-only support.

D series, encodings of the HFP-30:

| Parameter | Register | Encoding | Edit | Source |
|---|---|---|---|---|
| model | 0x00 | number | read only | READ |
| position | 0x0C | 0 to 16383, 8192 the center | read only | READ |
| ID | 0x32 | 0 to 255 | 0 to 255 | RCBENCH |
| direction | 0x5E | 0 CW, 1 CCW | mirrors 0xC2, 0xB2, 0xB0; from a raw 0x5E, 0x5E alone | CAPTURED |
| neutral, left end, right end | 0xC2, 0xB2, 0xB0 | position | 1 to 16383, left < neutral < right | CAPTURED |
| dead band | 0x4E | steps 1 to 5: 1, 4, 8, 12, 16 | 1 to 5 | CAPTURED (1 and 16; 4, 8, 12 third-party) |
| speed | 0x54 | 10% to 100% in 10% steps: 2 to 20; the factory 4095 shows 100% | 10% to 100% | CAPTURED |
| fail-safe | 0x4C | 0 limp, 1 off, 2 to 5000 a position in us | limp, off, 900 to 2100us | CAPTURED |
| soft start | 0x60 | 20% 1, 40% 3, 60% 6, 80% 8, 100% 100 | the 5 steps | CAPTURED |
| overload protection | 0x9C | off 100, 10% to 50% as 10 to 50 | off, 10% to 50% | CAPTURED |
| smart sensor | 0x6C, 0x44 | on 0 and 0; off the values of 0x8A and 0x8C | on, off | RCBENCH |
| sensitivity | 0x64 | number | read only | READ |
| 0x04, 0x22, 0x8A, 0x8C, 0xD4, 0xD6 | | number, meaning not known | read only | READ |

Classic, encodings of the HPP-21 Plus:

| Parameter | Cells | Encoding | Edit | Source |
|---|---|---|---|---|
| version | the reply to 0x67 | number | read only | READ |
| date | 0x70 to 0x73 | day, month, year high byte first | read only | READ |
| serial | 0x80 to 0x86 | 7 ASCII digits | read only | READ |
| checksum | 0x00 to 0x1C | OK, BAD | read only | CAPTURED |
| dead band | 0x02 | steps 1 to 5: 01, 04, 08, 0C, 10 | 1 to 5 | CAPTURED |
| speed | 0x06 | 10% to 100%: 01, 07, 0E, 15, 1C, 23, 2A, 31, 38, 40 | 10% to 100% | CAPTURED |
| center | 0x07, 0x08 | 0.25us: HS-5xxx stored + 2052, HS-7xxx stored + 2048 | 3600 to 8400 (900 to 2100us); sets 0x13 = 0x14 = 0x10 | CAPTURED |
| left end, right end | 0x13, 0x14 | number, unit not known; CW: right 0x13, left 0x14; CCW: left 0x13, right 0x14 | 0 to 255 | CAPTURED |
| direction | 0x1B bit 0 | 1 CW | swaps 0x13 and 0x14, 0x19 and 0x1A from 0x49 and 0x4A | CAPTURED |
| fail-safe | 0x1B bit 1 | on, off | on, off | CAPTURED |
| fail-safe position, HS-5xxx | 0x19, 0x1A | 0.25us: stored + 4 | 3600 to 8400; sets 0x1B bit 1 | CAPTURED |
| fail-safe position, HS-7xxx | 0x19, 0x1A | number, mapping not known | read only | READ |
| overload protection | HS-5xxx 0x20 with 0x21 = FF; HS-7xxx 0x21 with 0x20 = 00 | off 64, 10% to 50% as 0A to 32 | off, 10% to 50% | CAPTURED |
| resolution, HS-7xxx | 0x22 | 00 Normal; 01 and the factory 0B High | read only | CAPTURED |

A stored value that fits no encoding decodes as `HITEC_GET_RAW` with the
raw value, and the interface shows no decoded value beside it. Every
decode returns the stored value beside the decoded one. An edit of such a
parameter takes any value of the table, with its side effects; the raw
value cannot be entered by an edit, only written back by a restore. On the
bench reads this holds for the HS-5645MG's and the HS-5955TG's dead band
(02) and overload protection (0x20 = FF): an edit to dead band 2 writes
0x02 = 04 and the balance, an edit to overload protection 10% writes
0x20 = 0A and 0x21 = FF with no balance.

`hitec_param_clamp()` gives the nearest value an edit takes, a tie going
up; `hitec_param_ok()` tests one. An edit of a value equal to the decoded
one changes nothing, so a D series speed of 4095 stays 4095 when 100% is
entered.

### Write plans

`hitec_plan(from, to)` compares the writable addresses (`hitec_writable()`)
of the read image and the draft and lists the writes in order. A
difference anywhere else is not written: the position, the factory block,
the name.

- Classic: the HPP-21 Plus's settings, in its order: 0x00 to 0x06, the
  pairs 0x07/08 to 0x11/12, 0x13, 0x14, the pairs 0x15/16 to 0x19/1A,
  0x1B, 0x1D, the pairs 0x1E/1F and 0x20/21, 0x22, 0x23. A setting with a
  changed cell writes all its cells. After a setting of cells up to 0x1B
  the balance goes to 0x1C (`HITEC_STEP_C_SUM`); cells above 0x1C get none,
  as the HS-7955TG's overload protection in 0x20/0x21 shows. A read image
  with a bad checksum and no such setting gets one balance write. A
  restore of every cell is 35 cell writes and 19 balance writes.
- D series: per setting the registers the HFP-30 writes for it: direction
  0xC2, 0xB2, 0xB0, 0x4C (unchanged), 0x5E, and 0x5E alone from a read
  0x5E that is neither 0 nor 1: the servo's present direction is not
  known, so the positions are not mirrored and need not be read; overload protection 0x9C,
  0x9A = 3, 0x98 = 200; smart sensor 0x72 = 0x4E54, 0x6C, 0x44; every
  other setting its own register. A register goes out once. A plan with a
  write ends with the save and the reboot. `hitec_d_factory_plan()` is
  0x6E = 0x0F0F, save, reboot.
- `hitec_c_factory()` copies the factory block into 0x00 to 0x23 of a
  draft; the plan then writes the cells that differ, where the HPP-21 Plus
  writes all 24 settings.

| Wait after a write | Value | Source |
|---|---|---|
| D series register write | 20ms | the HFP-30's spacing |
| D series save to reboot | 100ms | the HFP-30's |
| D series reboot | 1000ms | third-party observation; the HFP-30 reads again 834.6ms after it |
| Classic write | 0ms | not measured; the HPP-21 Plus spaces two settings 121 to 128ms, with a read of 0x00 to 0x23 between them |

Not measured:

- No complete write plan from this module has documented hardware
  validation. Apart from the D series ID and smart sensor writes, the
  captured writes come from the vendor programmers.
- The HFP-30 writes a neutral or an end point after its adjust loop, with
  0x54 and 0x56 beside it; a plan writes the register alone.
- Whether a D series speed of 20 and the factory 4095 behave the same.
- The classic center's offset rests on one capture per layout; the end
  point unit; the HS-7xxx fail-safe position mapping; what a resolution
  change writes to the center.
- The fail-safe edit range of 900 to 2100us is Hitec's PWM range; the D
  series manual allows 2 to 5000us.
- ID 0 reaches every servo on the line: two D series servos on one port
  both take a plan.

## Session

`hitec_session.h` manages one servo as a state machine. It neither
accesses the wire nor reads a clock. The caller requests the next step,
runs it and returns its result. The bench programmer in
`shared/bench/hitec_prog.c` and `shared/bench/hitec_prog_write.c` uses
the session through the HITEC link page.

```c
static hitec_session_t s;               /* 1,068 bytes */
hitec_ses_step_t st;
hitec_ses_result_t r;

hitec_session_init(&s, HITEC_D, HITEC_SES_CLOCK_MS);
hitec_session_enter(&s, true, 0);       /* cycle the supply, off 0ms */

/* every pass of the caller's loop: */
switch (hitec_session_next(&s, now_ms, &st)) {
case HITEC_SES_STEP_XFER:   /* run st.xfer, decode with st.decoder */
case HITEC_SES_STEP_POWER:  /* supply off st.off_ms, on, then st.xfer */
    /* once it has ended: */
    hitec_session_feed(&s, now_ms, &r);
    break;
case HITEC_SES_STEP_WAIT:   /* nothing to run; st.wait_ms left */
    break;
case HITEC_SES_STEP_DONE:   /* hitec_session_result(&s) */
    break;
}
```

| Step | The caller | Result it feeds |
|---|---|---|
| XFER | runs `xfer` and decodes the capture with `decoder` and `dec_arg` | `run` RAN, the decoder's `rx` and `value` |
| POWER | switches the supply off for `off_ms`, on at its own set points, and runs `xfer`, a LISTEN, from the ON | as XFER |
| WAIT | nothing; `wait_ms` of the gap are left | none |
| DONE | nothing; no operation runs | none |

The decoders are 0 none, 1 `hitec_c_decode()` with the command byte, 2
`hitec_d_decode()` with the register, 3 `hitec_listen_decode()` with the
byte wanted, 4 `hitec_entry_decode()` with the byte wanted: the values of
the HITEC page's `DECODE` register (4 from link protocol 4.47). A step
that was cut (an abort, a close, a stop) is fed as CUT, one that did not
run (refused, not started, the supply refused, the link lost) as FAILED.

| Operation | Classic | D series |
|---|---|---|
| `hitec_session_enter()` | POWER: off 500ms by default, on, a LISTEN of 2,000,000us that answers the servo's `+` with `+`; a LISTEN of 1,000,000us for the servo's next `+`, measured 250 to 267ms after its first; then `67 00 00 99`, whose reply is the version | with a supply cycle: POWER with a LISTEN of 1000us that waits for nothing, then 1000ms; without one, at once. Then a read of register 0x00, the model |
| `hitec_session_read_all()` | the 100 cells of a full read | the 21 registers of a full read |
| `hitec_session_read_set()` | 1 to 256 cells | 1 to 128 even registers |
| `hitec_session_write()` | the plan from the image to the draft: per cell `62 cell value sum`, answered `+ +`, and the balance 0x1C after each setting of cells up to 0x1B; then a read of cells 0x00 to 0x23 | the plan: the writes, the save, the reboot, each a frame with no answer; then a read of the 21 registers |
| `hitec_session_run_plan()` | a plan the caller built, run the same way | the same, such as `hitec_d_factory_plan()` |
| `hitec_session_move()` | `66 high low`, the target in 0.25us (3600 to 8400), answered `+ +`; then `65 00 00`, answered with the feedback potentiometer, high byte first | a write of 0x1E, the target (0 to 6000), with no answer; then a read of 0x0C, the position |
| `hitec_session_enter_joint()` | as the entry, with one POWER whose LISTEN of 3,000,000us takes 2 bytes, answers the first with `+` and is decoded by `hitec_entry_decode()`; no second LISTEN; then `67 00 00 99` | refused (`HITEC_SES_ERR_ARG`) |
| `hitec_session_leave()` | POWER: off for the entry's off time, on, a LISTEN of 1000us with no answer | the reboot, `0x46 = 1`, then 1000ms before the next frame |

- One operation runs at a time. A read, a write, a plan and a move need a
  successful entry; a leave clears `in_mode`. The off time is 0 to
  10,000ms. A classic entry always cycles the supply. The caller must
  refuse it if the bench cannot switch the servo supply.
- Reads go in ascending address order, each address once. A full read
  starts from an empty image and keeps the classic version; a read of a
  set keeps the rest of the image.
- Gaps, counted from the result of the transaction before: 2ms after a
  classic transaction, 20ms after a D series transaction, and after a plan
  write its own wait when that is longer: 100ms after the save, 1000ms
  after the reboot; 1000ms after a D series leave. Every result starts its
  gap first, whether the step ran, was cut or was lost, since its frame
  may have reached the servo; an abort, an error or the end of an
  operation leaves it running for the next operation.
- Tries: a transaction with an answer has 3: a read, the first command, a
  classic write (sent again only when its `+ +` did not come). A D series
  write has no answer and goes once; the read-back finds one that did not
  take. The two entry LISTENs, and the one POWER of a joint entry, have 1:
  the servo sends its `+` once per power-up.
- A decoded step's code: 0 goes on; 1 (`ARG`) ends the operation with
  `HITEC_SES_ERR_STEP`, 2 (`ABORTED`) with `HITEC_SES_ERR_CUT`; 3 to 14
  are a failed try. With no try left the operation ends with
  `HITEC_SES_ERR_NO_SERVO` when the last try was 4 (`SILENT`), else with
  `HITEC_SES_ERR_ENTRY`, `HITEC_SES_ERR_READ` or `HITEC_SES_ERR_WRITE`.
  A step with no decoder (the D series POWER, a D series write, the leave)
  goes on whatever code comes. CUT ends the operation with
  `HITEC_SES_ERR_CUT`, FAILED with `HITEC_SES_ERR_LINK`.
- The read-back holds every writable address (`hitec_writable()`) and the
  classic balance as the draft holds it, where the draft knows it; `diff`
  names the addresses that differ (`HITEC_SES_ERR_VERIFY`).
- `hitec_session_abort()` ends the operation at once in a gap. With a step
  out it ends at that step's result, which the caller owes after cutting
  the step; the result is stored as far as it went, and the operation ends
  with `HITEC_SES_ERR_ABORTED`.
- The image holds what the servo confirmed: what was read, and each
  classic write answered `+ +`. A D series write has no answer and does
  not change the image; the read-back puts the register's value there.
- A write that ends with an error once a plan step was handed out and its
  result fed (ran, cut or lost: the bytes may have reached the servo)
  marks as not known (`hitec_image_forget()`) every address the servo may
  have changed and the read-back has not read: D series, every register
  of the full read and of the plan, since a save, a reboot or a factory
  reset may change any of them; classic, the cell whose last try got no
  `+ +`, a cut or lost try included, and the balance 0x1C. The next plan from that image is refused
  (`HITEC_PLAN_ERR_UNKNOWN`): a read comes before the next write.
  `step_index` counts the plan's writes that went out,
  `fail_addr` names the address that failed, `last_rx` the last code, for
  a journal and the messages.
- A move changes nothing in the image and forgets nothing: it writes no
  EEPROM cell and no saved register. No step of a move is marked `more`,
  so a supply cut during one cuts no write. `position` holds the read and
  `has_position` says it is this move's; an abort with the read out keeps
  the read. A classic move with no `+ +` on any try ends with
  `HITEC_SES_ERR_WRITE`, a position read with none with
  `HITEC_SES_ERR_READ`; `fail_addr` names the register (D series) or the
  command byte (classic).

Time is one free-running 32-bit clock the caller passes, in microseconds
or milliseconds, chosen at `hitec_session_init()`. Gaps are unsigned
differences of two readings, so the wraps at 2^32us (71.6 minutes) and
2^32ms (49.7 days) do not shorten or lengthen one. A gap has passed when
the clock has moved by more than the gap: one tick more, since a reading
lies up to one tick behind the time.

Limits:

- The gap after an operation's last transaction carries into the next
  operation. One started 2^32 ticks or more after that result can wait
  once more, up to one gap, 1000ms at most.
- The first command's bytes are the HPP-21 Plus's, `00 00`; the HFP-30
  sends `89 74`.
- The session checks no supply, holds no port and keeps no journal.

Not measured:

- Complete session operations have no documented hardware validation.
  The classic entry follows the IOmcu console runs of 2026-10-20 (POWER,
  the `+` answered, `67`), with a separate LISTEN for the servo's second
  `+`. The caller determines the delay between POWER completion and that
  LISTEN. The servo's second `+` arrives 250 to 267ms after its first.
  The joint entry, both `+` in the POWER's LISTEN, is not measured on a
  servo; its receive is modelled on the host (`test_hitec_pio_answer`).
- The classic EEPROM write time: the session spaces classic transactions
  2ms apart; the HPP-21 Plus spaces two settings 121 to 128ms, with a read
  of 0x00 to 0x23 between them.
- Whether a classic servo answers a second try of the first command.

## Live loop

`hitec_live.h` maps a D series move target (0x1E, 0 to 6000) to the
reported position (0x0C, 0 to 16383). It calculates motion toward the
value being edited and detects contact with a mechanical stop. It runs
no transactions and reads no clock. The caller supplies a 32-bit
millisecond clock; unsigned time differences preserve intervals across
clock wrap.

| Part | Rule |
| --- | --- |
| Stored ends | 0xB2, 0xC2, 0xB0 of an image, ascending, at most 16383, with 0x5E = 0 (CW) (`hitec_live_d_ends()`) |
| Target to position | below 3000: 0xC2 - (3000 - t) x (0xC2 - 0xB2) / 2600; from 3000: 0xC2 + (t - 3000) x (0xB0 - 0xC2) / 2600; rounded, clamped to 0 to 16383 (`hitec_live_d_pos()`) |
| Position to target | the inverse, clamped to 0 to 6000 (`hitec_live_d_target()`) |
| Reach | the positions of targets 0 and 6000: 2606 to 13743 on a factory D485HW (`hitec_live_d_reach()`) |
| Pulse width | t = (us - 750) x 4 (`hitec_live_d_us_target()`); 1000us takes the horn 76.9% of the way to the left end (`hitec_live_d_share_pm()`) |
| Command of a pass | the wanted position clamped to the reach, at most 150 counts (2.0deg) from the command before, and its target (`hitec_live_d_command()`); a command before up to 50 counts outside the reach counts as its edge, one further out is refused |
| Free | the position read within 50 counts (0.7deg) of the command; it becomes the last free position |
| Bound by lag | the position more than 150 counts from a command that stands still or moves outward, on 2 passes in a row |
| Bound by current | readings at or above 80% of the session's current limit (800mA of 1000mA) for 400ms; a pass with no reading leaves the run |
| Bound by AS5600 | the angle moved less than half of a commanded change of 3deg or more, counted to the pass before; a command that turns back starts the count again |
| Move back | the last free position, 75 counts (1.0deg) toward 0xC2, not past it (`hitec_live_back()`) |
| FIND STOP | from 0xC2 outward in steps of 37 counts (0.5deg), 2 passes a position; a bind gives the stop (the last free position) and the end point 75 counts inside it; 2 passes at the reach edge with no bind end it with no stop; 40s cap; abort (`hitec_live_find_*()`) |

A position is 220deg over 0 to 16383, 74.5 counts a degree, on a
standard servo (the D series manual). The stall time and the FIND
STOP cap are the KST limit run's (`SERVO_LIMRUN_STALL_MS`,
`SERVO_LIMRUN_SEARCH_MS`).

Not measured:

- Targets 400, 3000 and 5600 give 0xB2, 0xC2 and 0xB0 in the D series
  manual; through the IOmcu targets 2700, 3300 and 3000 landed within 13
  counts of the line on a D485HW. Whether the servo follows the line
  below 400 and above 5600 or stops at the end points is not measured: the
  reach assumes the line goes on.
- t = (us - 750) x 4 rests on the D series manual's mapping and a
  third-party observation; not measured with a pulse width
  (`HITEC_LIVE_D_US_ZERO`, `HITEC_LIVE_D_T_PER_US`).
- The mapping of a servo set to CCW; `hitec_live_d_ends()` takes CW only.
- Every threshold of the judges: no horn has been run against a block
  through this code. The stall current of a D485HW is not known.
- A pass's period: about 110ms is an estimate from the host model's 57ms
  a register read.

## Driver interface

```c
typedef struct {
    void *ctx;
    bool (*start)(void *ctx, const hitec_xfer_t *xfer);
    bool (*poll)(void *ctx, hitec_capture_t *out);
    uint32_t (*now_us)(void *ctx);
} hitec_driver_t;
```

- `start()` begins the transaction and returns at once; `false` when the
  line is not open, a transaction runs, the transaction is not valid
  (`hitec_xfer_valid()`), it is of another family, or it asks for a level
  the drive does not make.
- `poll()` returns `false` while the transaction runs. After it ends it
  fills the capture and returns `true` once.
- `now_us()` is a free-running microsecond clock. It may wrap;
  `hitec_elapsed_us()` and `hitec_due()` compare times across the wrap.

There is no delay function.

## PIO program

`hitec_pio.h` computes the divider for a system clock, lays a transaction
out as the words `rp2350/hitec_line.pio` reads and turns the words it
pushes into a capture, without hardware access.

One program runs both families. The clock divider makes a bit 16 state
machine cycles. For the D series the pad's input override inverts the pin,
so the program reads the idle level as 1 in both families. On the output
side the program sends each bit time as 2 bits of its stream, the pad's
direction and its level: an open-drain line keeps the level low and
switches the direction, a push-pull line keeps the direction and switches
the level. One output override cannot give both, which is why the
direction and the level come from the stream and the output overrides are
not used.

| Quantity | Value |
|---|---|
| Bit | 16 cycles |
| Receiver tick, the resolution of the window | 2 cycles, 1/8 bit |
| Start bit time in a capture | within 1 cycle (1/16 bit) of the edge, and the input synchroniser's 2 system clock cycles |
| Data bit samples | 23 to 25 cycles after the start bit's edge plus 16 per bit: 1.44 to 1.56 bit times into each bit |
| Stop bit sample | 151 to 153 cycles after the edge, 9.44 to 9.56 bit times |
| Answer | an open-drain line changes the direction for its start bit 160 cycles after the sample that saw the first byte's start bit: 10.0 to 10.13 bit times after that edge, 520.8 to 527.3us at 19,200bit/s. The programmers send theirs 0.52 to 0.55ms after it. A push-pull line changes the level 1 cycle later. The answer is 10 bit times; the receiver waits for the idle level again 1 cycle after its stop bit ends, so a start bit needs 1 cycle (1/16 bit: 3.26us classic, 0.54us D series) of idle level after the answer's stop bit: one with less is not taken at its time |
| Lead before the first start bit | the transaction's lead, rounded up to 2 cycles, or 8 cycles plus the bit times that pad the front of the stream to a word, whichever is longer: a D read is driven low 117.2us, a D write 89.0us |
| Window end to idle | 7 cycles: the drain empties the output shift register, which drops an answer no byte called for |
| Push-pull | the level moves 1 cycle after the direction would: the bits on the wire sit 1 cycle late, and the release cuts the last stop bit to 15 cycles |

A receiver that samples once near the middle of each bit accepts a
sender whose bit time is 4.4% shorter to 4.9% longer than its own. The
stop-bit sample at 9.44 to 9.56 bit times must fall within the sender's
tenth bit.

## Receive by precharge and sample

`hitec_pre.h` receives a D series answer with no pull-up on the wire
(receive mode PRECHARGE). The D series servo pulls the line low and leaves
it released for a high level, so a released line with no pull-up reads
low throughout. The master makes the high level itself, one sample at a
time: a second state machine drives the pad high (the precharge),
releases it, waits and samples it. A servo that pulls low has pulled the
line down when the sample is taken; one that leaves it released leaves it
high. The samples go to memory 32 to a word; the decoder reads them as
inverted 8N1 into the `hitec_capture_t` the PULL-UP receiver gives, so
`hitec_d_decode()` takes it unchanged.

Measured on one D485HW, IOmcu at 150MHz, no pull-up on the signal wire,
servo supply 5.0V from the PD mini, register 0x32 read 5 times per
setting:

| Sample after the release | Precharge | Reads that pass |
| --- | --- | --- |
| 40 to 187ns (6 to 28 cycles) | 6.7 to 200ns (1 to 30 cycles) | 5 of 5 at each setting |
| 213ns (32 cycles) | 13.3ns or longer | 5 of 5 |
| 213ns (32 cycles) | 6.7ns (1 cycle) | fail |
| 267ns and later | any | 0 of 5 |
| any | none | 0 of 5, every sample low |

With a 20ns precharge and the sample 80ns after the release, 133 of 133
reads of 19 registers passed with a 10ms window and 30 of 30 with a
25ms window, equal to the HFP-30's reads of the same registers. The
answer started 5.2 to 5.9ms into the bench reader's window.

With this module's values on GPIO 13 and no pull-up (D485HW, 2026-10-20),
the D decoder's delay, from the end of the request's last stop bit, was
5.93 to 6.52ms over 153 reads.

The module takes the middle of that window:

| Quantity | At 150MHz | Rule |
| --- | --- | --- |
| Sample period | 163 cycles, 1086.7ns, 7.99 samples a bit | the system clock cycles nearest to 1/8 of 8.68us |
| Precharge | 15 cycles, 100.0ns | 100ns rounded to cycles |
| Sample after the release | 17 cycles, 113.3ns | 113ns rounded to cycles |
| Program | 7 words: `set pindirs, 1 [14]`, `set pindirs, 0 [16]`, `in pins, 1 [31]`, 4 `nop` | `hitec_pre_program()` |
| Window | up to 30,000us | `HITEC_PRE_WINDOW_MAX_US` |
| Buffer | 928 words, 3,712 bytes: 30ms and 16 bytes at every clock taken | `HITEC_PRE_WORDS` |

`hitec_pre_timing()` computes the counts from the system clock at the open.
It takes 48 to 250MHz and refuses a clock whose rounded precharge or wait
falls outside the measured window; only 150MHz is measured.

The decoder:

- waits for the rest level (low), then for a start bit (the first high
  sample after a low one; a stop bit read low counts as that low sample);
- samples the middle of each bit, floor((j + 1/2) x samples a bit) samples
  after the start bit's first high sample, 3 to 75 at 150MHz; a start bit
  whose middle reads low is a glitch, and the wait goes on;
- counts every waiting sample against the window and none inside a byte,
  as the PULL-UP receiver does;
- ends at the bytes asked for, at the window's end, or at the end of the
  samples; a byte whose samples are not all in waits for the next call;
- decodes the servo's bit time 4% short to 4% long (host-tested; the
  servo's own bit time is not measured);
- gives a start bit's time as the middle between its first high sample
  and the one before, within half a sample, 543ns.

Integer arithmetic only. On the host (x86-64, gcc -Os) one call over a
whole 30ms window with 16 bytes takes 3.4us; with every sample a start
candidate (a line toggling every sample), 155us. The RP2350 pin driver
decodes in each poll only the words written since the last one, about 29
words a millisecond. The time on the RP2350 is not measured.

`hitec_pre_begin()` plans a transaction: a SEND with a window goes out on
the line's own state machine with no receiver (`hitec_pre_tx_xfer()`),
then the sampler takes the pad; a LISTEN samples from its start; a SEND
with no window (a write) and a LEVEL run as with PULL-UP; a LISTEN that
answers, a window above 30,000us and a classic transaction are refused.
`hitec_pre_abort()` keeps the whole bytes in any phase.

Classic servos need neither a pull-up nor a precharge: an HS-7955TG, an
HS-5955TG and an HS-5645MG enter serial mode and answer every read on an
open-drain port with neither, at a 5.0V supply. The servo drives the high
level itself, through about 1kΩ, and its answer starts inside the
master's stop bit. The line voltages are not measured. The pin driver
refuses PRECHARGE for classic.

Not measured: the current through the pad during a precharge while the
servo pulls the line low (2mA drive, 100ns of every 1086.7ns); a long
run at the values this module chose (100ns and 113.3ns lie inside the
passing window; the 133 reads ran at 20ns and 80ns); reads with the bank
armed (the HITEC page refuses OPEN
while it is); writes through a PRECHARGE line (a write has no window and
takes no sampler); windows of 30ms; any servo other than the one
D485HW; any clock but 150MHz.

## RP2350 pin driver

`rp2350/hitec_line.c` implements `hitec_driver_t` on one pin. Its header
includes no pico-sdk header and has `extern "C"` guards.
`hitec_line_open(line, pin, family, drive)` takes the family and the drive:
classic is open drain only; the D series is open drain, as Hitec's
reference circuit, or push-pull.

| Resource | Use |
|---|---|
| PIO state machines | 1 per open line, in a PIO block that reaches the pin; PRECHARGE 1 more, the sampler |
| PIO program space | 30 of 32 words per open line: every line loads its own copy, so a block holds 1 line and the RP2350's 3 blocks hold up to 3. PRECHARGE: the sampler's 7 words (at 150MHz) in a block with room for them, another block than the line's |
| DMA (direct memory access) channels | 2 per open line: the words of a transaction and the received bytes; PRECHARGE 1 more, the samples |
| Interrupts, PIO interrupt flags | none |
| Memory | 1 `hitec_line_t` per line, held by the caller; no static state |

`hitec_line_open()` claims the resources and `hitec_line_close()` gives all
of them back. `hitec_line_open_rx()` takes the receive mode as well;
`hitec_line_open()` is PULL-UP. With PRECHARGE the open claims the
sampler's state machine, program and DMA channel after the line's own, and
on a failure gives back everything it claimed before touching the pin.

PRECHARGE on the pin: the first `poll()` that finds a SEND's request
ended (the state machine idle with no word left) keeps the pin's IO_BANK0
control register and its pad register, puts the pin in the sampler's PIO
block with no input override, 2mA drive and slow slew, and starts the
sampler and its DMA channel; the pad's pull-up stays as it was. Each
`poll()` reads the channel's write address and decodes the words written
since the last one (`hitec_pre_step()`). At the decoder's end, at the last
word, at `hitec_line_abort()` and at `hitec_line_close()` the sampler
stops, its pad direction released, and the two registers are written back.
A sampler whose receive FIFO ran full while its DMA channel still had
words to take, or one that runs 1ms past its last word, ends with the
capture marked overflowed; an abort that finds it so marks the capture
aborted and overflowed. The FIFO running full after the last word, when
a poll comes more than 278us late, loses no sample. An open fails with its own code for a pin the chip does not
have, an unknown family or drive, push-pull for classic, a clock the open
refuses, no free state machine or program space, and fewer than 2 free DMA
channels; a failed open claims nothing and leaves the pin as it was.

The IOmcu image of this repository compiles the driver under its `-Werror`
and holds `hitec_line.pio` to `test/host/fixtures/hitec_line_words.txt`.
In a build of `rcbench-iomcu.bin` with 203,580 bytes the HITEC page and
this module take 12,452 of them (191,128 bytes without them,
arm-none-eabi-gcc 14.2, pico-sdk 2.3.0); their share of a later image is
not measured.

### Clock

| Family | Divider at 150MHz | Bit time | Lowest system clock |
|---|---|---|---|
| Classic | 488 + 72/256, exact | 52.083us | 1.2282MHz |
| D series | 81 + 97/256, 0.002% short | 8.680us | 7.3692MHz |

The lowest clock is 64 bit rates less half a step of the divider. The
open refuses a system clock that gives a divider below 4, where the
input synchroniser's 2 system clock cycles would be more than half a state
machine cycle, or a bit time more than 0.05% from the family's. The 8
fractional bits of the divider keep every clock from the lowest one up
within 0.049%, so the divider limit is the one that refuses. The limit is
the same for both families, for the same reason: the servo's bit time is
not measured and takes the receive margin of 4.4% and 4.9%.

| Family | What the bench shows of the servo's bit time |
|---|---|
| Classic | reply bytes 516 to 528us start to start against 520.8us for 10 bits: -0.9% to +1.4% per byte, stop bit included |
| D series | answer bytes 86 to 87us start to start against 86.8us, at 1us resolution |

How far the servo's own receiver accepts the master's bit time is not
measured.

### Line levels

| State | Classic | D series |
|---|---|---|
| Open, no transaction | an input, pull-down on | an input, pull-up on, input inverted |
| Lead and idle bits | released | driven low |
| A bit 0 | driven low | released (open drain), driven high (push-pull) |
| A bit 1 | released | driven low |
| Receive, end of the window, abort, restart | released | released |
| PRECHARGE receive | | driven high 100.0ns of every 1086.7ns at 2mA, slow slew, else released |
| After close | an input, pull-down on, no override | an input, pull-up on, no override |

The internal pulls are 50 to 80kΩ. The D series needs a pull-up on the
board. Tested with a D485HW: with the pad's pull-up alone the line stays
below the 1.4V threshold and the servo answers no read; with 2.2kΩ
from the signal wire to the servo supply it answers every read. The line
voltages are not measured. The HFP-30 holds the line low after a write until its next request
and releases it after a read; this driver releases it after every
transaction.

Limits:

- `hitec_line_poll()` ends a transaction whose state machine still runs
  1ms (`HITEC_LINE_GRACE_US`) after the longest time the transaction can
  take: the state machine is stopped, the receive channel takes the words
  still in the receive FIFO, the bytes are counted, and only then is the
  machine restarted with the pad released. The capture holds every byte
  pushed before the stop and is marked as overflowed. A line that keeps sending bytes back to
  back keeps the receiver from its window; a receive with a byte count ends
  at the count.
- A receive that reaches `max_rx` ends at the next `poll()`; until then the
  receiver takes further bytes and drops them. With an answer and a
  `max_rx` of 1 the end waits until the answer is out
  (`hitec_pio_answer_due()`). An abort or a restart past the
  transaction's time that comes while the answer goes out cuts it; the
  capture's `answered` is then 0.
- The open, a restart and an abort run the drain's 2 instructions on the
  stopped state machine and return with it stalled at idle: the output
  shift register is empty and `start()` takes a transaction at once.
- The answer follows the first byte received, also one with a bad stop bit
  or a byte made by a glitch.
- The system clock must not change while a line is open.
- Every function of one line is called from one context.

```c
static hitec_line_t line;
hitec_xfer_t x;
hitec_capture_t cap;
hitec_reply_t r;

hitec_line_init(&line);
if (hitec_line_open(&line, 14, HITEC_D, HITEC_DRIVE_OPEN_DRAIN)
    == HITEC_LINE_OK) {                       /* a released input */
    const hitec_driver_t d = hitec_line_driver(&line);

    hitec_d_read_xfer(0x00, 0x0C, &x);        /* position */
    if (d.start(d.ctx, &x)) {
        while (!d.poll(d.ctx, &cap)) { /* call every 1ms */ }
        if (hitec_d_decode(&cap, 0x0C, &r) == HITEC_RX_OK) {
            /* r.value */
        }
    }
}
hitec_line_close(&line);
```

## Electrical

Not measured: the line voltages, the edges and the servo's current; only
the 1.4V crossing is known.

| Master | Rating of its pin | Against |
|---|---|---|
| Fault-tolerant RP2350 digital GPIO, IOVDD (input/output supply) at 3.3V | 5.5V | a servo whose high level is not measured; no level shifter, no clamp |
| The same pin, IOVDD at 0V | 3.63V | a classic servo makes the high level itself and may drive the line while the master is off |

- Classic: whether the internal pull-down holds the line low with no servo
  is not measured.
- D series: a pull-up of R to 3.3V against the servo's 3kΩ pull-down
  gives 3.3V x 3 / (3 + R) at the line. With the 3.3kΩ of Hitec's
  reference circuit that is 1.57V, below the 2.0V an RP2350 input needs
  for a high at IOVDD 3.3V. 1.95kΩ or less gives 2.0V; whether the
  servo still pulls such a line low is not known. The pull-up for a 3.3V
  pin is not established.
- D series, tested with a D485HW: 2.2kΩ from the signal wire to the
  servo supply, and every read is answered. The line voltages are not
  measured. Against the 3kΩ pull-down reported for the servo the
  divider puts 58% of the servo supply on the line (computed): whether
  that stays within the pin's rating in the table above, also with the
  IOmcu unpowered, is not known. Push-pull drives the high level of a sent bit to
  3.3V, 1.1mA into 3kΩ; the servo's high bits still come from the
  pull-up.
- Which side drives each level of a D series answer is not measured.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/hitec)
target_link_libraries(my_target PRIVATE rcbench_hitec rcbench_hitec_rp2350)
```

`rcbench_hitec` is the core. `rcbench_hitec_rp2350` exists when the
pico-sdk is initialised before the `add_subdirectory()`; it is an INTERFACE
library, so `hitec_line.c` compiles in the target that links it. A project
on another chip links `rcbench_hitec` and supplies its own
`hitec_driver_t`. Nothing in the folder names a file outside it.

## What is measured and what is not

Measured, on an HS-5645MG, an HS-7955TG and a D485HW: the character format
and polarity of both families, the frames, the command bytes above, the
reply times and the byte spacing in the tables, the HFP-30's lead and the
D485HW's trailing byte.

Not measured:

- Whether a servo accepts this driver's timing: the answer at 520.8 to
  527.3us, a D read's lead of 117.2us on a servo other than the D485HW,
  the classic pacing of 572.9us, the push-pull stop bit of 15/16 of a bit.
- Bit time tolerances of the servos.
- `0x63`, the `-` reply and a D series ID other than 0.
- What sets the D series line level between transactions: the bench shows
  it high in some 20s windows and low in others.
- The electrical items above.
- On a chip: that autopull refills the output shift register before the
  `jmp !osre` after the last count, that `mov osr, null` and
  `out null, 32` leave it empty with autopull on and the FIFO empty, that
  `out null, 12` drops the front of the answer word, and the DMA
  handshakes. The host suite models them.
- On a chip: that a byte pushed just before the restart of a transaction
  past its time or an abort reaches the capture, and the time the DMA
  channel takes to empty the receive FIFO against the driver's 64 reads.
  The host suite runs the pin driver on a fake of the pico-sdk.
- The register model's open items, listed under
  [Write plans](#write-plans).

## Trademarks

Hitec is a name or trademark of its owner; it is used here only to say
which servos this module works with. The project is not affiliated with
it. The protocols are implemented from wire captures of hardware the
project owns, the servos and programmers named above, and from Hitec's
published D series protocol manual; no vendor code and no vendor document
is included. The full
notice is in the repository's
[README](../../README.md#legal-notice-and-disclaimer).

## Tests

`test/host/test_hitec_session.c` (15 cases) and
`test/host/test_hitec_session_write.c` (13 cases) run the session against
a servo model that answers each step with a capture and decodes it with
the decoder the step names, as the HITEC page does
(`test/host/hitec_session_rig.h`). The first: the classic entry with the
servo's `+` at 0.23ms and at 1999ms, none in the window, a byte after the
`+`, `-` in its place and `-` to the first command; the D series entry's
1000ms wait; a read answered on its first and third try and on none of
3; every code 1 to 14 on each of 16 kinds of step; an abort, a cut and a
step that did not run at each kind of step, and the wait an aborted, cut
or lost step leaves for the next operation; every refusal. The second:
the D series plan's order and waits and the classic cell and balance
pairs, a write the servo does not take, a plan the caller built, leave,
the gaps across the wrap of a microsecond and a millisecond clock, the
longest plan wait, 65535ms, the 1000ms after a D series leave, and what
a failed write forgets: a D series read-back that fails, an abort after
the first D series write, a classic cell with no `+ +` on its last try,
a first write cut or lost on either series.
`test/host/test_hitec_reg.c` (14 cases) and
`test/host/test_hitec_reg_plan.c` (9 cases) run the register models on the
bench reads of the D485HW, the HS-5645MG, the HS-7955TG and the HS-5955TG
(`test/host/hitec_reg_fix.h`). The first: every encoding at both ends of
its range and one step past, the clamp, the raw fallback, every refusal of
an edit, the checksum across its wrap modulo 256 and the identification of
every model. The second: the edits' side effects, the balance after every
classic setting, the plan of every setting of both series against the
vendor programmers' captured writes, and an edit from a raw value to a
table value on the HS-5645MG and the HS-5955TG.
`test/host/test_hitec_pre.c` (18 cases) runs the precharge receiver's
core: the counts at 150MHz and at every clock from 48 to 250MHz, the
sampler's program stepped instruction by instruction, a 7-byte answer at
7.99 samples a bit and the servo 4% fast and slow, a start bit on the
first sample and on the window's last, a byte across the window's end, a
framing error, no answer, a line stuck high, a glitch, the 30ms window, a
sampler that stops short, words fed one at a time, and an abort in every
phase. `test/host/test_hitec_wire.c` (11 cases) runs the core: the sums, the
transactions, every refusal of each decoder with its limits at both
edges, and the clock helpers across the wrap, with frames and reply times
read off bench captures. `test/host/test_hitec_pio.c` (23 cases) assembles
`hitec_line.pio` with its own assembler for the instructions the program
uses, runs the words in a model of the state machine
(`test/host/hitec_pio_model.h`), holds them to
`test/host/fixtures/hitec_line_words.txt` and runs both families through
it. `test/host/test_hitec_entry.c` (8 cases) runs `hitec_entry_decode()` with
the second `+` at 125ms, 1ns before, 1000ms and 1ns after, a byte too few
and too many, each bad byte, and the joint entry's steps, one try and
refusals. `test/host/test_hitec_pio_answer.c` (4 cases) runs the end of a
LISTEN's answer in the same model: the receiver waits again 161 cycles
after the answer's start bit, 1 after its stop bit, where the 16 bit times
of the answer word would give 257; a start bit from 1 cycle to 6 bit times
after the stop bit is taken and stamped; one right at the stop bit's end is
not taken at its time; one LISTEN of 3,000,000us takes both `+` of the
classic entry, 258ms apart, and the entry decoder takes the capture. `test/host/test_hitec_line.c` (14 cases) runs
`rp2350/hitec_line.c` on a fake of the pico-sdk calls it makes
(`test/host/fake_pico_hitec/`), whose receive channel takes a FIFO word
only while the driver waits for it: a transaction past its time with a
byte still in the FIFO and with bytes pushed as the time runs out, the
order stop, FIFO to buffer, count, channel stop, FIFO clear, restart; the
time at its limit, 1us before it and across the clock's wrap; the settle
giving up after 64 reads; a full receive, a word left in the FIFO kept out
of the next transaction, a receive that ends at idle; a 1-byte LISTEN's
answer let out whole, an answer cut by a restart past the time; an abort
during a receive, inside and after the answer, with nothing running and a
second time, of a PRECHARGE request and of the PRECHARGE sampler, which
gives back the pin's two registers.

```sh
cmake -S test/host -B test/host/build
cmake --build test/host/build
ctest --test-dir test/host/build -R hitec
```
