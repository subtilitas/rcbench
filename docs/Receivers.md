# Receiver buses

<sub>**English** · [Deutsch](Receivers-de.md)</sub>

Connecting a receiver to the bench and reading its output on the RECEIVER
screen.

## Support

| Bus | Wire | State |
| --- | --- | --- |
| S.BUS | inverted 8E2 UART (universal asynchronous receiver-transmitter), 100000 baud, one pin | received on a programming port of boards 1 and 2 and decoded on the panel |
| SUMD (Graupner HoTT) | UART, 8N1, not inverted, 115200 baud, one pin | received on a programming port of boards 1 and 2 and decoded on the panel |
| CRSF (TBS Crossfire, ExpressLRS) | UART, 8N1, not inverted, 416666 baud, one pin, receiver to bench only | received on a programming port of boards 1 and 2 and decoded on the panel |
| EX Bus (JETI) at 125000 baud (EX125) and 250000 baud (EX250) | UART, 8N1, not inverted, one pin, receiver to bench only | received on a programming port of boards 1 and 2 and decoded on the panel |
| iBUS, SRXL2 | UART, 8N1, one pin each | the IOmcu receives their bytes ([Receiver bus on a programming port](LinkRx.md)); the panel has no decoder for them |

Every bus is one signal wire plus ground into an IOmcu pin. No external
parts are needed. The IOmcu receives only; SRXL2 transmit, which a receiver
may need for its handshake, is not built. Boards 3 and 4 do not serve the
receiver pages.

## Connect a receiver

The receiver is wired to one position of J1 on the rbmod carrier. Positions 1
to 4 are the programming ports PROGP01 to PROGP04 (GPIO 0, 13, 14 and 15).

| Receiver | J1, position n |
| --- | --- |
| signal | the signal pin |
| ground | ground |
| supply | the position's supply pin, which the PROG 5V box feeds |

1. Open RECEIVER from the menu. The IOmcu opens the line on the port chosen
   in the port face right of the tabs and holds it while the screen is on top.
2. Choose the port in the port face. The face names it as the SERVO page does,
   `PROGP02  GPIO 13`. A change of port closes the line and opens it again.
3. Switch the receiver's supply on with PROG 5V ON, a 2s hold in the box under
   the lanes. PROG 5V OFF acts on the press. The box switches the supply of all
   four ports together; leaving RECEIVER switches it off if this screen
   switched it on. The current limit of the supply for a receiver is not
   measured.
4. The state block reads LIVE once frames arrive.

