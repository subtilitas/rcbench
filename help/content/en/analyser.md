---
screen: ANALYSER
title: Receiver
order: 40
---

# Receiver

First time here? [Connect and check a receiver](https://github.com/subtilitas/rcbench/wiki/FirstReceiver) shows every step with pictures.

RECEIVER displays the data from an S.BUS, SUMD, CRSF or JETI EX Bus receiver or a PPM sum signal: sixteen channels with their history, two digital channels, the frame rate and the decoder counters. Open it from the RECEIVER tile on the [menu](overview.md). The tile carries the SIMULATED mark while the IOmcu has no receiver pages (boards 3 and 4, and an IOmcu before link 4.51).

## The way through it

| Task | Steps |
|---|---|
| look at a receiver | wire it, choose the port and the bus, switch on its supply ([Connect a receiver](#connect-a-receiver)), read the state block ([What a fed screen shows](#what-a-fed-screen-shows)) |
| find a wiring or bus fault | the line under the state ([Messages](#messages)), the counters, then [RAW DATA](#raw-data) |
| let servos follow the receiver | map the outputs ([Choose the outputs](#choose-the-outputs)), switch on their supply ([Servo supply](#servo-supply)), PASS-THROUGH ON and ARM ([Servos on the receiver](#servos-on-the-receiver)) |

## Connect a receiver

![The receiver screen on the rbmod carrier](view:analyser-rbmod)

Wire an S.BUS, SUMD, CRSF or EX Bus receiver to one position of J1: signal to the signal pin, ground to ground, its supply to the position's supply pin. Choose the position in the port face, `J1-1 PROG PORT` to `J1-4 PROG PORT` (the plugs of J1 from left to right), and switch the receiver's supply on with PROG 5V ON, a 2s hold in the left box under the lanes. On a board without PROG 5V the servo supply box feeds the receiver as well ([Servo supply](#servo-supply)). The screen asks the IOmcu for the line while it is on top. The bench may arm and drive its other outputs meanwhile; only the held port's PWM is blocked.

![The port list](view:analyser-rbmod-ports)

Choose the bus in the bus face: AUTO tries S.BUS, SUMD, CRSF, EX250, EX125 and PPM in turn, 600ms each, and keeps the one that sends frames (the BUS row reads `TRY` while a bus is on trial and `AUTO` once one is found); or choose S.BUS (inverted, 100000 baud, 8E2), SUMD (115200 baud, 8N1) or CRSF (416666 baud, 8N1; an ExpressLRS receiver at 420000 baud is read as well), EX125 or EX250 (JETI EX Bus at 125000 or 250000 baud, 8N1) or PPM (a PPM sum signal of 4 to 16 channels). A bus whose frames hold fewer than 16 channels leaves the lanes past them empty.

![The receiver screen on SUMD](view:analyser-sumd)

A CRSF receiver set to another baud rate reads NO SIGNAL: set its serial rate to 420000. CRSF has no failsafe flag. A receiver in failsafe either stops its channel frames, which reads NO SIGNAL after 250ms, or sends its failsafe values, which read LIVE. The link report (RSSI, LQ, SNR) takes the place of CH17 and CH18.

![The receiver screen on CRSF](view:analyser-crsf)

An IOmcu of link 4.59 or later counts every SUMD and CRSF frame, up to 1000 a second. An older one can skip frames on CRSF at 250Hz and above and on SUMD with 32 channels: RATE then reads low, LINE ERR grows, and the line under LIVE reads `Frames are skipped. Update the IOmcu.` until 3000ms after the last skipped frame.

![CRSF on an IOmcu that skips frames](view:analyser-crsf-old)

EX Bus has no failsafe flag either: a JETI receiver without a transmitter sends no channel packets, which reads NO SIGNAL after 200ms. The bench only listens on the EX Bus line.

![The receiver screen on EX Bus](view:analyser-exbus)

PPM carries all channels on one wire and has no failsafe flag: the line under LIVE reads `No failsafe flag on PPM.` A receiver in failsafe either stops its pulses, which reads NO SIGNAL after 100ms, or keeps sending a position, which reads LIVE. FRAMES DROPPED takes the place of CH17 and CH18 and counts the frames a lost record of edges cut. A signal of 14 to 16 channels with frames shorter than 20ms is more than the IOmcu hands the panel (100 blocks a second): frames are dropped and counted. The pin takes 5.0V at most. PPM needs an IOmcu of link 4.57 or later; on an older one the row is set apart and a tap on it chooses nothing.

![The receiver screen on PPM](view:analyser-ppm)

![The bus list on an IOmcu before link 4.57](view:analyser-ppm-list)

![The receiver screen with AUTO on trial](view:analyser-auto)

![The receiver screen with AUTO on the bus it found](view:analyser-auto-found)

## Choose the outputs

![The MAPPING tab with four servo outputs](view:analyser-map)

PASS-THROUGH sends receiver channels to the servo PWM outputs you choose on the tab MAPPING. Each servo PWM output has a face with the channel it follows, `GPIO 0 <- CH1`, or `NONE`.

1. Tap an output.
2. Tap CH 1 to CH 16 in its list. REVERSE turns the direction round, REMOVE takes the channel away.

![The list of an output](view:analyser-map-list)
![No output on SERVO PWM](view:analyser-map-none)

The choice is kept after a restart. On an ARMED bench it cannot be changed: switch to SAFE first. If the tab says `No output is set to SERVO PWM: tap OPEN OUTPUTS.`, tap OPEN OUTPUTS and bind the servo's output there first.

PASS-THROUGH takes S.BUS, SUMD, CRSF and PPM. With AUTO it takes the bus AUTO has found; while none is found the footer says `AUTO FOUND NO BUS: PICK ONE`. CRSF needs an IOmcu of link 4.60 or later; with an older one the footer says `NO CRSF YET: UPDATE IOMCU(4.60)`. On CRSF and PPM the outputs follow whatever the receiver sends in its failsafe. Set the receiver to send nothing: the pulse then ends 250ms after the last frame on CRSF, 100ms on PPM.

## Servo supply

![The servo supply on, the bench ARMED from RECEIVER](view:analyser-sup-on-armed-raw-rbmod)

PASS-THROUGH and ARM switch no supply. The servos on the mapped outputs run from the PD mini or from a BEC (battery eliminator circuit) of their own. The box right of PROG 5V switches the PD mini on for the servo outputs on J2: hold `6.00V ON` for 2s. The button names the voltage, the line beside it both set points, `SET 6.00V  LIMIT 2.00A`; change them on [SUPPLY](supply.md). While the output is on, the line shows the measured volts, amps and watts, and `6.00V OFF` acts on the press. DISARM switches the PD mini and PROG 5V off, whichever screen switched them on: the servos on J2 and a receiver on PROG 5V lose their power. Hold each ON for 2s again before the next ARM. Servos on a BEC of their own keep their power. Leaving RECEIVER switches off what you switched on here.

| Line | Meaning |
|---|---|
| `J2: SWITCH ON OR USE A BEC` | PASS-THROUGH is on with an output mapped, and the servo supply is off. Switch it on, or feed the servos from a BEC. Nothing is refused for it |
| `SERVOS NEED THEIR OWN BEC` | the same with no PD mini answering |
| `NO PD MINI SET UP` | the PD mini is not enabled on SUPPLY |
| `PD MINI NOT ANSWERING` | it is enabled and does not answer: check its input and wiring |

On a board whose programming ports have no supply of their own, one box, `SERVO AND RECEIVER SUPPLY`, feeds both: the voltage must suit the receiver too.

![One supply for servos and receiver](view:analyser-sup-off-safe-ch)

![No PD mini set up](view:analyser-sup-none-safe-ch-rbmod)

## Servos on the receiver

![PASS-THROUGH on, LIVE](view:analyser-pass-rbmod)

1. Map at least one output on MAPPING and give its servo power.
2. Tap `PASS-THROUGH ON` in the footer. The bench must be SAFE. No servo moves yet: the footer reads the state and `HOLD 2s: ARM` appears beside it.
3. Hold `HOLD 2s: ARM` for 2s. The mapped servos then follow the receiver, at the pulse range of the SERVO profile.
4. `DISARM` and `PASS-THROUGH OFF` act as soon as you touch them. DISARM switches PROG 5V and the PD mini's output off as well.

![The bench ARMED from RECEIVER](view:analyser-pass-disarm-rbmod)

Leaving RECEIVER sends a DISARM for an ARM given here. The pass-through itself stays on.

| State | The mapped outputs |
|---|---|
| OFF | are not driven by the receiver |
| WAIT | give no pulse yet: 3 good frames in a row are needed |
| LIVE | follow the receiver while ARMED |
| HOLD | keep the last pulse: one frame was lost |
| FAILSAFE | give no pulse: the receiver reports failsafe |
| SILENT | give no pulse: no good frame for 100ms, on CRSF for 250ms |

After WAIT, FAILSAFE or SILENT the servos move again after 3 good frames, with no new ARM. STOP, an error and a lost link switch PASS-THROUGH off; a tap switches it on again. It is off after every restart.

## NO SIGNAL

![The receiver screen with nothing on the wire](view:analyser-silent)

The state block reads NO SIGNAL while no frame has arrived for 100ms (CRSF 250ms, EX Bus 200ms), and while the line is not listening. The line under the word says which: the IOmcu does not answer, it has no receiver page, another page holds the ports, the heartbeat is missing, the port has no pin, or the line is parked after a stop. A tap on the state block asks the line again after a stop or a refusal.

![The line parked after a stop](view:analyser-rbmod-stopped)

![The line refused for a port another page holds](view:analyser-rbmod-held)

## Messages

The line under the state word says why no frame arrives:

| Line | What to do |
|---|---|
| `No signal: check the wire and the receiver.` | check the receiver's power, signal wire, port and bus |
| `No answer from the IOmcu: check the CAN cable.` | check the IOmcu's power and the CAN wires |
| `The IOmcu is too old for this: update it.` | update the IOmcu on [Updates](updates.md) |
| `A programmer holds the ports: leave it, then tap.` | end the KST, HITEC, YGE or ESC session with LEAVE, then tap the state block |
| `No heartbeat: check the stop button, then tap.` | release the stop button or check its wire, then tap the state block |
| `Still stopped from before: press STOP, then hold it 2s.` | reset STOP |
| `Stopped: tap to listen again.` | tap the state block |
| `No pin on this port: set one on OUTPUTS.` | give the programming port a pin on [Outputs](outputs.md) |
| `The IOmcu refused the line. Tap to retry.`, `The IOmcu did not answer. Tap to retry.`, `Port kept its pin. Tap to try again.` | tap the state block |

The line in the footer says why PASS-THROUGH is off or lacks an output:

| Line | What to do |
|---|---|
| `BENCH ARMED: SAFE FIRST` | press DISARM on the screen that armed, then tap ON again |
| `AUTO FOUND NO BUS: PICK ONE` | switch the receiver on, or choose its bus |
| `IOMCU TOO OLD: UPDATE IT (4.55)`, `NO PPM YET: UPDATE IOMCU (4.58)`, `NO CRSF YET: UPDATE IOMCU(4.60)`, `FUTABA ONLY: UPDATE THE IOMCU` | update the IOmcu to the link protocol named or a later one |
| `MAP AN OUTPUT ON MAPPING FIRST` | give an output a channel on MAPPING |
| `OUTPUTS NOT READ: CHECK THE CAN` | check the CAN cable and the IOmcu's power |
| `PINS DAMAGED: SEE OUTPUTS` | CLEAR ALL on OUTPUTS, then set the pins again |
| `LINE NOT OPEN IN 3s: TAP AGAIN`, `IOMCU TOOK NO BUS: TAP AGAIN`, `NOT TAKEN: TAP AGAIN` | tap PASS-THROUGH ON again |
| `STOPPED: TAP TO START AGAIN`, `CUT BY A STOP: TAP AGAIN` | reset STOP when it is latched, then tap ON |
| `IOMCU LOST: CHECK CAN, TAP`, `NO IOMCU: CHECK THE CAN CABLE` | check the CAN wires and the IOmcu's power |
| `MAP NOT TAKEN: CHECK MAPPING`, `AN OUTPUT LEFT: CHECK MAPPING`, `CHANNEL MISSING: MAP IT AGAIN` | open MAPPING: an output is no servo PWM any more, or the bus does not send its channel |
| `S.BUS SCALE CHANGED: TAP AGAIN`, `LINE CHANGED: TAP AGAIN` | scale, bus or port changed while it was on: tap ON |

ARM answers in the band. `No answer to ARM in 3s, the bench stays SAFE. Hold ARM again.` asks for the hold once more; after `No ARM: the IOmcu has another channel for GPIO 7. Switch PASS-THROUGH OFF and ON.` the switch sends the map again.

## What a fed screen shows

![The receiver screen fed with S.BUS frames in the host renderer](view:analyser)

The host renderer supplies the frames for the screenshots in this section.

| Area | Shows |
|---|---|
| CH01 to CH16 | one lane per channel: about 2.8s of history at 71 frames a second, 200 samples, a bar for the current value and the value in us; on S.BUS the receiver's count stands under it |
| State block | NO SIGNAL, FRAME LOST, FAILSAFE or LIVE, with one line under it |
| BUS | `S.BUS`, `SUMD`, `CRSF`, `EX125`, `EX250` or `PPM`; with AUTO `TRY` and `AUTO` before the name; for S.BUS the scale follows (`S.BUS FUTABA`) |
| LINE ERR | bytes with a parity or framing error, bytes lost on the line and records the IOmcu could not hold, since the line opened; none of them switches an output off |
| RATE | frames a second, in Hz: the frames of a window of at least 1000ms divided by its length; `---` for the first second and after a silence |
| FRAMES, RESYNC, BAD TAIL | frames decoded, re-synchronisations, frames with a footer the decoder refuses (BAD CRC on SUMD, CRSF and EX Bus: frames with a wrong CRC; BAD SLOT on PPM: frames with a slot or a channel count the rules refuse) |
| DIGITAL | S.BUS only: CH17 and CH18 as lamps; the dot lights while the channel is set; they take no tap |
| RSSI, LQ, SNR | CRSF only, in place of DIGITAL: the uplink signal strength in dBm, link quality in % and signal to noise ratio in dB; `---` when none arrived within 3s |

A glitch is a spike in one lane. A dropout is a line over the lane's height in all sixteen lanes at the same sample, with the trace broken on both sides. In NO SIGNAL the last values stay on the screen in the faint colour.

| State | Line | Meaning |
|---|---|---|
| LIVE | `Signal received from the transmitter.` | frames arrive; the values are valid |
| LIVE | `Frames are skipped. Update the IOmcu.` | the values are valid, but an IOmcu before link 4.59 does not keep up with this SUMD or CRSF receiver; update the IOmcu |
| FRAME LOST | `A damaged frame was received.` | this frame did not arrive intact; frequent on the bench points to wiring |
| FAILSAFE | `These are fallback values.` | the receiver lost the transmitter and sends its failsafe values |
| NO SIGNAL | `No signal: check the wire and the receiver.` | no frame; check receiver power, wiring and pin |

![A receiver in failsafe: every trace red](view:analyser-failsafe)

In FAILSAFE, every trace is red. The receiver sends sixteen well-formed fallback values rather than the transmitter's commands. Treat FAILSAFE as a stop, not as sixteen valid channels.

## S.BUS scale

Receivers differ in which count is which pulse width. While the bus is S.BUS, the bus list has a second column with FUTABA, FRSKY and RADIOLINK; a tap on one sets the scale and closes the list.

![The bus list of S.BUS with the scale column](view:analyser-sbus-scale)

| Scale | Reference | Slope |
|---|---|---|
| FUTABA (default) | 1024 is 1500us | 0.625us a count |
| FRSKY (EdgeTX) | 992 is 1500us | 0.625us a count |
| RADIOLINK | 171 is 988us | 0.601us a count |

The count a lane shows under its pulse is the receiver's own. A transmitter at -100%, 0% and +100% gives 205, 1024 and 1841 on a Graupner GR-16, 171, 1023 and 1874 on a Radiolink R8XM behind a MULTI RadLink module, and 172, 992 and 1811 on the FrSky convention. A scale applies from the next frame. With an IOmcu of link 4.56 or later, RX>PWM decodes in this scale as well, taken when you switch PASS-THROUGH on: a change of the scale while it is on switches it off (`S.BUS SCALE CHANGED: TAP AGAIN`). The S.BUS output has its own row, S.BUS SCALE, on the SERVO list. An older IOmcu uses FUTABA for both and the footer says `FUTABA ONLY: UPDATE THE IOMCU`.

## RAW DATA

RAW DATA shows the newest frame the panel holds as hexadecimal bytes, 8 per row, up to 72 bytes. The header and footer bytes use the accent colour. Below them are four lines:

- The byte count and the frame gap, `25 bytes; the decoder ends a frame at a 2000us silence`. The gap is the protocol's constant, not a measurement of your receiver: 2000us on S.BUS, 1000us on SUMD.
- RESYNC and BAD TAIL, the decoder's counts.
- PARITY, FRAMING, LOST and DROPPED, the parts of LINE ERR: PARITY counts bytes with a wrong parity bit, FRAMING bytes with a low stop bit, LOST losses on the line (an event, not a byte) and DROPPED records the IOmcu could not hold.
- BYTES and BURSTS, what the line received.

Each count stops at 65535 except BYTES, and reads `---` while the line is not listening. CHANNELS, RAW DATA and MAPPING switch the left pane.

On PPM, RAW DATA lists widths instead of bytes: the sync slot, the mark and its polarity (positive when the mark is high), then one entry a slot, `CH01 1500us`, 8 to a column. The line under the list reads the channel count and the frame length, `16 channels, frame 30000us`. The decoder line reads RESYNC and BAD SLOT.

![RAW DATA on PPM, 16 channels](view:analyser-raw-ppm16)

## Related pages

- [Menu](overview.md): the SIMULATED mark.
- [Receiver buses](https://github.com/subtilitas/rcbench/blob/main/docs/Receivers.md): the S.BUS, SUMD, CRSF, EX Bus and PPM frames and the decoder rules.
