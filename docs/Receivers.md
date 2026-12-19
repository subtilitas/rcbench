# Receiver buses

<sub>**English** · [Deutsch](Receivers-de.md)</sub>

Connecting a receiver to the bench and reading its output on the RECEIVER
screen.

## Support

| Bus | Wire | State |
| --- | --- | --- |
| S.BUS | inverted 8E2 UART (universal asynchronous receiver-transmitter), 100000 baud, one pin | received on a programming port of boards 1 and 2 and decoded on the panel |
| SUMD (Graupner HoTT) | UART, 8N1, not inverted, 115200 baud, one pin | received on a programming port of boards 1 and 2 and decoded on the panel |
| iBUS, CRSF, SRXL2, EX Bus at 125000 and 250000 baud | UART, 8N1, one pin each | the IOmcu receives their bytes ([Receiver bus on a programming port](LinkRx.md)); the panel has no decoder for them |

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

The bus face lists S.BUS and SUMD, and a tap on a row chooses the bus. A change
of bus closes the line and opens it again with the new bus's baud, character
format and input level. The setting `rx_bus` holds 0 for AUTO or a bus's
number plus 1 (S.BUS 1, SUMD 3), and `rx_port` holds the port, 0 to 3. AUTO
opens S.BUS until the panel can find a bus; the list offers no AUTO entry.

While the line is open, the bench may arm and drive its other outputs. Only
the held port's PWM is blocked. A STOP, a stop edge, a lost heartbeat and a
link silent for 200ms park the line; the state block then reads NO SIGNAL
with `Line parked after a stop. Tap to listen again.`, and a tap on the state
block opens the line again.

## States

The RECEIVER screen shows up to sixteen channels with history, the two digital
channels of S.BUS, the frame rate and the counters (frames, resyncs, bad footers
or bad CRCs, LINE ERR). A bus whose frames hold fewer channels leaves the lanes
past them empty. The state block shows one of:

| State | Meaning | Action |
| --- | --- | --- |
| LIVE | frames arriving, transmitter received | values are valid |
| FRAME LOST | this frame did not arrive intact | occasional at range; frequent on the bench indicates wiring or decoder |
| FAILSAFE | the receiver has lost the transmitter and is sending its failsafe values | treat as stop; the values are well-formed but are not valid transmitter commands |
| NO SIGNAL | no frame within the bus's timeout (100ms on S.BUS and SUMD), or the line is not listening; the line under the word says why | receiver power, wiring, port; a tap on the word after a stop or a refusal |

LINE ERR sums the bytes with a parity or framing error, the bytes lost on the
line and the records the IOmcu could not hold, since the line opened. None of
them switches an output off. The silence timeouts are 100ms for S.BUS, iBUS,
SUMD and SRXL2, 250ms for CRSF and 200ms for EX Bus.

A receiver in failsafe sends sixteen plausible, smoothly moving channel values.
To check a receiver's failsafe behaviour, switch the transmitter off and watch
the state block. Most receivers make the failsafe behaviour configurable.

## S.BUS

- No checksum. The decoder frames on the inter-frame gap, not on the header
  byte, which is also a valid channel value.
- Frame: 25 bytes. Header 0x0F, sixteen 11-bit channels packed end to end, a
  flags byte carrying the two digital channels, frame-lost and failsafe, and a
  footer.
- Footer: the specification says 0x00; receivers also send 0x04, 0x14, 0x24 and
  0x34. The decoder accepts a low nibble of 0x0 or 0x4.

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

## Decoder rules

For every decoder, use a stronger frame-boundary indicator than the header
byte when the protocol provides one. Decode the failsafe flag before the
channels. Every
decoder is written from its specification; the licensing rule is in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
