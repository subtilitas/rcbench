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
nothing of the frames on it. It sends bytes with the time each arrived. The
panel finds the frames: S.BUS with `protocols/sbus`.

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

On the rbmod carrier the ports are J1 positions 1 to 4, GPIO 0, 13, 14 and 15.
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

OPEN and REFORMAT name the port and the bus. `BUS` is refused for a number past the table.

The panel changes the bus of a held port with REFORMAT: every step of AUTO, a choice of bus in the bus face and the restart of a stopped line. It closes the page only to leave the port or the screen. With an IOmcu before 4.54 the panel closes the page only when the screen's ask for the port ends (leaving the screen, or a change of port), whatever the status reads return; it offers no AUTO and makes no change of bus on a held port, because closing and opening the line would give the port the pin between the two and its PWM could pulse on the receiver's signal line; the state line says so, and leaving RECEIVER and entering it again chooses the bus. A restart of a stopped line is refused as well (the state line reads `To restart, leave RECEIVER and enter it again.`); leaving the screen closes the line and entering it opens it. A change of port still closes and opens the line, because it leaves the port.

| Bus (number) | Baud | Format | Input | Idle pull |
|---|---|---|---|---|
| S.BUS (0) | 100000 | 8 bits, even parity, 2 stop bits | inverted | pull-down |
| iBUS (1) | 115200 | 8 bits, no parity, 1 stop bit | | pull-up |
| SUMD (2) | 115200 | 8 bits, no parity, 1 stop bit | | pull-up |
| CRSF (3) | 416666 | 8 bits, no parity, 1 stop bit | | pull-up |
| SRXL2 (4) | 115200 | 8 bits, no parity, 1 stop bit | | pull-up |
| EX Bus (5) | 125000 | 8 bits, no parity, 1 stop bit | | pull-up |
| EX Bus, 250000 (6) | 250000 | 8 bits, no parity, 1 stop bit | | pull-up |

The panel decodes S.BUS only. SRXL2 is received without its handshake, so a
receiver that waits for the handshake sends nothing. The pull-up on a
non-inverted line into an unpowered receiver leaks a current that is not
measured.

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

| Record | Bytes |
|---|---|
| 0 | the data bytes in the record, 1 to 56 |
| 1 | flags: bit 0 parity error, 1 low stop bit, 2 bytes lost before the record, 3 continues the record before, 4 records before this one were dropped |
| 2 to 5 | the 1us timer when the record's first byte arrived, low byte first |
| 6 on | the data |

A block is 62 bytes of whole records, then bytes of 0. A record is never cut
across two blocks. The records of a pass are sealed at its end, so a block holds
what one or a few passes received. The queue holds 4 blocks. A record that does
not fit a full queue is dropped and counted in `DROPPED`; the next record stored
carries flag 4.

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
An acknowledgement that frees room in a full queue also seals the record that
waited for it, while the page is parked too.
Sequence numbers run 1 to 65535 and then 1 again; 0 means no block waits.

Bus time of a block: 1 request, 8 data frames and 1 acknowledgement, about
1.6ms (0.155ms a frame, [Budget](Link.md#budget)). An S.BUS frame every 7ms is
one block of 31 bytes, 11% of the bus at 71 blocks a second.

## Registers

`RX_CTL` reads:

| Reg | Name | Value |
|---|---|---|
| 0 | `STATE` | 0 `FREE`, 1 `RUN`, 2 `STOPPED`, 3 `NOT_BACK` |
| 1 | `SEQ` | the last SEQ taken |
| 2 | `OP` | the last operation |
| 3 | `RESULT` | low byte the result, high byte the last command's refusal |
| 4 | `FLAGS` | bit 0 `STOPPED`, bit 1 a block waits |
| 5 | `LINE` | low byte 0 parked, 1 listening; high byte the GPIO, 0xFF for none |
| 6 | `PORT` | the port held, 0xFF when free |
| 7 | `BUS` | the bus opened, 0xFF when free |
| 8, 9 | `BYTES_LO`, `BYTES_HI` | bytes received since OPEN |
| 10 | `BURSTS` | bursts started since OPEN |
| 11 | `BLOCKS` | blocks sealed since OPEN |
| 12 | `PARITY` | bytes with a parity error since OPEN |
| 13 | `FRAMING` | bytes with a low stop bit since OPEN |
| 14 | `LOST` | losses on the line since OPEN: the ring written right round while no read came (a stall of 178ms or more), a stalled FIFO, a DMA error; the entries waiting are given up and the next record carries the LOST flag |
| 15 | `DROPPED` | records not stored for a full queue |
| 16 | `STALE_ACKS` | acknowledgements of no block waiting |
| 17 | `T_MS` | ms in this state |
| 18 | `ERR_PPM` | the line's bit time error, ppm |

The counts stop at 65535 except `BYTES`. They are 0 while the page is free.

`RX_CTL` writes:

| Reg | Name | Value |
|---|---|---|
| 0 | `CMD` | 1 OPEN, 2 CLOSE, 3 ABORT, 4 STOP, 5 REFORMAT (from 4.54) |
| 1 | `SEQ` | `SEQ` + 1 modulo 65536 |
| 2 | `PORT` | OPEN, REFORMAT: the programming port, 0 to 3; REFORMAT: the port held |
| 3 | `BUS` | OPEN, REFORMAT: the bus, 0 to 6 |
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

## Older and newer

| Panel | IOmcu | What happens |
|---|---|---|
| any | 4.50 or older | both pages `BAD_PAGE`; `LINK_CAP_RECEIVER` is not reported |
| any | boards 3 and 4 | both pages `BAD_PAGE`; the capability is not reported |
| 4.50 or older | 4.51 | it never touches the pages; nothing is held |

## What is not measured

The host suite runs the PIO programs in a model of the state machine
(`test_rxu_pio`) and the page against a fake line (`test_rx_port`). Not measured:
the pull behaviour of the pad, the pass time of the main loop with the line
open, the current limit of the PROG 5V supply for a receiver, the leakage of the
pull-up into an unpowered receiver, and the DMA ring on a chip.
