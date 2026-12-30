# The INA3221 map and windows

<sub>**English** · [Deutsch](LinkSensors-de.md)</sub>

This page describes the INA3221 configuration and measurement pages.
[The link](Link.md) covers the wiring, frame format, page map and other
pages. I2C means Inter-Integrated Circuit.

SENSE_MAP (0x35), SENSE_WIN_A (0x37) and SENSE_WIN_B (0x38) require
protocol 4.25 or later; SENSE_LIMIT (0x36) requires 4.27.
SENSE_MAP configures up to 4 TI INA3221 current monitors at addresses
0x40 to 0x43 on the sensor bus opened by SENSE. It specifies the fitted
parts, the shunt and measurement assignment for each of their 12
channels, and the FAST channel. The two window pages provide each
channel's latest 50ms window. SENSE_LIMIT sets a current limit for
each channel and flags windows that exceed it.
`shared/outputs/sense_map.c` and `sense_limit.c` hold the rules;
`test_sense_map` and `test_sense_limit` test them on the host.

Channel c is part a's channel ch for c = 3 a + ch - 1, so 0 to 11: channel 0
is CH1 of the part at 0x40, channel 11 is CH3 of the part at 0x43.

## SENSE_MAP

| Register | Name | Meaning |
| ---: | --- | --- |
| 0 | `ENABLE` | bit a: the part at 0x40 + a is fitted. 0 to 15 |
| 1 | `FAST` | the channel read every 1ms, 0 to 11, or 0xFF for none. SERVO_WIN carries its last 4 windows and SERVO_SENSE times a move on it |
| 2 to 13 | `SHUNT[c]` | channel c's shunt in 0.1mΩ, 50 to 10000 (5mΩ to 1Ω); 0 switches the channel off: it is never read |
| 14 to 25 | `WATCH[c]` | what channel c measures: 0 nothing named, 0x01 to 0x08 output channel 1 to 8, from 4.41 0x40 to 0x47 output channel 9 to 16, 0x10 to 0x13 programming port 1 to 4, 0x20 the supply; from 4.33 a board's own rails, 0x30 servo rail A, 0x31 servo rail B, 0x32 the programming ports' 5V. The IOmcu keeps it and sets IDENTITY's capability bit 3 while a channel it reads watches an output, a port or a rail. On the rbmod carrier 0x40 CH1 to CH3 hold 0x31, 0x30 and 0x32 ([Link, Boards with soldered pins](Link.md#boards-with-soldered-pins)) |
| 26 to 29 | `ID[a]` | read only: the die ID part a answered at its last probe, 0 before one |
| 30 | `FLAGS` | read only: bit a part a online; bit 4 + a part a answered with another identity; bit 8 the map has been written and is kept (`IN_FORCE`); bit 9 it has never been written and is SENSE's one part (`DERIVED`) |
| 31 | reserved | reads 0 |

Registers 0 to 25 are stored in the IOmcu's flash. A write must remain
within this range; reaching register 26 gives READ_ONLY. The proposed
values are merged into the map, then the entire map is checked. If it
is refused, every register remains unchanged. A CAN frame carries 4
registers, and each frame is such a write of its own: a frame refused
leaves the frames taken before it in the map. BAD_VALUE is returned for:

- `ENABLE` above 15;
- `FAST` not 0xFF and past 11, on a part not fitted, or on a channel whose
  shunt is 0;
- a shunt not 0 outside 50 to 10000;
- a `WATCH` value outside the list above;
- on the rbmod carrier, a map without the part at 0x40 or with another
  `WATCH` on one of its three channels; on boards 3 and 4, a map without
  the parts at 0x40 to 0x42, with another `WATCH` on one of their nine
  channels or another shunt than 200;
- a fitted part with all three shunts 0;
- a fitted part on the INA228's address while SENSE enables the INA228;
- a map whose mirrored SENSE set-up (below) SENSE itself refuses: the bus's
  pins while the map opens the bus;
- any change while the bank drives an output.

Values written for an unfitted part are retained and checked only for
range. Changing `ENABLE`, `FAST` or a shunt creates a new configuration:
core 1 reconfigures the bus and discards all readings and windows from
the previous configuration. Changing only `WATCH` does not do this.
Writing the map already in force changes nothing and is accepted in
any bank state. The same applies to the first write of the derived map
with the values it currently reports.

## SENSE and the map

Until SENSE_MAP is first written the map is derived from SENSE's one INA3221:
`ENABLE` bit a for the part at SENSE's register 8 while SENSE's ENABLE bit 1
is set, SENSE's shunt on each channel in SENSE's register 10, `FAST` that
part's CH1 while CH1 is read, and nothing watched. `FLAGS` bit 9 says so. A
bench whose panel never writes SENSE_MAP runs on SENSE's one INA3221 alone.

