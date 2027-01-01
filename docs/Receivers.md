# Receiver buses

<sub>**English** · [Deutsch](Receivers-de.md)</sub>

First time here? [Connect and check a receiver](FirstReceiver.md) shows it with pictures,
step by step.

![RECEIVER with 5 numbers: kind of signal, place, PROG 5V ON, LIVE, channels](img/menu-receiver.png)

Does the signal of the transmitter arrive? RECEIVER shows all channels of your
receiver. You move a stick and see which channel moves.

## What you need

- a receiver that is bound to your transmitter. It puts out all channels over a single
  cable: S.BUS, SUMD, CRSF, EX Bus or PPM. One of them is on the receiver or in its
  manual.
- a connecting cable with servo plugs at both ends
- a receiver that takes 5V. Check in its data sheet first.

The receiver goes to the **programming port (J1)**, the right one seen from the front.
It always has 5V there, as soon as you switch them on.

![The plug on place 1: signal on top, + in the middle, minus at the bottom](img/first-servo-pins.png)

## Check the receiver

1. **Plug it in:** connect the bus output of the receiver to J1, place 1 at the far left.
   The signal goes on top. Check on the receiver where signal, + and minus are.
2. Switch the transmitter on.
3. Tap RECEIVER on the start page.
4. Tap the field for the kind of signal at the top and choose AUTO. The RCbench then
   searches by itself.
5. Tap the field beside it and choose J1-1 PROG PORT.
6. Hold PROG 5V ON for 2 seconds. The receiver gets its voltage.
7. After a few seconds the right reads LIVE in green. Move the sticks: the lines move
   along.
8. Tap PROG 5V OFF and unplug the receiver.

**It reads something else?**

