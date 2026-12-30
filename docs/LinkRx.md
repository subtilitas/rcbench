# Receiver bus on a programming port

<sub>**English** · [Deutsch](LinkRx-de.md)</sub>

This page describes the link pages that receive a receiver's bus on a
programming port. [The link](Link.md) covers the wiring, frame format, page map
and other pages. GPIO means general-purpose input/output, PIO programmable
input/output, DMA direct memory access and PWM pulse-width modulation.

From protocol 4.51, `RX_CTL` (0x48) and `RX_DATA` (0x49) hold one receiver line
of [`protocols/rxuart`](../protocols/rxuart/README.md) on the pin of a
programming port and carry the bytes it receives to the panel.
`shared/outputs/rx_port.c` holds the rules. An IOmcu that serves them reports
`LINK_CAP_RECEIVER` (bit 5). Boards 1 and 2 serve them; boards 3 and 4 refuse
both with `BAD_PAGE` and do not report the bit.

The IOmcu knows the line (baud, 8N1 or 8E2, an inverted input, an idle pull) and
nothing of the frames on it, except where it decodes them itself
([RX_PASS](#bus-receiver-on-the-pwm-outputs-rx_pass) and
[decoded frames](#decoded-frames-rx_frame-and-rx_fraw-from-459)). It sends bytes with the time each arrived. The
panel finds the frames: S.BUS, SUMD, CRSF, EX Bus and PPM, each with its decoder under `protocols/` (`shared/rxbus/`). One bus is not a UART:
bus 7, from 4.57, is the PPM (pulse-position modulation) sum signal, which the
line carries as the edges of the pin ([The PPM bus](#the-ppm-bus-bus-7-from-457)).

The line only receives. The pages drive no pin, switch no supply and hold
neither ARM nor the SUPPLY page.

## Which pin

| Target | Taken when |
|---|---|
| Programming port 0 to 3 | the IOmcu holds its pin and its FUNC is not DShot, as for KST, HITEC and YGE (`prog_port_wire_pin()`) |

Any other port is refused with `NO_PIN`, a port number past the build's ports
with `TARGET`. The port's FUNC does not change. Only this pin moves. While the page holds
the port, a write of the PROG page that changes that port's PIN or FUNC is
refused with `BUSY` until CLOSE; writes to the other ports are not refused.

On the rbmod carrier the ports 1 to 4 are J1 positions 4 to 1, GPIO 0, 13, 14 and 15 on V2
and GPIO 15, 0, 13 and 14 on V1 ([BOARD](Link.md#board)).
Wiring: the receiver's signal to the signal pin of a position, its ground to the
position's ground, its supply to the position's supply pin, which PROG_SUPPLY
feeds ([The PROG 5V box](Carrier.md#the-prog-5v-box)). The current limit of the supply for a
receiver is not measured.

## The way in and back

| Step | What happens |
|---|---|
| OPEN | Refused while another page holds a port: KST, HITEC, ESC_WIRE, YGE_PROG or a firmware update (`HELD`, every port; the 5V of the ports is common to them), or the rail refuses the port (`HELD`, that port); with the heartbeat not trusted or the link silent (`UNSAFE`). Not refused while the bench is armed. The port's PWM ends in this frame; no other port's does. |
| `RUN` | The line is open on the pin with the bus's baud, format, input inversion and idle pull, and listens. No state machine, program space, DMA channel or divider: `NO_LINE`, the pin goes back, the page is free. |
| CLOSE | The line closes and the pin goes back to its port, which binds it as the PROG page has it. A port that does not take the pin back ends `NOT_BACK`: the page stays held, and a CLOSE tries again. |
| REFORMAT (from 4.54) | The held line takes another bus's baud, character format, input inversion and idle pull, and listens; a `STOPPED` page listens again. The pin stays the page's and the port binds nothing, so the port's PWM stays off between the two buses. Refused: `NOT_OPEN` with the page free, `BUSY` with the page `NOT_BACK`, `TARGET` for a port other than the one held, `BUS` past the table, `UNSAFE` with the heartbeat not trusted. The counters and the queue start again. A line that gets no resources ends `STOPPED` with the result `NO_LINE` and the pin still the page's; CLOSE gives it back. An IOmcu before 4.54 refuses the command with `BAD_VALUE`. |

OPEN and REFORMAT name the port and the bus. `BUS` is refused for a number past the table: 6 on an IOmcu before 4.57, 7 from 4.57.

The panel changes the bus of a held port with REFORMAT: every step of AUTO, a choice of bus in the bus face and the restart of a stopped line. It closes the page only to leave the port or the screen. The panel uses the receiver pages of an IOmcu from 4.54 on and takes an older one, 4.51 to 4.53 included, for an IOmcu without the pages: RECEIVER reads NO SIGNAL with `The IOmcu is too old for this: update it.` and opens nothing. The panel sends an OPEN or REFORMAT only for an ask of the user or for a step of the bus search on a line that runs and is not parked; a page that reads STOPPED stays STOPPED until the user asks, whatever stopped it. A STOP still owed when an ask is made is not delivered.

The panel sends bus 7 only to an IOmcu from 4.57 on (`rx_link_has_ppm()`: the receiver pages and a minor of 57 or more). With an older IOmcu it sends no OPEN and no REFORMAT for bus 7. The ask stays unopened, the link module reports it refused with the reason `BUS`, and the bytes a page of an older bus still carries are not decoded. The IOmcu does not read the panel's minor: it takes bus 7 from any panel that writes it.

| Bus (number) | Baud | Format | Input | Idle pull |
|---|---|---|---|---|
| S.BUS (0) | 100000 | 8 bits, even parity, 2 stop bits | inverted | pull-down |
| iBUS (1) | 115200 | 8 bits, no parity, 1 stop bit | | pull-up |
| SUMD (2) | 115200 | 8 bits, no parity, 1 stop bit | | pull-up |
| CRSF (3) | 416666 | 8 bits, no parity, 1 stop bit | | pull-up |
| SRXL2 (4) | 115200 | 8 bits, no parity, 1 stop bit | | pull-up |
| EX Bus (5) | 125000 | 8 bits, no parity, 1 stop bit | | pull-up |
| EX Bus, 250000 (6) | 250000 | 8 bits, no parity, 1 stop bit | | pull-up |
| PPM (7, from 4.57) | none | the pin's edges, 2 bytes each | | pull-up |

The panel decodes S.BUS, SUMD, CRSF, EX Bus at both rates and PPM. Of iBUS and SRXL2 it shows the bytes only. SRXL2 is received without its handshake, so a
receiver that waits for the handshake sends nothing. The pull-up on a
non-inverted line into an unpowered receiver leaks a current that is not
measured.

## The PPM bus (bus 7, from 4.57)

Bus 7 carries a PPM sum signal: all channels on one wire, each channel a pulse
period of 700us to 2300us, closed by a sync slot of 2700us or more. The line
receives no characters. The state machine pushes a word for each change of the
pin, and the IOmcu sends each change as 2 bytes in the records of `RX_DATA`
([`protocols/rxuart`](../protocols/rxuart/README.md#ppm-edges) holds the program
and the reader). The decoder is [`protocols/ppmin`](../protocols/ppmin/README.md). The IOmcu
carries bus 7 to the panel, and from 4.58 `RX_PASS` decodes it too ([PPM on the
PWM outputs](#ppm-on-the-pwm-outputs-from-458)); an IOmcu before 4.58 refuses it
in `RX_PASS` with `BAD_VALUE`.

| Byte of an edge | Bits |
|---|---|
| 0 | bits 0 to 7 of the interval since the edge before, in us |
| 1 | bits 0 to 6: bits 8 to 14 of the interval; bit 7: the level after the edge, 1 for high |

The interval is cut to 32767us. The first edge after OPEN, REFORMAT, a ring
written right round or a loss has no edge before it and carries 32767us. Both
bytes of an edge carry the edge's 1us stamp; a decoder reads the interval and
needs no stamp.

| Rule | Value |
|---|---|
| Record | whole edges: an even length of 2 to 56 bytes, starting at the first byte of an edge. A record after a loss (flag 2) or a drop (flag 4) starts at the first byte of an edge as well |
| Request to the line | 32 bytes at a time, 256 bytes a pass, 64 while `RX_PASS` decodes them; the line returns whole edges only, so no edge is ever split between two calls or two records |
| Burst | ends after 2400us without an edge, or at 56 bytes; the next record carries flag 3 |
| Stop | as for every bus: the line stops, the ring is drained, the burst under way is sealed; the wait for the receive FIFO is at most 20us |
| `BYTES` | bytes, 2 an edge |
| `PARITY`, `FRAMING`, `ERR_PPM` | 0 |
| Idle pull | up; with nothing connected the line is high and no edge arrives |
| Pin | 3.3V logic; 5.0V at most at the pin (the carrier has no divider) |

A frame of 16 channels is 34 edges, 68 bytes: a record of 56 bytes, which with
its header fills a block, and a record of 12 bytes in the next block. That is 2
blocks a frame, 111 blocks a second at 18ms frames, 89 at 22.5ms and 50 at
40ms. A frame of 8 channels at 22.5ms is 18 edges, 36 bytes, 1 block and 44
blocks a second. The panel takes up to 4 blocks a pass of its control task
([Rates](#rates)), so a 16-channel stream at 18ms is carried whole while that
pass stays under 36ms. Above that a full queue drops whole records and counts
them in `DROPPED`, and the decoder drops the frame the record belonged to. The
panel counts the frames in progress that a lost or dropped record cut (FRAMES
DROPPED on RECEIVER, [PPM](Receivers.md#ppm)). The host suite carries a
16-channel stream at 18ms whole for 10s with the panel's pass at 18ms and at
25ms (`test_rx_link_rate`); on the bench this is not measured. The ring of 2048 entries holds 1.08s of that stream. The IOmcu's pass
time with the line open on bus 7 and the wire's edge jitter are not measured.

## ARM, supply and stops

The page holds no ARM. While it holds a port, only that port's PWM is blocked;
the bench may arm and drive its other outputs. It switches no supply: PROG_SUPPLY
stays the panel's PROG 5V box.

| Event | Line | After |
|---|---|---|
| ARM asked, page free or held | no change | the page does not refuse a non-zero ARM, and does not hold the bank down |
| STOP, ABORT | parked at once | held, `STOPPED` |
| Heartbeat lost or link silent 200ms | parked at once | held, `STOPPED` |
| A stop edge of the bank, a firmware update | parked at once | held, `STOPPED` |
| A disarm | no change | `RUN` |
| Parity error, low stop bit, a lost byte, a full queue | no change | counted; no output is switched off |
| IOmcu restart | the chip's reset state | free; the port binds as the PROG page has it |

Parked is an input with its pull-down and its input buffer off. A page
`STOPPED` is not started again by the heartbeat returning: CLOSE, then OPEN. The
bytes received before the stop stay readable until CLOSE.

## Bytes in blocks

The line writes each received character and the 1us timer into two rings of
2048 entries (16KiB). The page reads at most 256 entries each pass of the main
loop. A pass that reads all 256 does not close a burst: the next byte's stamp
decides where the burst ends. Bytes less than 4 character times apart are one
burst; a burst is stored as records of up to 56 bytes.

While the IOmcu decodes the line (the frames mode, and `RX_PASS` on any bus) a
pass takes at most 64 bytes, on PPM 32 edges, so the time a pass spends on
decoding has a bound whatever the bytes are. What waits stays in the ring and is
read by the next passes. A pass of up to 1.5ms keeps up with a full line at
420000 baud. The host suite holds this with passes of 0.1ms to 1.4ms
(`test_rx_pass_bound`). A stall of 6ms, 20ms and 45ms on that line is caught up
with after 9, 36 and 84 passes of 1ms, with no byte lost. The ring holds 48.7ms
of it; a longer stall is one `LOST`.

Silence and ages go by the time on the line: a frame counts from when its last
byte arrived, and while bytes wait they are judged at the time of the last byte
read. So a line with frames in the ring is not silent, and on a line that died
`RX_PASS` ends the pulse the bus's timeout (100ms, on CRSF 250ms) after the last
good frame plus the time to read what waits. Noise on the dead line is read like any byte and can make that time
longer, above all while the main loop stalls. The limit holds whatever waits:
twice the timeout (200ms, on CRSF 500ms) after the last good frame ended, plus one
pass, by the clock.
It holds on a live line too: `RX_PASS` goes SILENT when the line is read twice the
timeout or more late, and comes back after 3 good frames read less than the timeout
late.

| Record | Bytes |
|---|---|
| 0 | the data bytes in the record, 1 to 56 |
| 1 | flags: bit 0 parity error, 1 low stop bit, 2 bytes lost before the record, 3 continues the record before, 4 records before this one were dropped |
| 2 to 5 | the 1us timer when the record's first byte arrived, low byte first |
| 6 on | the data |

A block is 62 bytes of whole records, then bytes of 0. A record is never cut
across two blocks. At the end of a pass the block being filled is sealed when no
sealed block waits. While sealed blocks wait it stays open and takes the records
of the next passes, until a record does not fit or the panel acknowledges a
block: then it is sealed behind the blocks that wait. The queue holds 16 sealed
blocks and the open one. A record that does not fit a full queue is dropped and
counted in `DROPPED`; the next record stored carries flag 4.

The panel stamps the bytes of a record at one character time apart from the
record's stamp. A record that continues the one before (flag 3, no flag 2 or 4)
takes its first stamp from the last byte before it plus one character time and
not from its own: the real idle between the bytes of a burst, under 4
character times each, would otherwise open a gap at the record boundary. A gap
of 4 character times or more always starts a new burst, so a decoder's frame
gap (2000us on S.BUS, 1000us on SUMD) sees every real gap between bursts.

Every byte the line received before a stop is readable through `RX_DATA`
until CLOSE, or counted: a byte lost on the line in `LOST`, a record the queue
could not hold in `DROPPED`. A stop first disables the line's state machine, so no new
character starts, and waits until its receive FIFO is empty and both DMA
channels stand on the same ring entry: at most 2 character times, 240us on
S.BUS and 174us at 115200 baud 8N1. It then stops the channels, takes every
entry the line's ring holds, at most 2048, and parks the line. A character
whose stop bit was sampled before the stop is received; a character still
being shifted in is not, and is not counted. An entry that is still in the
FIFO or lacks its stamp when the time runs out is counted in `LOST`. The time
the ring's drain takes on the chip is not measured.

`RX_DATA` shows the oldest block that has not been acknowledged. A read
consumes nothing, so a reply that is lost loses nothing. The panel releases the
block by writing its sequence number to `RX_CTL` register 4. A sequence number
that is not the oldest block's is counted in `STALE_ACKS` and releases nothing.
An acknowledgement also seals the open block behind the blocks that wait, while
the page is parked too.
Sequence numbers run 1 to 65535 and then 1 again; 0 means no block waits.

Bus time of a block: a read of 32 registers is 2 exchanges of 16 (a READ and a
READ_HELD), each 1 request and 4 data frames, and the acknowledgement is 1 write
and 1 answer: 12 frames, about 1.86ms (0.155ms a frame, [Budget](Link.md#budget)).
A read that finds no block is 10 frames, 1.55ms. An S.BUS frame every 7ms is a
record of 31 bytes, 143 records a second. Two share a block whenever a block
waits, so the stream is 72 to 143 blocks a second, 13% to 27% of the bus.

### Rates

Each pass of the panel's control task reads the blocks that wait, oldest first,
and acknowledges each: up to 4 blocks (`RX_LINK_DRAIN_MAX`), at most every 5ms.
The drain ends at a read that finds no new block, at an exchange that gets no
answer or a refusal, and at a stop or a disarm applied during it. A record in
the open block waits no longer than the blocks ahead of it: the acknowledgement
of the first of them seals it, and the same drain reads it unless the drain has
reached 4 blocks. A stream is carried whole while it needs no more than 4 blocks
a pass: 222 blocks a second at an 18ms pass and 160 at a 25ms pass, with the
queue of 16 blocks for bursts. The panel's pass time on the bench is not
measured.

| Stream | Record | Blocks a frame | Blocks a 25ms pass, at most | Carried whole |
|---|---|---|---|---|
| S.BUS, 7ms | 31 bytes | 1; 1/2 while a block waits | 3 | yes |
| S.BUS, 10ms | 31 bytes | 1; 1/2 while a block waits | 2 | yes |
| SUMD 8 channels, 10ms | 27 bytes | 1; 1/2 while a block waits | 2 | yes |
| SUMD 16 channels, 10ms | 43 bytes | 1 | 3 | yes |
| SUMD 32 channels, 10ms | 62 and 19 bytes | 2 | 6 | no |
| CRSF, 150Hz | 32 bytes | 1 | 4 | yes |
| CRSF, 250Hz and 500Hz | 32 bytes | 1 | 7 and 13 | no |
| PPM 8 channels, 22.5ms | 42 bytes | 1 | 2 | yes |
| PPM 16 channels, 18ms | 62 and 18 bytes | 2 | 4 | yes |

The host suite holds the rows S.BUS at 7ms, 8ms and 10ms, SUMD 16 channels and
PPM 16 channels, with the panel's pass at 18ms and at 25ms, for 10s each
(`test_rx_link_rate`).

The SUMD and CRSF rows apply to an IOmcu before 4.59 and to the `SENSE_TRACE`
image. A newer IOmcu decodes these two buses itself
([Decoded frames](#decoded-frames-rx_frame-and-rx_fraw-from-459)): every frame
counts at any rate the line carries, and the panel's reads take under 10.5% of
the CAN bus with the pass at 18ms or 25ms, or under 12% on SUMD with 32
channels, at 0.155ms a frame. Calculated for CRSF at 1000Hz, SUMD with 16 and SUMD
with 32 channels: 9.5%, 9.7% and 11.0% at a pass of 18ms, and 11.1%, 11.4% and
12.9% at a pass of 5ms. The host suite holds the bounds for 10s each on CRSF at
150Hz, 250Hz, 500Hz and 1000Hz and on SUMD with 16 and 32 channels at 10ms
(`test_rx_link_frames`). The load on the bench's bus is not measured.

Not carried whole through `RX_DATA`, a current limitation: SUMD with 32 channels
at 10ms needs 200 blocks a second, CRSF at 250Hz 250 and at 500Hz 500. That is more than the 4
blocks a pass the panel takes at a pass of 20ms, 16ms and 8ms or longer, and
37%, 47% and 93% of the CAN bus's time at 1.86ms a block. The queue fills,
whole records are dropped and counted in `DROPPED`, and RATE reads less than
the source's rate. RECEIVER then shows `Frames are skipped. Update the IOmcu.`
([Rates](Receivers.md#rates)): the panel takes flag 4 of a record as the sign, on
SUMD and CRSF, for 3000ms.

## Registers

`RX_CTL` reads:

| Reg | Name | Value |
|---|---|---|
| 0 | `STATE` | 0 `FREE`, 1 `RUN`, 2 `STOPPED`, 3 `NOT_BACK` |
| 1 | `SEQ` | the last SEQ taken |
| 2 | `OP` | the last operation |
| 3 | `RESULT` | low byte the result, high byte the last command's refusal |
| 4 | `FLAGS` | bit 0 `STOPPED`, bit 1 a block waits, bit 2 (from 4.59) the IOmcu decodes the frames |
| 5 | `LINE` | low byte 0 parked, 1 listening; high byte the GPIO, 0xFF for none |
| 6 | `PORT` | the port held, 0xFF when free |
| 7 | `BUS` | the bus opened, 0xFF when free |
| 8, 9 | `BYTES_LO`, `BYTES_HI` | bytes received since OPEN |
| 10 | `BURSTS` | bursts started since OPEN |
| 11 | `BLOCKS` | blocks sealed since OPEN |
| 12 | `PARITY` | bytes with a parity error since OPEN; 0 on bus 7 |
| 13 | `FRAMING` | bytes with a low stop bit since OPEN; 0 on bus 7 |
| 14 | `LOST` | losses on the line since OPEN: the ring written right round while no read came (2048 bytes: a stall of 178ms or more at 115200 baud, of 49ms or more at CRSF's 416666 baud), a stalled FIFO, a DMA error; the entries waiting are given up and the next record carries the LOST flag |
| 15 | `DROPPED` | records not stored for a full queue |
| 16 | `STALE_ACKS` | acknowledgements of no block waiting |
| 17 | `T_MS` | ms in this state |
| 18 | `ERR_PPM` | the line's bit time error, ppm; 0 on bus 7 |

The counts stop at 65535 except `BYTES`. They are 0 while the page is free.

`RX_CTL` writes:

| Reg | Name | Value |
|---|---|---|
| 0 | `CMD` | 1 OPEN, 2 CLOSE, 3 ABORT, 4 STOP, 5 REFORMAT (from 4.54) |
| 1 | `SEQ` | `SEQ` + 1 modulo 65536 |
| 2 | `PORT` | OPEN, REFORMAT: the programming port, 0 to 3; REFORMAT: the port held |
| 3 | `BUS` | OPEN, REFORMAT: the bus, 0 to 6; 0 to 7 from 4.57; bit 8 from 4.59, with bus 2 or 3, asks for [decoded frames](#decoded-frames-rx_frame-and-rx_fraw-from-459) |
| 4 | `ACK` | the sequence number of the block read; a write of this register alone |

Registers 0 to 3 are one frame. A SEQ other than `SEQ` + 1 is `BAD_VALUE`; the
frame last taken, sent again, is acknowledged and does nothing. A command that
is taken is acknowledged, and what became of it is on the page: `RESULT`'s high
byte says why it started nothing, or 0. Refusals: 1 `BUSY`, 2 `TARGET`, 3
`HELD`, 4 `UNSAFE`, 5 `NOT_OPEN`, 6 `NO_PIN`, 7 `BUS`. Results: 1 done, 2
`NO_LINE`, 3 `CUT`, 4 `NOT_BACK`.

`RX_DATA` is read only, 32 registers: register 0 the sequence number, registers
1 to 31 the block's 62 bytes, the low byte of a register first. With no block
waiting all 32 read 0.

## Decoded frames (RX_FRAME and RX_FRAW, from 4.59)

`RX_DATA` carries bytes, and a fast bus sends more of them than the panel
fetches ([Rates](#rates)). From protocol 4.59 the IOmcu decodes SUMD and CRSF
itself when the OPEN or REFORMAT asks: bit 8 of register 3, `BUS`, with bus 2 or
3 in the low byte (`LINK_RX_BUS_FRAMES`, 0x0100). `RX_FRAME` (0x4E) then holds the
newest frame and the decoder's counters, `RX_FRAW` (0x4F) the frame's bytes
(`shared/outputs/rx_frame_page.c`). An IOmcu that serves them reports
`LINK_CAP_RX_FRAMES` (bit 13). Boards 3 and 4 and the `SENSE_TRACE` debug image do
not: they refuse the pages with `BAD_PAGE`, and the bit with `BUS`, as a line on
any other bus does.

- `RX_CTL` reads `BUS` without the bit, and `FLAGS` bit 2 says the frames are
  decoded. `BYTES`, `BURSTS`, `PARITY`, `FRAMING` and `LOST` count as on any line.
- No record is stored: `RX_DATA` reads 0, and `BLOCKS` and `DROPPED` stay 0. The
  bytes a stop drains from the line are counted in `BYTES` and not readable.
- Without the bit, `RX_CTL` and `RX_DATA` behave as before 4.59.
- `RX_PASS` runs beside it on SUMD and, from 4.60, on CRSF, with the same decoder:
  `ENABLE` 1 leaves the counters going, and the pass-through still waits for 3
  frames that began after it.

`RX_FRAME` reads, 32 registers:

| Reg | Name | Value |
|---|---|---|
| 0, 1 | `FRAMES_LO`, `FRAMES_HI` | channel frames decoded since the line opened, 32 bits; wraps |
| 2 | `FLAGS` | bit 0 `ON` the line listens and is decoded, bit 1 `HAVE` a frame came, bit 2 `FAILSAFE` and bit 3 `FRAME_LOST` that frame's flags, bit 4 `LINK` a link report came |
| 3 | `BUS_NCH` | low byte the bus, 0xFF for none; high byte the channels the frame carries, 0 to 32 |
| 4 | `RAW_LEN` | bytes of the frame, 0 to 72 |
| 5 | `AGE_MS` | ms from the frame's last byte to the time the line has been read to; 65535 for none or longer |
| 6 | `RESYNC` | bytes dropped looking for a frame start |
| 7 | `BAD` | whole frames with a wrong CRC (cyclic redundancy check) |
| 8 | `CUT` | bytes with a parity or framing error and losses on the line; each ends the frame in progress |
| 9 | `RSSI` | the link report's signal strength, dBm, signed |
| 10 | `LQ_SNR` | low byte its link quality, %; high byte its signal-to-noise ratio, dB, signed |
| 11 | `LINK_AGE_MS` | the same for the link report; 65535 for none or longer |
| 12 to 27 | `US` | channels 1 to 16, us; 0 for a channel the frame lacks |
| 28 to 31 | `RAW_TAIL` | bytes 64 to 71 of the frame, low byte first |

`RX_FRAW` reads bytes 0 to 63 of the frame, 32 registers, low byte first. The
counts in registers 6 to 8 stop at 65535. Both pages are read only. While the
page is free or the line carries records, `BUS_NCH` reads 0x00FF, the two ages
65535 and every other register 0.

A read of `RX_FRAME` that starts at register 0 latches the newest frame, its
bytes, its flags, its ages and the counters. Every other register of both pages
reads from that latch until the next such read, so a frame that completes between
two reads does not mix with it. A request the panel repeats for a lost answer is
answered from the link's copy and does not latch again.

OPEN and REFORMAT clear the frame, the counters and the latch. After a STOP the
frame and the counters stay readable, with `ON` 0, until OPEN, REFORMAT or CLOSE.

A byte with an error ends the frame in progress, and the decoder goes on with the
next byte. The rest of that frame is then looked through for a frame start: one
bad byte in a 26-byte CRSF frame adds up to 25 to `RESYNC`.

SUMD channels 17 to 32 have no register of their own: `BUS_NCH` counts them, and
the frame's bytes carry them.

The panel sets the bit on SUMD and CRSF when the IOmcu's minor is 59 or newer
and it reports `LINK_CAP_RX_FRAMES`, and on no other bus. While `FLAGS` bit 2 is
set it reads the two pages in place of `RX_DATA` (`rx_frame_link.c`):

- `RX_FRAME` at most every 15ms (`RX_FRAME_POLL_MS`), registers 0 to 27, or all
  32 while the frames are longer than 64 bytes: 9 or 10 CAN frames.
- `RX_FRAW` at most every 100ms (`RX_FRAME_RAW_MS`), right after a read of
  `RX_FRAME`, as many registers as the frame's bytes fill: 5 to 10 CAN frames. A
  stop that came in during the read of `RX_FRAME` skips it.

The screen shows the newest frame. The frames between two reads are counted by
`FRAMES` and are no loss. An unanswered read costs one poll. A line that already
runs in the other mode, as after a link that came back, is reformatted.

## Bus receiver on the PWM outputs (RX_PASS)

From protocol 4.55, `RX_PASS` (0x4B) decodes the bytes of the line `RX_CTL`
holds and drives PWM outputs from the receiver's channels. Boards 1 and 2 serve
it (`shared/outputs/rx_pass.c`, glue in `firmware/iomcu/src/iomcu_rx.c`);
boards 3 and 4, an IOmcu before 4.55 and the `SENSE_TRACE` debug image, whose
RAM holds the trace ring, refuse it with `BAD_PAGE`. The IOmcu
decodes S.BUS, SUMD, from 4.58 PPM and from 4.60 CRSF; an `ENABLE` 1 on another
bus is refused. One decoder takes the line's bytes (`shared/outputs/rx_frames.c`), each
byte once, and hands `RX_PASS` the complete frames and the dropped ones; it runs
while `ENABLE` is 1. The line
has to be open (`RX_CTL` in `RUN`) before `ENABLE` is written. Nothing is kept
across a restart.

Each byte the line receives is given to the decoder in the main loop's pass
that takes it, before the bank's step. A complete frame commands the mapped
channels in that pass. The panel is not in the path: `RX_DATA` carries the same
bytes to the RECEIVER screen unchanged.

| Step | Time |
|---|---|
| frame's last byte to the bank's command | 0 to 1ms, mean 0.5ms (the loop runs at 1000Hz) |
| first byte to the start of the pulse, S.BUS, PWM at 333Hz | mean 5.0ms, at most 7.0ms |
| first byte to the start of the pulse, SUMD with 16 channels, PWM at 333Hz | mean 5.2ms, at most 7.2ms |
| first byte to the start of the pulse, CRSF, PWM at 333Hz | mean 2.6ms, at most 4.6ms |
| PWM at 50Hz | add 8.5ms to the mean and 17ms to the most |

The times are computed from the loop period, the frame time on the wire (3.0ms
for S.BUS, 3.2ms for SUMD, 0.6ms for CRSF) and the PWM slice's wrap; they are not measured. The
pass time of the loop with the line open is not measured.

### The map

`MAP` has one register for each of the bank's channels 1 to 16, the channels
of `CHANNELS` and `CHANNELS_HI`. Bits 0 to 7 hold the receiver channel, 1 to
16, or 0 to leave the bank channel to the bench. Bit 8 reverses it. Two bank
channels may name one receiver channel.

The value is the receiver's pulse over 1000us to 2000us as the command 0 to
1000, clamped. The bank's endpoints, slew and role then act as on any command:
with the default endpoints of 1000us to 2000us the pulse equals the receiver's
pulse to 1us, and with endpoints of 760us to 860us the same range is scaled
onto them. The IOmcu reads S.BUS in the scale `ENABLE` names ([The S.BUS scale](#the-sbus-scale)): FUTABA by default (1024 is 1500us, 0.625us a count: 224 to 1824 is 1000us to 2000us); SUMD is the channel word over 8; CRSF is 1500us at 992 and 0.625us a count: 192 to 1792 is 1000us to 2000us, and the 172 to 1811 a transmitter sends at its ends, 988us to 2012us, are clamped to it.
Reverse is the command 1000 minus the value.

A bank channel can be mapped only when its role is surface and no slot renders
it as DShot, bidirectional DShot or PPM; a channel no slot renders is accepted.
A mapped channel that becomes a throttle or an ESC or PPM output goes back to
the bench in the next pass, at its rest, and `FLAGS` bit 1 is set. A mapped
channel takes no command from `CHANNELS`, the SERVO sweep, the SERVO `HOLD` or
the throttle control while the pass-through runs; a write to those pages is
accepted and changes nothing for it. A channel that joins the map starts at
rest. A channel whose `MAP` entry changes carries no pulse and no command until
the next good frame supplies its value, and `PULSING` shows that.

### States

| State | Number | Trigger | Mapped outputs |
|---|---|---|---|
| `OFF` | 0 | `ENABLE` 0 | the bench's |
| `WAIT` | 1 | enabled, fewer than 3 good frames in a row | no pulse |
| `LIVE` | 2 | good frames | follow the frame |
| `HOLD` | 3 | the frame-lost flag, or a frame dropped for a wrong footer or CRC, a parity or framing error or a loss on the line (on PPM: a glitch, a missed edge, a slot out of range, a channel count the lock does not hold or a loss) | the last value |
| `FAILSAFE` | 4 | the frame carries the failsafe flag (S.BUS bit 3, SUMD status 0x81); never on PPM and CRSF, which have no flag | no pulse at once |
| `SILENT` | 5 | no good frame for the bus's timeout, 100ms for S.BUS, SUMD and PPM, 250ms for CRSF, at the time the line has been read to, or for twice the timeout by the clock ([Bytes in blocks](#bytes-in-blocks)) | no pulse |

A channel without a pulse is not driven: its slot renders no edge. The
state runs while the bank is SAFE and the pulse comes with the ARM, within one
pass for a channel with no slew. The ARM is not touched by any state.

- `WAIT`, `FAILSAFE` and `SILENT` return to `LIVE` after 3 good frames in a row
  without the failsafe flag, 21ms to 42ms on S.BUS (a chosen figure, not from a
  specification), with no new ARM. Frames count as in a row only while each
  comes within the silence timeout (100ms on S.BUS, SUMD and PPM, 250ms on CRSF) of the one before:
  a gap of that length restarts the count in every state. A frame with the failsafe or frame-lost flag or
  a dropped frame restarts the count. A frame read the timeout or more after it ended
  does not count: the line can have died since. `HOLD` returns to `LIVE` with one good
  frame.
- `HOLD` keeps the channels alive, so the bank's command timeout does not
  take them to rest, until the silence timeout ends it.
- Silence shorter than the timeout leaves the state and the value as they
  are. `FAILSAFE` counts its timeout from the last frame of any kind, so a
  receiver that sends failsafe frames stays in `FAILSAFE` and one that stops is
  `SILENT` after the timeout plus the time to read what waits, twice the timeout
  plus one pass at the latest.
- A frame the bus delivers with fewer channels than the map names (SUMD with 6
  channels, map to 8): that output carries no pulse and `FLAGS` bit 0 is set;
  the other outputs follow.
- A frame the decoder completes while a stop drains the line is not given to
  it.

### What stops it

A STOP, an ABORT, a CLOSE, a stop edge, a lost heartbeat and a link silent for
200ms park or close the line (above). In the pass that sees it, `ENABLE`
becomes 0, `FLAGS` bit 2 is set, and every mapped channel goes to its role's
rest. The pass-through stays off after the line returns: the way back is a
write of `ENABLE` 1 with the line open again. A write of `RX_CTL` that parks the
line acts in its own frame.

An `RX_CTL` OPEN, CLOSE or REFORMAT that the page performs changes the line's source, so
the decoder in use is not the right one: in the frame that
carries it `ENABLE` becomes 0, `FLAGS` bit 3 is set, the mapped channels go to
their role's rest and the decoder is dropped. A refused operation (the page answers with a reason),
a frame sent again and any other operation change nothing. The panel shows the reason and the user taps ON
again, which starts the decoder of the bus the line carries.

`ENABLE` 0 acts at any time, in the frame that carries it. `ENABLE` 1 and any
change of `MAP` are taken only while the bank is SAFE, with no role armed:
while it is ARMED they are refused with `BUSY`. A write of the registers as
they stand is taken.

The receiver line stays an input. A receiver's failsafe, a lost frame and a
silent line are states of this page; none of them is a bench error and none
switches an output off for the bench. CRSF's link quality is not judged by it. A bus in
to S.BUS out through the map is not part of it.

### The S.BUS scale

From protocol 4.56, `ENABLE` carries the scale that turns the receiver's count
into a pulse: bit 0 is ON, bits 1 to 2 are an `sbus_scale_t` (0 FUTABA, 1
FRSKY, 2 RADIOLINK; [Receivers: Scale](Receivers.md#scale)). `ENABLE` reads
back as written while the pass-through runs (1, 3 or 5) and 0 while it is off,
so the panel compares what runs with what it asked for.

- `BAD_VALUE`, with nothing changed: a scale of 3, a scale with ON clear, a
  scale other than 0 on a bus other than S.BUS, a bit above bit 2.
- The scale is read at `ENABLE` 1. A write of `ENABLE` 1 with another scale
  than the one that runs is an ON again: the decoder starts fresh in `WAIT`,
  `FRAMES` and `BAD` read 0, no mapped output carries a pulse before 3 good
  frames in the new scale, and the bank has to be SAFE (`BUSY` otherwise, the
  old scale and its pulses stay). The same scale written again changes
  nothing.
- A frame counted in the old scale is never read in the new one: the decoder
  that read it is gone with the write.
- An IOmcu before 4.56 reads `ENABLE` above 1 as `BAD_VALUE` and decodes
  FUTABA.

### PPM on the PWM outputs (from 4.58)

From protocol 4.58 `RX_PASS` decodes bus 7. The IOmcu runs
[`protocols/ppmin`](../protocols/ppmin/README.md) on the pin's edges, 2 bytes
each ([The PPM bus](#the-ppm-bus-bus-7-from-457)), in the pass that takes
them; a frame commands the mapped channels in that pass. The width of a slot in
us is the receiver's pulse and maps as SUMD's does: 1000us to 2000us as the
command 0 to 1000, clamped. No scale applies: `ENABLE` above 1 is refused with
`BAD_VALUE`. `BUS` reads 7 while it runs.

| State rule | PPM |
|---|---|
| `WAIT` | 2 frames with the same channel count lock the count, then 3 good frames follow: 5 complete frames, 90ms at frames of 18ms and 200ms at 40ms, counted from the sync slot that starts the first. No pulse before. |
| `HOLD` | a frame the decoder drops: an interval under 20us, a missed edge, a slot under 700us or over 2300us (a slot from 2301us to 2699us included), a channel count the lock does not hold, a record the line lost. The last value stays; one good frame ends it. |
| `FAILSAFE` | never entered: PPM has no failsafe flag. |
| `SILENT` | no good frame for 100ms, while bytes wait up to 200ms plus one pass: no pulse; 3 good frames in a row end it. |
| Channel past the count | no pulse, `FLAGS` bit 0, as for SUMD. |

A frame the decoder drops gives no pulse: the values of a frame reach the bank
only when the frame is complete and passes every rule of the decoder. The lock
holds the count of the last accepted frame; another count is dropped, and 3
frames in a row with the same new count move the lock, the first 2 of them
dropped. `BAD` counts each event that drops the frame in progress, so a frame
cut by 2 faults (a slot out of range and then a glitch) counts twice. The
channel 1 slot is known when the frame ends, at the edge that closes the sync
slot's mark: its pulse follows the slot by one frame (18ms to 40ms), plus 0 to
1ms for the pass and up to 3ms for the PWM period at 333Hz, 22ms to 44ms in all
(computed, not measured).

A receiver that keeps sending positions in its failsafe is followed: the
outputs take what it sends, and no stop comes from the receiver. Set the
receiver to send no pulses in failsafe; the state is then `SILENT` 100ms after
the last good frame, plus the time to read what waits and never more than 200ms
plus one pass, and the pulse ends.

The decoding takes the edges from the line's ring in the same pass that reads
them for the panel and does not depend on the panel's blocks. A stream that
needs more than the 4 blocks a pass the panel reads ([Rates](#rates)) drops
records of `RX_DATA` and leaves what `RX_PASS` decodes as it is. A loss the line reports (the ring
written right round) drops the frame in progress and counts in `BAD`.

### CRSF on the PWM outputs (from 4.60)

From protocol 4.60 `RX_PASS` decodes bus 3 with the decoder of `RX_FRAME`
([`protocols/crsf`](../protocols/crsf/README.md)). Channels 1 to 16 of a type 0x16
frame command the mapped channels. No scale applies: `ENABLE` above 1 is refused
with `BAD_VALUE`. `BUS` reads 3 while it runs.

| State rule | CRSF |
|---|---|
| `WAIT` | 3 good channels frames: 60ms at 50Hz, 6ms at 500Hz. |
| `HOLD` | a frame of any type with a wrong CRC, a framing error or a loss on the line. The last value stays; one good channels frame ends it. |
| `FAILSAFE` | never entered: CRSF has no failsafe flag. |
| `SILENT` | no good channels frame for 250ms, while bytes wait up to 500ms plus one pass: no pulse; 3 good frames in a row end it. A receiver that sends link reports and no channels is silent. |

- Only type 0x16 counts as a frame. The link report (type 0x14) and every other
  type with a right CRC change nothing.
- At 4Hz, the slowest rate of the specification, the frames are 250ms apart: the
  count of good frames never reaches 3 and no pulse comes. From 5Hz on it does.
- A CRSF frame ends by its length alone. After a wrong length byte the decoder
  can hold up to 63 bytes, 2 whole frames among them. When no byte has arrived for
  5ms (`RX_FRAMES_IDLE_MS`), a whole frame among them goes out and the rest is
  dropped. A frame counts from the time its own last byte arrived, whatever let it
  out, so it neither lengthens a pulse nor counts after a silence. The 5ms go by the
  times of the bytes: a stall of the main loop is no idle line.
- A receiver that sends channels in its failsafe is followed, as on PPM. Set it to
  stop them ([CRSF](Receivers.md#crsf)).
- The panel opens the line with bit 8 of `BUS`, so `RX_FRAME` serves the screen
  beside the pass-through. The bound of 64 bytes a pass holds for both together.

### The panel's end

The panel holds the line and the map for the pass-through; the RECEIVER screen
and the OUTPUTS screen only post what the user taps.
(`shared/bench/rx_pass_link.c`, glue in `firmware/panel/main/panel_rx.c`.)

- ON asks for the pass-through on a port and a bus. The panel opens the line
  (`RX_CTL`) on that port and bus, also with the RECEIVER screen closed, writes
  the map, and writes `ENABLE` 1 as soon as `RX_CTL` reads `RUN` on that port
  and bus and the bench is SAFE. The ask ends when the line is not `RUN`
  within 3000ms of ON. Against an IOmcu of 4.56 or later `ENABLE` carries the
  scale shown on RECEIVER (`sbus_in_scale`) for an S.BUS ask, 0 for any other bus.
- The map goes to the IOmcu in frames of 4 registers (one link frame), only
  the frames that differ from the IOmcu's own `MAP`, only while the bench is
  SAFE, also with the pass-through off. A frame the IOmcu answers `BUSY` is
  sent again after 1000ms. A frame answered `BAD_VALUE` is not sent again until
  the map changes or the outputs are bound anew, and an ON on that map ends at once.
- `MAP` counts bank channels, and a binding of the outputs counts them. From a
  write of the binding on, the panel sends no frame of the map and no `ENABLE` 1
  and arms no pass-through until it has read the outputs back and moved each
  entry with its output. An ON that waits for that ends after 3000ms with `OUTPUTS NOT READ: CHECK THE CAN`. `ENABLE`
  stays 1 over a new binding, which the IOmcu takes only while SAFE.
- `RX_PASS` registers 0 to 25 are read every 100ms while the ask stands or
  `ENABLE` reads 1, every 500ms otherwise. After 3 exchanges in a row without
  an answer the page counts as unknown and is tried every 100ms.
- The pulses in RAW DATA's list of driven outputs come from the panel's own
  decoder, which reads the same line through `RX_DATA`. The panel computes each
  one as the IOmcu does and with the same code: the receiver channel the
  IOmcu's `MAP` names, `rx_pass_command()` for the clamp and the reversal, and
  `out_pulse_of()` for the output's endpoints. While the list is shown and
  `ENABLE` reads 1 the panel reads the endpoints from `CHAN_CFG` (outputs 1 to
  8) and `CHAN_CFG_HI` (9 to 16), each page only while one of its outputs is
  fed: at once, at once after the bench arms or disarms (an ARM writes the
  servo profile's endpoints before it lands), and every 500ms. A pair with the
  higher endpoint first is taken as the IOmcu takes it, lower to higher. A page is a read
  of 32 registers, 10 CAN (Controller Area Network) frames, 1.55ms. A pulse is
  shown only in the state `LIVE` with the bench ARMED from RECEIVER; what the
  list shows otherwise is in
  [Receiver to PWM outputs](Receivers.md#receiver-to-pwm-outputs).
- OFF writes `ENABLE` 0 as the first exchange of the next 5ms pass of the
  control task, right after the arming service and before the line's status
  reads and every other page's exchange, in any bench state. The panel's own
  stop edge owes the same write, and so does the end of an ask that sent
  `ENABLE` 1. The cached status does not decide: after 3 unanswered exchanges
  in a row the page is unknown, and unknown means it may be on. An unanswered
  `ENABLE` 0 is sent again in every pass until a write is acknowledged or a
  read says 0.
- An ON that finds no link, or an IOmcu without the page (before 4.55, or
  without `LINK_CAP_RECEIVER`), is refused at once: no ask stands, the line
  is not held for it, and the reason is `RXP_R_LINK` or `RXP_R_NO_PAGE`.
- An ON is one ask of the user to the line module: it gives one token, which
  opens the line, or opens again a line a stop parked on the same port and
  bus, with REFORMAT, so the PROG pin stays held and the port's PWM gets no
  window. The panel closes and opens nothing of its own for an ON.
- An ON records the count of the panel's STOPs it was accepted under. A STOP
  counted after that, wherever the control task takes it between two passes,
  ends the ON with `RXP_R_STOP` before the next `ENABLE` 1 is decided and again
  before it is sent, and drops the ON's ask for the line; the `ENABLE` 0 is
  owed as for any end of an ask. An ON accepted after the STOP runs. Without a
  count of STOPs an ON is refused with `RXP_R_REFUSED` and no `ENABLE` 1 is
  written.
- The ask ends, and `ENABLE` is not written again, when: the IOmcu cut it
  (`ENABLE` reads 0 after it read 1), `ENABLE` 1 is answered `BUSY` or
  `BAD_VALUE`, the panel's own stop comes, the link goes down, or the IOmcu
  answers `BAD_PAGE`. The way back is a new ON.
- A panel talking to an IOmcu before 4.55, or one without `LINK_CAP_RECEIVER`,
  sends nothing to the page.
- An ON on bus 7 against an IOmcu with the page and a minor below 58 is
  refused at once, like an ON with no page: no ask stands, the line is not held
  for it, nothing is written to the IOmcu, and the reason is `RXP_R_PPM_OLD`
  (`NO PPM YET: UPDATE IOMCU (4.58)`; the tap on PASS-THROUGH answers
  `This IOmcu cannot pass PPM on: update it (4.58).`). S.BUS and SUMD on the
  same IOmcu are asked as before.
- An ON on CRSF against an IOmcu with the page and a minor below 60 is refused
  the same way, with the reason `RXP_R_CRSF_OLD` (`NO CRSF YET: UPDATE IOMCU(4.60)`; the tap answers `This IOmcu cannot pass CRSF on: update it (4.60).`).
- An ON names the bus the screen has chosen, with AUTO the bus the search has found.
  With AUTO and none found it is refused with the reason `RXP_R_NO_BUS` (`AUTO FOUND NO BUS: PICK ONE`). While the ask stands the search stands still on its find
  (`rx_auto_pass_on()`), so the end of the ask leaves the line as it is.
- A tap on PASS-THROUGH that the screen refuses (the bench ARMED, a bus the
  IOmcu does not decode, PPM on an IOmcu before 4.58, CRSF on one before 4.60, AUTO
  without a bus found) is also posted as an ON,
  and the link module ends it in the same pass with the reason `RXP_R_ARMED`,
  `RXP_R_REFUSED`, `RXP_R_PPM_OLD`, `RXP_R_CRSF_OLD` or `RXP_R_NO_BUS`: no ask stands, no line is held, nothing is
  written to the IOmcu, and the footer names the reason. Such an ON changes
  nothing of a pass-through that already runs: its ask, its line and the
  panel's belief that the IOmcu may feed outputs stand, and OFF, STOP and a cut
  end it with `ENABLE` 0 as usual. A change of the line's
  configuration under a running pass-through ends it with `RXP_R_BUS`
  (`LINE CHANGED: TAP AGAIN`).
- An ON that `ENABLE` does not read 1 for ends with `RXP_R_CLEAR` (`NOT TAKEN:
  TAP AGAIN`) before the panel writes CLEAR, for every writer of it. The
  IOmcu refuses the line in its failsafe; the ON waits up to 3000ms for the
  line and would be sent after the CLEAR with nobody asking
  (`test_start_clear`).
- The panel sends no scale bit to an IOmcu before 4.56: `ENABLE` is 1 and the
  IOmcu decodes FUTABA. While `sbus_in_scale` is not FUTABA, the footer of
  RECEIVER says `FUTABA ONLY: UPDATE THE IOMCU` in place of the idle line and
  while the pass-through runs.
- The scale is part of the ask. A change of `sbus_in_scale` after ON, against
  an IOmcu of 4.56 or later, ends the ask in the same pass with the reason
  `RXP_R_SCALE` (`S.BUS SCALE CHANGED: TAP AGAIN`), before any `ENABLE` 1 of
  that ask is sent, and `ENABLE` 0 goes first in the next pass as for any end
  of an ask; ARM of the pass-through's outputs is refused from that call on.
  A status read that shows `ENABLE` on with another scale than the ask ends
  it the same way. Between the setting's change and the `ENABLE` 0 reaching
  the IOmcu the IOmcu still decodes the scale ON took, one pass of the control
  task (5ms) plus one link exchange; no output is ever commanded in a scale
  the panel did not ask for. The way back is a new ON with the scale held then.

### Registers

`RX_PASS` is 26 registers, read in one window. The receiver's pulses are not on
it: the panel decodes the same line.

| Reg | Name | Value |
|---|---|---|
| 0 | `STATE` | the state above |
| 1 | `FLAGS` | bit 0 a mapped channel is not in the frame, bit 1 a mapped channel went back to the bench, bit 2 the line stopped and `ENABLE` went to 0, bit 3 the line's configuration changed (OPEN, CLOSE, REFORMAT) and `ENABLE` went to 0; bits 1 to 3 stay until `ENABLE` changes |
| 2 | `BUS` | the bus decoded: S.BUS is 0, SUMD is 2, CRSF is 3 (from 4.60) and PPM is 7 (from 4.58); 255 while off |
| 3 | `FRAMES` | good frames since `ENABLE`, modulo 65536 |
| 4 | `BAD` | frames dropped since `ENABLE`; on PPM also the events that drop a frame in progress; stops at 65535 |
| 5 | `AGE_MS` | ms since the last good frame; 65535 for none, or 65535ms or more |
| 6 | `NCH` | channels in the newest good frame |
| 7 | `FED` | bit k: bank channel k+1 is mapped |
| 8 | `PULSING` | bit k: bank channel k+1 is mapped and carries the receiver's value |
| 9 | `ENABLE` | bit 0 ON while it runs, bits 1 to 2 the S.BUS scale (from 4.56); read as written; written |
| 10 to 25 | `MAP` | bank channels 1 to 16; written |

A write has to lie inside registers 9 to 25. A link frame carries 4 registers
([Frames](Link.md#frames)), so the panel writes `MAP` in 4 frames and `ENABLE`
in one; each frame is taken whole or not at all, and the entries of a frame
that is taken are in force together. A write that touches register 0 to 8
is refused with `READ_ONLY`, one past register 25 with `BAD_RANGE`. `BAD_VALUE`: `ENABLE` above
bit 2 (0x0007), a scale of 3, a scale with ON clear, a scale other than
0 on a bus other than S.BUS, a `MAP` register with a bit outside 0x01FF, a receiver channel
above 16, reverse without a channel, a bank channel that cannot be mapped, or
`ENABLE` 1 with the line not in `RUN` or on a bus the IOmcu does not decode.
`BUSY`: see above, and a scale other than the running one.

### Not covered

What has run on a receiver and a servo is in
[Receivers on the bench](Receivers.md#receivers-on-the-bench); CRSF is held by the
host suite against frames built from the specification and against the PIO model
of the line, and is not measured on a receiver. EX Bus and iBUS bytes are received and not
decoded on the IOmcu; their silence timeouts (200ms, 100ms) are in the
bus table and take effect when their decoders run there. A receiver set to send
failsafe values is passed as it sends them on a bus without a failsafe flag.

## Older and newer

| Panel | IOmcu | What happens |
|---|---|---|
| any | 4.50 or older | both pages `BAD_PAGE`; `LINK_CAP_RECEIVER` is not reported |
| any | boards 3 and 4 | both pages `BAD_PAGE`; the capability is not reported |
| 4.50 or older | 4.51 | it never touches the pages; nothing is held |
| any | 4.54 or older | `RX_PASS` is refused with `BAD_PAGE`; `RX_CTL` and `RX_DATA` work |
| 4.54 or older | 4.55 | it never touches `RX_PASS`; nothing is mapped |
| any | 4.55 | `RX_PASS` works; `ENABLE` above 1 is refused with `BAD_VALUE`, so the scale is FUTABA |
| 4.55 or older | 4.56 | it writes `ENABLE` 1: the scale is FUTABA, as before |
| 4.56 or newer | 4.55 | it writes `ENABLE` 1 and no scale bit; RECEIVER says the IOmcu decodes FUTABA only; with another `sbus_in_scale` RAW DATA's list shows `--` for an S.BUS output, since the panel's values are not the IOmcu's |
| any | 4.56 or older | OPEN and REFORMAT with bus 7 are refused with the reason `BUS` |
| 4.56 or older | 4.57 | it never writes bus 7; the line runs the buses 0 to 6 |
| 4.57 or newer | 4.56 or older | it sends no OPEN or REFORMAT with bus 7; the ask reads refused with `BUS` |
| any | 4.57 or older | `ENABLE` 1 with the line on bus 7 is refused with `BAD_VALUE` |
| 4.57 or older | 4.58 | it never asks for bus 7 in `RX_PASS`; the pass-through runs S.BUS and SUMD only |
| 4.58 or newer | 4.57 or older | it asks nothing for PPM; the ON is refused with the reason `RXP_R_PPM_OLD` |
| 4.55 to 4.58, a build that asks for registers 26 to 41 of `RX_PASS` | any | its link module sends no window past 32 registers, so the request never leaves the panel and RAW DATA's list shows no pulse; the state, the map and `ENABLE` work |
| any | 4.55 to 4.58, a build whose `RX_PASS` has 42 registers | registers 0 to 25 are the same and the panel reads no others |
| 4.58 or older | 4.59 | it never sets bit 8 of `BUS` and reads neither `RX_FRAME` nor `RX_FRAW`; `RX_DATA` carries every bus, with the same loss at the fast rates |
| 4.59 or newer | 4.58 or older, or the `SENSE_TRACE` image | it sets no bit 8 and reads SUMD and CRSF through `RX_DATA`, with the same loss at the fast rates |
| any | 4.58 or older, or the `SENSE_TRACE` image | bit 8 of `BUS` is refused with `BUS`, `RX_FRAME` and `RX_FRAW` with `BAD_PAGE`; `LINK_CAP_RX_FRAMES` is not reported |
| 4.59 or older | 4.60 | it never asks for CRSF in `RX_PASS`; the pass-through runs S.BUS, SUMD and PPM |
| 4.60 or newer | 4.59 or older | it asks nothing for CRSF; the ON is refused with the reason `RXP_R_CRSF_OLD`; RECEIVER shows CRSF as before |
| any | 4.59 or older | `ENABLE` 1 with the line on CRSF is refused with `BAD_VALUE` |
| 4.54 or newer | 4.51 to 4.53 | it takes the IOmcu for one without the receiver pages (NO SIGNAL, no page); nothing is opened |

## What is not measured

The host suite runs the PIO programs in a model of the state machine
(`test_rxu_pio`) and the page against a fake line (`test_rx_port`). Not measured:
the pull behaviour of the pad, the pass time of the main loop with the line
open, the current limit of the PROG 5V supply for a receiver, the leakage of the
pull-up into an unpowered receiver, and the DMA ring on a chip.