The first write activates the map. No subsequent write can return it
to derived mode. SENSE's ENABLE bit 1 and registers 8 to 10 then
mirror the map:

| SENSE | With the map in force |
| --- | --- |
| ENABLE bit 1 | set while a part is fitted |
| 8 `I3221_ADDR` | the mirror part: `FAST`'s part, or the lowest fitted part while `FAST` is 0xFF |
| 9 `I3221_SHUNT_DMOHM` | the mirror part's CH1 shunt, or its first shunt that is not 0 |
| 10 `I3221_CHANNELS` | the mirror part's channels with a shunt |

A SENSE write that would change ENABLE bit 1 or registers 8 to 10 is then
refused with BAD_VALUE; a SENSE write that carries them as they read is taken.
SENSE's flag bits 4 to 6 and its INA3221 die ID are the mirror part's.
SERVO_SENSE's registers 0 to 11 are the mirror part's three channels.
SERVO_WIN is `FAST`'s ring, and a capture's channel 1 on SERVO_SENSE is
`FAST`: an arm while `FAST` is 0xFF is refused with BAD_VALUE.

IDENTITY's capability bit 3 (`SERVO_SENSE`, current per output) is SENSE's
INA3221 bit while the map is derived. With the map in force it is set while a
channel the map reads (a fitted part, a shunt not 0) watches an output
channel or a programming port. It changes only with a SENSE or SENSE_MAP
write taken.

## Parts another master sets up

On board 4, the servo node(9x), the sensor bus is I2C0: SDA on GPIO 4 and SCL
on GPIO 1, one I2C block's pair (the rule is in [The link](Link.md), page
0x2B). The three INA3221s at 0x40 to 0x42 measure ports 1 to 9 on 20mΩ
shunts. The rail controller on core 0 owns their set-up: Configuration
7007h, the critical limits and Mask/Enable. SENSE reads them and writes
nothing to them.

| | Parts at 0x40 to 0x42 on board 4 | Every other part |
| --- | --- | --- |
| Written | never | Configuration, critical limits, Mask/Enable |
| Read | shunt and bus registers, 01h to 06h | also the identity, Configuration and Mask/Enable |
| Probe | one read of the first enabled channel's shunt register | identity, then the set-up written and read back |
| `ID[a]`, SENSE's die ID | 0 | the die ID answered |
| Mask/Enable at 25Hz, Configuration read back at 25Hz | not read | read |
| Scan | the address is never asked; `PRESENT`'s bit is the part's online state | asked while the part is not online |

Two layers hold the rule. The INA3221 driver sends nothing else to such a
part (`ina3221_read_only()`). The sensor bus refuses a write to a guarded
address, and a read of one at a register outside 01h to 06h, with
BAD_ARG before the wire (`sense_bus_read_only()`). A read without a register
pointer, as the scan makes, would read the register the rail controller last
named, and a read of Mask/Enable clears its alert flags. `test_sense_ro`
holds both layers to the rule.

The map on board 4 is fixed as on board 3: the parts at 0x40 to 0x42
fitted, channel c (0 to 8) watching output c + 1 (S1 to S9), every shunt
200 (20mΩ). SENSE writes no critical limit on board 4, and no
SENSE_LIMIT is seeded. The J826 module's INA228 (0x45 as shipped, 0x44 by
its solder bridge) is SENSE's as on the other boards.

Core 1's I2C queue runs I2C0. The rail controller's transactions on it go
through that queue ahead of SENSE's (`sense_i2c_outside()`,
`firmware/iomcu/src/sense_i2c.h`):

- Core 0 posts one transaction in a slot under a hardware spin lock. Core 1
  hands it to the queue as a hard transaction with the time it was posted
  as its deadline. The queue starts the earliest deadline first, so it goes
  ahead of every SENSE transaction submitted after it.
- SENSE waits for each of its transactions before it sends the next, so a
  posted transaction waits for one SENSE transaction at most.
- Worst case from the code: 60µs line check and 1,000µs timeout for the
  SENSE transaction ahead, the same 1,060µs for the rail controller's own,
  2,120µs in all. Core 1's time to reach its next serve point is not
  measured. A bus clear under way adds 24 half clocks of 5µs and up to
  100µs on each of the 9 clocks a part stretches.
- Core 0 waits 2,500µs at most. A wait that ends without a result, and any
  result other than OK, is a NACK to the rail controller.