The bus face lists AUTO, S.BUS, SUMD, CRSF, EX125 and EX250, and a tap on a row chooses the bus. While the bus is S.BUS the list ends with the S.BUS scale ([Scale](#scale)). A change
of bus closes the line and opens it again with the new bus's baud, character
format and input level. The setting `rx_bus` holds 0 for AUTO or a bus's
number plus 1 (S.BUS 1, SUMD 3, CRSF 4, EX125 6, EX250 7), and `rx_port` holds the port, 0 to 3.

### AUTO

AUTO searches for the bus of the receiver. The control task opens one bus
after another on the chosen port and leaves a bus when it has had its turn:

| Step | Rule |
| --- | --- |
| Order | S.BUS, SUMD, CRSF, EX250, EX125, then S.BUS again. Buses the panel does not decode are not tried |
| Turn | 600ms, counted from the moment the IOmcu reports the line open on the bus tried; no time counts while the line closes or opens |
| Found | the decoder of the bus takes 3 frames after the turn began (frames counted before it, as on a return to the bus found earlier, do not count), and the frames with a right start and a wrong tail or CRC (BAD TAIL, BAD CRC) are at most one eighth of the frames taken |
| Kept | a found bus stays open for as long as it sends |
| Lost | the decoder reads silence (100ms on S.BUS and SUMD, 250ms on CRSF, 200ms on EX Bus) and 2000ms later the search begins again at S.BUS |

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
stream of one bus gives no frame on the decoder of another. S.BUS carries no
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
with `Line parked after a stop. Tap to listen again.`, and a tap on the state
block opens the line again.

## States

The RECEIVER screen shows up to sixteen channels with history, the two digital
channels of S.BUS, the frame rate and the counters (frames, resyncs, bad footers
or bad CRCs, LINE ERR). On CRSF the receiver's link report takes the place of
the digital channels. A bus whose frames hold fewer channels leaves the lanes
past them empty. The state block shows one of:

| State | Meaning | Action |
| --- | --- | --- |
| LIVE | frames arriving, transmitter received | values are valid |
| FRAME LOST | this frame did not arrive intact | occasional at range; frequent on the bench indicates wiring or decoder |
| FAILSAFE | the receiver has lost the transmitter and is sending its failsafe values | treat as stop; the values are well-formed but are not valid transmitter commands |
| NO SIGNAL | no frame within the bus's timeout (100ms on S.BUS and SUMD, 250ms on CRSF, 200ms on EX Bus), or the line is not listening; the line under the word says why | receiver power, wiring, port; a tap on the word after a stop or a refusal |

LINE ERR sums the bytes with a parity or framing error, the bytes lost on the
line and the records the IOmcu could not hold, since the line opened. None of
them switches an output off. The silence timeouts are 100ms for S.BUS, iBUS,
SUMD and SRXL2, 250ms for CRSF and 200ms for EX Bus.

A receiver in failsafe sends sixteen plausible, smoothly moving channel values.
To check a receiver's failsafe behaviour, switch the transmitter off and watch
the state block. Most receivers make the failsafe behaviour configurable.

## RAW DATA

The RAW DATA tab of RECEIVER shows the last frame's bytes, eight to a row,
and these lines under them:

- The byte count of the frame and the frame gap of the bus: the silence at
  which the decoder ends a frame. The gap is the protocol's constant (2000us
  for S.BUS, 1000us for SUMD), not a measurement of the receiver. A bus that
  ends a frame by its length and a CRC (cyclic redundancy check) shows no gap.
- RESYNC and BAD TAIL (BAD CRC where the frames end in a CRC): the decoder's
  counters.
- PARITY, FRAMING, LOST and DROPPED: the parts of LINE ERR.
- BYTES and BURSTS: what the line received.

All counters count from the open of the line. The IOmcu keeps them; each stops
at 65535 except BYTES. A counter reads `---` while the line is not listening.

| Counter | Counts | Unit |
| --- | --- | --- |
| PARITY | bytes whose parity bit is wrong | per byte |
| FRAMING | bytes whose stop bit is low | per byte |
| LOST | losses on the line: the receive ring written right round before a read came (a stall of 178ms or more), a stalled FIFO (first in, first out buffer), a DMA (direct memory access) error | per event |
| DROPPED | records the IOmcu's queue to the panel did not hold | per record |
| BYTES | bytes received | per byte |
| BURSTS | bursts started: bytes less than 4 character times apart are one burst | per burst |

LINE ERR on the state card is PARITY + FRAMING + LOST + DROPPED. A LINE ERR
that grows while RESYNC and BAD TAIL stay at 0 shows in these lines whether
the receiver's bytes are wrong (PARITY, FRAMING) or the line or the panel
dropped them (LOST, DROPPED).

![RAW DATA with the line counters](img/analyser-raw-lineerr.png)

The blocks of RAW DATA have places of their own: the byte grid in the left
278px from body y 112, the list of the outputs the receiver drives
([Receiver to PWM outputs](#receiver-to-pwm-outputs)) from x 308, and the four
lines (byte count, decoder counters, two lines of line counters) under both,
from y 300 at a 20px pitch. The lines end at y 376, above the PROG 5V box
at y 380. The byte rows are 24px apart up to 8 rows (64 bytes) and 18px apart
beyond, so a frame of up to 72 bytes (SUMD 69, CRSF 64, EX Bus 32, S.BUS 25)
ends above y 300. The list takes 8 rows to a column, two columns for 9 to 16
outputs. With no frame decoded the text "No data decoded yet." takes the
grid's place and the byte count and decoder lines are not drawn.

![RAW DATA with a 72-byte frame and the PROG 5V box](img/analyser-raw-long-rbmod.png)

![RAW DATA with no frame, 16 outputs mapped and the PROG 5V box](img/analyser-raw-nodata-rbmod.png)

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
Each lane of CHANNELS shows the count the receiver sent in the 6 x 12 face
under its pulse, so the scale in force can be checked against the receiver.

A scale change applies from the next frame. From link 4.56 the scale also
reaches the IOmcu. The pass-through decodes in `sbus_in_scale`, taken when PASS-THROUGH
is switched on; a change of the scale while PASS-THROUGH is on ends it and the
footer reads `S.BUS SCALE CHANGED: TAP AGAIN` (see
[Receiver to PWM outputs](#receiver-to-pwm-outputs)). The S.BUS output counts in
the setting `sbus_out_scale`, the row S.BUS scale of the SERVO list
([Servo](Servo.md#sbus-servos)). An IOmcu before 4.56 decodes and sends FUTABA
whatever the settings hold, and the panel sends it no scale bit: while
`sbus_in_scale` is not FUTABA the footer of RECEIVER reads `OLD IOMCU DECODES
FUTABA ONLY`.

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
  register. The decoder starts it at 0 (the CRC-16/XMODEM start). A frame from
  a receiver has not been checked against this value (not measured). If the
  value is wrong, no frame is accepted: BAD CRC counts every frame and the
  state stays NO SIGNAL.
- A silence of 1000us inside a frame drops it (a chosen value; the document
  gives the 50us byte spacing and the 10ms frame period). A frame whose CRC is
  wrong is counted in BAD CRC and not shown; the decoder then looks for the
  next 0xA8 inside the bytes it held.
- The channel count is a receiver setting. A receiver set to 2 channels sends
  2-word frames, and the lanes past CH02 stay empty.

## Receiver to PWM outputs

From link protocol 4.55 the IOmcu can decode the line of an S.BUS or a SUMD
receiver and drive PWM outputs from its channels (the page `RX_PASS`,
[LinkRx](LinkRx.md#bus-receiver-on-the-pwm-outputs-rx_pass)). The panel holds
the map and the switch; the pulse does not pass through the panel.

1. Open RECEIVER and choose the bus and the port the receiver is on. A bus
   other than S.BUS or SUMD is refused. For S.BUS choose the scale too
   ([Scale](#scale)); the pass-through decodes in it.
2. On OUTPUTS, in the overview (protocol OFF), tap a servo PWM output. Its list
   names the output and offers CH 1 to CH 16, REVERSE and REMOVE. The output
   follows the receiver channel you tap: the receiver's 1000us to 2000us is
   scaled over the output's own pulse endpoints. A throttle output, a DShot
   output and a PPM output take no channel. The map is kept in the panel's
   settings and stays after a restart.
3. On RECEIVER, tap PASS-THROUGH. It reads ON in green once the IOmcu enables
   it; the right slot shows the state and, where there is one, why it is not
   running. While the bench is ARMED the map and the switch take no change:
   switch to SAFE first.
4. While the pass-through is enabled and the bench is SAFE, the right footer
   slot holds ARM, a 2s hold. It arms the surface role through the same
   arming service as the ARM of SERVO, so ARMED, the band, STOP and every stop
   path behave as for any ARM; the mapped outputs pulse once they are LIVE
   or HOLD. The slot then reads DISARM, which acts on the press. Leaving
   RECEIVER while it holds an ARM sent from there sends a DISARM, as SERVO
   and SERVO NODE do on leaving; the pass-through stays enabled and nothing
   pulses unarmed.

The band shows the chip RX>PWM while the state is LIVE or HOLD, on every
screen. A tap on the chip opens its box. RAW DATA lists each mapped output as
`PWM02 <- CH1 1,512us`, with REV for a reversed one.

| State | Output |
| --- | --- |
| WAIT | no pulse: fewer than 3 good frames since ON |
| LIVE | follows the receiver |
| HOLD | holds the last value: one frame was lost or dropped |
| FAILSAFE | no pulse at once; the receiver's failsafe flag is set |
| SILENT | no pulse: no good frame in 100ms |

After FAILSAFE, SILENT or WAIT the output returns after 3 good frames in a
row, with no new ARM. STOP, an error, a lost link, a lost heartbeat and a
receiver line that stops switch the pass-through off; PASS-THROUGH reads OFF
and a tap switches it on again. The pass-through always starts OFF after a
restart of the panel or the IOmcu. Arming is per role
and bank-wide, so while any output is fed (the pass-through enabled with a
mapped output) no SERVO ARM of any target is accepted. The same holds while the panel does not know the pass-through is off: before the first status read after the link comes up, after 3 status reads in a row went unanswered, while an OFF is owed and while ON is not yet read back. An ENABLE 1 sent, answered or not, and a map frame sent while the IOmcu may be enabled, count the mapped outputs as fed from then on; only a status read after it, which reads ENABLE 0 or the outputs not fed, clears them: an acknowledgement alone never does, neither does a read from before, and a lost link keeps them until a read after the link is back. The screen says `The pass-through state is being confirmed. Try again in a moment.`, and the control task checks it again where the ARM is applied. A read that says ENABLE 0, or an IOmcu without the page, ends the wait; the surface role is
armed from RECEIVER. RECEIVER's ARM is refused while a SERVO run holds the
role. OFF while armed is always taken: the mapped outputs go back to the
bench at rest. Boards 3 and 4 and an IOmcu before 4.55
do not offer the page.

Limits: CRSF, EX Bus and the automatic bus choice are not decoded on the IOmcu;
the list on OUTPUTS reaches bank channels 1 to 8 of the first OUTPUTS page;
the pulse timing on a pin, the latency figures and the behaviour on a
receiver and a servo are not measured.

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
- Rate: the IOmcu hands the panel at most 100 blocks a second. A stream of 150
  frames a second (77 blocks a second) is carried whole. Above about 190 frames
  a second whole bursts are dropped and counted in LINE ERR, and RATE reads
  less than the source's rate. This is from the block budget
  ([Receiver bus on a programming port](LinkRx.md)); a receiver at 250 or 500
  frames a second has not been connected (not measured).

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