- **NO SIGNAL:** nothing arrives. Check plug, place and whether the receiver has its
  light on ([help](Problems.md#receiver-shows-no-signal)).
- **FAILSAFE:** the receiver runs but does not hear the transmitter.

**Tip:** switch the transmitter off. Then you see what your receiver puts out when the
signal is lost.

## Extras

- **Move servos from the transmitter:** under MAPPING you give each servo on the servo
  port (J2) a channel, then you switch PASS-THROUGH ON
  ([step by step](#receiver-to-pwm-outputs)).
- **RAW DATA** shows what exactly arrives on the wire.

## Details

## Support

| Bus | Wire | State |
| --- | --- | --- |
| S.BUS | inverted 8E2 UART (universal asynchronous receiver-transmitter), 100000 baud, one pin | received on a programming port of boards 1 and 2 and decoded on the panel |
| SUMD (Graupner HoTT) | UART, 8N1, not inverted, 115200 baud, one pin | received on a programming port of boards 1 and 2; decoded on an IOmcu of link 4.59 or later, on the panel with an older one ([Rates](#rates)) |
| CRSF (TBS Crossfire, ExpressLRS) | UART, 8N1, not inverted, 416666 baud, one pin, receiver to bench only | received on a programming port of boards 1 and 2; decoded on an IOmcu of link 4.59 or later, on the panel with an older one ([Rates](#rates)) |
| EX Bus (JETI) at 125000 baud (EX125) and 250000 baud (EX250) | UART, 8N1, not inverted, one pin, receiver to bench only | received on a programming port of boards 1 and 2 and decoded on the panel |
| PPM (pulse-position modulation) sum signal | all channels on one wire, 4 to 16 channels of 700us to 2300us, one pin | received on a programming port of boards 1 and 2 with an IOmcu of link 4.57 or later and decoded on the panel ([PPM](#ppm)) |
| iBUS, SRXL2 | UART, 8N1, one pin each | the IOmcu receives their bytes ([Receiver bus on a programming port](LinkRx.md)); the panel has no decoder for them |

Every bus is one signal wire plus ground into an IOmcu pin. No external
parts are needed. The IOmcu receives only; SRXL2 transmit, which a receiver
may need for its handshake, is not built. Boards 3 and 4 do not serve the
receiver pages.

## Connect a receiver

The receiver is wired to one position of J1 on the rbmod carrier. Positions 1
to 4 are the programming ports J1-1 to J1-4 (GPIO 15, 14, 13 and 0 on V2,
GPIO 14, 13, 0 and 15 on V1, [Carrier: V1 or V2](Carrier.md#v1-or-v2)).

| Receiver | J1, position n |
| --- | --- |
| signal | the signal pin |
| ground | ground |
| supply | the position's supply pin, which the PROG 5V box feeds |

A board whose programming ports have no supply of their own (the generic board
1) runs them from the PD (Power Delivery) mini, as the servo outputs: the servo
supply box of RECEIVER then feeds the receiver too, and the voltage set must suit
both ([The servo supply](#the-servo-supply)).

1. Open RECEIVER from the menu. The IOmcu opens the line on the port chosen
   in the port face right of the tabs and holds it while the screen is on top.
2. Choose the port in the port face. The face names it as the SERVO page does,
   `J1-2 PROG PORT`. Until a port is chosen it is the first of the list: J1-1 on
   the rbmod carrier, port 1 on another board. A change of port closes the line and opens it again.
3. Switch the receiver's supply on with PROG 5V ON, a 2s hold in the left box
   under the lanes. PROG 5V OFF acts on the press. The box switches the supply of all
   four ports together; leaving RECEIVER switches it off if this screen
   switched it on. The current limit of the supply for a receiver is not
   measured.
4. The state block reads LIVE once frames arrive.

The bus face lists AUTO, S.BUS, SUMD, CRSF, EX125, EX250 and PPM, and a tap on a row chooses the bus. PPM is offered only to an IOmcu of link 4.57 or later: with an older one the row is set apart in a dim colour, a tap on it chooses nothing and the notice reads `PPM needs an IOmcu of link 4.57 or later. Update the IOmcu.` While the bus is S.BUS the list ends with the S.BUS scale ([Scale](#scale)). A change
of bus closes the line and opens it again with the new bus's baud, character
format and input level. The setting `rx_bus` holds 0 for AUTO or a bus's
number plus 1 (S.BUS 1, SUMD 3, CRSF 4, EX125 6, EX250 7, PPM 8), and `rx_port` holds the port, 0 to 3, or 4 while none was chosen. Every choice in the bus face and the port face asks for a save.

### AUTO

AUTO searches for the bus of the receiver. The control task opens one bus
after another on the chosen port and leaves a bus when it has had its turn:

| Step | Rule |
| --- | --- |
| Order | S.BUS, SUMD, CRSF, EX250, EX125, PPM, then S.BUS again. Buses the panel does not decode are not tried, and PPM is tried only on an IOmcu of link 4.57 or later. The lap is 3.6s with PPM and 3.0s without |
| Turn | 600ms, counted from the moment the IOmcu reports the line open on the bus tried; no time counts while the line closes or opens |
| Found | the decoder of the bus takes 3 frames after the turn began (frames counted before it, as on a return to the bus found earlier, do not count), and the frames with a right start and a wrong tail or CRC (BAD TAIL, BAD CRC) are at most one eighth of the frames taken |
| Kept | a found bus stays open for as long as it sends |
| Lost | the decoder reads silence (100ms on S.BUS, SUMD and PPM, 250ms on CRSF, 200ms on EX Bus) and 2000ms later the search begins again at S.BUS |

While a bus is on trial the BUS row reads `TRY SUMD`, and the state block
names it: `Looking for the bus: trying SUMD.` When a bus is found the row
reads `AUTO SUMD`. A chosen bus is opened as it is and never searched. A STOP, a stop edge, a
safety stop and a silent link park the line, and the search stands still with
it: no bus is opened or given up while the line is parked, and the BUS row
keeps the bus last asked. A tap on the state block opens the line again on that
bus and starts its turn anew. Every choice in the bus face (a bus or AUTO) or in the port face is the user's
ask, also when it names the bus or port already in force: it opens the line and,
on AUTO, begins the search at S.BUS. Nothing else resumes a parked line or the
search. A STOP that arrives in the same 5ms pass as a choice or a tap leaves the
line parked. The panel sends an OPEN or REFORMAT only for an ask of the user
(a choice, a tap, opening the screen, a link that comes up) or for a step of
the search on a line that runs and is not parked; each ask gives one command
(sent again at most 3 times when no answer comes) and any later STOP cancels
it. A page that reads STOPPED stays STOPPED until the user asks, whatever
stopped it: the panel's STOP, the safety stop, a stop edge or the page giving
the line up. A STOP whose answer is lost and an ask made right after it leave
the page STOPPED; the next choice or tap opens it. A command that gets no answer in 4 sends ends the same way: the state
line reads `The IOmcu did not answer. Tap to retry.`, the line stays as it is,
nothing is sent again and the search stands still until a tap or a choice. A
change of port begins the search again at S.BUS.

A decoder takes only frames with its own start and its own tail or CRC, so a
stream of one bus gives no frame on the decoder of another. The PPM decoder
takes the line's bytes as edges: the first slot of a UART stream is under
700us, so it drops the frame and counts it in BAD SLOT. PPM is found after 2
frames that lock the channel count and 3 more that count, 5 frames: 100ms to
200ms at 18ms to 40ms frames, inside the 600ms turn. S.BUS carries no
checksum: its frames are accepted by the footer byte (low nibble 0 or 4)
alone, which the 1 to 8 rule above holds against a line read at the wrong baud.
SUMD and iBUS share the line format (115200 baud, 8N1); they are told apart by
header and checksum, and the panel decodes SUMD only, so a receiver sending
iBUS is not found. The two EX Bus rates carry the same packets; the line tells
them apart by its baud, and EX250 is tried first. A receiver that sends only
after a handshake, or that sends less often than every 600ms, may be left
before it is found; a bus chosen by hand has no turn.

While the line is open, the bench may arm and drive its other outputs. Only
the held port's PWM is blocked. A STOP, a stop edge, a lost heartbeat and a
link silent for 200ms park the line; the state block then reads NO SIGNAL
with `Stopped: tap to listen again.`, and a tap on the state
block opens the line again.

## States

The RECEIVER screen shows up to sixteen channels with history, the two digital
channels of S.BUS, the frame rate and the counters (frames, resyncs, bad footers
or bad CRCs, LINE ERR). On CRSF the receiver's link report takes the place of
the digital channels. On PPM the counter FRAMES DROPPED takes their place and
the bad-frame counter reads BAD SLOT. A bus whose frames hold fewer channels leaves the lanes
past them empty. The state block shows one of:

| State | Meaning | Action |
| --- | --- | --- |
| LIVE | frames arriving, transmitter received | values are valid |
| FRAME LOST | this frame did not arrive intact | occasional at range; frequent on the bench indicates wiring or decoder |
| FAILSAFE | the receiver has lost the transmitter and is sending its failsafe values | treat as stop; the values are well-formed but are not valid transmitter commands |
| NO SIGNAL | no frame within the bus's timeout (100ms on S.BUS, SUMD and PPM, 250ms on CRSF, 200ms on EX Bus), or the line is not listening; the line under the word says why | receiver power, wiring, port; a tap on the word after a stop or a refusal |

LINE ERR sums the bytes with a parity or framing error, the bytes lost on the
line and the records the IOmcu could not hold, since the line opened. None of
them switches an output off. The silence timeouts are 100ms for S.BUS, iBUS,
SUMD, SRXL2 and PPM, 250ms for CRSF and 200ms for EX Bus.

### Rates

RATE is the frames counted between two reads at least 1000ms apart, divided by
the time between them. The host suite holds it within 2Hz at 100Hz to 1000Hz
with a screen pass of 20ms, 100ms and 250ms.

An IOmcu of link 4.59 or later decodes SUMD and CRSF itself
([Decoded frames](LinkRx.md#decoded-frames-rx_frame-and-rx_fraw-from-459)).
FRAMES and RATE count every frame, at any rate the line carries. The panel
fetches the newest frame at most every 15ms: the lanes and RAW DATA show that
one, and the frames between two fetches are counted, not shown and no error.

An IOmcu before link 4.59 and the `SENSE_TRACE` debug image hand the panel the
bytes of these two buses, as every IOmcu does for S.BUS, EX Bus and PPM. SUMD
with up to 16 channels at 10ms and CRSF at 150Hz are carried whole. SUMD with 32
channels and CRSF at 250Hz and above can lose records: it depends on the pass of
the panel's control task, 20ms and 16ms at the longest for these two
([Rates](LinkRx.md#rates)). When records are lost, DROPPED
and LINE ERR grow and RATE reads less than the source's rate. The line
under LIVE reads `Frames are skipped. Update the IOmcu.` from the first dropped
record until 3000ms after the last one.

A receiver in failsafe sends sixteen plausible, smoothly moving channel values.
To check a receiver's failsafe behaviour, switch the transmitter off and watch
the state block. Most receivers make the failsafe behaviour configurable.

## RAW DATA

The RAW DATA tab of RECEIVER shows the bytes of the newest frame the panel holds,
eight to a row, and these lines under them. On SUMD and CRSF decoded on the IOmcu
the bytes change at most every 100ms.

- The byte count of the frame and the frame gap of the bus: the silence at
  which the decoder ends a frame. The gap is the protocol's constant (2000us
  for S.BUS, 1000us for SUMD), not a measurement of the receiver. A bus that
  ends a frame by its length and a CRC (cyclic redundancy check) shows no gap.
- RESYNC and BAD TAIL (BAD CRC where the frames end in a CRC): the decoder's
  counters. RESYNC counts the bytes dropped in search of a frame start. On S.BUS
  a frame that a gap cut counts 1, whatever its length; PPM counts edges
  ([PPM](#ppm)).
- PARITY, FRAMING, LOST and DROPPED: the parts of LINE ERR.
- BYTES and BURSTS: what the line received.

All counters count from the open of the line. The IOmcu keeps them; each stops
at 65535 except BYTES. A counter reads `---` while the line is not listening.

| Counter | Counts | Unit |
| --- | --- | --- |
| PARITY | bytes whose parity bit is wrong | per byte |
| FRAMING | bytes whose stop bit is low | per byte |
| LOST | losses on the line: the receive ring written right round before a read came (a stall of 178ms or more at 115200 baud, of 49ms or more at CRSF's 416666 baud), a stalled FIFO (first in, first out buffer), a DMA (direct memory access) error | per event |
| DROPPED | records the IOmcu's queue to the panel did not hold; stays 0 on SUMD and CRSF decoded on the IOmcu | per record |
| BYTES | bytes received | per byte |
| BURSTS | bursts started: bytes less than 4 character times apart are one burst | per burst |

LINE ERR on the state card is PARITY + FRAMING + LOST + DROPPED. A LINE ERR
that grows while RESYNC and BAD TAIL stay at 0 shows in these lines whether
the receiver's bytes are wrong (PARITY, FRAMING) or the line or the panel
dropped them (LOST, DROPPED).

![RAW DATA with the line counters](img/analyser-raw-lineerr.png)

On PPM the view lists widths, not line bytes. The sync slot and the mark are
the first two rows of the grid, then one entry a slot, down the left column
for channels 1 to 8 and down the right one for channels 9 to 16:

```
SYNC 5047us
MARK 300us, negative
CH01 1500us    CH09 1500us
CH02 1513us    CH10 1500us
```

- SYNC is the sync slot's width. The sync slot includes its mark.
- MARK is the mean width of the short level in the frame, and the polarity
  names that level: positive when the mark is high, negative when it is low.
  The polarity is a finding of the decoder; it is not a setting.
- CHnn is the channel's slot in us, measured from one rising edge to the next.
  The first column is slots 1 to 8, the second slots 9 to 16.
- The line under the grid reads the channel count and the frame's length, for
  example `8 channels, frame 22500us`. The length is the sum of the slots and
  the sync slot. The line replaces the byte count and the frame gap, which PPM
  has none of.
- The decoder line reads RESYNC and BAD SLOT, as the state card does.

The raw bytes behind the view are 2 bytes a slot, low byte first, for each
channel, then the sync slot, the mark width and one polarity byte (1 when the
mark is the low level): 5 + 2 n bytes, 37 for 16 channels and 21 for 8. They
are not shown. BYTES counts the line's bytes, 2 for each edge. A frame of
fewer than 5 bytes is drawn as no frame.

![RAW DATA on PPM, 8 channels, positive mark](img/analyser-raw-ppm.png)

![RAW DATA on PPM, 16 channels, negative mark](img/analyser-raw-ppm16.png)

The blocks of RAW DATA have places of their own: the byte grid, or the widths
of PPM, in the left 278px from body y 112, the list of the outputs the receiver drives
([Receiver to PWM outputs](#receiver-to-pwm-outputs)) from x 308, and the four
lines (byte count, decoder counters, two lines of line counters) under both,
from y 300 at a 20px pitch. The lines end at y 376, above the PROG 5V box
at y 380. The byte rows are 24px apart up to 8 rows (64 bytes) and 18px apart
beyond, so a frame of up to 72 bytes (SUMD 69, CRSF 64, EX Bus 32, S.BUS 25)
ends above y 300. The PPM view takes 2 header rows and up to 8 slots to a
column, 18px apart from 7 slots on and 24px apart below, and ends above y 300
for any channel count from 4 to 16. The list takes 8 rows to a column, two columns for 9 to 16
outputs. With no frame decoded the text "No data decoded yet." takes the
grid's place and the byte count and decoder lines are not drawn.

![RAW DATA with a 72-byte frame and the PROG 5V box](img/analyser-raw-long-rbmod.png)

![RAW DATA with no frame, 4 outputs mapped and the PROG 5V box](img/analyser-raw-nodata-rbmod.png)

## S.BUS

- No checksum. The decoder frames on the inter-frame gap, not on the header
  byte, which is also a valid channel value.
- Frame: 25 bytes. Header 0x0F, sixteen 11-bit channels packed end to end, a
  flags byte carrying the two digital channels, frame-lost and failsafe, and a
  footer.
- Footer: the specification says 0x00; receivers also send 0x04, 0x14, 0x24 and
  0x34. The decoder accepts a low nibble of 0x0 or 0x4.

### Scale

A channel is a count from 0 to 2047. Which count is which pulse width differs
between receivers, and the RECEIVER screen turns the count into microseconds
with one of three conventions. Each is a line, pulse = reference pulse +
(count - reference count) * slope, rounded to 1us with a half going up and
clamped to 800us to 2200us:

| Scale | Reference | Slope |
| --- | --- | --- |
| FUTABA (default) | 1024 is 1500us | 0.625us a count |
| FRSKY (EdgeTX) | 992 is 1500us | 0.625us a count |
| RADIOLINK | 171 is 988us | 1024/1703us a count (0.601) |

FUTABA is the default because Futaba defined the protocol. The counts of three
receivers for a transmitter that shows 988us at -100%, 1500us at 0% and
2012us at +100%:

| Receiver | -100% | 0% | +100% |
| --- | --- | --- | --- |
| Graupner GR-16 (Futaba style) | 205 | 1024 | 1841 |
| Radiolink R8XM via MULTI RadLink | 171 | 1023 | 1874 |
| FrSky convention | 172 | 992 | 1811 |

The scale is set on RECEIVER while the bus is S.BUS, or AUTO has found S.BUS:
the bus list ends with the rows FUTABA, FRSKY and RADIOLINK, set off by a
rule. A tap on a row sets the scale and closes the list. The BUS row of the
state card names the scale after the bus (`S.BUS FUTABA`). The setting is
`sbus_in_scale` (0 FUTABA, 1 FRSKY, 2 RADIOLINK) and stays after a restart.
Each lane of CHANNELS shows the count the receiver sent in the 8 x 16 face
under its pulse, so the scale in force can be checked against the receiver.

A scale change applies from the next frame. From link 4.56 the scale also
reaches the IOmcu. The pass-through decodes in `sbus_in_scale`, taken when PASS-THROUGH
is switched on; a change of the scale while PASS-THROUGH is on ends it and the
footer reads `S.BUS SCALE CHANGED: TAP AGAIN` (see
[Receiver to PWM outputs](#receiver-to-pwm-outputs)). The S.BUS output counts in
the setting `sbus_out_scale`, the row S.BUS scale of the SERVO list
([Servo](Servo.md#sbus-servos)). An IOmcu before 4.56 decodes and sends FUTABA
whatever the settings hold, and the panel sends it no scale bit: while
`sbus_in_scale` is not FUTABA the footer of RECEIVER reads `FUTABA ONLY: UPDATE THE IOMCU`.

## SUMD

Source: Graupner, "HoTT SUMD Data Protocol", revision 01, 06/12/12,
<https://www.deviationtx.com/media/kunena/attachments/98/HoTT-SUMD-Spec-REV01-12062012-pdf.pdf>.
The decoder (`protocols/sumd`) is written from that document.

- Wire: 115200 baud, 8 data bits, no parity, 1 stop bit, not inverted. The
  IOmcu pulls the pin up while it listens. The receiver sends a frame every
  10ms, the bytes of a frame less than 50us apart.
- Frame: vendor byte 0xA8, status, channel count n (2 to 32), n channel words of
  16 bits (high byte first) and a CRC-16 (high byte first). The longest frame
  is 69 bytes. RAW DATA shows up to 72 bytes.
- Status 0x01 is a live frame. Status 0x81 is a frame with the transmitter's
  failsafe values: the screen reads FAILSAFE. Any other status is an invalid
  frame; the decoder drops it and counts the bytes in RESYNC.
- A channel word is 8 times the pulse width in microseconds: 12000 is 1500us,
  8800 is 1100us, 15200 is 1900us. The lanes show the first 16 channels; a
  frame with more channels is decoded whole and its CRC checked over all of it.
- CRC: polynomial 0x1021, bit 15 first, over the header and the data. The
  specification gives the update function and no start value for the
  register. The decoder starts it at 0 (the CRC-16/XMODEM start). A Graupner
  GR-16 set to SUMD with 10 channels sends frames that pass with this value:
  BAD CRC stays 0 ([Receivers on the bench](#receivers-on-the-bench)). With a
  wrong value no frame is accepted: BAD CRC counts every frame and the state
  stays NO SIGNAL. A receiver of another make has not been read.
- A silence of 1000us inside a frame drops it (a chosen value; the document
  gives the 50us byte spacing and the 10ms frame period). A frame whose CRC is
  wrong is counted in BAD CRC and not shown; the decoder then looks for the
  next 0xA8 inside the bytes it held.
- The channel count is a receiver setting. A receiver set to 2 channels sends
  2-word frames, and the lanes past CH02 stay empty.
- Rate: 100 frames a second. With an IOmcu before link 4.59 frames of 32 channels
  are not carried whole ([Rates](#rates)).

## PPM

PPM (pulse-position modulation) sum puts all channels on one wire. A frame is
a run of slots. Each slot starts with a mark, a short pulse of fixed width, and
ends where the next slot's mark starts; the slot's length is the channel's
pulse width. A longer sync slot closes the frame. The bench measures a slot from
one rising edge to the next, so the mark's level does not matter: a positive
signal (mark high) and a negative one (mark low) give the same slots, and the
RAW DATA names the polarity found.

There is no specification of the signal. The decoder (`protocols/ppmin`) is
written from two public pages, Wikipedia's article "Pulse-position modulation"
and the EdgeTX manual, and from the project's own brief; no other
implementation was read. The pages give a frame of about 22.5ms that "can vary",
a mark of 0.3ms and the names of a transmitter's settings (frame length, pulse
length, polarity), and no numbers for the rest. Every limit below is chosen:

| Rule | Value | Result |
| --- | --- | --- |
| Channels in a frame | 4 to 16 | a frame outside it is dropped, BAD SLOT |
| Channel slot | 700us to 2300us | a slot outside it, or from 2301us to 2699us, drops the frame, BAD SLOT |
| Sync slot | 2700us or more | closes the frame |
| Shortest interval between two edges | 20us | a shorter one drops the frame, RESYNC |
| Two edges of one level in a row | | a missed edge: the frame is dropped, RESYNC |
| Channel count | the same in 2 frames in a row before the first is shown; a new count needs 3 frames in a row | a frame with another count while locked is dropped, BAD SLOT |

The signal carries no check value, so the lock on the channel count is the
check: a missed edge merges two slots and a spurious pulse splits one, and either
changes the count. Two merges and two splits in one frame that leave the count
unchanged are not found (not measured). The first frame is shown from the third
frame of a stream. Channel 1 of a shown frame is one frame old (18ms to 40ms)
plus up to 2ms.

The IOmcu times the edges with a resolution of 1us and sends each edge as 2
bytes ([The PPM bus](LinkRx.md#the-ppm-bus-bus-7-from-457)); a slot is the
difference of two stamps. The accuracy on the wire is not measured, and neither
is the edge jitter of a transmitter.

- Wire: one pin, input only, 3.3V logic, pulled up while the bus is open. With
  nothing connected the line is high, no edge arrives and the screen reads NO
  SIGNAL. The pin takes 5.0V at most; a source above that needs your own
  divider, the carrier has none. Every pin of J1 has a 120Ω series resistor.
  The level of a transmitter's trainer jack is not known: measure it before you
  connect it.
- IOmcu: PPM needs link 4.57 or later. With an older IOmcu the panel sends no
  OPEN and no REFORMAT for bus 7, the bus list does not offer PPM, AUTO does
  not try it, and a stored choice of PPM reads NO SIGNAL with `This IOmcu takes
  no PPM. Update it.`
- Failsafe: PPM has no failsafe flag, and the state line under LIVE reads
  `No failsafe flag on PPM.` A receiver in failsafe does one of two things, set
  in the receiver: it stops the pulses, and the screen reads NO SIGNAL 100ms
  after the last frame; or it keeps sending the last or a set position, and the
  screen reads LIVE. To check, switch the transmitter off and see which.
- Counters: FRAMES counts frames shown. RESYNC counts the edges refused: an
  interval under 20us or two edges of one level in a row. Each drops the frame in
  progress. BAD SLOT counts frames dropped for a
  slot outside its range or a channel count the lock does not hold. FRAMES
  DROPPED counts frames in progress that a lost or dropped record of edges cut;
  LINE ERR counts the records (LOST, DROPPED).
- Block rate: the panel takes up to 4 blocks a pass of its control task
  ([Rates](LinkRx.md#rates)). An edge is 2 bytes, a frame of n channels has
  2 (n + 1) edges, 4 (n + 1) bytes, and a record holds at most 56 bytes. A
  frame of up to 13 channels is one record and one block a frame; a frame of 14
  to 16 channels is two blocks. 8 channels are 44 blocks a second at 22.5ms
  frames and 56 at 18ms. 16 channels are 111 blocks a second at 18ms frames, 89
  at 22.5ms and 50 at 40ms. A signal of 16 channels at 18ms is carried whole
  while the panel's pass stays under 36ms. Above that the queue fills, whole
  records are dropped, the frames they belong to are not shown, RATE reads less
  than the transmitter's rate and FRAMES DROPPED counts them. The figures are
  computed from the record size, and the host suite holds 16 channels at 18ms
  with the panel's pass at 18ms and at 25ms; on hardware they are not measured.
- RX>PWM decodes PPM from link 4.58 ([Receiver to PWM outputs](#receiver-to-pwm-outputs)).

## Receiver to PWM outputs

From link protocol 4.55 the IOmcu can decode the line of an S.BUS or a SUMD
receiver and drive PWM outputs from its channels (the page `RX_PASS`; from 4.58
also a PPM sum signal, from 4.60 also a CRSF receiver,
[LinkRx](LinkRx.md#bus-receiver-on-the-pwm-outputs-rx_pass)). The panel holds
the map and the switch; the pulse does not pass through the panel.

1. Open RECEIVER and choose the bus and the port the receiver is on. A bus
   other than S.BUS, SUMD, CRSF or PPM is refused. PPM is refused with an IOmcu
   before link 4.58 (`This IOmcu cannot pass PPM on: update it (4.58).`) and
   CRSF with one before 4.60 (`This IOmcu cannot pass CRSF on: update it (4.60).`); the panel asks that IOmcu nothing. With AUTO chosen the pass-through
   takes the bus AUTO has found; before that it is refused (`AUTO found no bus: switch the receiver on, or pick the bus.`). While it is on, AUTO keeps that bus and does not search: a
   receiver on another bus is found once PASS-THROUGH is off. For S.BUS choose the scale too
   ([Scale](#scale)); the pass-through decodes in it.
2. On RECEIVER, open the tab MAPPING and tap a servo PWM output. Its list
   names the output and offers CH 1 to CH 16, REVERSE and REMOVE. The output
   follows the receiver channel you tap: the receiver's 1000us to 2000us is
   scaled over the output's own pulse endpoints. A throttle output, a DShot
   output and a PPM output take no channel and are not on the tab. On a board whose OUTPUTS
   screen shows the grid, a tap on the output in the overview (protocol OFF)
   opens the same list. The map is kept in the panel's
   settings and stays after a restart. Binding or unbinding another output on OUTPUTS leaves
   the channel of this one as it is; an output bound anew has none.
3. On RECEIVER, tap PASS-THROUGH ON. It is grey while no output is mapped or
   the outputs are not read, and the footer says so. It turns to PASS-THROUGH OFF in red;
   the footer shows the state and, where there is one, why it is not
   running. While the bench is ARMED the map and the switch take no change:
   switch to SAFE first.
4. While the pass-through is enabled and the bench is SAFE, the middle footer
   slot holds HOLD 2s: ARM. It arms the surface role through the same
   arming service as the ARM of SERVO, so ARMED, the band, STOP and every stop
   path behave as for any ARM; the mapped outputs pulse once they are LIVE
   or HOLD. The slot then reads DISARM, which acts on the press. Leaving
   RECEIVER while it holds an ARM sent from there sends a DISARM, as SERVO
   and SERVO NODE do on leaving; the pass-through stays enabled and nothing
   pulses unarmed.

### The servo supply

The PASS-THROUGH switch and ARM switch no supply. The servos on the mapped
outputs run from the PD mini, switched in the servo supply box under the lanes, or from a BEC
(battery eliminator circuit) of their own.

| Board | The programming ports, the receiver | The servo outputs |
| --- | --- | --- |
| 2, the rbmod carrier | J1: PROG 5V, the left box | J2: the PD mini, the right box `SERVO SUPPLY J2` |
| 1 | the PD mini | the PD mini, one box `SERVO AND RECEIVER SUPPLY` |
| 3 and 4 | no receiver page: no box while the output is off | |

- The button names the voltage it switches on, `6.00V ON`, and the line beside it
  both set points, `SET 6.00V  LIMIT 2.00A`. They are SUPPLY's and are changed
  there only.
- ON is a 2s hold, with the bench SAFE or ARMED. A STOP, a lost touch, a
  programming port that takes the supply, a PD mini that stops answering and a set point
  that changes end the hold.
- While the output is on, the line shows the volts, amps and watts the PD mini reads,
  and the button reads `6.00V OFF`: it acts on the press, for any finger,
  whoever switched the output on.
- DISARM on RECEIVER switches the PD mini's output and PROG 5V off on the press,
  whichever screen switched them on, as on LIVE. On PROG 5V, and on board 1, the
  receiver loses its supply too. A BEC keeps feeding its servos. Before the
  next ARM switch the supplies on again, each with its 2s hold.
- Leaving RECEIVER switches off an output RECEIVER switched on, an ON still on its
  way included. An output another screen switched on stays; one no screen
  switched on goes off too, unless PASS-THROUGH is on.
- Every error, a STOP, a lost heartbeat and a silent link switch it off
  ([Safety](Safety.md#errors)).
- With no PD mini there is no button: the line reads `NO PD MINI SET UP`
  or `PD MINI NOT ANSWERING`.
- With PASS-THROUGH on, an output mapped and the supply off, the box reads
  `J2: SWITCH ON OR USE A BEC` in amber (board 1: `SERVOS: SWITCH ON OR USE A
  BEC`; without a PD mini: `SERVOS NEED THEIR OWN BEC`). Nothing is refused for
  it.

![The servo supply on, the bench ARMED from RECEIVER](img/analyser-sup-on-armed-raw-rbmod.png)

### States and pulses

The band shows the chip RX>PWM while the state is LIVE or HOLD, on every
screen. A tap on the chip opens its box.

RAW DATA lists each mapped output as `J2-2 <- CH1 1512us`, with REV for a
reversed one. The width is the pulse the IOmcu drives on the output: the
receiver's value clamped to 1000us to 2000us, reversed where the entry says so
and scaled over the output's pulse endpoints. An output with a SPEED limit
moves to that width at its own rate. Where the IOmcu drives no pulse, or the
panel cannot tell which, a word stands in place of the width:

| The IOmcu reports | The list shows |
| --- | --- |
| off, or switched off by a STOP or an error | OFF |
| WAIT, HOLD, FAILSAFE or SILENT | the state's word |
| LIVE, the bench SAFE | SAFE |
| LIVE, the bench ARMED from RECEIVER | the width |
| LIVE, the bench ARMED from another screen | `--` |
| LIVE, the output's channel not in the frame | `--` |
| LIVE, an OFF on its way | `--` |
| no link, no page, or no state read yet | `--` |

In LIVE an output reads `--` also while the panel has no good frame of the
line, while the IOmcu's map differs from the panel's for it, and until its
endpoints are read. HOLD shows no width: the IOmcu holds the value of the last
good frame. The state is read every 100ms, so a word follows the output by up
to 100ms. When the link is lost, the panel can wait up to 1000ms for the answer
to its last request: a width goes after the bus's silence timeout (100ms on
S.BUS, SUMD and PPM, 250ms on CRSF), a word changes to `--` when the wait ends. REV is left out where a row has no room for it, more than 27
characters: `GPIO 13 <- CH16 FAILSAFE`.

| State | Output |
| --- | --- |
| WAIT | no pulse: fewer than 3 good frames since ON (PPM: also the 2 frames that lock the channel count) |
| LIVE | follows the receiver |
| HOLD | holds the last value: one frame was lost or dropped (PPM: a glitch, a missed edge, a slot outside its range or another channel count than the lock holds) |
| FAILSAFE | no pulse at once; the receiver's failsafe flag is set (never on PPM and CRSF: they have no flag) |
| SILENT | no pulse: no good frame in 100ms, on CRSF in 250ms; while received bytes wait to be read, for example with noise on the line, twice that plus one pass of the IOmcu at the latest |

PPM: no pulse comes before 5 complete frames, 90ms at frames of 18ms and 200ms
at 40ms. A frame the decoder drops gives no pulse, and none of its slots reaches
an output. PPM has no failsafe flag, so a receiver that keeps sending positions
in its failsafe is followed: the outputs take what it sends and no stop comes
from the receiver. Set the receiver to send no pulses in failsafe; the state is
then SILENT 100ms after the last good frame, 200ms plus one pass of the IOmcu at
the latest, and the pulse ends, as on any bus
whose line goes quiet. To check what a receiver does, switch the transmitter
off and read the state. The pulse of channel 1 follows its slot by one frame
(18ms to 40ms) plus up to 4ms, 22ms to 44ms, computed and not measured.

CRSF: the first pulse comes with the third channels frame, 60ms after ON at 50Hz
and 6ms at 500Hz. CRSF has no failsafe flag either, and the link report is no
frame of the channels: a receiver that stops the channels and goes on with its
reports is SILENT 250ms after the last channels frame, and the pulse ends. A
receiver set to send positions in its failsafe is followed. Set it to send none, then
switch the transmitter off and read the state: it has to be SILENT. The link
quality switches nothing off. A receiver at 4Hz, the slowest rate of the
specification, gives no pulse, as its frames are 250ms apart.

After FAILSAFE, SILENT or WAIT the output returns after 3 good frames in a
row, with no new ARM. STOP, an error, a lost link, a lost heartbeat and a
receiver line that stops switch the pass-through off; the button reads PASS-THROUGH ON
and a tap switches it on again. The pass-through always starts OFF after a
restart of the panel or the IOmcu. Arming is per role
and bank-wide, so while any output is fed (the pass-through enabled with a
mapped output) no SERVO ARM of any target is accepted. The same holds while the panel does not know the pass-through is off: before the first status read after the link comes up, after 3 status reads in a row went unanswered, while an OFF is owed and while ON is not yet read back. An ENABLE 1 sent, answered or not, and a map frame sent while the IOmcu may be enabled, count the mapped outputs as fed from then on; only a status read after it, which reads ENABLE 0 or the outputs not fed, clears them: an acknowledgement alone never does, neither does a read from before, and a lost link keeps them until a read after the link is back. The screen says `The pass-through state is being confirmed. Try again in a moment.`, and the control task checks it again where the ARM is applied. A read that says ENABLE 0, or an IOmcu without the page, ends the wait; the surface role is
armed from RECEIVER. RECEIVER's ARM is refused while a SERVO run holds the
role. OFF while armed is always taken: the mapped outputs go back to the
bench at rest. Boards 3 and 4 and an IOmcu before 4.55
do not offer the page.

Limits: EX Bus is not decoded on the IOmcu;
the list on RECEIVER and on OUTPUTS reaches bank channels 1 to 8 of the first OUTPUTS page;
the pulse timing on a pin and the latency figures are not measured.

### Receivers on the bench

Read on a beta bench on 2026-12-22: the rbmod carrier, panel and IOmcu image
from main 0e3e9444b.

| Receiver | Bus | Read |
| --- | --- | --- |
| Graupner GR-16, SUMO on output 8 | PPM | 8 channels, 50Hz, frame 20,002us, mark 500us, polarity negative; FRAMES DROPPED 0 in 6,176 frames |
| Graupner GR-16 | S.BUS | 100Hz; DROPPED, PARITY and LOST 0 |
| RadioLink R8XM | S.BUS | 124Hz; DROPPED, PARITY and LOST 0, FRAMING 1 |

The GR-16 on PPM drove an 1102HB servo on J2-3 (GPIO 4) from channel 3: the servo
ran quietly, the widths on RAW DATA agreed with the stick, and the direction of
travel was right. With the transmitter off the GR-16 goes on sending its
failsafe values on PPM: the servo follows them and the state stays LIVE, as PPM
has no failsafe flag.

Read again the same day with an image from main ee4484c49:

| Receiver | Bus | Read |
| --- | --- | --- |
| Graupner GR-16, set to SUMD with 10 channels | SUMD | 10 channels received, the values agree with the transmitter; RATE 100Hz; BAD CRC 0 |
| Graupner GR-16 | S.BUS | DROPPED 0 |
| RadioLink R8XM | S.BUS | DROPPED 0 |

The SUMD frames pass the CRC with the start value 0 ([SUMD](#sumd)). With
RX>PWM on SUMD driving a servo, switching the transmitter off gave FAILSAFE on
RECEIVER and ended the pulse; with the transmitter on again the servo followed
again without a new ARM, after 3 good frames ([States and pulses](#states-and-pulses)).

The servo supply switch on RECEIVER, with PROG 5V and the PD mini at 5V: the two
outputs switch independently of each other, and leaving RECEIVER switches both
off. A servo on J2 with its own cable ran from the PD mini's output. The pulse
timing on a pin, the latency and a SUMD frame of 32 channels are not measured.

## CRSF

Source: TBS, Crossfire protocol specification,
<https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md>. The decoder
(`protocols/crsf`) is written from that document.

- Wire: 8N1, not inverted, 3.3V logic. The IOmcu listens only: it takes the
  stream a receiver sends to a flight controller (its TX pad) and sends
  nothing. The single-wire half-duplex link between a handset and its module
  (400000 baud) is not supported.
- Baud: the line is set to 416666, the rate the specification gives for the
  flight controller side. ExpressLRS receivers send 420000, which the
  specification does not name. The bit time at 420000 is 0.79% shorter than at
  416666, and the line's reader holds 3% in the host model of its PIO program
  (a stream of 64 and 40 characters at 420000 is read whole). One setting
  therefore reads both. The divider at 150MHz is 22.5, which sets the bit
  time 0.00016% off. Reading a receiver at 420000 has not been done on
  hardware (not measured).
- A receiver set to another rate is not decoded, and the screen reads NO SIGNAL: the
  line reads rates within 3% of 416666, and no other rate can be set on the panel. Set
  the receiver's serial rate to 420000.
- Frame: sync 0xC8, length (2 to 62), type, payload, CRC-8 (polynomial 0xD5,
  start 0, over type and payload). A frame is 64 bytes at most. The screen
  uses type 0x16 (RC channels: 16 channels of 11 bits, 992 is 1500us, 5/8us a
  count) and type 0x14 (link statistics); every other type is checked by its
  CRC and ignored. FRAMES counts type 0x16 frames.
- The lanes show the 16 channels in microseconds: 172 is 988us, 992 is
  1500us, 1811 is 2012us.
- LINK shows the uplink RSSI of the stronger antenna in dBm, the uplink link
  quality in % and the uplink SNR in dB from the newest type 0x14 frame, and
  `---` when 3000ms have passed since the newest one arrived, also while channel
  frames go on and while no byte comes at all. The age is counted on the panel's
  clock. ExpressLRS sends it
  about 10 times a second by default.
- There is no failsafe flag in CRSF. A receiver in failsafe does one of two
  things, set in the receiver: it stops sending type 0x16, and the screen reads
  NO SIGNAL 250ms after the last frame; or it sends failsafe values, and the
  screen reads LIVE, because those frames are the same as any other. To check a
  receiver's failsafe, switch the transmitter off and watch which of the two
  happens.
- RX>PWM decodes CRSF from link 4.60 ([Receiver to PWM outputs](#receiver-to-pwm-outputs)).
- Rate: 150Hz, 250Hz, 500Hz and 1000Hz are counted whole by an IOmcu of link
  4.59 or later. An older one carries 150Hz whole while the panel's pass stays
  under 26ms, and can drop records at 250Hz and above ([Rates](#rates)). The host
  suite holds the four rates; a receiver at any of them has not been connected
  (not measured).

## EX Bus

Source: JETI model, "EX Bus communication protocol", version 1.21,
<https://www.jetimodel.cz/uloz/c6d00c58-78ab-4c4d-9f15-34e84523479e.pdf/?1626095164>.
The decoder (`protocols/exbus`) is written from that document.

- Wire: 8N1, not inverted. The master (the receiver) sends at 125000 baud (low
  speed) or 250000 baud (high speed) and does not change it. Choose EX125 or
  EX250. The divider at 150MHz is 75 and 37.5; the bit time error is 0%.
- The line is half-duplex: the receiver's transmit and receive are joined
  through a resistor (the document recommends 2.4 kilohms). The bench connects
  one pin to that line, listens, and never drives it. A slave that is not
  there leaves the line idle.
- Packet: header 0x3E or 0x3D, then 0x01 or 0x03, the length, the packet id,
  data blocks and a CRC-16 (low byte first). The screen uses the channel block
  (data id 0x31: one 16-bit value, low byte first, 1/8us a count, for each
  channel); the packets with header 0x3D (telemetry and JETIBOX requests) are
  checked by their CRC and ignored. FRAMES counts channel packets. 0x1F82 is
  1008us. The lanes show the first 16 channels.
- There is no failsafe flag. The document says the master sends no packet with
  channel values while it has none, so a receiver without a transmitter reads
  NO SIGNAL 200ms after its last channel packet.
- Read only. The master sends channel packets without waiting for a slave, as
  the document describes. Whether every receiver does so with no slave on the
  line has not been checked (not measured); a receiver that waits for a slave
  sends the bench nothing and reads NO SIGNAL.
- The document names no packet rate. The packets are as long as the receiver's
  channel count: 40 bytes for 16 channels.

## Decoder rules

For every decoder, use a stronger frame-boundary indicator than the header
byte when the protocol provides one. Decode the failsafe flag before the
channels. Every
decoder is written from its specification; the licensing rule is in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