- A transaction core 0 stopped waiting for is never sent if core 1 has not
  taken it yet. If core 1 has taken it, it runs to its end and the result
  is dropped, so a write may have reached its part.
- Common case: a 6-byte SENSE read on the wire (210µs) ahead of a 2-byte
  rail read (120µs).
- I2C1 (the TPS55285 at 0x75) stays core 0's own.

Neither safety rule depends on I2C0. F1 (VIN under 8.0V) and the RAIL
over 9.0V cut of F13 take RAIL_EN low from the ADC interrupt on core 0. The
converter's REF readback of F13 runs on I2C1. Source: servo node(9x) integration
notes 10.1 F1 and F13.

The queue's line check turns the pads' own pull-ups of GPIO 4 and 1 on for
up to 50µs when a line reads low before a start, as on every board. F4
of the integration notes asks for no internal pulls on these two pins; it
forbids the pull-up absolutely only on GPIO 34, 36 and 39.

## SENSE_WIN_A and SENSE_WIN_B

These pages expose each channel's latest complete 50ms window:
channels 0 to 5 on SENSE_WIN_A and 6 to 11 on SENSE_WIN_B. All writes
are refused with READ_ONLY. These pages are not stored in flash.

| Register | Name | Meaning |
| ---: | --- | --- |
| 0 | `WINDOW` | the window's number modulo 65536, SERVO_SENSE's register 12 |
| 1 | `FLAGS` | bit a part a online, on both pages; bit 8 a window has closed under the set-up in force (`HAVE`) |
| 2 + 5 k | `MEAN_MA` | entry k, the page's channel k: mean current in mA, signed |
| 3 + 5 k | `MAX_MA` | highest current in mA, signed |
| 4 + 5 k | `MEAN_MV` | mean bus voltage in mV, at the load side of the shunt |
| 5 + 5 k | `MIN_MV` | lowest bus voltage in mV |
| 6 + 5 k | `E_FLAGS` | bit 0 current samples, bit 1 voltage samples, bit 2 a current sample at the top of the range, bit 3 one at the bottom |

Entry k of SENSE_WIN_B is channel 6 + k. A clipped sample is left out of the
figures, as on SERVO_SENSE. A channel that is off, or of a part not online,
reads 0 throughout.

The rates, per 1ms tick at 400kHz: `FAST` every 1ms; every other channel
with a shunt in turn, one a tick, 1000 / n Hz for n of them (500Hz each for
CH2 and CH3 of one part, 90.9Hz each with 11); each bus voltage every 24ms
(41.7Hz); each part's Mask/Enable and Configuration read back at 25Hz,
except on a part another master sets up (above). The
longest tick holds 742.5µs of bus time. 4 parts with 12 channels, the INA228
and the AS5600 output encoder take 60.8% of the bus; one part with 3
channels and the INA228 take 43.4%. At most one part is probed a tick.

## SENSE_LIMIT

This page holds a current limit for each channel and flags channels
whose window exceeds it. The IOmcu sets the flag but takes no action
itself. The panel reads the flag every 200ms and treats it as an
error: the bench switches to SAFE and the supply output switches off.
From link 4.31, if a programming port holds the supply during a write
to servo memory, shutdown waits for that write to finish
([Safety, A programming port's supply](Safety.md#a-programming-ports-supply)).

| Register | Name | Meaning |
| ---: | --- | --- |
| 0 to 11 | `LIMIT_MA[c]` | channel c's limit in mA, 1 to 32767; 0 = none |
| 12 | `OVER` | read only: bit c, a window of channel c was over its limit since the last read of this register |
| 13 | `OVER_COUNT` | read only: channel windows over, modulo 65536, since the IOmcu started |
| 14, 15 | reserved | read 0 |

Registers 0 to 11 are kept in the IOmcu's flash. A write lies within them:
one that reaches register 12 is refused with READ_ONLY, a value above 32767
with BAD_VALUE, and a refused write stores none of its registers. A write is
taken in any bank state.

Core 1 judges each channel's 50ms window once, as the window closes. A
window is over when its highest current, in mA as SENSE_WIN shows it, is
above the limit: with a limit of 100mA, 100.4mA is not over and 100.5mA
is. A window is also over when one of its samples read the top of the range
and that top, not rounded, is above the limit: 163.8mV across the shunt,
1638.0mA on 0.1Ω, 163.8mA on 1Ω, so a limit of 163mA on 1Ω is passed.
A negative current is never over. A channel that is off, or of a part not
online when the window closes, is never over. Core 1 counts each channel's
windows over; core 0 adds what the counts gained whenever it takes core 1's
snapshot, so no window is missed however long core 0 takes. A limit
written applies from the next window that closes.

`OVER` retains its bits until a read includes register 12. That read
returns and clears the bits. If the reply is lost on the link, those
bits are lost to the reader, but remain included in `OVER_COUNT`.
Reconfiguration preserves `OVER` and `OVER_COUNT`. The console reads
both without clearing them.

## Kept in flash

The IOmcu's version 9 store record contains SENSE_MAP registers 0 to
25, the flag indicating whether the map is in force, and SENSE_LIMIT
registers 0 to 11. A version 9 record occupies 436 bytes in a slot of
two 256-byte flash pages: 8 slots per 4096-byte sector, 16 in the
store. A save programs both pages in one window. Programming interrupted
in either page leaves no valid record, because the record's count of
0 bits and its CRC-16 cover both pages.

At boot the limits come back through SENSE_LIMIT's write checks; a kept
value above 32767 leaves every limit 0. The map comes back after SENSE's
set-up, through the write's own
checks, and only when SENSE's set-up was taken. A kept map that is refused
there is not restored, and the map reads derived.

A store written by an earlier build holds records of version 3 to 7 in
one-page slots. This build reads the newest of them while the store holds no
record of version 8 or 9: the map then reads derived. The sector that holds
that record is not erased until the first version 9 record is written, so a
power cut before then loses nothing. A version 8 record, 308 bytes in the same
slots, holds the map and the limits as well. An IOmcu image older than 4.41
reads no version 9 record and starts as from an empty store.

## Older peers

| Panel | IOmcu | SENSE_MAP, SENSE_WIN_A, SENSE_WIN_B and SENSE_LIMIT |
| --- | --- | --- |
| 4.25 or later | 4.27 or later | served. The panel reads SENSE_MAP whole at every link-up, writes the registers of 0 to 25 that differ as SETUP > SENSORS sets them, in 1 to 9 frames with `ENABLE` and `FAST` last, and reads registers 26 to 30 every 500ms while a part is fitted. After a write taken it reads SENSE and IDENTITY again: capability bit 3 can change with `WATCH` alone. It reads SENSE_WIN_A whole while 0x40 or 0x41 is fitted in the map in force, and SENSE_WIN_B while 0x42 or 0x43 is, each on every poll after SERVO_WIN and at most every 40ms, ARMED or SAFE, for the run log's columns ([Screens](Screens-bench.md#table-and-what-the-esc-says)). It reads SENSE_LIMIT whole at every link-up, writes registers 0 to 11 in one write 500ms after the last limit edit in any bank state and only where the page differs, and reads registers 12 and 13 every 200ms while the page holds a limit that is not 0 ([Screens](Screens-setup.md#sensors-the-ina3221-parts)) |
| 4.33 or later | 4.32 or older, on the rbmod carrier | SENSE_MAP refuses the carrier's map: its `WATCH` values 0x30 to 0x32 are not in that IOmcu's list. SETUP > SENSORS marks 0x40 `NOT ACCEPTED BY THE IOMCU` until the IOmcu runs the panel's image |
| 4.25 or later | 4.25 or 4.26 | SENSE_MAP and SENSE_WIN as above; the panel sends nothing to SENSE_LIMIT, and SETUP > SENSORS marks every limit that is not OFF as not judged |
| 4.25 or later | 4.24 or older | the panel sends nothing to the four pages and sets SENSE's one INA3221 to one fitted part ([Screens](Screens-setup.md#sensors-the-current-monitors)) |
| 4.24 or older | 4.25 or later, map derived | the panel never reads or writes the four pages. SENSE keeps its one INA3221. Kept limits are judged and `OVER` holds its bits until something reads it |
| 4.24 or older | 4.25 or later, map in force | SENSE's ENABLE bit 1 and registers 8 to 10 read the mirror part. A SENSE write that changes them is refused with BAD_VALUE, so that panel cannot change the INA3221 set-up. The INA228, the encoder and the pins stay its own |

## On the console

An image built with `IOMCU_CONSOLE=ON` prints the map every 3s while a part
on SENSE is enabled, after the two `sense` lines
([First run on hardware](FirstRun.md#8-current-monitors-ina228-ina3221)):

```
rcbench-iomcu: sense map fit 0x3 fast 0 flags 0x0103 | mA 120 4 0 310 0 0 0 0 0 0 0 0 | over 0x008 count 3
```

`fit` is `ENABLE`, `fast` is `FAST` (255 for none), `flags` is `FLAGS`, the
12 figures are each channel's `MEAN_MA` from channel 0 on, and `over` and
`count` are SENSE_LIMIT's `OVER` and `OVER_COUNT`.
