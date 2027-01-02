# The link

<sub>**English** · [Deutsch](Link-de.md)</sub>

The panel and IOmcu communicate over CAN (Controller Area Network) at 1Mbit/s.
This page describes the wiring, failure handling and protocol.

## Wiring

| | |
| --- | --- |
| Bus | classic CAN without FD (flexible data rate), 1Mbit/s, 29-bit identifiers only |
| Panel | TWAI controller on GPIO21 (RX) and GPIO22 (TX) to the board's TJA1051T/3 transceiver, clocked from the 40MHz crystal |
| IOmcu | XL2515 (MCP2515-compatible) on `spi1`: SCK GPIO 10, MOSI GPIO 11, MISO GPIO 12, CS GPIO 9, INT GPIO 8; SPI (Serial Peripheral Interface) clock 10MHz |
| Transceiver | SIT65HVD230 (3.3V) on the IOmcu module |
| Termination | 120Ω at both ends: on the panel the resistor H5, soldered at the factory; on the RP2350-CAN its small switch at ON |
| Crystal | the XL2515 must have a 16MHz crystal; 8MHz limits the controller to 500kbit/s |

The panel's CAN pins are its own: CAN and the USB (Universal Serial Bus)
console run at the same time. Pin 1 of the panel's CAN header H11 is the
board's 5V rail, so the link cable can power the panel; the panel's
current draw on that path is not measured.

If frames do not reach the other board: [Bringing up the link](Bringup.md).

## Failure behaviour

The IOmcu applies failsafe values after 200ms without a request; the panel
escalates after 1s without an answer. The failsafe latches. Resumed traffic
stops the silence counter but does not clear the failsafe. Clearing it requires a
write of 0x5AFE to the CLEAR register of the control page. From 4.37 a
request whose answer is lost is sent once more after 50ms, so one lost
answer reaches neither limit ([A lost answer](#a-lost-answer)).

The IOmcu also has an arm latch. It is set at every start, when the link
becomes silent, when the heartbeat stops being trusted and when an ARM
request is refused. While it is set a write of ARM is refused with NOT_ARMED. The same
CLEAR releases it. It is not the failsafe: STATUS does not report it, and the
supply's ON does not read it. [Safety](Safety.md#arm-latch) has the rules.

### The IOmcu's CAN controller

The XL2515 loses its set-up when it resets by itself, for example on a dip
of its supply: it then sits in configuration mode and answers nothing. The
IOmcu brings it up again from its main loop (`shared/can/include/can_watch.h`):

| | |
| --- | --- |
| Looked at | with no frame for 200ms, no output driven, once per 1000ms: the mode in CANSTAT and the bit timing in CNF1 to CNF3 |
| Restarted | when either differs from what the IOmcu set on two reads in a row, so one wrong SPI (Serial Peripheral Interface) transfer restarts nothing: reset, 10ms, configuration, 1ms, normal mode. The waits pass between passes of the main loop |
| No answer | also when the controller does not answer at boot: a new try every 1000ms |
| Bus-off | no restart: the controller keeps its set-up and rejoins by itself |
| Outputs | unchanged. The 200ms of silence switched them off, and the failsafe and the arm latch stay set until a CLEAR |

A lost set-up is found and repaired within about 1.3s by calculation from
these limits; the time until the panel's band shows the link again is not
measured. `restarts` in the [console report](Bringup.md#iomcu) counts the
times the main loop brought the controller up. The UART transport has no
such set-up to lose.

### A lost answer

From protocol 4.37 the panel numbers its requests and sends a request once
more when its answer has not come within 50ms. The IOmcu answers the repeat
with the answer it gave the request and does not act on it again.

| | |
| --- | --- |
| Exchange number | 1 to 7, the next one for each request, in bits 13 to 11 of the identifier ([Identifier](#identifier)); 0 is an unnumbered request. The answer carries the number of its request |
| Repeat | once, 50ms after the request (`LINK_HOST_RETRY_MS`), and never 200ms or more after it (`LINK_HOST_RETRY_LAST_MS`) |
| Timeout | unchanged: 1000ms from the request. A repeat that is lost as well ends there, as a request without a repeat does |
| IOmcu | keeps the last exchange's messages with their answers, up to 8 messages, for 1000ms from its first message. A request with that exchange's number that equals a kept message is answered from the copy, and no page is read or written. A new number or an unnumbered request drops the copy |
| Counter | `retried`: requests answered after their repeat, in the console report and the card's log line ([Link report](Bringup.md#link-report)) |

The 50ms follows from the reply times. The longest answer the IOmcu gives
by design is a COMMIT or ACTIVATE that writes a 4KiB sector first, about
19.2ms. A save of the output store delays a request by the same time
(19,178µs for erase and program, measured on the bring-up module). The
round trip of one exchange is 334 to 1400µs ([Bringing up the
link](Bringup.md)). An answer not in by 50ms is lost, not late. The panel
polls every 50ms, so the IOmcu heard a request at most 50ms before the
lost one, and the repeat reaches it about 100ms after that request: half
its 200ms silence limit. A repeat that is answered therefore latches no
`FAULT 01` and takes no link down, and the exchange takes about 50ms
instead of 1000ms. The heartbeat, the 200ms failsafe and the 1000ms
timeout are unchanged. How often a repeat is needed on the bench is not
measured.

| Request | Repeated | Why |
| --- | --- | --- |
| a read, READ_HELD included | yes | answered from the copy: a read the page answers by taking from a queue, or one that keeps registers for READ_HELD, runs once, and a repeated READ_HELD gets its data, not BUSY |
| a write of a setting: CHAN_CFG, OUTPUTS, BIND, SENSE_MAP, TONE and the other set-up pages | yes | answered from the copy; the page is written once |
| CONTROL: ARM, THROTTLE, MOTOR_POLES, CLEAR | yes | answered from the copy: ARM arms once, CLEAR lifts the failsafe once |
| a write that stops: ARM 0, SUPPLY OFF, PROG_SUPPLY OFF | yes | as any write. The stop at the panel does not wait for it: the heartbeat stops in the pass of the STOP, whatever the link waits for |
| a step of a programming port: KST, HITEC, ESC_WIRE, ESC_DATA, YGE_PROG, YGE_DATA | yes | answered from the copy; the servo or ESC (electronic speed controller) gets the step once |
| LA_CTL's command and LA_DATA's block number | yes | answered from the copy; a command sent again with the same SEQ is acknowledged and not done again |
| UPDATE_CTL and UPDATE_DATA at the check after a link-up: HASH_RUNNING, BUY, ABORT | yes | answered from the copy |
| the update itself, BEGIN to FINISH | no | the update takes the link down first and runs unnumbered; a COMMIT sent again is harmless ([The transfer](#the-transfer)) |
| ACTIVATE | no | the IOmcu restarts 20ms after its answer, and a repeat could reach the new image as a command of its own |
| a request whose wait saw a STOP, or a disarm an error or a screen posted | no | the request can be the ARM the stop overtook; it waits out the 1000ms. The disarm's own write keeps its repeat |
| any request to an IOmcu older than 4.37, and the identity probes while the link is down | no | unnumbered: an older IOmcu refuses a numbered frame as a window past the end of a page, and the IOmcu that answers a probe may be an older one |

A late answer to a request already answered after its repeat carries that
request's number. The next request has another number, so the late answer
is not taken, even for the same window, and counts as `stale`.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.37 | 4.37 | numbered; a lost answer costs 50ms |
| 4.37 | 4.36 or older | unnumbered; a lost answer costs the 1000ms timeout, and the IOmcu latches `FAULT 01` after 200ms of silence |
| 4.36 or older | 4.37 | unnumbered; the IOmcu keeps nothing and answers as a 4.36 IOmcu does |

`shared/link/link_host.c` holds the repeat and `shared/link/link_dev.c` the
copy. `test_link_retry` runs both over a modelled bus with a millisecond
clock: an answer lost and recovered (no timeout, `retried` 1, the IOmcu not
silent), a repeat lost as well (the timeout at 1000ms), a request lost
before the IOmcu (the repeat acts once), a first answer that arrives after
the repeat (taken once, the copy refused by the next request for the same
window), a 32-register write whose last 2 acknowledgements are lost
(written 8 times, not 16), a repeated READ_HELD, ACTIVATE, a cancelled
repeat, the window at 49ms, 50ms, 199ms and 200ms, and the 32-bit ms wrap.

### Bus off

A CAN transmitter retries an unacknowledged frame. Sending an error flag
normally adds 8 to its transmit error counter, but missing ACK alone need
not cause bus off. An error-passive transmitter does not increase that
counter for a missing ACK if it detects no dominant bit during its passive
error flag ([Bosch CAN specification, fault confinement](https://www.mi.fu-berlin.de/inf/groups/ag-tech/projects/ScatterWeb/moduleComponents/CanBus_can2spec.pdf)).
Bus off begins at a transmit error counter of 256; the time to reach it
depends on the errors ([ESP32-P4 TWAI documentation](https://docs.espressif.com/projects/esp-idf/en/v5.5.1/esp32p4/api-reference/peripherals/twai.html#bus-errors-and-recovery)).

The ESP32-P4's TWAI (Two-Wire Automotive Interface) controller does not return
on its own. `can_twai_recover()` runs on the identity poll while the link is
down, once per second: it calls `twai_initiate_recovery()` from the bus-off
state, waits out the 128 bus-free signals the controller counts in the
recovering state, and starts the controller again from the stopped state.
On a bus that allows recovery, this takes up to three polls, about 3s.
Without recovery and restart, a controller in bus off remains disconnected;
restoring the other node alone does not restart it.

The report printed every 5s while the link is down carries the counters:

```
LINK ...
  bus    tx errors 0 rx errors 0 bus errors 0 rx overrun 0 rx missed 0
```

A rising transmit error counter indicates transmission errors. Missing
acknowledgements are one possible cause; the counter alone does not identify it.
`rx overrun` counts frames the TWAI controller's receive FIFO had no room
for, and `rx missed` frames the driver's queue of 16 had no room for, both
since the driver started: frames lost with no error on the bus. The line ends in `-- BUS OFF` when the panel has already stopped transmitting. It
reads `the controller is not running` instead of the counters when TWAI never
started, which is a different diagnosis from a bus with no errors.

## Protocol

The protocol uses pages of up to 32 sixteen-bit registers, read and written in windows. The
IOmcu transmits only in answer to a request. Protocol version 4.63. The
major version is register 0 of page 0. The major version changes when a register
changes meaning or a page is renumbered. The minor version changes when a page or
register is added at the end, where an older panel can ignore it.

An IOmcu reporting a protocol major other than the panel's is treated as
absent: the link stays down, the splash screen marks the IOmcu step
failed beside the version it reported, the panel logs both majors and raises
the alert `Panel and IOmcu have firmware that does not fit, ARMED is blocked. Update on UPDATES.`, and no write reaches the
IOmcu. Its outputs stay off, and the panel runs as it does with no
IOmcu connected. Update both the panel and IOmcu
when changing the major protocol version.

Registers 0 to 6 of IDENTITY and the two update pages, UPDATE_CTL (0xF0)
and UPDATE_DATA (0xF1), are frozen: they keep their numbers, layout and
meaning under every later major, and an IOmcu of any later major
answers them. Changing one of them is a new page, not a major change. A
panel that meets another major therefore still reads what the IOmcu
runs and offers its own IOmcu image
([Firmware update over the link](#firmware-update-over-the-link)).

### Compatibility

Only the major is compared. The link comes up and the bench switches to ARMED whatever
the two minors are. The panel reads the IOmcu's minor at link-up and uses nothing that minor
does not have. The table names each minor that brings a page, an operation or a rule; the list below it
gives the detail. The minors 4.4, 4.5, 4.39 and 4.40 are named where their registers and
bits are described, SUPPLY, STATUS and BENCH; 4.53 is not described on this page.

| Minor | What it brings | What an older IOmcu does |
| --- | --- | --- |
| 4.1 | SERVO's frame rate | not used by the panel |
| 4.2 | SERVO's sweep | not used by the panel |
| 4.3 | SUPPLY | not used by the panel |
| 4.6 | The sweep's RESUME | not used by the panel |
| 4.7 | SENSE (0x2B) and SERVO_SENSE (0x2C) | the panel sends nothing to either page; the IOmcu answers both with BAD_PAGE |
| 4.8 | TONE (0x2D) | the IOmcu answers every read and write with BAD_PAGE; the panel sends nothing there |
| 4.9 | SENSE's output encoder (ENABLE bit 2, registers 26 to 31) | the panel does not write ENABLE bit 2 and reads registers 12 to 25 only; with the encoder enabled it says `This IOmcu cannot read the AS5600 yet. Update it on UPDATES (0.15.0 or later).` |
| 4.10 | BIND_CFG, BIND_OUT and BIND | not used by the panel |
| 4.11 | SERVO_WIN, SENSE's `RESETS`, a signed `CAP_HOLD_MA` | `RESETS` reads 0; the panel does not read SERVO_WIN |
| 4.12 | KST | not used by the panel |
| 4.13 | PROG with the programming ports of the KST page (0x32); SUPPLY's flag bit 11; SERVO_SENSE's port bit | not used by the panel |
| 4.14 | The programming port plans a write over several passes and reports results 33 to 35 | the panel writes nothing differently |
| 4.15 | Operation LEAVE and write register 28 of the KST page | the panel does not send them |
| 4.16 | The IOmcu refuses a slew above 3000 and a PWM endpoint longer than its frame; the panel states a port's range before the write that switches the pulse on | not stated |
| 4.17 | TONE refuses a busy pin with BUSY | it refuses with BAD_VALUE |
| 4.18 | The panel's ARM names the roles it switches to ARMED | not stated |
| 4.19 | SERVO's frame rate drives the PWM target alone; a TARGET change returns it to 0 | not stated |
| 4.20 | ARTWORK serves the board's drawing with a hash in registers 7 and 8 | the panel does not read ARTWORK |
| 4.21 | STATUS counts refused frames in registers 8 and 9 | the panel does not read them |
| 4.22 | UPDATE_CTL and UPDATE_DATA take a new IOmcu image over the link | it refuses both with BAD_PAGE; the panel says a USB load is needed |
| 4.23 | HITEC (0x34): raw transactions of the Hitec servo wire; KST refuses ENTER and a REBOOT from PWM with BUSY while HITEC holds the port | it refuses HITEC with BAD_PAGE |
| 4.24 | HITEC takes the receive mode of a D series line in write register 23 | a 4.23 IOmcu refuses the register with READ_ONLY and receives with the pull-up |
| 4.25 | SENSE_MAP (0x35), SENSE_WIN_A and SENSE_WIN_B (0x37, 0x38) | it refuses the three with BAD_PAGE |
| 4.26 | PROG has 28 registers: registers 24 to 27 are each port's FUNC; the build has 4 ports | the panel reads 24 registers and offers the ports SERVO PWM only |
| 4.27 | SENSE_LIMIT (0x36): a current limit per channel; a channel whose window passed it is flagged and the panel answers with an error | it refuses the page with BAD_PAGE |
| 4.28 | A port's FUNC takes DSHOT150, DSHOT300 and DSHOT600; FLAGS bits 12 to 15 | it refuses those values with BAD_VALUE; the panel offers them from 4.28 only |
| 4.29 | HITEC holds SUPPLY from the OPEN that takes a port to the CLOSE that gives it back | it holds SUPPLY while a POWER runs only; the panel reads flag bit 11 either way |
| 4.30 | KST takes bit 5 of a REBOOT's command: after the supply cycle the port waits in LEAVING for the time in write register 28 | it refuses the bit with BAD_VALUE; the panel sends REBOOT without the bit and the cycle ends in PWM |
| 4.31 | SUPPLY defers a panel OFF while the programming port writes to the servo's memory, at most 10000ms; HITEC takes bit 4 of a step's command | it switches the PD mini off at the OFF and refuses the bit with BAD_VALUE |
| 4.32 | PROG_SUPPLY (0x39) switches the programming ports' own supply on a board that has one (rbmod carrier, GPIO 21) | it refuses the page with BAD_PAGE |
| 4.33 | SENSE_MAP takes WATCH values 0x30, 0x31 and 0x32 of a board's own rails; the rbmod carrier holds its INA3221 at 0x40 | it refuses a map with them with BAD_VALUE |
| 4.34 | ESC_WIRE (0x3A) and ESC_DATA (0x3B): an ESC's settings over its signal wire; `LINK_CAP_PROGRAM` | it refuses both with BAD_PAGE |
| 4.35 | The READ_HELD op, the second part of a read wider than 16 registers | it drops a frame of an op it does not know; the panel sends it none |
| 4.36 | The rbmod carrier takes FUNC SERVO PWM on its programming ports | the carrier refuses it with BAD_VALUE; the panel offers it no choice of port |
| 4.37 | Numbered requests; a repeat is answered from the IOmcu's copy | it refuses a numbered frame; the panel does not number its requests to it |
| 4.38 | BIND register 1, `WHY`: the cause of the last refused binding write | BIND has 1 register and refuses a read of register 1 with BAD_RANGE; the panel shows `REFUSED` without a cause |
| 4.41 | 16 slots and 16 channels: CHANNELS_HI, CHAN_CFG_HI, OUTPUTS_HI (0x3C to 0x3E), BIND_CFG_HI, BIND_OUT_HI (0x3F, 0x40), BIND register 2 `COMMIT_ALL`, WATCH 0x40 to 0x47 | it refuses the five pages with BAD_PAGE and register 2 with BAD_RANGE; the panel sends them from 4.41 only |
| 4.42 | YGE_PROG (0x44) and YGE_DATA (0x45): a YGE ESC over its telemetry wire; `LINK_CAP_YGE` | it refuses both with BAD_PAGE |
| 4.43 | LA_CTL (0x46) and LA_DATA (0x47) in the logic analyser image (`LINK_CAP_LA_IMAGE`) | the normal images and an older IOmcu refuse both with BAD_PAGE |
| 4.44 | Board 4 serves POWER (0x43) registers 6 to 12 | the servo node reads them from a board 4 at 4.44 or later only |
| 4.45 | Boards 3 and 4 take POWER's write-only `PORT_SET` (13) and `PORT_CLR` (14) | the servo node uses them from 4.45 or later only |
| 4.46 | Board 4 serves PASS (0x41) and PASS_STAT (0x42) | the servo node reads them from a board 4 at 4.46 or later only |
| 4.47 | HITEC takes decoder 4 in `DECODE` | it refuses the decoder with RANGE; the panel sends it from 4.47 only and programs a classic Hitec servo on a servo node's port only then |
| 4.48 | The rbmod carrier numbers its programming ports and outputs in connector position order | a carrier of 4.36 to 4.47 numbers its ports GPIO 13, 14, 15, 0; the panel offers it no choice of port |
| 4.49 | Board 4 serves POWER's read-only `RAIL_MA` (15) and `CRIT_MA` (16 to 24); its free channels start in PASS-THROUGH | the servo node reads them from a board 4 at 4.49 or later only |
| 4.50 | IDENTITY has 10 registers; register 9 `FIRMWARE_RC` is the rc number of the firmware | it refuses a read of register 9 with BAD_RANGE; the panel counts the rc as unknown, shows `0.24.1-rc?` and offers the IOmcu image of the panel's own version |
| 4.51 | RX_CTL (0x48) and RX_DATA (0x49): a receiver's bus on a programming port; `LINK_CAP_RECEIVER` on boards 1 and 2 | an older IOmcu and boards 3 and 4 refuse both with BAD_PAGE |
| 4.52 | An OUTPUTS slot can have driver 5 (S.BUS out); SBUS_CTL (0x4A); `LINK_CAP_SBUS_OUT` (bit 11) on boards 1 and 2 | an older IOmcu and boards 3 and 4 refuse the page with BAD_PAGE and the driver with BAD_VALUE |
| 4.54 | RX_CTL takes the operation REFORMAT | it refuses it with BAD_VALUE |
| 4.55 | RX_PASS (0x4B) decodes S.BUS or SUMD and drives PWM outputs | an IOmcu before 4.55 and boards 3 and 4 refuse it with BAD_PAGE |
| 4.56 | The S.BUS count-to-pulse scale reaches the IOmcu: `RX_PASS` `ENABLE` bits 1 to 2, `SBUS_CTL` `FLAGS` bits 2 to 3 | it refuses a scale bit with BAD_VALUE and works in the FUTABA scale |
| 4.57 | RX_CTL takes bus 7, the PPM sum signal | it refuses bus 7 with the refusal `BUS`; the panel sends no OPEN or REFORMAT for that bus |
| 4.58 | RX_PASS decodes bus 7 and drives the mapped PWM outputs from the slots of the sum signal | it refuses `ENABLE` 1 on bus 7 with BAD_VALUE; the panel does not ask |
| 4.59 | RX_CTL takes bit 8 of `BUS` with SUMD and CRSF; RX_FRAME (0x4E) and RX_FRAW (0x4F); `LINK_CAP_RX_FRAMES` (bit 13) on boards 1 and 2 | it refuses the bit with the refusal `BUS` and the pages with BAD_PAGE |
| 4.60 | RX_PASS decodes CRSF, bus 3, and drives the mapped PWM outputs | it refuses `ENABLE` 1 on it with BAD_VALUE; the panel does not ask |
| 4.61 | The rbmod carrier's IOmcu (board 2) serves BOARD (0x50), the carrier's version, which decides the GPIO of each programming port | an IOmcu before 4.61 and every other board refuse the page with BAD_PAGE; the panel takes a carrier of 4.48 to 4.60 as V2 |
| 4.62 | BUSTEL_CTL (0x4C) and BUSTEL_DATA (0x4D): a telemetry sensor on a programming port; `LINK_CAP_BUSTEL` (bit 12) on boards 1 and 2 | an IOmcu before 4.62 and boards 3 and 4 refuse both with BAD_PAGE; the panel does not ask |
| 4.63 | SENSE register 7 is the INA228's front end: a voltage factor and a current direction; BENCH flag bit 9 marks a current of -0.5A or less | it refuses a register 7 other than 0 with BAD_VALUE and the whole frame with it; the panel sends it 0, and the rows Voltage factor and Current direction say `Not in use: update the IOmcu.` It never sets bit 9: such a current reads 0.00A |

#### Details by minor

- From 4.1 the panel uses SERVO's frame rate.
- From 4.2 the panel uses SERVO's sweep.
- From 4.3 the panel uses SUPPLY.
- From 4.6 the panel uses the sweep's RESUME.
- From 4.7 the panel uses SENSE and SERVO_SENSE.
- From 4.8 the panel uses TONE.
- From 4.9 the panel uses SENSE's output encoder.
- From 4.10 the panel uses BIND_CFG, BIND_OUT and BIND.
- From 4.11 the panel uses SERVO_WIN, SENSE's `RESETS` and a signed `CAP_HOLD_MA`.
- From 4.12 the panel uses KST.
- From 4.13 the panel uses PROG, the programming ports of the servo programming page (`KST`,
  0x32), SUPPLY's flag bit 11 and SERVO_SENSE's port bit.
- From 4.14 the programming port plans a write over several passes and reports results 33 to
  35; the panel writes nothing differently for it.
- The operation LEAVE and write register 28 of that page are sent from 4.15.
- From 4.16 the IOmcu refuses a slew above 3000 and a PWM endpoint longer than its frame,
  and the panel states a programming port's range ahead of the write that switches the
  port's pulse on ([A pulse no longer than its frame](#a-pulse-no-longer-than-its-frame)).
- From 4.17 the TONE page refuses a busy pin with BUSY rather than BAD_VALUE, and the panel
  offers a frame refused with BUSY again ([A busy pin on the phase
  tap](#a-busy-pin-on-the-phase-tap)).
- From 4.18 the panel's ARM names the roles it switches to ARMED ([An arm for one
  role](#an-arm-for-one-role)).
- From 4.19 SERVO's frame rate drives the PWM target alone, and a TARGET change returns it
  to 0; the panel then shows the rate as not sent until it writes it again.
- From 4.20 ARTWORK serves the board's drawing with a hash of it in registers 7 and 8, and
  the panel reads ARTWORK from 4.20 only ([The board drawing](#the-board-drawing)).
- From 4.21 STATUS counts the frames the IOmcu refused in registers 8 and 9, and the panel
  reads them from 4.21 only ([Refused frames](#refused-frames)).
- From 4.22 UPDATE_CTL and UPDATE_DATA take a new IOmcu image over the link; an older IOmcu
  refuses both with BAD_PAGE, and the panel then says a USB (Universal Serial Bus) load is
  needed ([Firmware update over the link](#firmware-update-over-the-link)).
- From 4.23 HITEC (0x34) runs raw transactions of the Hitec servo wire on a programming
  port, and the KST page refuses ENTER and a REBOOT from PWM with BUSY while HITEC holds the
  port; an older IOmcu refuses HITEC with BAD_PAGE.
- From 4.24 HITEC takes the receive mode of a D series line in write register 23; the panel
  writes Hitec D receive there, and a 4.23 IOmcu refuses the register with READ_ONLY and
  receives with the pull-up. The panel uses this page for Hitec servo-programming
  transactions ([The programming port for Hitec servos](LinkHitec.md)).
- From 4.25 SENSE_MAP (0x35) sets up to 4 INA3221 with a shunt and a watch target per
  channel, and SENSE_WIN_A and SENSE_WIN_B (0x37, 0x38) carry every channel's last window;
  an older IOmcu refuses the three with BAD_PAGE. The panel writes SENSE_MAP from SETUP >
  SENSORS and reads the window pages for fitted parts ([The INA3221 map and
  windows](LinkSensors.md)).
- From 4.26 PROG has 28 registers: registers 24 to 27 are each port's FUNC, and the build
  has 4 ports; the panel reads 24 registers of an older IOmcu and offers its ports SERVO PWM
  only ([The programming ports](#the-programming-ports)).
- From 4.27 SENSE_LIMIT (0x36) holds a current limit per channel and flags each channel
  whose window passed it, which the panel answers as an error ([Safety,
  Errors](Safety.md#errors)); an older IOmcu refuses it with BAD_PAGE. The panel writes the
  limits set in SETUP > SENSORS.
- From 4.28 a port's FUNC also takes DSHOT150, DSHOT300 and DSHOT600, and FLAGS bits 12 to
  15 say a port's DShot holds its pin; an older IOmcu refuses those values with BAD_VALUE
  and the panel offers them from 4.28 only.
- From 4.29 HITEC holds SUPPLY from the OPEN that takes a port to the CLOSE that gives it
  back, as KST holds it out of PWM; an older IOmcu holds it while a POWER runs only. The
  panel reads SUPPLY's flag bit 11 either way and writes nothing differently ([The supply
  while a port is held](LinkHitec.md#the-supply-while-a-port-is-held)).
- From 4.30 KST takes bit 5 of a REBOOT's command from PROGRAMMING: after the supply cycle
  the port waits in LEAVING for the time in write register 28 before PWM. An older IOmcu
  refuses the bit with BAD_VALUE; the panel sets it from 4.30 only and sends an older IOmcu
  the REBOOT without it, whose cycle ends in PWM ([The wait after a supply
  cycle](LinkKST.md#the-wait-after-a-supply-cycle)).
- From 4.31 SUPPLY defers a panel OFF command while the programming port writes to the
  servo's memory, for at most 10000ms after the OFF. It also refuses the port's own ON
  commands until the port releases the supply; HITEC takes bit 4 of a step's command, more
  steps of this write follow. An older IOmcu switches the PD mini off at the OFF and refuses
  the bit with BAD_VALUE. The panel switches a supply a port holds off on an error from 4.31
  only, and sets the bit from 4.31 only ([Safety, A programming port's
  supply](Safety.md#a-programming-ports-supply)).
- From 4.32 PROG_SUPPLY (0x39) switches the programming ports' own supply on a board that
  has one, the rbmod carrier's GPIO 21; an older IOmcu refuses the page with BAD_PAGE
  ([Carrier, Power](Carrier.md#power)).
- From 4.33 SENSE_MAP takes the WATCH values of a board's own rails, 0x30 servo rail A, 0x31
  servo rail B and 0x32 the programming ports' 5V, and on the rbmod carrier holds its
  INA3221 at 0x40 with its three channels on them; an older IOmcu refuses a map with them
  with BAD_VALUE ([Carrier, The current monitor](Carrier.md#the-current-monitor)).
- From 4.34 ESC_WIRE (0x3A) and ESC_DATA (0x3B) read and write an ESC's settings over its
  signal wire, and the IOmcu reports `LINK_CAP_PROGRAM`; an older IOmcu refuses both with
  BAD_PAGE ([The ESC settings pages](LinkEsc.md)).
- From 4.35 the IOmcu answers the READ_HELD op, the second part of a read wider than 16
  registers ([Reads of at most 16 registers](#reads-of-at-most-16-registers)); the panel
  sends it to no older IOmcu, which drops a frame of an op it does not know.
- From 4.36 the rbmod carrier takes FUNC SERVO PWM on its programming ports; an older
  carrier refuses it with BAD_VALUE, and the panel offers no choice of port to it.
- From 4.37 the IOmcu takes numbered requests and answers a repeat from its copy ([A lost
  answer](#a-lost-answer)); the panel numbers its requests to a 4.37 or later IOmcu only,
  because an older one refuses a numbered frame.
- From 4.38 BIND (0x30) has register 1, `WHY`: the cause of the last refused binding write.
  An older IOmcu's BIND page has 1 register and refuses a read of register 1 with BAD_RANGE;
  the panel reads `WHY` from a 4.38 or later IOmcu only and shows `REFUSED` without a cause
  otherwise.
- From 4.41 the bank has 16 slots and 16 channels: CHANNELS_HI, CHAN_CFG_HI and OUTPUTS_HI
  (0x3C to 0x3E) carry channels 9 to 16 and slots 9 to 16, BIND_CFG_HI and BIND_OUT_HI
  (0x3F, 0x40) prepare them, BIND register 2 `COMMIT_ALL` takes all four prepared pages, and
  SENSE_MAP's `WATCH` names outputs 9 to 16 as 0x40 to 0x47. An older IOmcu refuses the five
  pages with BAD_PAGE and register 2 with BAD_RANGE; the panel sends them to a 4.41 or later
  IOmcu only ([Slots and channels 9 to 16](#slots-and-channels-9-to-16)).
- From 4.42 YGE_PROG (0x44) and YGE_DATA (0x45) program a YGE ESC over its telemetry wire on
  a programming port, and the IOmcu reports `LINK_CAP_YGE`; an older IOmcu refuses both with
  BAD_PAGE ([Programming for YGE ESCs](LinkYge.md)).
- From 4.43 the logic analyser image, which reports `LINK_CAP_LA_IMAGE`, serves LA_CTL
  (0x46) and LA_DATA (0x47): they control the bench logic analyser (LA) and carry its
  capture. The normal images and an older IOmcu refuse both with BAD_PAGE ([The logic
  analyser pages](#the-logic-analyser-pages)).
- From 4.44 board 4 serves POWER (0x43) with registers 6 to 12, its rail controller's set
  point and report; the servo node reads them from a board 4 at 4.44 or later ([POWER on
  board 4](#power-on-board-4)).
- From 4.45 boards 3 and 4 take POWER's write-only `PORT_SET` (13) and `PORT_CLR` (14),
  which add and clear `PORT_WANT` bits in one step; the servo node uses them on an IOmcu of
  4.45 or later ([The POWER page](#the-power-page)).
- From 4.46 board 4 serves PASS (0x41) and PASS_STAT (0x42) as board 3 does; the servo node
  reads them from a board 4 at 4.46 or later ([The PASS and PASS_STAT
  pages](#the-pass-and-pass_stat-pages)).
- From 4.47 HITEC takes decoder 4 in `DECODE`: a classic POWER or LISTEN of 2 bytes that
  answers the first takes both `+` of the classic entry in one transaction, and the page
  checks their spacing. An older IOmcu refuses the decoder with RANGE; the panel sends it to
  a 4.47 or later IOmcu only, and programs a classic Hitec servo on a servo node's port only
  then ([The classic entry in one
  transaction](LinkHitec.md#the-classic-entry-in-one-transaction)).
- From 4.48 the rbmod carrier numbers its programming ports and its outputs along
  their connectors: PROG port 0 is J1 position 4 (GPIO 0; from 4.61 on V1 GPIO 15)
  and output channel 0 the first bound of J2 positions 4 to 1 (GPIO 5, 4, 2, 1); at its
  start it puts a binding, channel settings and watches kept by an older image into that
  order. A carrier of 4.36 to 4.47 numbers its ports GPIO 13, 14, 15, 0, and the panel
  offers it no choice of port ([Carrier: Stored port
  numbers](Carrier.md#stored-port-numbers)).
- From 4.49 board 4 serves POWER's read-only `RAIL_MA` (15), the converter's current limit,
  and `CRIT_MA` (16 to 24), each port's INA3221 critical limit; the servo node reads POWER's
  first 16 registers every 10ms and `CRIT_MA` for a central that asks, from a board 4 at
  4.49 or later ([POWER on board 4](#power-on-board-4)). The same image starts board 4's
  free channels in PASS-THROUGH ([The PASS and PASS_STAT
  pages](#the-pass-and-pass_stat-pages)).
- From 4.50 IDENTITY has 10 registers: register 9 `FIRMWARE_RC` is N of the firmware's
  `MAJOR.MINOR.PATCH-rcN`, 1 to 255, and 0 for a final release. The panel reads it after the
  identity page, from an IOmcu of its own major at 4.50 or later. An IOmcu before 4.50
  refuses a read of register 9 with BAD_RANGE; the panel then counts the rc as unknown,
  shows the version as `0.24.1-rc?` and offers the IOmcu image of the panel's own version.
- From 4.51 RX_CTL (0x48) and RX_DATA (0x49) receive a receiver's bus on a programming port
  and carry its bytes, and the IOmcu of boards 1 and 2 reports `LINK_CAP_RECEIVER`; an older
  IOmcu and boards 3 and 4 refuse both with BAD_PAGE ([Receiver bus on a programming
  port](LinkRx.md)).
- From 4.52 an OUTPUTS slot can have the driver 5 (S.BUS out) and SBUS_CTL (0x4A) holds the
  digital channels of its frame and its frame counts; the IOmcu of boards 1 and 2 reports
  `LINK_CAP_SBUS_OUT` (bit 11), and an older IOmcu and boards 3 and 4 refuse the page with
  BAD_PAGE and the driver with BAD_VALUE ([S.BUS output](#sbus-output)).
- From 4.54 RX_CTL takes the operation REFORMAT: the held port's line changes bus and the
  pin stays with the page ([Receiver bus on a programming port](LinkRx.md)); an older IOmcu
  refuses it with BAD_VALUE.
- From 4.55 RX_PASS (0x4B) decodes S.BUS or SUMD (from 4.58 also PPM, from 4.60 also CRSF)
  on the IOmcu and drives PWM outputs from the receiver's channels; an IOmcu before 4.55 and
  boards 3 and 4 refuse it with BAD_PAGE ([Bus receiver on the PWM
  outputs](LinkRx.md#bus-receiver-on-the-pwm-outputs-rx_pass)).
- From 4.56 the S.BUS count-to-pulse scale ([Receivers: Scale](Receivers.md#scale)) reaches
  the IOmcu: `RX_PASS` `ENABLE` bits 1 to 2 for the decode and `SBUS_CTL` `FLAGS` bits 2 to
  3 for the output. An IOmcu before 4.56 refuses a scale bit with BAD_VALUE and works in the
  FUTABA scale.
- From 4.57 RX_CTL takes bus 7, the PPM (pulse-position modulation) sum signal: the line
  carries the pin's edges, 2 bytes each ([The PPM
  bus](LinkRx.md#the-ppm-bus-bus-7-from-457)). An IOmcu before 4.57 refuses bus 7 with the
  refusal `BUS`, and the panel sends it no OPEN or REFORMAT for that bus.
- From 4.58 RX_PASS decodes bus 7 and drives the mapped PWM outputs from the slots of the
  sum signal ([PPM on the PWM outputs](LinkRx.md#ppm-on-the-pwm-outputs-from-458)). An IOmcu
  before 4.58 refuses `ENABLE` 1 on bus 7 with BAD_VALUE, and the panel does not ask it.
- From 4.59 RX_CTL takes bit 8 of `BUS` with SUMD and CRSF: the IOmcu decodes the frames of
  the line, and RX_FRAME (0x4E) and RX_FRAW (0x4F) hold the newest one and the decoder's
  counters. The IOmcu of boards 1 and 2 reports `LINK_CAP_RX_FRAMES` (bit 13). An IOmcu
  before 4.59 refuses the bit with the refusal `BUS` and the pages with BAD_PAGE ([Decoded
  frames](LinkRx.md#decoded-frames-rx_frame-and-rx_fraw-from-459)).
- From 4.60 RX_PASS decodes CRSF, bus 3, and drives the mapped PWM outputs from its channels
  ([CRSF on the PWM outputs](LinkRx.md#crsf-on-the-pwm-outputs-from-460)). An IOmcu before
  4.60 refuses `ENABLE` 1 on it with BAD_VALUE, and the panel does not ask it.
- From 4.61 the rbmod carrier's IOmcu (board 2) serves [BOARD](#board) (0x50), the carrier's
  version, which decides the GPIO of each programming port. An IOmcu before 4.61 and every
  other board refuse the page with BAD_PAGE; the panel does not ask them and takes a carrier
  of 4.48 to 4.60 as V2.
- From 4.62 BUSTEL_CTL (0x4C) and BUSTEL_DATA (0x4D) poll a telemetry sensor of a model on a
  programming port and hold its current and voltage ([Telemetry sensor on a programming
  port](LinkTelemetry.md)). The IOmcu of boards 1 and 2 reports `LINK_CAP_BUSTEL` (bit 12).
- From 4.63 SENSE register 7 holds the INA228's front end: bits 0 to 14 the voltage factor in
  0.001, bit 15 the current direction ([the page](#page-map)). BENCH flag bit 9 marks a
  current of -0.5A or less.

The IOmcu never reads the panel's minor; a page an older panel does not know is a page it never writes.

| Panel | IOmcu | Link and switching to ARMED | SENSE (0x2B) and SERVO_SENSE (0x2C) |
| --- | --- | --- | --- |
| 4.7 | 4.7 | up, switches to ARMED | served |
| 4.7 | 4.6 | up, switches to ARMED | the panel sends nothing to either page; the IOmcu answers both with BAD_PAGE. BENCH bits 5 and 6 read 0 |
| 4.6 | 4.7 | up, switches to ARMED | the panel neither reads nor writes either page and ignores BENCH bits 5 and 6. A set-up kept in the IOmcu's flash from a 4.7 panel stays in force and its two pins stay held from the outputs. Once the IOmcu reads an INA228, BENCH carries its voltage and current at the same scales, and the panel counts charge and energy from that current itself |

This build's IOmcu serves both pages, keeps the set-up in flash and
holds its pins. Its core 1 reads the enabled parts on a 1ms tick, and core
0 publishes what core 1 read into both pages; the read-only registers read
0 until core 1 has read under the set-up in force, about 1ms after a
change. With the INA228 answering, BENCH carries its voltage and current
(the last 50ms window's means), their product as power, the run's peaks
from its 500Hz samples, and its charge and energy, with bits 5 and 6. On
the edge into driving it clears bit 6 and the charge and energy registers in
the same pass, rather than at its next 50Hz sample, so no read after the
switch to ARMED carries the last run's totals. A
run that starts with the INA228 answering keeps it as BENCH's source to the
run's end: if it stops answering, those fields go empty rather than back to
the ESC's telemetry. A capture's level before the command is CH1's mean
over the 50ms before the edge; an arm while the INA3221 is not reading CH1
ends at once as lost and counts in CAP_SEQ. This build's panel reads SENSE's registers 0 to 11 at every
link-up, writes the set-up from SETUP SENSORS one frame at a time where it
differs (`shared/bench/sense_link.c`, `test_sense_link`), and reads the
identity page again after a write is taken. It writes no capture to
SERVO_SENSE. It reads SERVO_WIN (0x31) on a 4.11 IOmcu:
[The window ring](#the-window-ring).

The page refuses SDA and SCL pins that do not form a pair on the same block, regardless of ENABLE; an IOmcu of 0.15.0 or older takes them with ENABLE 0 and refuses
the part enabled afterwards. The wire format and the protocol minor are the
same. A panel of 0.15.0 or older, whose two pin settings are independent,
sees the refusal when editing the pins instead of when enabling the part: its alert `Sensor pins GPIO 15/GPIO 17 rejected. Check SENSORS.`, once per edit and per
link-up, and the page keeps the pins it had. Its pins at −1 are written as
ENABLE 0 with 0 for the pin and are taken. A configuration in the
IOmcu's flash whose pins are not a valid pair is rejected as a whole at boot, and
the page starts at its defaults with no part enabled; a panel writes what
differs at link-up. This build's panel offers only pairs.

TONE (0x2D) is its own page, and 4.8 moves nothing else:

| Panel | IOmcu | TONE (0x2D) |
| --- | --- | --- |
| 4.8 | 4.8 | served |
| 4.8 | 4.7 | the IOmcu answers every read and write of the page with BAD_PAGE; a panel reads the minor at link-up and sends nothing there |
| 4.7 | 4.8 | the panel neither reads nor writes the page. A tap kept in the IOmcu's flash starts at boot, runs, and is never read; its pin stays held from the outputs |

The page has no capability bit. A panel that reads the minor knows the page
exists; FLAGS says whether the tap runs.

This build's IOmcu serves the page and keeps registers 0 to 6 in flash
(store record version 9, the tap's registers from version 6; a record of
version 3 to 5 reads with the tap off at
its defaults). Core 0 owns the PIO (programmable input/output) state machine
and its DMA (direct memory access) channel, core 1 reads the ring on its 1ms
tick and runs the detector, and core 0 takes the finished beeps and the status
into the page. The page, the ring reader, the service and the PIO program, run
in a cycle-counting model of the state machine, are host-tested
(`test_tone_page`, `test_edge_ring`, `test_tone_svc`, `test_tone_pio`).

The output encoder is part of SENSE, and 4.9 moves nothing else: ENABLE gains
bit 2 and the page grows from 26 registers to 32, 26 to 30 new and 31
reserved.

| Panel | IOmcu | The encoder (SENSE bit 2, registers 26 to 31) |
| --- | --- | --- |
| 4.9 | 4.9 | served |
| 4.9 | 4.8 or 4.7 | the panel does not write ENABLE bit 2 and reads SENSE's registers 12 to 25 only; with the encoder enabled on SETUP it says `This IOmcu cannot read the AS5600 yet. Update it on UPDATES (0.15.0 or later).`, at link-up and when the encoder is enabled while the IOmcu answers. A 4.8 IOmcu's page has 26 registers and refuses a read past them |
| 4.9 | 4.6 or older | nothing is sent to SENSE; the same alert |
| 4.8 or 4.7 | 4.9 | the panel never writes bit 2 and never reads registers 26 to 31. An encoder kept in the IOmcu's flash from a 4.9 panel stays enabled and is read; its two pins stay held from the outputs |

The encoder is an ams OSRAM AS5600 on the servo's output shaft, at its fixed
address 0x36 on the bus SENSE already runs, GPIO 16 and GPIO 17 by default. It has
no parameter on the page beyond the enable bit: the pins and the 400kHz are
the bus's. Each register is read in a transaction of its own, since RAW ANGLE
and MAGNITUDE are registers the part treats specially: the address pointer
does not increment past them, and a read that arrives at one by the increment
from STATUS or AGC is not relied on. The IOmcu reads STATUS (1 byte)
and RAW ANGLE (2 bytes) on every second 1ms tick, 500Hz, on the ticks that
read no rotation item: 217.5µs of bus time at 400kHz. Once in 25 of those
slots it reads RAW ANGLE, AGC (1 byte) and MAGNITUDE (2 bytes) instead:
337.5µs. That is 500 angle reads a second at a 2ms interval, 480 STATUS
reads and 20 AGC and MAGNITUDE reads. A transaction of N bytes is 9 × (3 + N)
+ 3 clocks; the controller's own time between transactions is not counted
and not measured. An odd tick is the INA3221's CH1, one other INA3221
channel, the INA228's slot and the encoder: 600µs, 720µs in a slot with
MAGNITUDE. An even tick stays under 690µs. The encoder adds 11.1% to the
bus time of a second: with all three INA3221 channels and the INA228,
43.4% without it and 54.5% with it.

| Register | Name | Reads |
| ---: | --- | --- |
| 26 | `AS5600_FLAGS` | bit 0 answering at 0x36 with a STATUS an AS5600 can give; bit 1 STATUS MD (magnet detected); bit 2 ML (field too weak); bit 3 MH (field too strong); bit 4 something answers at 0x36 with ML and MH both set, which no AS5600 gives, and is not used; bit 5 the angle and bits 1 to 3 hold a reading of this set-up. Bits 1 to 3 read 0 while bit 0 does. `AS5600_ANGLE` is a position only while bits 0, 1 and 5 are all set |
| 27 | `AS5600_ANGLE` | RAW ANGLE, 0 to 4095 for one turn (360 / 4096 = 0.0879 degrees a count), as last read and with no center applied; 0 until read |
| 28 | `AS5600_MAGNITUDE` | the CORDIC (coordinate rotation digital computer) magnitude, 12 bits, read at 20Hz; 0 until read |
| 29 | `AS5600_SAMPLES` | angle reads, modulo 65536: two reads of the page with the same count are one sample |
| 30 | `AS5600_STILL_MS` | how long the angle has stayed within 12 counts (1.05 degrees) of an anchor, in ms, saturating at 65535; 0 without a sample and while MD is clear |
| 31 | `RESETS` | since 4.11, and not the encoder's: the current monitors found reset, the INA228 in the low byte and the INA3221 in the high byte, each modulo 256, since the set-up in force was taken. [The window ring](#the-window-ring) has the rule. A 4.10 or older IOmcu reads 0 |

The anchor is the angle at the last sample that lay more than 12 counts from
the previous anchor, taken on the circle across the 4095 to 0 wrap. A move
that ends at time t_end, read at time t_read, shows `AS5600_STILL_MS` =
t_read - t_end to within the 2ms sample interval, so the panel times the end
of a move to the IOmcu's resolution whatever its own polling interval.
The panel's own error is the time between the IOmcu's reading and the
reply reaching the panel: not measured. The part going offline, or a new
set-up, clears the anchor and registers 26 to 31.

The magnet bits are STATUS (0x0B) bit 5 MD, bit 4 ML and bit 3 MH. The
datasheet (ams AS5600 DS000365 v1-06) says of MD clear: "If the measured
magnet field strength goes below the minimum specified level (Bz_ERROR), the
output is driven low [...] and the MD bit in the STATUS register is 0", with
Bz_ERROR at 8 mT. The count then does not represent a position: a sample with MD clear
clears the anchor, `AS5600_STILL_MS` reads 0, and the panel does not pass the angle
to the SERVO screen, ENC CENTER or a run. ML and MH are
"AGC maximum gain overflow, magnet too weak" and "AGC minimum gain overflow,
magnet too strong"; the datasheet states no effect on the angle and
specifies its noise only for 30 to 90 mT. With MD set the count is used
whatever ML and MH say, and the panel reports them. A slot that reads
MAGNITUDE reads no STATUS and goes by the one read 2ms before.

STATUS bits 7, 6, 2, 1 and 0 are blank in the datasheet's register map,
whose note says "Blank fields may contain factory settings". They are masked
off and do not affect the result. The part has no identity register: the probe takes
whatever answers at 0x36 as the AS5600, except a STATUS with ML and MH both
set: the gain at both ends of its range, which a device answering 0xFF
shows and an AS5600 does not. That exception follows from the two bits'
meanings; the datasheet does not state it.

STATUS and RAW ANGLE are one
sample for the failure count: a RAW ANGLE read that fails counts as a failure
even when the STATUS read before it answered, so 3 samples in a row whose RAW
ANGLE read fails take the part offline (3 failed transactions in a row, as for
the INA parts). The panel reads registers 12
to 31 every 40ms while the encoder is enabled on the page. Registers 26 to 31
are read only; a write is refused with READ_ONLY.

### A busy pin on the phase tap

The TONE page distinguishes two reasons for refusing the first frame
(registers 0 to 3). BAD_VALUE means the frame remains invalid regardless of other configuration: a value
out of range, a tone range the detector refuses, a GPIO past the bank,
reserved by the board or an ADC pin, or, with ENABLE set, an IOmcu
whose core 1 did not start at boot, which runs no capture before a restart.
BUSY (since 4.17) is a pin that an
output, SENSE, SUPPLY or a programming port holds, or a capture the
IOmcu cannot start. The same frame is taken once that pin or
that state machine is free.

The panel (`shared/bench/tone_link.c`) reports a refused first frame once on
the band. It offers a frame refused with BUSY again every 5s
(`TONE_LINK_RETRY_MS`), one write each time, and writes one refused with
BAD_VALUE again only after the set-up on SETUP SENSORS changes or the
link comes up again.

| Panel | IOmcu | A refused first frame |
| --- | --- | --- |
| 4.17 | 4.17 | BUSY: offered again every 5s. BAD_VALUE: written again after the next change of the set-up or link-up |
| 4.17 | 4.16 or older | the IOmcu says BAD_VALUE for both. The panel offers the frame again every 5s when its tone range and gap are ones the page takes (the highest tone above the lowest, the gap at least one period of the lowest tone), and not otherwise. A frame refused for a GPIO past the bank, reserved or an ADC pin then goes out every 5s and is refused each time |
| 4.16 or older | 4.17 | the panel takes BUSY as a refusal and offers the first frame again every 5s, as it does for BAD_VALUE |

`test_tone_page` holds each reason against its code and `test_link_pages`
the code through the dispatcher. `test_tone_link` holds a busy pin taken
once it is free from a 4.17 and a 4.16 page, a 4.16 page's BAD_VALUE
offered 3 times in 15s and no more, and a BAD_VALUE not written again in
15s from a 4.17 page for a board pin and from both pages for tones that
fail.

### A binding taken whole

BIND_CFG (0x2E), BIND_OUT (0x2F) and BIND (0x30) are new in 4.10, and 4.10
moves nothing else. A binding is two pages of 32 registers, CHAN_CFG and
OUTPUTS, 16 frames. A write to either page is in force frame by frame, so a
sequence that stops part way leaves the first entries of one binding and the
rest of another. The three pages make the change one step:

| Page | Registers | Rules |
| --- | --- | --- |
| BIND_CFG | 32, as CHAN_CFG | a CHAN_CFG page that is not in force. A frame is checked by CHAN_CFG's value rules (role 0 or 1, slew 0 to 3000, endpoints 400 to 2500µs) and refused with BAD_VALUE, storing nothing, on a breach. No output changes |
| BIND_OUT | 32, as OUTPUTS | an OUTPUTS page that is not in force. A frame is checked by OUTPUTS' value rules (a driver 0 to 5, a pin number up to 63) and refused with BAD_VALUE on a breach. No output changes |
| BIND | 2: `COMMIT`, `WHY`; 3 from 4.41 with `COMMIT_ALL` | a write of `COMMIT` carries the CRC (cyclic redundancy check) of the 64 prepared registers. `COMMIT` reads the CRC of what is prepared. `WHY` (since 4.38) reads the cause of the last refused binding write, numbered in the [page map](#page-map). `COMMIT_ALL` (since 4.41) takes the _HI pages as well: [Slots and channels 9 to 16](#slots-and-channels-9-to-16) |

The CRC is CRC-16/CCITT-FALSE: polynomial 0x1021, seed 0xFFFF, no
reflection, no final XOR, over the 32 BIND_CFG registers and then the 32
BIND_OUT registers, each as its low byte and then its high byte, 128 bytes.

A write of `COMMIT`:

1. is refused with BAD_VALUE when its value is not the CRC of what the
   IOmcu holds prepared. Nothing changes. A frame that did not arrive,
   or an IOmcu that restarted since the pages were prepared, ends here;
2. judges the prepared CHAN_CFG page by every rule of a CHAN_CFG write and
   puts it in force, or refuses with BAD_VALUE and changes nothing;
3. judges the prepared OUTPUTS page by every rule of an OUTPUTS write —
   ARMED, the supply's, the sensor bus's and the phase tap's pins, the SERVO
   rate, what the silicon binds — and puts it in force, or refuses with
   BAD_VALUE and puts the CHAN_CFG page of before the commit back, and with
   it every channel's role, command and output as they were;
4. is acknowledged, and the binding is saved once.

However the sequence ends, both active pages contain either the old binding
or the new binding. A commit whose acknowledgement is lost has
been taken: the host reads the pages to learn it.

What is prepared starts as the pages in force at boot. It is not kept in
flash and not cleared by link silence; the CRC is what ties a commit to the
frames one host sent. CHAN_CFG and OUTPUTS stay writable one entry a frame,
in force as each is acknowledged: the SERVO screen writes a channel's range
that way, and the panel the throttle's endpoints.

| Panel | IOmcu | A binding edited on OUTPUTS |
| --- | --- | --- |
| 4.10 | 4.10 | prepared and committed: SERVO `FRAME_HZ` = 0, 8 frames to BIND_CFG, 8 to BIND_OUT, `COMMIT`, then OUTPUTS and CHAN_CFG read back. 20 exchanges |
| 4.10 | 4.9 or older | the panel reads the minor at link-up and sends nothing to the three pages. SERVO `FRAME_HZ` = 0 (4.1 and later), 8 frames to CHAN_CFG, 8 to OUTPUTS, each its own acknowledged exchange and in force as acknowledged, then both pages read back. 19 exchanges. A frame lost part way leaves the entries before it in force; the panel then shows the pages as they read and writes nothing over them but a binding with no pin |
| 4.9 or older | 4.10 | the panel never writes the three pages. It writes CHAN_CFG and OUTPUTS as 8 frames back to back in one exchange each, as between two older builds |
| another host | 4.10 | a `COMMIT` that does not name the CRC of the prepared pages is refused with BAD_VALUE; BIND_CFG and BIND_OUT are refused frame by frame as above |

Every write this panel sends that is wider than one frame goes out one frame
of up to 4 registers per exchange, each acknowledged before the next is sent
(`link_write_acked()` in `shared/link/link_port.c`). The XL2515 holds 2
received frames and the IOmcu reads it from its main loop. With one
request frame in flight at a time, a late pass delays the next frame
instead of losing it to a full buffer. The same write as 8 frames back to back
loses 6 of them to one 20ms pass (`test_bind_link`).

The cost of one edit, by a panel of 4.9 or older and by this build's panel with a 4.10 IOmcu:

| | Panel of 4.9 or older | This build, 4.10 IOmcu |
| --- | ---: | ---: |
| Exchanges | 5 | 20 |
| Request frames | 19 | 20 |
| Reply frames | 33 | 34 |
| Request frames on the bus at once, at most | 8 | 1 |
| CHAN_CFG and OUTPUTS applied to the outputs | 16 times, once a frame | once each, at the commit |
| Save requests to the flash store | 16 | 1 |

54 frames at about 130µs are 7ms of bus time in both. An exchange adds the
IOmcu's loop pass and the panel task's wake: [Bringing up the
link](Bringup.md) prints 334 to 1400µs for the round trip of one, which
puts the 20 between 7 and 28ms; the sequence itself is not timed on
hardware. The panel's control task runs every 5ms and sends the sequence
from one pass, so that pass is 2 to 6 periods long; the safety loop — the
heartbeat's 20ms edges, STOP — runs inside it, between two frames of a
page once 5ms have passed since it last ran, and in every 5ms an answer is
waited for. The
50ms poll with its ARM and THROTTLE write is late by the same time; an edit
is refused while the bench is ARMED, so a bench that is ARMED never waits on it. The
IOmcu's 200ms silence limit counts from the last request it heard,
and every exchange of the sequence is one: the sequence cannot starve it
however long it takes as a whole, and a single frame the IOmcu does
not take for 200ms latches `FAULT 01` as any request does. On a 4.37
IOmcu a frame whose answer is lost is sent once more after 50ms and the
sequence goes on ([A lost answer](#a-lost-answer)). A frame lost twice, or
lost on an older IOmcu, ends the sequence after the 1000ms of its own
exchange, with the link taken down and the binding in force unchanged.

`shared/outputs/out_stage.c` is the IOmcu's half and
`shared/outputs/bind_link.c` the panel's, under `test_bind_link`: the
sequence through a model of the 2-frame buffer with a 20ms deaf window
opened at every 125µs, a frame lost at each of the 18 positions, the
timeouts across the 2^32ms wrap.

### Slots and channels 9 to 16

From 4.41 the IOmcu's bank has 16 slots and 16 channels. Each output page
has a second page with the same layout for the second eight:

| Page | First eight | Second eight (4.41) |
| --- | --- | --- |
| Commands | CHANNELS (0x13), channels 1 to 8 | CHANNELS_HI (0x3C), channels 9 to 16 |
| Channel set-up | CHAN_CFG (0x23), 4 registers a channel | CHAN_CFG_HI (0x3D) |
| Slots | OUTPUTS (0x22), 4 registers a slot | OUTPUTS_HI (0x3E), slots 9 to 16 |
| Prepared set-up | BIND_CFG (0x2E) | BIND_CFG_HI (0x3F) |
| Prepared slots | BIND_OUT (0x2F) | BIND_OUT_HI (0x40) |

Register r of a _HI page is register r of its first page for channel
r + 9 (CHANNELS_HI), channel r / 4 + 9 (CHAN_CFG_HI) or slot r / 4 + 9
(OUTPUTS_HI). The bench throttle's channel and the programming ports'
channels lie past channel 16 in the IOmcu's bank and are on no page.

Rules:

- A window that runs past a page's end is refused with BAD_RANGE: a write
  of channels 8 and 9 is two frames, one to each page.
- A slot on either page renders any run of channels 1 to 16. A `RANGE`
  whose first channel and count reach past channel 16 is refused with
  BAD_VALUE, on OUTPUTS, OUTPUTS_HI, BIND_OUT and BIND_OUT_HI alike.
- A write to either page is judged with the other page in force: a pin or
  a channel that a slot of the other page already has is refused, and so
  is every rule of [A binding taken whole](#a-binding-taken-whole), ARMED
  included.
- BIND register 2, `COMMIT_ALL`, takes the CRC-16/CCITT-FALSE of the four
  prepared pages, 128 registers in the order BIND_CFG, BIND_OUT,
  BIND_CFG_HI, BIND_OUT_HI, low byte first. It judges and puts all four in
  force, or none, by the rules of `COMMIT`. `COMMIT` takes BIND_CFG and
  BIND_OUT alone and keeps CHAN_CFG_HI and OUTPUTS_HI as they are in
  force; what BIND_CFG_HI and BIND_OUT_HI hold is not taken.
- SENSE_MAP's `WATCH` names output channels 9 to 16 as 0x40 to 0x47. 0x09
  to 0x0F stay unassigned, because 0x10 is programming port 1.

| Panel | IOmcu | A binding written |
| --- | --- | --- |
| 4.41 | 4.41 | SERVO `FRAME_HZ` = 0, 8 frames each to BIND_CFG, BIND_OUT, BIND_CFG_HI and BIND_OUT_HI, `COMMIT_ALL`: 34 exchanges. Read back as OUTPUTS, CHAN_CFG, OUTPUTS_HI and CHAN_CFG_HI |
| 4.41 | 4.40 or older | as between two 4.40 builds: 18 exchanges to a 4.10 or later IOmcu. A binding with a slot from 9 to 16 bound, or with a slot whose channel run reaches past channel 8, is refused by the panel before anything is sent: that IOmcu's bank channel 8 is its bench throttle and 9 to 12 its programming ports. The read asks for the first two pages only |
| 4.40 or older | 4.41 | the panel writes BIND_CFG and BIND_OUT and `COMMIT`: slots 9 to 16 and channels 9 to 16 stay as they are in force |

The panel's binding model holds slots 1 to 8 for the boards it has today.
It sends slots 9 to 16 unbound and channels 9 to 16 as CHAN_CFG_HI starts,
surfaces at 1000 to 2000µs. A reading from a 4.41 IOmcu with a slot from
9 to 16 bound is a page no binding describes (`PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM`): the panel shows it and writes nothing over it but a binding with
no pin, which `COMMIT_ALL` clears in all 16 slots.

The output store keeps both halves in record version 9, 436 bytes in its
512-byte slot (`shared/outputs/include/out_store_rec.h`). A record of
version 8 or older reads with no slot past slot 8 and channels 9 to 16
as CHAN_CFG_HI starts; the first save writes version 9. A slot of such a
record whose run reaches past channel 8 starts unbound: under 4.40 its
channels were the IOmcu's bench throttle (channel 9 counted from 1), its
programming ports or no page's channel. A binding made on the panel
holds no such slot: a motor sits on one of channels 1 to 8 with the
THROTTLE role and keeps its slot, its role and the throttle command. A
slot of any record whose run reaches past channel 16 starts unbound as
well, and the bank configures no such slot however a page holds it:
channels 17 to 21 of the bank are the bench throttle's and the
programming ports'. An image older than 4.41 reads no version 9 record:
it starts from a one-page record of version 7 or older if the flash
still holds one, and with an empty store otherwise.

`test_out16` holds the page rules at channels 8 and 9 and at 16 and 17,
the binding over both halves, a 4.40 panel against a 4.41 IOmcu and the
reverse; `test_outstore` reads a version 8 record back and saves it as
version 9.

### A save that fails

The IOmcu reads back every sector it erases for a save and every record it
programs, and compares the bytes (`shared/outputs/include/out_store_verify.h`).
A save has 3 attempts, each on a pass of its own while nothing drives; a
sector that is not all 0xFF after its erase and a record that differs from
what was written each use one, and a wrong record is skipped for the next
slot. After the third:

- the IOmcu sets fault bit 6 (`STORE_OFF`), and the panel's alert band says
  `The IOmcu cannot save its settings, a restart loses them. Restart it, then tap SAVE.`
- the binding in use stays in force from RAM, and the record saved before
  stays the live one in flash: a restart brings that one back;
- PD mini wiring that is not in flash stays unattached and its ON is
  refused with NOT_ARMED, because a restarted IOmcu would not find the
  module to switch it off. This holds after a failed save and with the
  store off for this boot. Wiring that is in flash stays usable.

The next save starts with 3 new attempts, 500ms or more apart. The bit is
clear while it runs and sets again when it fails, 1400ms at the earliest, so
the alert shows for every failed save. A return to the set-up the flash holds
clears the bit without a write.

SAVE on SETUP is offered while the bit is set. A press, and every write of
the panel's settings, writes SUPPLY's wiring to the IOmcu once more as the
page holds it, once its output is off. While a failed save stands, a write to
SUPPLY's wiring, SENSE, SENSE_MAP, SENSE_LIMIT or PROG asks for a save even
with the same content. One save holds the whole set-up of the IOmcu. With the
store off for this boot, only a restart of the IOmcu helps.

A sector that holds nothing still wanted is erased ahead of the save that
needs it. One that does not read as erased afterwards is not erased again
until a save has been good.

`test_out_store_run` runs the sequence of load, save and erase, and
`test_out_store_verify` the read-back, both on a modelled flash. How
often a save fails on the module's flash is not measured.

### Reads of at most 16 registers

A reply arrives as back-to-back frames, and the panel's TWAI controller keeps
them in its receive FIFO only until its interrupt moves them to the driver's
queue of 16. The interrupt runs on core 0 at level 1 and not from IRAM. A
critical section, a flash write with the cache disabled or a higher-priority task's interrupt
on that core can delay it. So a read asks for at most 16 registers, 4 frames
(`LINK_READ_REGS_MAX`, `link_read_split()` in `shared/link/link_port.c`). The
FIFO is taken as 64 bytes, the size the ESP32 family's controller has: 4
frames of 13 bytes leave 12 bytes, and a 5th frame would not fit. ESP-IDF v6.1
does not state the ESP32-P4's FIFO size; its register file has a 7-bit message
counter and no size.

A wider read is two exchanges. The first is a READ of 16 registers. The IOmcu
reads that window and up to 16 registers after it in one page call, answers the
16 and keeps the rest. The second is a READ_HELD (op 6) of the rest, answered
from that copy. Both parts therefore represent the page at the first
exchange, even if it changes at every sample. The read returns a consistent
snapshot. The copy serves one READ_HELD for the same page and offset.
The next READ of 16 registers on any page replaces it. A READ_HELD with nothing
kept for it gets a NACK of BUSY, and one for more registers than are kept a
NACK of BAD_RANGE. The panel answers a refused READ_HELD with one wide read,
which is one state as well. An IOmcu older than 4.35 gets the one wide read
every time, and its reply of up to 9 frames can overrun the FIFO.

| Read | Registers | Exchanges | Frames, requests and replies | As one read: exchanges, frames |
| --- | ---: | ---: | ---: | ---: |
| PROG, every 500ms | 28 | 2 | 9 | 1, 8 |
| ESC_WIRE status, every 500ms free and 100ms held | 21 | 2 | 8 | 1, 7 |
| SUPPLY, from 4.4 | 18 | 2 | 7 | 1, 6 |
| SERVO_WIN | 28 | 2 | 9 | 1, 8 |
| A read of 32: SENSE_WIN_A, SENSE_WIN_B, KST, HITEC, SENSE_MAP, ESC_DATA, CATALOGUE, PADS, CHAN_CFG, OUTPUTS, ART_DATA | 32 | 2 | 10 | 1, 9 |

### The window ring

SERVO_WIN (0x31) is new in 4.11. 4.11 also gives SENSE's register 31 a
meaning, `RESETS`, and makes SERVO_SENSE's `CAP_HOLD_MA` a signed register.
No page and no register moves.

SERVO_SENSE shows the last 50ms window of each channel and no other. A host
whose reads lie more than 50ms apart misses a window there. SERVO_WIN holds
the last 4 complete windows of INA3221 CH1, the servo under test, 200ms. A
host that takes each window number once misses none while two of its reads
lie at most 200ms apart. A read ends nothing, so a reply lost on the link
loses nothing. The page is read only: every write is refused with READ_ONLY.

| Register | Name | Reads |
| ---: | --- | --- |
| 0 | `WINDOW` | the number of the newest complete window, modulo 65536: the number SERVO_SENSE's register 12 shows |
| 1 | `FLAGS` | bit 0 a window has closed under the set-up in force, so `WINDOW` is a number; bit 7 SERVO_SENSE's register 13 bit 7, a sample of the capture's move read an end of the range |
| 2 | `CAP_STATE` | SERVO_SENSE's register 18 as it reads at this moment |
| 3 | `CAP_SEQ` | SERVO_SENSE's register 19 |
| 4 + 6 k | `MEAN_MA` | entry k, 0 to 3, is window number `WINDOW` - k modulo 65536: the mean current in mA, signed |
| 5 + 6 k | `MAX_MA` | the highest current sample in mA, signed |
| 6 + 6 k | `MIN_MA` | the lowest current sample in mA, signed |
| 7 + 6 k | `MEAN_MV` | the mean bus voltage in mV, at the load side of the shunt |
| 8 + 6 k | `MIN_MV` | the lowest bus voltage sample in mV |
| 9 + 6 k | `E_FLAGS` | bit 15 a window closed with this number; bit 8 it holds current samples; bit 9 it holds voltage samples; bit 10 a current sample read the top of the range, 163.8mV across the shunt; bit 11 one read the bottom; bits 0 to 7 the number of current samples that read an end, held at 255 |

The page is 28 registers. Registers 0 to 15 are the header and the two
newest windows: one request and four data frames, as a BENCH read. Currents
are rounded to the mA and held to -32767 to 32767, voltages to 0 to 65535mV.
The IOmcu reads CH1's current every 1ms and its bus voltage every
24ms: a window holds up to 50 current samples and 2 or 3 voltage samples.

An entry with bit 15 clear reads 0 in all six registers. No window closed
with that number: the IOmcu's 1ms tick ran late by 50ms or more and no sample
fell in that window, or the number lies before the first window of the
set-up. An entry with bit 15 set and bits 8 and 9 clear closed with no
sample: the INA3221 was not online.

A clipped current sample counts in an entry as the reading it is, the end of
the range: 4095 steps of 40µV across the shunt at the top and 4096 at the
bottom, 1.638A and -1.6384A on the 0.1Ω shunt. It enters the mean, the
highest and the lowest at that value, and bits 0 to 7 count it. The current
was at least that; by how much more is not known. SERVO_SENSE's registers 0
to 11 leave a clipped sample out of their figures, so the two pages differ
for a window with a clipped sample, and only for such a window. The
IOmcu applies no rule to the count.

`CAP_STATE`, `CAP_SEQ` and bit 7 of `FLAGS` are SERVO_SENSE's as that page
reads in the same pass: an arm reads armed (1) here from the write's
acknowledgement on, and a capture that has ended shows in the read that
fetches the windows.

Nothing is retained across an IOmcu restart: all registers read 0 until
the first window closes. Applying a SENSE configuration has the same effect.

**A part that resets itself.** Both current monitors answer every read after
a reset of their own, on their power-on set-up. The INA228 then computes its
current at ADCRANGE 0: a set-up at ADCRANGE 1, any whose shunt voltage at
the maximum current is at most 40.96mV, the default of the MATEK
I2C-INA-BM board among them, reads a quarter of the current. The INA3221 converts all three channels at 1.1ms,
one CH1 result every 6.6ms where the bench set-up gives one every 280µs
(CH1 alone) to 840µs (three channels). The INA228 resets when its supply
falls under about 1.26V (TI SLYS021A §7.4.2).

The IOmcu reads the INA228's ADC_CONFIG and the INA3221's
Configuration back, each once in 40ms. A value other than the one written
is read a second time in the same tick, so one corrupted read is no reset.
A read-back of FFFFh is not read again: a bus that no part drives reads all
ones, and the part is taken as lost on that one read. When both reads
differ from the configured value, or the single read is FFFFh:

- the part loses ONLINE in SENSE's `FLAGS` and is probed and set up again
  1000ms later;
- its byte of `RESETS` (SENSE register 31) counts one: the INA228 in the low
  byte, the INA3221 in the high byte, each modulo 256, since the set-up in
  force was taken. The count shows a reset found and repaired between two
  reads of `FLAGS`;
- the windows being filled from the part are emptied. For the INA3221 the
  SERVO_WIN entry of that window reads closed with no sample, and so do the
  entries of the next 1000ms;
- for the INA228, charge and energy read 0 and BENCH bit 6 stays clear until
  the next switch to ARMED, and BENCH's voltage, current and power read empty while the
  part is offline;
- a capture under way ends lost (state 8) and counts in `CAP_SEQ`.

The readings themselves are not checked for all ones. An all-ones current or
voltage register reads as code -1: -390µA on a 200µΩ INA228 shunt,
-400µA on a 0.1Ω INA3221 shunt, and -8mV of INA3221 bus voltage. Such
readings stand in the windows until the next read-back takes the part
offline, at most 40ms later.

A reset is found within 40ms. The samples read between the reset and its
detection lie in the window before the emptied one when a window boundary
falls between them: the INA228's at a quarter for a set-up at ADCRANGE 1,
the INA3221's correct in value but each up to 6.6ms old.

The read-backs have slots of their own in the schedule's rotation of 20
slots, one every second 1ms tick, 40ms: the INA228's ADC_CONFIG and the
INA3221's Configuration at 25Hz each, as the INA228's die temperature and
the INA3221's Mask/Enable. A read-back is one 2-byte read, 120µs. An even
tick stays at 690µs of bus time; the tick in which a set-up register is
read a second time is 742.5µs.

| Panel | IOmcu | SERVO_WIN (0x31), `RESETS` and `CAP_HOLD_MA` |
| --- | --- | --- |
| 4.11 | 4.11 | served. While SENSE enables the INA3221 with CH1, this build's panel reads SERVO_WIN every poll and SENSE's registers 12 to 31, `RESETS` among them. It arms no capture |
| 4.11 | 4.10 or older | the IOmcu answers a request to 0x31 with BAD_PAGE; the panel reads the minor at link-up and sends nothing there below 11. It takes the INA3221's windows from SERVO_SENSE, the last one per read, reads the PD mini as the servo rail's meter and says once `The servo current comes from the PD mini. Update the IOmcu to 0.16.0 for the INA3221.`. Register 31 reads 0, and a part that reset itself stays ONLINE on its power-on set-up. A `CAP_HOLD_MA` of 32768 to 65535 is refused with BAD_VALUE |
| 4.10 or older | 4.11 | the panel never reads 0x31 and reads register 31 as a reserved register it ignores. A holding level it writes, 0 to 32767mA, means the same. A part found reset reads offline for 1000ms and then online again |

**The panel's reads.** `shared/bench/sense_link.c` takes each CH1 window
number once and hands the windows over oldest first. It reads SERVO_WIN
while the IOmcu's minor is 11 or more and SENSE enables the INA3221
with CH1; with CH1 off, or on an older IOmcu, the windows are
SERVO_SENSE's last one per read (`shared/bench/sense_link_view.c`).

- Every poll it reads registers 0 to 15, the header and the two newest
  windows.
- When 100ms or more have passed since the last read that caught up with all windows, a
  third window can have closed, and the read is the whole page, registers 0
  to 27, in place of registers 0 to 15. Every window then comes from one
  reply. Entries of two replies are not joined: a window that closes
  between them shifts every entry by one number.
- A read of registers 0 to 15 with more than two windows outstanding hands nothing
  over and is followed by a read of the whole page in the same poll.
- A window number more than 4 behind the newest has left the ring. It is
  counted as lost and not handed over. With reads at most 200ms apart none
  is lost; with reads 250ms apart one in five is.
- An entry with bit 15 clear is handed over as no window and is not
  counted. A skipped number that has left the ring before a read counts as
  a lost one: the page does not say which it was.
- A reply lost on the link changes nothing: the next read still needs the same
  windows and any that have closed since.
- The first read after a link-up hands nothing over. The hand-over starts
  with the window after the newest that read shows, so a window taken
  before the link went is not taken again.
- After a set-up the panel wrote, after a read with `FLAGS` bit 0 clear,
  and when the newest number lies behind the last one taken, the ring has
  started again: every closed entry of the next read is handed over.
- At most 4 windows wait for the control task. It takes them in every pass,
  so none waits longer than a pass.

CH2 and CH3 have no ring. Their figures are SERVO_SENSE's last window, and
the bench log writes them on the row whose window number that read showed.
When a window closes between the SERVO_SENSE read and the SERVO_WIN read of
one poll, the row of the window that closed in between has no CH2 and CH3
figures.

**The servo rail's meter.** `shared/bench/servo_source.c` decides once per
poll which meter measures the servo rail. The INA3221 channel that watches
the servo tester's target is the meter while all of these hold:

| # | Condition |
| ---: | --- |
| 1 | SETUP SENSORS has a fitted part with a channel that watches the servo tester's target; that channel is the part's CH1 |
| 2 | the IOmcu's protocol minor is 11 or more |
| 3 | SENSE's registers 0 to 11 are the set-up asked: no write owed, no frame refused; with SENSE_MAP its INA3221 enable bit and registers 8 to 11 are the map's, and SENSE_MAP's registers 0 to 25 are the map asked: read since the link came up, not refused, no write owed |
| 4 | the last SENSE read is less than 200ms old, and its `FLAGS` have the INA3221's bits 4 and 5 set and bit 9 clear |
| 5 | SERVO_WIN's newest window holds current samples and its number moved less than 200ms ago |
| 6 | the INA3221's byte of `RESETS` has not moved since the poll before |
| 7 | conditions 1 to 6 have held for 1000ms without a break |

The meter is the PD mini from the first poll in which one of 1 to 6 fails,
and the INA3221 again 1000ms after they all hold. With no IOmcu
answering it is the panel's model. A clipped window or negative current
is a valid reading and does not itself disqualify the meter. The module counts the changes of the meter,
modulo 2^32. The answer and that count are in the control task's snapshot
with the count of windows lost, and the windows are on a queue to the
render task, 8 deep, the oldest dropped when it is full, each with the
answer and the count of the poll that took it; the supply's samples carry
them on their queue as well. The SERVO screen takes the snapshot's answer,
every window and every supply sample once per frame and shows the meter's
reading in its CURRENT row, line and plot ([Screens](Screens-bench.md#servo)). When it receives
two answers, it keeps the one with the later count. A window whose count is
behind the meter in force is dropped, and a supply sample with an older count
is not plotted: the snapshot and the queues are three
paths, and each can be the oldest. A count more than one ahead of the one
in force means changes the screen did not see, and it empties the plot
whatever the meter is. An automatic servo test reads the meter in force
when it starts, to its end: a run on the INA3221 ends when a window, a
supply sample or the snapshot brings another meter or another change count
([Servo](Servo.md#the-meter)). The panel keeps why the INA3221 last stopped
being the meter with the count of that poll (`servo_source_dropped()`) and
hands it over with each of the three, so the run's report names the
condition: a reset count that moved in that poll is the reason kept, since
the IOmcu takes a part it found reset offline in the same read. Each
window is stamped with its latest possible closing time: the panel's tick at
the read, less 50ms for each window after it in that read
(`sense_link_win_t.taken_ms`).

`test_sense_windows` runs the modelled INA3221, the IOmcu's schedule
and pages and `sense_link` on one clock: polls 50, 53, 55, 100, 150, 199 and
200ms apart with no window lost, 201 and 250ms apart with the lost count
equal to the numbers missing, a reply lost in one, two and three polls in a
row, the window number across 65535, the reads across the 2^32ms tick wrap,
a set-up written, an IOmcu restart, a late IOmcu tick, a link
lost and back, a part that resets itself, and a 4.10 IOmcu.
`test_servo_source` holds each condition failing alone, a read fresh at
199ms and not at 200 and 201ms, the INA3221 back at 1000ms and not at
999ms, a reset repaired between two reads, and each timer across the tick
wrap.

`shared/sense/sense_sched.c` keeps the ring and runs the read-backs, under
`test_sense_sched`: the ring after 1, 4, 5 and 6 windows, across window
65535, with a tick late by 49, 50 and 51ms and by 5 windows, with 0, 1, 44,
45 and 50 clipped samples; a reset found at each of the 40 ticks of a
rotation, the part back at 1000ms and not at 999ms, across the 2^32ms
wrap; the bus time of every tick. `shared/outputs/sense_page.c` holds the
page, under `test_sense_page` and `test_link_pages`.

### The programming ports

PROG (0x33) was added in 4.13 without moving any page or register. A programming
port is a separate output with its own pin. It occupies neither an OUTPUTS slot
nor a CHANNELS channel. Its pin has exactly one of these functions:

- SERVO PWM (pulse-width modulation): a servo pulse from the PWM generator
  that drives the standard servo ports. The port's function `FUNC` 0.
- NONE (since 4.26): no driver. The port reserves the pin as an input
  with its pull-down enabled and sends no signal. `FUNC` 1.
- DSHOT150, DSHOT300, DSHOT600 (since 4.28): plain DShot at 150, 300 or
  600kbit/s from a PIO (programmable I/O) state machine of its own, a
  frame every 1ms. The port is a throttle: MOTOR & ESC drives it. `FUNC`
  2, 3 and 4. No telemetry wire: bidirectional DShot is not offered on a
  port. A KST or HITEC session refuses a DShot port with NO_PIN: an ESC is
  on that lead.
- PROGRAMMING: the wire protocol for KST and Chaservo servos, which the
  servo programming page (`KST`, 0x32) runs, see
  [The programming port for KST and Chaservo servos](LinkKST.md); or, since
  4.23, the Hitec wire, which the Hitec page (`HITEC`, 0x34) runs, see
  [The programming port for Hitec servos](LinkHitec.md). ESC_WIRE (0x3A),
  YGE_PROG (0x44) and RX_CTL (0x48) take a port as well. One page holds a
  port at a time.

The page supports 4 ports. Register 0 reports how many the build provides: 4 from
4.26, 1 before. `shared/outputs/prog_port.c` implements the rules.

| Register | Name | Access | Holds |
| ---: | --- | --- | --- |
| 0 | `COUNT` | read | the ports of this build, 0 to 4 |
| 1 | `FLAGS` | read | bit n: the PWM generator has port n's pin (SERVO PWM). Bit 4 + n (since 4.26): port n's pin is parked (NONE). Bit 8 + n: port n names a pin it does not hold: the stored pin was taken at start, the silicon refused it, or no PIO state machine was free for its DShot. Bit 12 + n (since 4.28): port n's DShot holds its pin |
| 2 | `PWM` | read, write | bit n: port n renders its pulse while the bank is ARMED for the surfaces. Not kept |
| 3 | `TARGET` | read, write | what SERVO's frame rate, sweep and hold drive: 0 the standard servo ports, n + 1 port n. A change sets SERVO's frame rate to 0 (since 4.19). Not kept |
| 4 + 5 n | `PIN` | read, write | port n's IOmcu GPIO (general-purpose input/output), or 0xFFFF for none. Kept |
| 5 + 5 n | `CMD` | read, write | the command, 0 to 1000; a higher value is taken as 1000. Refused with BAD_VALUE on a DShot port, whose command is the bench throttle (since 4.28). Not kept |
| 6 + 5 n | `SLEW` | read, write | as CHAN_CFG's slew: 0 to 3000, a higher value refused with BAD_VALUE, nothing stored (since 4.16). Not applied on a DShot port. Kept; a kept slew above 3000 starts as 3000 |
| 7 + 5 n | `MIN_US` | read, write | the pulse at command 0, 400 to 2500µs, default 1000; while the port's `PWM` bit is set, at most the frame of the port's rate minus 1µs (since 4.16). Kept |
| 8 + 5 n | `MAX_US` | read, write | the pulse at command 1000, 400 to 2500µs, default 2000; while the port's `PWM` bit is set, at most the frame of the port's rate minus 1µs (since 4.16). Kept |
| 24 + n | `FUNC` | read, write | since 4.26: port n's function, 0 SERVO PWM, 1 NONE; since 4.28 also 2 DSHOT150, 3 DSHOT300, 4 DSHOT600. Any other value is refused with BAD_VALUE, and so are 2 to 4 by a 4.26 or 4.27 IOmcu. Default 0 for port 0, 1 for the others. Kept |

A port's pulse is a channel of the output bank: port n is bank channel
17 + n, above the 16 output channels, 0 to 15, and the bench throttle's channel 16.
The switch to ARMED, the clamp to 0 to 1000, the slew, the endpoints and the 500ms
command timeout are the bank's and act on a port as on a standard servo
port. A SERVO PWM port is a surface: it renders a pulse while the bank is ARMED for
the surfaces (ARM 1, 0x0004 or 0x0006), its `PWM` bit is set,
the generator has its pin and the servo programming page holds the port in
PWM.

A DShot port is a throttle (since 4.28): its bank channel has the
throttle's role and rest, 0. The bench throttle on CONTROL reaches it as it
reaches every slot bound as a motor, and the port sends a frame every 1ms
while the bank is ARMED for the throttle (ARM 1, 0x0002 or 0x0006): the
throttle as DShot 48 to 2047, or 0 at rest. While the bank is not ARMED
for the throttle (SAFE, ARMED for the surfaces alone, STOP, heartbeat
loss, link silence) the port sends no frame and the ESC times out, as on
a motor slot. `PWM`, `TARGET` and `CMD` never name a DShot port; its
`SLEW`, `MIN_US` and `MAX_US` stay on the page for SERVO PWM and are not
applied. A change of `FUNC` from or to DShot puts the channel at the new
role's rest. The port that `TARGET` names runs at SERVO's frame rate (register 0 of
SERVO), or at 50Hz while that reads 0. Every other port runs at 50Hz, and
the PWM slots run at their own OUTPUTS rates while a port is the target
(since 4.19).

The servo tester controls or measures a port in three ways:

- `CMD` is the manual command. It is written at least every 500ms, as a
  channel of CHANNELS is.
- `TARGET` points SERVO's frame rate, sweep, hold and RESUME at one port. A
  change of `TARGET` ends a running or held sweep as a SWEEP of 0 does and
  sets SERVO's frame rate to 0 (since 4.19), so the new target starts at
  50Hz or, for the standard servo ports, at each slot's own rate. A change
  away from the standard servo ports while SERVO reads a rate other than 0
  is refused with BAD_VALUE when a PWM slot back at its own rate would carry
  an endpoint longer than that frame.
- A capture of SERVO_SENSE names a port with bit 11 of its arm register
  (since 4.13): bits 8 to 10 are then the port, not an output channel.
  Refused with BAD_VALUE for a port that renders no pulse. A port whose
  pulse stops ends a capture that has not finished.

Pins. A port and a slot never share a pin. A write of `PIN` is refused with
BAD_VALUE for a reserved pin, a pin past GPIO 63, or a pin held by a slot,
SUPPLY, SENSE, TONE or another port. For a SERVO PWM port it is also refused
for a pin past GPIO 47 (no PWM slice), one that shares a PWM slice or a
compare register with a PWM slot's pin, and one on the compare register of
another SERVO PWM port; a NONE or DShot port's pin is under none of the PWM
rules. A DShot port needs a PIO block that reaches its pin and a free state
machine in it; without one the port holds no pin and bit 8 + n of `FLAGS`
is set. The output slots come first: an OUTPUTS or BIND write that binds a
DShot or PPM slot anew lets every DShot port go, binds the slots, and binds
the ports again on the state machines left. The IOmcu's DShot driver holds
20 pins, the 16 slots and the 4 ports. A `FUNC` or `PIN` write that binds a
DShot port is refused with BAD_VALUE, and changes nothing, while the
supply's PD mini UART waits for its save and the port would leave it no
PIO room, as a slot or TONE write is.
A pin absent from the chip is refused when the IOmcu cannot configure it as an
input, and the write is undone. An OUTPUTS or BIND write that conflicts with a
port's pin or PWM resources is also refused, as is a SUPPLY, SENSE or TONE write
that takes its pin.

Channels. A slot's channel range never reaches the ports' bank channels 17 to 20: a write
of OUTPUTS or BIND with such a slot is refused with BAD_VALUE, and a stored
slot with one starts unbound. Two ports may
share a slice. The RP2350 runs both channels of one PWM slice from one
divider and one wrap register, so both pins run at one rate. A port whose
pin shares its slice with another held port's pin takes a SERVO rate of 0
or 50Hz only, any other is refused with BAD_VALUE; and while the `TARGET`
port runs at a rate other than 50Hz, a `PIN` write that moves another port
onto its slice is refused with BAD_VALUE (both since 4.19). Neither `PIN`
nor `FUNC` changes while the bank is ARMED, while the port's `PWM` bit is
set, while it is the `TARGET` (before or after the frame) or while a wire
page (KST, HITEC) holds a port; a `PIN` is judged under the `FUNC` the frame
leaves. `PWM` and `TARGET` name only SERVO PWM ports whose pin the
generator has, and no port whose `PIN` or `FUNC` the same frame changes. A write that reaches a register of a port the
build does not have is refused with BAD_VALUE, a write of register 0 or 1
with READ_ONLY. A refused write changes nothing, SERVO's frame rate and sweep
included.

An IOmcu that has stored no port has port 0 on GPIO 13, pad 17 of the
bring-up module, and the other ports without a pin. GPIO 13's slice partner
GPIO 12 is reserved and the pin with its compare register, GPIO 29, is not on the
header. GPIO 13 is therefore no slot's pin until port 0's `PIN` is written to
another pin or to 0xFFFF. A stored pin that a slot, SUPPLY, SENSE or TONE
holds at start stays theirs: the port holds no pin and bit 8 + n of `FLAGS`
is set until another `PIN` is written.

The functions are kept in one word of the store record, the word before
the ports' registers that was spare until 4.26 (`prog_func`): bits 4n to
4n + 3 hold 1 + port n's `FUNC`, 0 none stored. A record without one reads
as port 0 SERVO PWM and the others NONE. The word has no version of its
own: version 7 and version 8 records carry it at the same place.

A DShot function is stored as 3 to 5.

| Image the board goes down to | What it does with the word | Back on 4.26 or later |
| --- | --- | --- |
| 4.26 or 4.27 | reads a DShot port's 3 to 5 as no value it takes: the port starts at its default function and keeps its pin, unless that default is SERVO PWM and the pin is no PWM pin | the port is at the function the older image wrote back, the default |
| 4.25 | reads it as spare and writes it back as 0 | the ports keep their pins and are at the default functions; a kept pin a SERVO PWM port cannot hold (past GPIO 47) is dropped |
| older than 4.25 | reads no version 8 record and starts with an empty store | every port is at its default pin and function |

The panel writes `PIN` and `FUNC` only at the operator's request, through OUTPUTS'
PROG PORT entry ([Screens](Screens-setup.md#the-prog-port-entry)). It does not restore
them from panel settings: port configuration belongs to the board, as output
bindings do. The request waits until the bench is at rest. A port selected as
`TARGET` is released first (its `PWM` bit off, `TARGET` 0). After reading the
page again, the panel restores the screen's requested target.

`PWM` and `TARGET` are not kept. An IOmcu that starts again reads 0 in
both: the standard servo outputs are the target and no port pulses. The
panel writes the target the SERVO screen wants back on a bench at rest,
then its pulse bit, within 500ms of link-up or of the read
that reveals the change. A position written to the port before the restart
is not sent again. Its pending release goes to the standard servo outputs
selected by the IOmcu after the restart. If no surface is bound there, the release
completes without a write. A bench that was ARMED stops with the link (STOP); the
port renders no pulse until the operator arms again, and the arm centers
the target in force first. `test_servo_link_restart` runs a restart while
SAFE and while ARMED, during an ask, one the panel does not see as a link
loss, two in a row, one during a running servo auto test whose release
goes unanswered, a link lost without a restart and a programming session
that took the target.

| Panel | IOmcu | PROG (0x33) |
| --- | --- | --- |
| 4.13 | 4.13 | served |
| 4.13 | 4.12 or older | the IOmcu answers a request to 0x33 with BAD_PAGE; the panel reads the minor at link-up and sends nothing there below 13 |
| 4.12 or older | 4.13 | the panel never reads or writes 0x33: no port renders a pulse, and port 0 holds GPIO 13 |
| 4.26 | 4.13 to 4.25 | the panel reads 24 registers and takes every port as SERVO PWM; it asks no `FUNC` and says `SERVO PWM ONLY: UPDATE THE IOMCU (0.22.0) FOR MORE` |
| 4.13 to 4.25 | 4.26 | the panel reads 24 registers and never writes `FUNC`; a port it sets as the target must be SERVO PWM, or the IOmcu refuses the `TARGET` |
| 4.28 | 4.26 or 4.27 | the panel offers SERVO PWM and NONE only and asks no DShot `FUNC` |
| 4.26 or 4.27 | 4.28 | the panel shows a DShot port as NONE and never sets it as the target; MOTOR & ESC's throttle reaches it all the same |

`test_prog_port_fn` runs the functions: the five values taken and 5, 15,
32768 and 65535 refused, a NONE or DShot port's pin under the pin rules and
none of the PWM rules, a DShot port's channel a throttle at rest with no
slew, its `CMD` refused, `PWM` and `TARGET` refused on it, FLAGS bit
12 + n, the kept nibbles 3 to 5, a function change under every lock, SERVO PWM refused on a
pin the generator cannot take, the parked flag, the kept word and a record
an older image wrote back. `test_prog_link_ask` runs the panel's asks.
`test_prog_port` runs the page: every pin refusal in both directions, the
endpoints at 399, 400, 2500 and 2501µs, the slew at 3000 and 3001 and a kept
slew of 3001 and 65535, a pin move under a bank in ARMED, a
set `PWM` bit and a `TARGET`, 0 and 5 ports asked of a 4-port model, a
stored pin taken at start, the SERVO rate reaching the target port alone, a
target change judged at 50Hz, a pin refused onto the slice of a target at
its own rate, and a target change that would leave a slot with a pulse
longer than its frame. `test_outputs_hw_ports` runs a DShot port: bound at
150, 300 and 600kbit/s, moved by a rate or function change, no state
machine left, a DShot slot bound anew taking the port's state machine,
a frame every 1ms only while ARMED for the throttle, the
throttle at 1000 as 2047, none on SAFE, ARM SURFACE and STOP, and the
period across the microsecond clock's wrap. No pulse or frame of a port
has been measured on hardware.

PIO budget. The RP2350 has 3 PIO blocks of 4 state machines and 32
instructions. The pico-sdk loads one copy of a program for each pin. By
the generated program lengths, a plain DShot pin takes 1 state machine
and 4 instructions, a bidirectional one 2 and 16, a Hitec line 1 and 30
and its precharge sampler 1 more and up to 12. Two bidirectional slots,
two DShot ports and a Hitec line with precharge take 8 of 12 state
machines and 82 of 96 instructions. A block reaches GPIO 0 to GPIO 31 or GPIO 16 to GPIO 47, so a pin above
GPIO 31 can be refused earlier. A bidirectional pin needs its 2 state
machines adjacent in one block, n and (n + 1) modulo 4. The driver takes
the first block, PIO2 down to PIO0, that reaches the pin and has such a
free pair and 16 free instructions, so 3 blocks hold 6 bidirectional pins
in any order of binding (`test_out_dshot`).

### The programming port for KST and Chaservo servos

The servo programming page (`KST`, 0x32) is described on [its own page](LinkKST.md):
supply control, leaving without a supply cycle, the registers, and how STOP,
a switch to SAFE, heartbeat loss and link loss affect a session.

### The programming port for Hitec servos

The Hitec page (`HITEC`, 0x34) is described on [its own page](LinkHitec.md):
entering and leaving programming mode, transactions, POWER, the effect of a
stop on the port, and the registers.

### The ESC settings pages

ESC_WIRE (0x3A) and ESC_DATA (0x3B) are described on [their own page](LinkEsc.md):
pin selection, entering and leaving programming mode, how events affect the
line and supply, and the registers.

### Programming for YGE ESCs

YGE_PROG (0x44) and YGE_DATA (0x45) are described on [their own page](LinkYge.md):
the programming port, the power, the boot wait and the takeover, how events
affect the line and supply, and the registers.

### Receiver bus on a programming port

RX_CTL (0x48), RX_DATA (0x49), RX_PASS (0x4B), RX_FRAME (0x4E) and RX_FRAW (0x4F) are described on [their own
page](LinkRx.md): the programming port, the bus, what a held port blocks and
what it leaves to the bench, the stops, the blocks of received bytes and their
acknowledgement, the map of a bus receiver's channels onto the PWM outputs, and
the registers.

### Telemetry sensor on a programming port

BUSTEL_CTL (0x4C) and BUSTEL_DATA (0x4D) are described on [their own
page](LinkTelemetry.md): the commands, the stops, the values with their ages and
the registers.

### S.BUS output

From protocol 4.52 an OUTPUTS slot with the driver 5 sends S.BUS frames on its
pin, and SBUS_CTL (0x4A) holds the two digital channels of the frame and
counts the frames. The IOmcu of boards 1 and 2 serves both and reports
`LINK_CAP_SBUS_OUT` (bit 11). Boards 3 and 4 refuse the page with BAD_PAGE
and a slot with the driver with BAD_VALUE, and do not report the bit. An
IOmcu before 4.52 refuses the driver number with BAD_VALUE and the page with
BAD_PAGE. The pin driver is [`protocols/sbus`](../protocols/sbus/README.md);
the rules of the slot are in `shared/outputs/outputs.c` and `out_render.c`.

The line is 100000 baud, 8 data bits, even parity, 2 stop bits, inverted: the
pad is low when idle. A character is 12 bit times, 120us, and a frame of 25
characters 3000us. A frame is 16 channels of 11 bits and a flag byte; the
frame-lost and failsafe bits are never set.

| Part of the slot | Rule |
|---|---|
| Pin | 1, a pin of any other slot is refused |
| Channels | 1 to 16 from a first channel; the run stays within channels 1 to 16 as for every slot. Slot channel k is S.BUS channel k + 1 |
| Channels the slot does not have | sent at 1500us: raw 1024 in the FUTABA scale, 992 in FRSKY, 1023 in RADIOLINK |
| Value | the pulse of the channel through its CHAN_CFG endpoints and slew, counted in the scale `FLAGS` bits 2 to 3 name (FUTABA until written): in FUTABA (1024 is 1500us, 0.625us a count) 1000us is raw 224, 2000us raw 1824, 860us to 2139us in between a pulse gives one count, and the bank's widest endpoints 400us and 2500us clamp to 0 and 2047. FRSKY (992 is 1500us, 0.625us a count) gives 192 and 1792; RADIOLINK (171 is 988us, 1024/1703us a count) gives 191 and 1854 |
| Role | surface. A channel of the slot with the throttle role is refused with BAD_VALUE (BIND WHY 11) |
| Rate register | 71, a frame every 14000us, or 143, every 7000us. Any other value is refused with BAD_VALUE (BIND WHY 11) |
| Slots | one S.BUS slot; a second is refused with BAD_VALUE (BIND WHY 11) |
| PIO and DMA | 1 state machine of 1 instruction and 1 DMA channel ([PIO budget](#the-programming-ports)) |

Frames start on a grid of due times one period apart. A frame is sent on the
first pass of the IOmcu's loop at or after its due time. A pass late by up to
half a period moves no later frame. A stall of a period or more sends one frame
and puts the next due time half a period after it (7000us, or 3500us at 143),
never a burst. Both are longer than the 3000us a frame is on the pin, so a
frame never starts on another; a due time that finds the pin still sending
skips its frame and counts in `NOT_SENT`.

| Event | Frames | After |
|---|---|---|
| SAFE | none | |
| ARM for the surface role | the first frame in the pass that arms, then one at each due time | |
| ARM for the throttle role alone | none | |
| STOP, ABORT, an error, a lost heartbeat, a link silent 200ms | none after the frame in flight, which ends in 3000us at most | the pad stays low |
| a channel with no command for 500ms | frames go on with the channel at its rest, 1024 | |
| the slot cleared or rebound | the frame in flight is cut | `FRAMES` and `NOT_SENT` restart at 0 |

No failsafe frame is sent: the same events switch the PD mini output off, so a
servo on the bench rail loses power at the same time, and a servo on its own
supply holds or moves as its own stop mode says. A stop never cuts a frame.
Clearing or rebinding the slot gives the pin back and cuts a frame that
started less than 3000us before.

| Register | Name | Meaning |
|---|---|---|
| 0 | `FLAGS` | bit 0 CH17, bit 1 CH18, in bits 0 and 1 of the frame's flag byte; bits 2 to 3 (since 4.56) the scale of the frame's counts, 0 FUTABA, 1 FRSKY, 2 RADIOLINK, applied from the next frame; read as written; written; 0 at every start, not kept. A value with a bit above bit 3, or a scale of 3, is refused with BAD_VALUE. A write that changes the scale while the bank is ARMED is refused with BUSY and stores nothing; the channels, and the scale written as it stands, are taken |
| 1 | `FRAMES` | frames started since the S.BUS slot was bound, modulo 65536; reads 0 while none is bound |
| 2 | `NOT_SENT` | due times that found the pin still sending, modulo 65536 |
| 3 | `SERVO` | the S.BUS channel, 1 to 16, that the SERVO page's sweep and hold command; written; 0 at every start, not kept |

`SERVO` points the SERVO page's target at one channel of the S.BUS slot: the
bank channel first + `SERVO` - 1, where first is the slot's first channel. The
sweep, its hold and its resume then drive that channel alone; the other
channels of the slot keep what they have. With an S.BUS slot bound and
`SERVO` 0 or a channel the slot does not have, the page has no target: a write
that starts a sweep, a hold or a resume is refused with BAD_VALUE, a running
sweep or hold stops, and a write of SWEEP 0 is taken. `SERVO` is 0 at every
IOmcu start, so a sweep that reaches an IOmcu before the panel has written
`SERVO` moves no servo. With no S.BUS slot bound the target is the standard
servo ports (every surface). A programming port as the tester's target
(PROG's `TARGET`) takes precedence. A change of target stops a running sweep and returns the
SERVO page's `FRAME_HZ` to 0. A position goes through `CHANNELS` and reaches
the channels it names.

A write of register 0 with a bit above bit 3 or the scale 3, or of register 3 above 16, is
refused with BAD_VALUE, a window that reaches register 1 or 2 with READ_ONLY
and one past register 3 with BAD_RANGE; none changes the page. The flags reach
the frame that is built after the write.

`test_sbus_out` runs the slot's rules and the frames over a fake of the pin:
the channel limits, the periods, the wrap of the microsecond clock, a stall,
SAFE, ARM and a stop at every 100us of a frame; `test_sbus_pio` runs the
state machine's program and reads the pad back as a UART; `test_sbus_line`
runs the pin driver over a fake of the pico-sdk; `test_sbus_page` runs the
page; `test_sbus_servo` runs a sweep, a hold, a resume and a position with
servo 3 named over the SERVO page and the renderer, and reads the frames: only
channel 3 leaves 1024. Not measured: that a servo takes these frames, the periods a
servo accepts, which bits a servo reads CH17 and CH18 from (another source
places them at bits 7 and 6), the pad's rise and fall on the carrier, the
character timing on the pad, and `NOT_SENT` on the chip.

The panel offers the driver as the OUTPUTS entries S.BUS and S.BUS FAST
only while IDENTITY reports `LINK_CAP_SBUS_OUT` and the minor is 4.52 or
more. It writes `FLAGS` when the wanted value changes and every 1,000ms, so
an IOmcu that restarted holds the value again within that time; a refused
write is not sent again until the value changes. It reads `FRAMES` and
`NOT_SENT` in the same pass. `test_sbus_link` runs this against the page's
code over a modelled bus: the period across the wrap of the 32-bit
millisecond clock, a refusal, a lost answer, the counts across 65535 and an
IOmcu that restarted.

The scale of the output is the setting `sbus_out_scale` (the row S.BUS SCALE of
the SERVO list's S.BUS rows, kept with the list's other rows). The panel puts
it into `FLAGS` bits 2 to 3 for an IOmcu of 4.56 or later and sends such an
IOmcu the digital channels only otherwise, so no write is refused; with
another scale than FUTABA held, the S.BUS heading of that list then reads
`FUTABA SCALE ONLY: UPDATE THE IOMCU (4.56) FOR MORE`. A scale change moves every servo on
the line, without a command, by 20us from FUTABA to FRSKY and by up to 39us from FRSKY to RADIOLINK (at 2000us), so it
takes a SAFE bench. The IOmcu answers a write of `FLAGS` that changes bits 2
to 3 while the bank is ARMED with BUSY and stores nothing, and a write of the
channels, or of the scale as it stands, is taken. The row S.BUS SCALE is held
while the bench is ARMED (`Set on a SAFE bench only`, DE `Nur bei SAFE
einstellbar`), and while ARMED the panel puts the scale the IOmcu last
acknowledged into every write of `FLAGS` (a write whose answer is lost is read back at once, and while the panel has no value read, ARMED sends no `FLAGS` and reads them first, once a period), so a scale that changed some other
way, a restored settings file for one, goes out with the first pass at SAFE. An
IOmcu that answers BUSY to a write that carries a scale the panel did not
know it held is asked again after 1,000ms at SAFE, not before. At SAFE a change
acts from the next frame. No other output follows the scale.

### PWM copy of an S.BUS channel

An OUTPUTS slot with the driver PWM, one channel and a first channel inside
the range of the S.BUS slot is a copy of that S.BUS channel: its pin carries
the pulse the frame carries for the channel, the same value through the same
endpoints and slew, at the slot's PWM rate. It is the one case of two slots
sharing a channel; a PWM slot of 2 channels, a PPM or DShot slot on a channel
of the line, a second copy of one channel and two PWM slots on one channel
elsewhere stay refused. The copy stops with the bus: SAFE, a disarm,
an error and a lost heartbeat leave it no pulse, as they leave the line no
frame. A copy renders while its S.BUS slot is unbound (a bind the silicon
refused), because it is a PWM slot of its own.

`test_sbus_copy` reads the encoded frame and the pulse for each of the 8
channels, both orders of configuring the slots, the endpoints of the channel,
SAFE, an error and a timeout, and the refusals above.

The panel's OUTPUTS offers one entry, COPY S.BUS, while an S.BUS pin is bound;
the channel 1 to 8 is chosen per pin in a list of 9 rows ([Screens](Screens-setup.md#outputs)).
`outbind_to_slots()` writes a copy as a PWM slot at 50Hz of one channel, the
first channel of the S.BUS slot plus the pin's channel minus 1, and no channel
budget; `outbind_from_slots()` reads a PWM slot of one channel inside the S.BUS
slot's run back as a copy, and refuses a page with two copies of one channel.
`test_out_copy` holds the page for each of the 8 channels, the bank taking both
slots in either order, the round trip and the S.BUS pin's removal;
`test_outputs_screen_copy` and `test_picker_screen_copy` hold the list on the
grid and on the board.

### The INA3221 map and windows

SENSE_MAP (0x35), SENSE_LIMIT (0x36), SENSE_WIN_A (0x37) and SENSE_WIN_B
(0x38) have [their own page](LinkSensors.md): up to 4 INA3221 and their 12
channels, the FAST channel that SERVO_WIN and a SERVO_SENSE capture follow,
how SENSE mirrors a map in force, the current limits, every channel's
window, and the flash record over two pages.

### Identifier

A 29-bit extended identifier carries the whole address, so a read or a
READ_HELD is a frame with no payload.

| Bits | Field | Width | Values |
| --- | --- | ---: | --- |
| 28..26 | priority | 3 | 0 control (CONTROL, LIMITS, FAILSAFE, SUPPLY and PROG_SUPPLY pages, their acknowledgements included), 1 normal (SENSE, SERVO_SENSE and TONE among them), 2 bulk (UPDATE_CTL and UPDATE_DATA); lower wins arbitration |
| 25..22 | op | 4 | 1 READ, 2 WRITE, 3 DATA, 4 ACK (acknowledge), 5 NACK (negative acknowledge), 6 READ_HELD (from 4.35) |
| 21..14 | page | 8 | page map below |
| 13..11 | exchange number | 3 | 0 unnumbered, 1 to 7 from 4.37 ([A lost answer](#a-lost-answer)); bits 7 to 5 of the 8-bit offset field |
| 10..6 | offset | 5 | first register in this frame, 0 to 31 |
| 5..0 | count | 6 | registers in this frame, 0..32 |

Priority is derived from the page: CONTROL, LIMITS, FAILSAFE, SUPPLY and
PROG_SUPPLY with their acknowledgements are class 0, the firmware update's
pages UPDATE_CTL and UPDATE_DATA are class 2; everything else is class 1
(`link_can_priority()`).

### Frames

A frame carries up to four registers (8 bytes, little-endian). Each frame
carries its own offset and count, so a reply wider than four registers is
several independent frames in any order, and a dropped frame costs one register
range. The host poller tracks the window it asked for and completes when every
register has arrived; the transport does no reassembly. There is no CRC (cyclic
redundancy check) in the payload; CAN's 15-bit CRC, acknowledge slot and
retransmission apply.

A NACK carries its reason in register 0:

| Value | Reason |
| ---: | --- |
| 1 | BAD_PAGE |
| 2 | BAD_RANGE: offset + count past the end of the page |
| 3 | READ_ONLY |
| 4 | BAD_VALUE |
| 5 | NOT_ARMED |
| 6 | BUSY: the value is one the page takes, and something else holds what it names; the same write is taken once that is freed. First used by TONE in 4.17 ([A busy pin on the phase tap](#a-busy-pin-on-the-phase-tap)); the sections of the other pages name their own cases, such as SUPPLY, the programming pages and POWER. From 4.35 also a READ_HELD with nothing kept for its page and offset |

A write is all or nothing. Every register of a frame is checked before any of
them is stored, so a NACK leaves the page exactly as it was: none of the up to
four registers a frame carries is kept, and no side effect of one of them runs.
Clearing a latched failsafe is such a side effect.

A NACK is an answer, not a link fault. The panel counts them in its link
report (`nack`, [Bring-up](Bringup.md#link-report)): a set-up from SETUP
that a page refuses is one NACK per refused value, written once
until the value changes, and a pin a page refuses as held elsewhere is one
per 5s offer.

### The headers of the pages

The registers of each page, or group of pages that belong together, stand in a
header of their own, `shared/link/include/link_pages_*.h`, with the first minors
of the page. `link_page_ids.h` holds the page numbers, `link_version.h` the
protocol's version, and `link_msg.h` the reasons a NACK (negative acknowledge)
carries. A C file includes the header of every page it names, itself or through
its own header (`x.h` of `x.c`), and no other. So a new register rebuilds the
users of its page, and the minor it raises rebuilds the files that compare
versions. No header includes every page.
`tools/check_link_pages.py --check` holds the includes and at most 200 code
lines a header; `--write` corrects the include lines, those of a branch that
includes `link_pages.h` as well.

### Page map

| Page | Name | Access | Registers |
| ---: | --- | --- | --- |
| 0x00 | IDENTITY | read | protocol major, protocol minor, firmware major, minor, patch, board (1 the RP2350-CAN wired by hand, 2 the rbmod carrier, 3 the servo node's Core2350B, 4 the servo node(9x); [Boards with soldered pins](#boards-with-soldered-pins)), capabilities bitmap (bit 10, `LINK_CAP_LA_IMAGE`, alone: the logic analyser image, [The LA image](LogicAnalyser.md#the-la-image)) (continued below the table) |
| 0x01 | STATUS | read | 10 registers (since 4.21; 8 before it): state (0 idle, 1 armed, 2 failsafe), faults bitmap, uptime in ms (two registers), requests accepted (two registers), XL2515 receive error counter, XL2515 transmit error counter, CAN frames refused since power-up (two registers, low half first; [Refused frames](#refused-frames)) |
| 0x10 | CONTROL | read, write | ARM (0 switches to SAFE; 1 switches every output to ARMED; from 4.18 0x0002 switches the throttle channels to ARMED, 0x0004 the surfaces and the SERVO PWM programming ports, 0x0006 both; a DShot programming port is a throttle (since 4.28); any other value is refused with BAD_VALUE, [An arm for one role](#an-arm-for-one-role)), THROTTLE (0..10000, hundredths of a percent, and it commands every channel CHAN_CFG marks a throttle and every DShot programming port, since 4.28), MOTOR_POLES, CLEAR (write 0x5AFE to leave failsafe). Registers 0 to 2 are the frame that switches to ARMED |
| 0x11 | LIMITS | | declared, not served |
| 0x12 | FAILSAFE | | declared, not served |
| 0x13 | CHANNELS | read, write | one command per output channel, 0..1000 of the channel's travel; channels 1 to 8. A read gives the command last written, or what the bank holds after boot, after a failsafe and for a channel whose role changed: the role's rest, 0 for a throttle and 500 for a surface |
| 0x20 | BENCH | read | voltage (10mV), current (10mA), power (W), rpm (revolutions per minute), ESC (electronic speed controller) temperature and motor temperature (0.1°C, signed), charge (mAh), energy (0.1Wh), minimum voltage, maximum current, maximum power, maximum rpm, flags |
| 0x21 | reserved | | not assigned; not to be reused |
| 0x22 | OUTPUTS | read, write | per slot: driver (0 none, 1 PWM (pulse-width modulation), 2 PPM (pulse-position modulation), 3 DShot, 4 bidirectional DShot, and since 4.52 5: S.BUS), pin, first channel and channel count in one register, rate in Hz (kbit/s for both DShot drivers; 71 or 143 for S.BUS); slots 1 to 8 of four registers. A slot renders any run of channels 1 to 16; from 4.41 a run past channel 16 is refused with BAD_VALUE |
| 0x23 | CHAN_CFG | read, write | per channel: role (0 throttle, 1 surface), slew (thousandths of the span per second, 0 to 3000, 0 = immediate; a higher value is refused with BAD_VALUE and nothing is stored (since 4.16); a slew above 3000 kept in the IOmcu's flash by an older build starts as 3000), minimum and maximum pulse in µs, 400 to 2500 and, on a channel a PWM slot renders, at most its frame minus 1µs (since 4.16); channels 1 to 8 of four registers |
| 0x24 | CATALOGUE | read | the board's own pins, one register each: GPIO (general-purpose input/output) number in 6 bits, the pad number printed beside it in 6, what holds it in 4 (0 free, 1 heartbeat, 2 CAN, 3 flash, 4 debug, 5 sensor, 15 other); 32 slots, and a pad number of 0 means there is no pin in that slot |
| 0x25 | SHAPE | read | where those pads are: outline width and height in 0.01mm, the corner pad 1 sits at and the pads in one row packed as (corner << 8) \| per side, the pitch in 0.01mm, and the distance from the edge to the center of a pad row. Two rows on one pitch, numbered away from pad 1 along its edge and back along the opposite one. All zero when the IOmcu has no shape for its board, which means it is listed and not drawn |
| 0x26 | ARTWORK | read | what the board's drawing is, 9 registers (since 4.20; 7 before it): blocks of payload (0 when the IOmcu carries none), outline width and height in 0.01mm, format (0 none, 2 the board drawing; 1, an RGB565 photograph, is served by 4.19 and older only), payload length in two registers, a CRC (cyclic redundancy check) over the whole payload seeded zero, and an FNV-1a (Fowler-Noll-Vo) hash over it in two registers, low half first. [The board drawing](#the-board-drawing) has the layout |
| 0x27 | ART_DATA | read, write | the drawing itself: write register 0 to say which block, then read the page. Register 0 reads back the block being served and registers 1 to 31 carry 62 bytes of it. A block does not advance on being read, so a reply that goes missing is asked for again rather than skipped |
| 0x28 | PADS | read | the pads that are not pins, one register each: the pad number in 6 bits, what it is in 2 (0 no pad and the list ends, 1 ground, 2 a rail, 3 neither), and the rail in 8 bits of tenths of a volt. Zero volts on a rail means it is not a fixed voltage, which is not the same as a ground's 0V. 32 slots, in pad order |
| 0x29 | SERVO | read, write | register 0: the frame rate in Hz of the PWM target PROG's `TARGET` names, 40 to 560, or 0 for its own rate. With the standard servo ports as target: every PWM output whose first channel is a surface, 0 for each slot's own rate from OUTPUTS; refused with BAD_VALUE, and nothing changes, when it would leave a PWM slice asked for two rates, and while it is not 0 so is a CHAN_CFG or OUTPUTS write that would (since 4.1) (continued below the table) |
| 0x2A | SUPPLY | read, write | a WeAct PD Power Mini V1 Buck on a PIO (programmable input/output) UART on two of the IOmcu's pins (since 4.3). Registers 0 to 3, one frame: enable, the GPIO that transmits (to the module's DM) and the one that receives (its DP), and the module's UART Baudrate setting, 0 to 6 for 9600, 19200, 38400, 57600, 115200, 230400 and 460800 baud, or 7 (since 4.4) to find it: the UART tries the next rate after every WHO_AM_I without a valid answer, starting at 19200, until a module has answered once; (continued below the table) |
| 0x2B | SENSE | read, write | two I2C (Inter-Integrated Circuit) current monitors on one bus on two of the IOmcu's pins, a TI INA228 in the ESC's power path and a TI INA3221 on the servo rail (since 4.7). Registers 0 to 3, one frame: enable (bit 0 INA228, bit 1 INA3221, bit 2 the AS5600 output encoder since 4.9), the SDA GPIO, the SCL GPIO, and the clock, 400kHz and no other value: at 100kHz one read takes 480 to 750µs and the IOmcu's 1ms schedule does not fit (continued below the table) |
| 0x2C | SERVO_SENSE | read, write | the INA3221's channels and a move timed on the IOmcu's clock (since 4.7). Registers 0 to 11, read only, four a channel from CH1: mean current (mA, signed), highest current (mA, signed), mean bus voltage (mV) and lowest bus voltage (mV) over the last 50ms window, the voltage at the load side of the shunt. Register 12, read only: the window number modulo 65536; a read does not end a window (continued below the table) |
| 0x2D | TONE | read, write | the beeps of an ESC heard on one motor phase, through a series resistor and a zener clamp on one IOmcu GPIO, stamped by a PIO state machine at 26.7ns (since 4.8). Registers 0 to 3, one frame: enable (bit 0), the GPIO (default 22, pad 29), the lowest tone heard in Hz (50 to 2000, default 400) and the highest (above the lowest, to 6900, default 6500) (continued below the table) |
| 0x2E | BIND_CFG | read, write | a CHAN_CFG page prepared and not in force (since 4.10): the registers and the value rules of CHAN_CFG. [A binding taken whole](#a-binding-taken-whole) has the three pages |
| 0x2F | BIND_OUT | read, write | an OUTPUTS page prepared and not in force (since 4.10): the registers and the value rules of OUTPUTS |
| 0x30 | BIND | read, write | register 0 `COMMIT` (since 4.10): a write of the CRC-16 of the 64 prepared registers of BIND_CFG and BIND_OUT puts both prepared pages in force or neither, with CHAN_CFG_HI and OUTPUTS_HI as they are in force; refused with BAD_VALUE for another value and for a page its own rules refuse. Reads the CRC of what is prepared. Register 1 `WHY` (since 4.38), read only: the cause of the last refused write to CHAN_CFG, OUTPUTS, BIND_CFG, BIND_OUT or BIND, and 0 once a later CHAN_CFG, OUTPUTS or BIND write is taken (continued below the table) |
| 0x31 | SERVO_WIN | read | the last 4 complete 50ms windows of INA3221 CH1, newest first (since 4.11). Register 0: the newest window's number modulo 65536. Register 1: bit 0 a window has closed, bit 7 the capture's clipped bit. Registers 2 and 3: SERVO_SENSE's capture state and count (continued below the table) |
| 0x32 | `KST` | read, write | the servo programming page: the programming protocol for KST and Chaservo servos on a programming port (since 4.12; a port and the supply since 4.13). A read gives 32 registers: state, flags and port, `SEQ`, operation and frames, result and refusal, the failing register, 4 register masks, the fingerprint, the measured half-cell and reply delay, and the servo image in 16 registers (continued below the table) |
| 0x33 | PROG | read, write | the programming ports (since 4.13): 28 registers, 24 before 4.26. The port count, flags, the pulse switch and the servo tester's target in registers 0 to 3, then 5 registers a port for 4 ports: pin, command, slew and the two endpoints, then each port's FUNC in 24 to 27 (since 4.26). [The programming ports](#the-programming-ports) has the rules. Pin, slew, endpoints and FUNC are kept in the IOmcu's flash |
| 0x34 | `HITEC` | read, write | raw transactions of the Hitec servo wire on a programming port (since 4.23). A read gives 32 registers: state, flags and port, `SEQ`, operation and transaction count, result and refusal, the capture's count and flags, the decoder's result, the decoded value, `VIEW`, the received bytes in 8 registers, and in 16 registers the bytes' start times or the run (continued below the table) |
| 0x35 | SENSE_MAP | read, write | up to 4 INA3221 at 0x40 to 0x43 on SENSE's bus (since 4.25). Register 0 the parts fitted, bit a for 0x40 + a; 1 `FAST`, the channel read every 1ms (0 to 11, 0xFF none); 2 to 13 each channel's shunt in 0.1mΩ (0 off, 50 to 10000); 14 to 25 what each channel measures (0 none, 0x01 to 0x08 output channels 1 to 8, 0x40 to 0x47 output channels 9 to 16 since 4.41, 0x10 to 0x13 a programming port, 0x20 the supply, 0x30 to 0x32 a board's own rail since 4.33); read only: 26 to 29 each part's die ID, 30 flags, 31 reserved (continued below the table) |
| 0x36 | SENSE_LIMIT | read, write | a current limit per channel of SENSE_MAP (since 4.27); the IOmcu flags a limit passed and the panel answers it as an error. Registers 0 to 11 each channel's limit in mA (0 none, 1 to 32767), kept in the IOmcu's flash; read only: 12 `OVER`, bit c a window of channel c above its limit since the last read of the register, which clears it; 13 `OVER_COUNT`, channel windows over, modulo 65536; 14 and 15 reserved. 16 registers. [The INA3221 map and windows](LinkSensors.md#sense_limit) has the rules |
| 0x37 | SENSE_WIN_A | read | channels 0 to 5's last 50ms window (since 4.25): the window number, flags, and 5 registers a channel: mean and highest current (mA, signed), mean and lowest bus voltage (mV), flags. Every write is refused with READ_ONLY. Nothing is kept |
| 0x38 | SENSE_WIN_B | read | channels 6 to 11's, as SENSE_WIN_A (since 4.25) |
| 0x39 | PROG_SUPPLY | read, write | the programming ports' own supply on a board that switches one with a pin of the IOmcu: the rbmod carrier's GPIO 21, the enable of its 5V buck M7 (since 4.32). Register 0: output, 1 on, 0 off. An ON is refused with NOT_ARMED without a live heartbeat, and with BAD_VALUE on a board without the switch and while a programming port holds the supply. An OFF is always taken; while a port writes to the servo's memory it waits for the write's end, 10,000ms after the OFF at most, and the port's own ON is refused after it until the port lets go (continued below the table) |
| 0x3A | `ESC_WIRE` | read, write | an ESC's settings over its signal wire on a throttle slot's or DShot port's pin (since 4.34): state, line, result, operations ([The ESC settings pages](LinkEsc.md)) |
| 0x3B | `ESC_DATA` | read, write | the block of the page, draft, name or text values `ESC_WIRE` names, 64B (since 4.34) |
| 0x3C | CHANNELS_HI | read, write | channels 9 to 16, as CHANNELS (since 4.41): register c is channel c + 9 |
| 0x3D | CHAN_CFG_HI | read, write | channels 9 to 16, as CHAN_CFG (since 4.41): four registers a channel. Before anything is written, and after a store record of version 8 or older, each channel is a surface at 1000 to 2000µs |
| 0x3E | OUTPUTS_HI | read, write | slots 9 to 16, as OUTPUTS (since 4.41): four registers a slot. The two pages are judged as one bank: a pin or a channel two slots name is refused whichever page holds them |
| 0x3F | BIND_CFG_HI | read, write | a CHAN_CFG_HI page prepared and not in force (since 4.41), as BIND_CFG |
| 0x40 | BIND_OUT_HI | read, write | an OUTPUTS_HI page prepared and not in force (since 4.41), as BIND_OUT |
| 0x41 | PASS | read, write | the servo node's pass-through and its pulse capture (board 3 since 4.41, board 4 since 4.46; boards 1 and 2, board 4 before 4.46 and the servo node(9x) console image refuse it with BAD_PAGE): registers 0 to 8 `SOURCE` of channel k (0 OFF, 1 PASS-THROUGH, 2 BENCH), 9 to 17 `IN_US`, input k's last pulse in µs, 18 to 26 `OUT_US`, output k's last pulse as captured, 27 `LOST` (bit k: input k lost), 28 `WINDOW`, 29 `FLAGS`, 30 `GLITCH` (bit k: a glitch on input k). Registers 0 to 8 take writes; the rest refuse them with READ_ONLY (continued below the table) |
| 0x42 | PASS_STAT | read, write | the capture's counts (board 3 since 4.41, board 4 since 4.46): registers 0 to 8 `PERIOD`, input k's frame period in µs, 9 to 17 `MISSED`, 18 to 26 `FRAMES`, 27 `RESET`, 28 `GLITCHES`. Register 27 takes writes; the rest refuse them with READ_ONLY |
| 0x43 | POWER | read, write | the servo rail's master switch and the 9 port switches of the servo node (since 4.41, boards 3 and 4; boards 1 and 2 refuse it with BAD_PAGE): register 0 `RAIL` (0 or 1), 1 `FITTED` (bit k a switch on port k; 0 without the switches), 2 `PORT_ON` (bit k port k on as driven), 3 `PORT_WANT` (bit k the panel asks for port k), 4 `TRIPPED` (bits 0 to 8 channel k's critical alert flag, bit 9 CRIT_N low, bit 10 a switch in thermal shutdown, bit 11 a SENSE_LIMIT trip), 5 `BEC` (bit k port k read 500mV or more at the last BEC check) (continued below the table) |
| 0x44 | `YGE_PROG` | read, write | programming for YGE ESCs over the ESC's telemetry wire on a programming port (since 4.42): state, line, result, the read copy's identity, operations ([Programming for YGE ESCs](LinkYge.md)) |
| 0x45 | `YGE_DATA` | read, write | 32 values of the read copy, the draft or the last table received, the block `YGE_PROG` names (since 4.42) |
| 0x46 | `LA_CTL` | read, write | the bench logic analyser (since 4.43): 22 registers of state, the last command's SEQ and refusal, the capture's format, span, mask, rate, count, trigger, length, CRC-32, blocks, number and flags; a command in registers 0 to 3 and a request staged in 4 to 19 ([The logic analyser pages](#the-logic-analyser-pages)) |
| 0x47 | `LA_DATA` | read, write | the capture held, 62 bytes a block: register 0 the block, written to name it, registers 1 to 31 its bytes (since 4.43) |
| 0x48 | `RX_CTL` | read, write | a receiver's bus on a programming port (since 4.51; boards 1 and 2): state, line, port, bus, counts, the commands OPEN, CLOSE, ABORT and STOP and the acknowledgement of a block; bus 7, the PPM sum signal, since 4.57; bit 8 of `BUS`, frames decoded on the IOmcu, since 4.59 ([Receiver bus on a programming port](LinkRx.md)) |
| 0x49 | `RX_DATA` | read | the oldest block of received bytes not yet acknowledged, 62 bytes: register 0 its sequence number, 0 when none waits, registers 1 to 31 its bytes (since 4.51) |
| 0x4A | `SBUS_CTL` | read, write | the S.BUS output (since 4.52; boards 1 and 2): register 0 `FLAGS` (bit 0 CH17, bit 1 CH18, bits 2 to 3 the scale since 4.56, written), 1 `FRAMES` and 2 `NOT_SENT` (read, modulo 65536), 3 `SERVO` (the channel the sweep and hold command, written) ([S.BUS output](#sbus-output)) |
| 0x4B | `RX_PASS` | read, write | a bus receiver's channels on the PWM outputs, decoded on the IOmcu (since 4.55; boards 1 and 2): state, flags, bus, counts, `ENABLE` (bit 0 ON, bits 1 to 2 the S.BUS scale since 4.56), and the `MAP` of bank channels 1 to 16 ([Bus receiver on the PWM outputs](LinkRx.md#bus-receiver-on-the-pwm-outputs-rx_pass)) |
| 0x4C | `BUSTEL_CTL` | read, write | a telemetry sensor on a programming port (since 4.62; boards 1 and 2): state, port, bus, sensor ID, the IDs found, counts, and the commands OPEN, CLOSE, SEARCH, STOP and RESUME ([Telemetry sensor on a programming port](LinkTelemetry.md)) |
| 0x4D | `BUSTEL_DATA` | read | its newest current and voltage with their ages and the interval between readings (since 4.62) |
| 0x4E | `RX_FRAME` | read | the newest frame of a SUMD or CRSF line decoded on the IOmcu (since 4.59; boards 1 and 2): 32 registers, the frame count, flags, bus and channel count, length, age, error counts, the link report, channels 1 to 16 in us and bytes 64 to 71; a read from register 0 latches the frame for both pages ([Decoded frames](LinkRx.md#decoded-frames-rx_frame-and-rx_fraw-from-459)) |
| 0x4F | `RX_FRAW` | read | bytes 0 to 63 of the frame `RX_FRAME` latched, low byte first: 32 registers (since 4.59) |
| 0x50 | BOARD | read, write | board 2 only (since 4.61): register 0 `REV`, the rbmod carrier's version, 1 V1 or 2 V2. Kept in flash; 2 with nothing kept ([BOARD](#board)) |
| 0xE0 | `CONSOLE` | read, write | exists only in debug console builds (`IOMCU_CONSOLE`); the servo node(9x)'s console image is the one released image with it: [The bench console](BenchConsole.md#over-the-link-with-no-usb-on-the-iomcu) |
| 0xF0 | UPDATE_CTL | read, write | the IOmcu's own firmware update (since 4.22; frozen across majors): 32 registers. Version, state, error, slot, slot sectors, next block, image size, then the command in register 8 with up to 3 arguments, and a SHA-256 digest in registers 16 to 31. A write that is not a command is refused with READ_ONLY. [Firmware update over the link](#firmware-update-over-the-link) has the rules. Nothing is kept |
| 0xF1 | UPDATE_DATA | read, write | the 64 bytes of the block in hand, low byte first in each register (since 4.22; frozen across majors): 32 registers. FINISH takes the expected SHA-256 from registers 0 to 15. Nothing is kept |

**0x00 IDENTITY, continued:** Since 4.41 the page has 9 registers: register 7 the chip's revision (SYSINFO CHIP_ID bits 31 to 28: 2 on an RP2350 A2, 3 on A3 and A4) and register 8 its boot ROM's version (2 on A2, 3 on A3, 4 on A4), both 0 on boards 1 and 2. Since 4.50 it has 10: register 9 `FIRMWARE_RC`, N of `MAJOR.MINOR.PATCH-rcN`, 1 to 255, 0 for a final release; a read of it before 4.50 is refused with BAD_RANGE. The panel reads registers 0 to 6 from every IOmcu, register 9 from an IOmcu of its major at 4.50 or later

**0x29 SERVO, continued:** With a programming port as target: that port's pin alone, 0 for 50Hz (since 4.19, [The target's frame rate](#the-targets-frame-rate)). Refused the same way when it would leave a PWM output or a pulsing programming port with an endpoint longer than its frame (since 4.16, [A pulse no longer than its frame](#a-pulse-no-longer-than-its-frame)). A change of `TARGET` sets register 0 to 0 (since 4.19). Registers 1 to 4, one frame: a sweep of the surfaces, curve (0 stopped, 1 square, 2 sine, 3 triangle), speed in thousandths of a cycle a second (50 to 5000), amplitude in command units either side of the center (0 to 500), hold at each end in ms (0 to 5000); a sweep starts or changes only from all four written together, refused with BAD_VALUE otherwise, and with NOT_ARMED while the bench is SAFE or one ARMED for the throttle alone (since 4.18); 0 in register 1 alone stops it, and 4 alone holds every surface where its output is, under the same switch to SAFE and 500ms rules. A sweep running when the hold begins keeps its phase (since 4.6): how far into the curve it was, and so its point, its dwell and the ends reached; one that has made its movements is held at the center it ended on. A write is judged against the page as the IOmcu's next pass would leave it at that moment: a sweep past its last movement, unwritten for 500ms or SAFE has ended, even when the write is served before the pass that ends it. 5 alone (RESUME, since 4.6) carries that sweep on from the kept phase; the surfaces are commanded along the curve again at once and slew there from where they were held, at their own rate. RESUME is refused with BAD_VALUE when no phase is kept (no sweep was running when the hold began, or the hold ended by a write of 0, a curve written over it, a switch to SAFE, 500ms unwritten or a restart) and when registers 2 to 5 read other than what the paused sweep runs, and with NOT_ARMED while the bench is SAFE or one ARMED for the throttle alone. A 4.5 IOmcu refuses 5 with BAD_VALUE. Register 5: the ends a sweep started after it reaches before it stops, 0 for no end. Register 6, read only: the ends the sweep has reached. A sweep stops on a write of 0, on a switch to SAFE and when it has not been written for 500ms, leaving each surface where its output has got to; repeating it keeps its curve going, and a sweep that has made its movements is not started again by a repeat (since 4.2). Nothing is kept: an IOmcu restart reads 0 throughout

**0x2A SUPPLY, continued:** refused with BAD_VALUE on a pin that is reserved, bound to an output or the other pin, and for any change while the output is asked on or may be on (bit 6 of the flags). Since 4.5, a change while a module has answered is acknowledged and held: registers 0 to 3 read the wiring in force and flag bit 8 is set until a state read of the module sent after the change answers, at most about 1.2s; a read showing the output off takes the change, one showing it on or failing refuses it, and bit 9 is set until the next write of registers 0 to 3. Such a change comes alone, without registers 4 to 6, and an ON is refused with BAD_VALUE while one is held. A host older than 4.5 that writes the wiring again while it is held is acknowledged and the hold goes on. The pins are no output's while held. Registers 4 to 6, one frame: output (1 on) and the set points in mV and mA, up to 20000mV and 3000mA; an ON is refused with NOT_ARMED without a live heartbeat, and while wiring just written is not yet in flash (a save is taken 400ms after the last write), and the output goes off when the heartbeat stops. Registers 7 to 16, read only: flags (bit 0 online, bit 1 output on, bits 3..2 mode 0 normal, 1 constant current, 2 overcurrent, bit 4 an output that would not switch, bit 5 set points that would not take, bit 6 an output on or possibly on (read on, an ON not yet confirmed, or an OFF owed to a module that stopped answering), bit 7 an output the module switched off by itself while ON was asked, held off until OUTPUT is written 0, since 4.5 bit 8 a wiring change held for a state read and bit 9 one that read refused, bit 10 an output switched off because the module's input read under the set point plus 500mV on 2 input reads in a row, held off until OUTPUT is written 0, bit 12 the input's mV were read 1500ms ago or earlier while the module answers the rest; the register keeps the last reading, and an IOmcu image that does not know the bit reads 0, since 4.13 bit 11 a programming port holds registers 4 to 6: a write that is not an OFF is refused with BAD_VALUE (since 4.15 every change of a set point; before it an ON and a raise of the voltage), see [The programming port for KST and Chaservo servos](LinkKST.md); since 4.31 an OFF written while bit 11 is set waits for the port's write to the servo's memory, 10,000ms after the OFF at most, and the port's own ON is refused after it until bit 11 clears, see [Safety, A programming port's supply](Safety.md#a-programming-ports-supply)), the output's mV and mA, the set points read back, the input's state and mV, readings taken and transactions failed modulo 65536, and (since 4.4) the rate in use, 0 to 6, or 7 while AUTO has found none. Register 17 (since 4.4), written alone as 1 with the output asked off and the supply enabled, restarts the module (SYSTEM_RESET) once it has answered and its output reads off; it reads 0. While bit 11 is set it is refused with BUSY; firmware up to v0.24.1-rc6 takes it then. The wiring is kept in the IOmcu's flash and driven at boot with the output off, so a module left on is switched off after a restart; the command is not kept

**0x2B SENSE, continued:** The schedule reads INA3221 CH1 at 1000Hz, CH2 and CH3 in turn at 500Hz each, each channel's bus voltage every 24ms (41.7Hz), the INA228's current and voltage at 500Hz each, its die temperature, the INA3221's Mask/Enable and each part's set-up register read back (since 4.11) at 25Hz each, and the INA228's DIAG_ALRT, ENERGY and CHARGE at 50Hz. Both modules carry pull-ups on SDA and SCL, and they add in parallel: the DAOKAI INA3221 has 10kΩ to its VS (3.3V); the MATEK INA228's pull-up value and rail are unknown. The combined value must stay above about 1kΩ: an I2C output sinks 3mA at 0.4V, and (3.3V − 0.4V) / 3mA is 967Ω. Below 10kΩ it shortens the rise time: the 300ns rise limit at 400kHz allows 35pF of bus with 10kΩ alone, and more with less. SDA and SCL are one I2C block's pair (`link_sn_pins_pair()`): SDA's GPIO number mod 4 is 0 or 2 (I2C0 or I2C1 SDA in the RP2350's GPIO function table), SCL's mod 4 is 1 or 3 on the same block ((GPIO / 2) mod 2), both GPIO 0 to 47. GPIO 16 and GPIO 17 are the default; board 4's sensor bus is GPIO 4 and GPIO 1. Registers 4 to 7, one frame: the INA228's address, 0x40 to 0x4F (default 0x45, the MATEK I2C-INA-BM's as shipped; its solder bridges give 0x44 or 0x41); its shunt in µΩ, 50 to 20000 (default 200); the current its range is set for in 0.1A, 10 to 3000 (1.0 to 300.0A, the bench's design maximum; default 2048). The maximum chooses ADCRANGE only: 1 while the shunt's voltage at it is at most 40.96mV, 0 up to 163.84mV, and above that the write is refused. CURRENT_LSB is the shunt ADC's step divided by the shunt (78.125 nV or 312.5 nV over R), so CURRENT and the shunt voltage clip together, and SHUNT_CAL is 4096 at either range. A shunt whose full scale at the chosen range passes 2000A is refused as well, so below 81.92µΩ only ADCRANGE 1 is taken; the rule is the driver's, `ina228_calibrate()`; register 7 the front end of the INA228's board (since 4.63, before that reserved): bits 0 to 14 the voltage factor in 0.001, 0 for 1.000 or 1000 to 10000 (1.000 to 10.000), by which the IOmcu multiplies the INA228's voltage, power and energy; bit 15 set where the load current flows from IN- to IN+, which turns the sign of current, charge and energy. Every reading of the INA228 on SENSE and BENCH has both applied. Registers 8 to 11, one frame: the INA3221's address, 0x40 to 0x43 (default 0x40); its shunt in 0.1mΩ, 50 to 10000 (5mΩ to 1Ω, default 1000, the 0.1Ω that reads to 1.638A); the channels read, bits 0..2 for CH1 to CH3, at least one while enabled (default CH1); register 11 reserved. The reserved registers read 0 and take only 0. Refused with BAD_VALUE: a value out of range, SDA and SCL not one block's pair whatever ENABLE holds, while a part is enabled a pin that is reserved, bound to an output or held by SUPPLY, both parts on one address while both are enabled, and any change while the bank is ARMED; a write of the set-up in force is taken. One frame that is not a pair is taken: ENABLE 0 with SDA or SCL 0, which is what a panel writes for pins that are not set. The pins are no output's while any part is enabled, and an OUTPUTS write binding one is refused. Registers 12 to 25, read only: flags (bit 0 INA228 online, bit 1 its last identity read was an INA228's, bit 2 something else answers at its address, bit 3 a current read at the end of its range in the last 50ms window or since the run's switch to ARMED, so BENCH's current and power, or their peaks, are bounds and not values; bits 4 to 6 the same three for the INA3221; bit 8 the bus is open on its pins, bit 9 SDA or SCL is held low and being clocked free; lines low at idle that rise within 50µs on the pads' own pull-ups, 32 to 86kΩ, are held by nothing (pins with no part and no pull-up wired to them) and leave bit 9 clear, the parts not answering), the addresses that answered the last scan (bit n for 0x40 + n), the INA228's DEVICE_ID and the INA3221's die ID as read, transactions failed modulo 65536, the INA228's die temperature in 0.1°C (signed) and DIAG_ALRT, its charge in 0.01mAh (signed, 32 bit, registers 19 and 20, low first) and energy in 0.01Wh (32 bit, registers 21 and 22, low first) since the run's switch to ARMED, the ESC's own telemetry voltage (10mV) and current (10mA), and their valid bits (bit 0 voltage, bit 1 current). Registers 26 to 30, read only, since 4.9: the output encoder's flags, RAW ANGLE, MAGNITUDE, sample count and still time in ms (see below). Register 31, read only, since 4.11: `RESETS`, the current monitors found reset, the INA228 in the low byte and the INA3221 in the high byte, each modulo 256 ([The window ring](#the-window-ring)); a 4.10 or older IOmcu reads 0. Registers 0 to 11 are kept in the IOmcu's flash

**0x2C SERVO_SENSE, continued:** Register 13, read only: bits 0..2 a channel's window holds readings, bits 4..6 one of them read the top of the range (163.8mV across the shunt), which makes that channel's mean and highest current lower bounds, bit 7 the same of the capture. Registers 14 to 17, one frame: a capture, bit 7 set, the INA3221 channel in bits 0..1, CH1 only (2 and 3 are refused; the field stays for a channel read fast enough later), and the output channel (0 to 7) in bits 8..10 whose next changed command starts the timing, or with bit 11 set (since 4.13) the programming port in those bits ([The programming ports](#the-programming-ports)); the holding level the move ends at in mA, signed, -32768 to 32767 (since 4.11; 0 to 32767 before it, a larger value refused); the movement threshold and the arrival band, each 1 to 32767mA. An arm of the capture is the whole frame and restarts a capture already running. 0 in register 14 cancels the capture, state 0 idle, and is never refused; the bench and its outputs stay as they are; written at the head of the frame, the other three are not stored. Refused with BAD_VALUE: any other write that is not the whole frame, other bits set in register 14, a value out of range, a channel other than CH1 or one SENSE does not read, and an output channel that is not a surface on a PWM slot the IOmcu has bound (a pin whose compare register another pin holds is not); with NOT_ARMED on a SAFE bank or one ARMED for the throttle alone (since 4.18). A bank that stops driving the surfaces ends a capture that has not finished. Registers 18 to 24, read only: the state (0 idle, 1 armed, 2 waiting for movement, 3 moving, 4 arrived, 5 settled on an end stop, 6 late: movement and no arrival within 3000ms plus the meter's lag, 7 unseen: no movement in that time, 8 lost: the INA3221 stopped answering, or no PWM edge came within 3000ms of the arm), captures finished modulo 65536, the time from the PWM frame carrying the new pulse to movement and to arrival in 0.1ms, resolved to CH1's 1ms sample interval, the highest and mean filtered current of the move (mA, signed), and the samples in it. Nothing is kept: an IOmcu restart reads 0 throughout

**0x2D TONE, continued:** Registers 4 to 7, one frame: the pitch change in percent that starts a new beep without a silence (0 splits on silence only, 50 at most, default 8), the silence that ends a beep in ms (1 to 100 and at least the period of the lowest tone, default 3), the tone periods that make a beep (1 to 64, default 3), and register 7 reserved. The reserved register reads 0 and takes only 0. Refused with BAD_VALUE: a value out of range, a combination the detector refuses (a silence shorter than the lowest tone's period), and, while the tap is enabled, a GPIO past the bank (63), reserved by the board, or an ADC (analog-to-digital converter) pin: GPIO 26 to GPIO 29 of the RP2350A and GPIO 40 to GPIO 47 of the RP2354B, which are not fault tolerant, and any GPIO on an IOmcu whose core 1 did not start at boot (no capture runs before a restart). Refused with BUSY (since 4.17; BAD_VALUE before it), while the tap is enabled: a GPIO bound to an output or held by SENSE, SUPPLY or a programming port, and a capture the IOmcu cannot start (core 1 in a pass, or no PIO state machine or DMA channel left by the outputs and the supply) ([A busy pin on the phase tap](#a-busy-pin-on-the-phase-tap)). The GPIO is no output's while the tap is enabled, and an OUTPUTS, SENSE or SUPPLY write that takes it is refused. A change is taken armed or not: the tap is an input and drives nothing. Registers 8 to 12, read only: flags (bit 0 the capture runs, bit 1 the tap is enabled and its pin could not be taken, bit 2 the capture ring or the state machine's FIFO overran since the capture started, bit 3 a run of bursts is under way, bit 4 the last window held a tone), the window number modulo 65536 (windows of 8ms), the last window's tone in 0.1Hz (0 for none) and the tone periods in it, and the number of the newest beep. The IOmcu keeps the last 64 beeps and numbers them 1 to 65535, then from 1 again; the newest number is 0 before the first beep. Register 13, EVT_SEL, is the one writable register after register 7 and is not kept: the number of the beep that registers 14 to 21 show. A read consumes no beep, so a reply lost on the link loses nothing. Registers 14 to 21, read only: EVT_SEL again while that beep is among the 64, else 0 with registers 15 to 21 reading 0; the beep's first rise in ms since the capture started (32 bit, registers 15 and 16, low first); its length to its last edge in 0.1ms; its mean pitch in 0.1Hz; its bursts; the carrier it was chopped at in 100Hz steps (0 unchopped); flags (bit 0 it began at a pitch change with no silence before it, bit 1 it ended at one). Registers 22 and 23, read only: beeps lost, and lows shorter than 500ns that the detector ignored, each modulo 65536. The capture's 8µs hold-off removes every low shorter than 8µs before the detector sees it, so register 23 reads 0 on the tap. The capture starts when the tap is enabled or its pin changes, and then empties the 64. Registers 0 to 6 are kept in the IOmcu's flash and the tap starts at boot. While the tap is disabled the pin is an input with its pull-down on (32 to 86kΩ), and it stays on while the tap runs. On the A2 stepping of the RP2350 the internal pull-down does not hold an open pin low (erratum RP2350-E9, about 2.2V); the tap's external 8.2kΩ pull-down to GND does

**0x30 BIND, continued:** 1 a register value outside its page's rules; 2 a `COMMIT` that does not name the CRC of the prepared pages; 3 the ESC_WIRE page holds an output; 4 a role, a throttle channel or a slot changes while ARMED; 5 on a board with soldered pins, a slot off the servo outputs; 6 a programming port's pin, bank channel or PWM slice; 7 a pin of the supply's PD mini; 8 a pin of the sensor bus; 9 the phase tap's pin; 10 a PWM slice shared with a surface at another frame rate; 11 an endpoint longer than its PWM slot's frame; 12 a driver did not bind (no PIO state machine, instruction memory, DMA channel or PWM slice free, or the pin refused); 13 the slots leave the supply's UART no PIO block. A write to it is refused with BAD_RANGE. Register 2 `COMMIT_ALL` (since 4.41): a write of the CRC-16 of the 128 registers of BIND_CFG, BIND_OUT, BIND_CFG_HI and BIND_OUT_HI puts all four in force or none, by the rules of `COMMIT`; reads the CRC of the four

**0x31 SERVO_WIN, continued:** Then 4 entries of 6 registers, entry k from register 4 + 6 k for window number register 0 - k: mean, highest and lowest current (mA, signed), mean and lowest bus voltage (mV), and flags (bit 15 a window closed with this number, bit 8 current samples, bit 9 voltage samples, bit 10 a sample at the top of the range, bit 11 one at the bottom, bits 0 to 7 the samples at an end, held at 255). A clipped sample counts at the end of the range. Every write is refused with READ_ONLY. [The window ring](#the-window-ring) has the rules. Nothing is kept

**0x32 KST, continued:** The write page has 29 registers: the command in 0 to 3, sent as one frame; the staged image, unlock set and start check in 4 to 24; the image-view selector in 25; the supply voltage and current of an ENTER in 26 and 27; and the LEAVE_MS wait in 28. [The programming port for KST and Chaservo servos](LinkKST.md) has the rules. Nothing is kept

**0x34 HITEC, continued:** A write takes 24: the command in registers 0 to 3, one frame, the staged transaction, decoder and POWER set points in 4 to 21, `VIEW` in 22, and the receive mode of a D series line in 23 (since 4.24). [The programming port for Hitec servos](LinkHitec.md) has the rules. Nothing is kept

**0x35 SENSE_MAP, continued:** Registers 0 to 25 are kept in the IOmcu's flash. While the map is in force SENSE's ENABLE bit 1 and registers 8 to 10 mirror it. [The INA3221 map and windows](LinkSensors.md) has the rules

**0x39 PROG_SUPPLY, continued:** The output goes off when the heartbeat stops or the link goes silent, and an OFF waits for the end of a frame a port has on the wire, 12ms at most. Registers 1 to 3, read only: flags (bit 0 the board has the switch, bit 1 the pin switches the supply on, bit 2 a programming port holds it, bit 3 the panel's OFF waits for a port's write), the switching GPIO (255 without), and the voltage in mV (5000 on the carrier, 0 without). Register 4, panel: 1 written alone says the panel knows the page, refused with NOT_ARMED without a live heartbeat and with BAD_VALUE for any other value; it reads 0 from every start and from every loss of the heartbeat. A programming port switches the supply on only while it reads 1, so the ports of a panel before 4.32 never get it; the panel writes it whenever a read finds 0. Not kept: off at every start. On the carrier the KST and Hitec ports cycle this supply in place of the PD mini

**0x41 PASS, continued:** [The PASS and PASS_STAT pages](#the-pass-and-pass_stat-pages) has the rules

**0x43 POWER, continued:** Registers 0 and 3 take writes; the rest refuse them with READ_ONLY. Board 4 from 4.44: 6 `RAIL_MV`, 7 `STATE`, 8 `REASON`, 9 `VIN_MV`, 10 `RAIL_V_MV`, 11 `HB_PAUSE`, 12 `CHECK`; register 6 takes writes ([POWER on board 4](#power-on-board-4)). Boards 3 and 4 from 4.45: 13 `PORT_SET` and 14 `PORT_CLR`, write only, read 0; board 3 reads 0 at 6 to 12 and refuses writes there with BAD_RANGE. Board 4 from 4.49: 15 `RAIL_MA`, read only, and 16 to 24 `CRIT_MA` of ports 0 to 8, read and write. [The POWER page](#the-power-page) has the rules

Faults bitmap: bit 0 link silent, bit 1 overcurrent, bit 2 over-temperature,
bit 3 stall, bit 4 heartbeat stopped, bit 5 protocol version mismatch, bit 6
the IOmcu's flash store is off for this boot (since 4.7): its second
core did not register for the flash lock-out, so nothing is saved and
set-ups written over the link run from RAM until a restart, or the last
save failed ([A save that fails](#a-save-that-fails)), bit 7 the
IOmcu's own watchdog restarted it (since 4.39): core 0 did not pass its
main loop for 500ms, the restart released every output, and the bit is set
from the start after it until a CLEAR
([Safety](Safety.md#iomcu-loop-watchdog)). An older IOmcu has no such
watchdog and never sets bit 7. Bit 8 (since 4.41, board 3 only): the chip
is older than the RP2350 A4 stepping and the IOmcu drives nothing
([The chip's stepping](#the-chips-stepping)); set from the start until a
restart. On board 3 bit 1 stands for POWER's `TRIPPED` bits 0 to 9 and 11
and bit 2 for its bit 10, while they are set. Faults
are sticky until read and cleared; bit 6 stays set until a restart, or after
a failed save until the next save starts, and returns if that one fails. Bit 0 needs the link to have carried at
least one request before it can be set: the IOmcu is awake before the
panel polls, and the wait for the first one is not silence.

Capabilities bitmap: bit 0 ESC drive, bit 1 ESC telemetry, bit 2 servo PWM, bit
3 servo current sense, bit 4 pack sense, bit 5 receiver bus, bit 6 vibration
sensor and index pulse, bit 7 cell monitor, bit 8 programming, bit 9
programming for YGE ESCs (since 4.42), bit 11 the S.BUS output (since 4.52), bit
12 a telemetry sensor on a programming port (since 4.62), bit
13 receiver frames decoded on the IOmcu (since 4.59). The panel
derives the menu marks from it. Bits 3 and 4 describe configured sensing:
bit 3 the INA3221, bit 4 the INA228, whether or not the configured parts
answer (since 4.7). SENSE writes can change these capabilities; when
SENSE_MAP is in force, its watched channels determine the servo-sense
capability. The panel reads the capabilities again after writing SENSE.
SENSE's FLAGS and BENCH bit 5, which the panel polls, report whether a part answers. The TONE page
adds no bit.

The rpm register carries 0 to 65,535rpm. For a speed above 65,535rpm it
reads 65535 with flag bit 2 clear: a bound, not a reading. A speed nothing
measured reads 0 with bit 2 clear. The maximum rpm register reads 65535
for a peak above 65,535rpm with flag bit 8 set (since 4.40): a bound, not a
reading. With bit 8 clear it is the peak, 65535 for exactly 65,535rpm. The
panel shows both bounds as `>65535` and logs the speed's. An IOmcu with
firmware 0.23.14 or older reports a speed above 65,535rpm as 65535 with
bit 2 set. An IOmcu of 4.39 or older never sets bit 8: the panel shows its
maximum of 65535 as 65,535rpm.

BENCH flags: bit 0 voltage valid, bit 1 current valid, bit 2: rpm valid, bit 3
the ESC's temperature valid, bit 4 the motor's temperature valid, bit 5 the
voltage, current and power are the INA228's and not the ESC's telemetry
(since 4.7), bit 6 charge and energy are the INA228's accumulators, cleared
at this run's switch to ARMED, with the part answering throughout (since 4.7), bit 7
simulated, bit 8 the maximum rpm is above 65,535rpm and its register a
bound (since 4.40), bit 9 the INA228's current is -0.5A or less (since 4.63).
The current and power registers carry no sign: with bit 9 set they read 0,
bit 1 stays set because the part answers, and the 0 is no reading. This
build's panel shows `<-0.5A` for it and no power. Without bit 6 a panel counts charge and energy itself from the
current; with it, this build's panel shows the INA228's, in SENSE's 0.01mAh
and 0.01Wh steps from a SENSE read younger than 100ms, from 100ms into the run. The two temperatures have
separate validity bits because they come from different sources, and one
is usually unavailable: an ESC reports
its own temperature over extended DShot telemetry and knows nothing about the
motor it drives. Bit 3 validated both until protocol 3.0; separating them
required a major version change. This IOmcu leaves
bit 7 clear and reports only available measurements. The panel models the
bench, marked SIMULATION, only when no IOmcu answers.

MOTOR_POLES is the magnet count of the motor under test: an even number between 2
and 42, or zero if unspecified. A bidirectional DShot ESC reports electrical
periods without knowing the motor's pole count. The IOmcu needs this count
to calculate mechanical speed; at zero it reports no speed. The panel
sends it from the `Motor poles` setting when an IOmcu starts answering,
again whenever the setting changes, and in the frame that switches to ARMED whether or not
a change is pending. An unanswered write stays pending and is retried at
the next 50ms poll. A refused write waits for the next edit or link-up edge;
repeating the same request would produce the same refusal.
The zero guard covers a count that was never sent, not an outdated count:
every count the setting allows is inside the range the page takes.

The throttle channels' endpoints, the `Idle pulse` and `Full pulse`
settings, travel on CHAN_CFG and not in the frame that switches to ARMED.
The panel sends them when an IOmcu starts answering, after each edit and
after each binding, once the edit has rested 300ms, at a poll whose write
of ARM = 0 was acknowledged: it reads the page and writes it only when the
throttle channels differ, and checks the stored registers the
acknowledgement carries. An unanswered read or write remains pending. A
refused read or write, an Idle pulse less than 100us below Full pulse, or an
acknowledgement containing a different pair ends the retries, raises an
alert and blocks the switch to ARMED. An edit, a binding or link-up must
bring the requested pair into force. While the endpoints are pending or
blocked and the link is up, the panel writes no switch to ARMED and says why, from `Pulse
range not yet sent to the IOmcu. Hold ARM again.` to `No pulse range from
the IOmcu. Update the IOmcu firmware, then hold ARM again.`; [A pulse range
on its way](Safety.md#a-pulse-range-on-its-way) has the rules and the
texts. The rule is the
panel's: the IOmcu takes a CHAN_CFG write before it acknowledges it and
has no rule of its own for an edit it has not received.

The IOmcu refuses a pin it must not drive: the safety line, the CAN
controller's pins, GPIO 23, GPIO 24, GPIO 25 and GPIO 29 (used by the module, not brought
out) and any number above GPIO 29, on the OUTPUTS and SUPPLY pages alike. An
OUTPUTS write with a slot the silicon cannot bind (such a pin, or a PIO state
machine, instruction memory or DMA channel that the phase tap or the supply's
UART holds) is refused with BAD_VALUE, the slots in force stay, and nothing
is saved. From 4.38 BIND's `WHY` register reads the cause, 12 for a slot the
silicon cannot bind, and OUTPUTS shows it on its reason line
(`NO ROOM FOR ONE MORE PROTOCOL: SWITCH ONE OFF`). [DShot and the output drivers](DShot.md) has the rest.

CHAN_CFG and OUTPUTS entries are written whole, four registers at a time. A
channel's pulse range defaults to 1000..2000µs; endpoints outside 400..2500µs
are refused with BAD_VALUE, and so is an endpoint longer than the frame of the
PWM output that renders it
([A pulse no longer than its frame](#a-pulse-no-longer-than-its-frame)). A
command outside its range is clamped. Two slots
on one pin, or two slots rendering the same channel, are refused. Switching to ARMED is
decided by the IOmcu: a write of ARM is refused with NOT_ARMED while the
link is in failsafe, the heartbeat is not trusted or the arm latch is set.

While the bench is ARMED (the bank drives, or the ARM register is set) an
OUTPUTS write that changes any register is refused with BAD_VALUE, and so is
a CHAN_CFG write that changes a channel's role or the role, slew or
endpoints of a channel whose role is throttle. A surface's slew and endpoints
are taken while ARMED, and so is a write of the page in force; an OUTPUTS
write of the page in force while ARMED binds nothing anew. The rule is
`outputs_chan_cfg_armed_check()` and `outputs_slots_armed_check()`, under
`test_link_pages`.

The arm latch and the refusal while ARMED change no register and no frame, so they
carry no protocol version of their own. What a peer built without them sees:

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| older | this build | the link comes up and the bench switches to ARMED: that panel writes CLEAR ahead of every switch to ARMED. Its first switch to ARMED after a STOP can be refused once with NOT_ARMED, because it waits a fixed 100ms; the refusal leaves the latch set and the second hold switches to ARMED. An ARM = 1 it writes after an IOmcu restart is refused, and it latches a stop |
| this build | older | the link comes up and the bench switches to ARMED. The panel stops on the link-down edge, so a restart it notices leaves nothing ARMED. A restart it does not notice (the request is retransmitted until the IOmcu answers again) is ARMED again by the next poll, as between two older builds. A heartbeat distrusted for under one poll interval does not latch there |
| another host | this build | an ARM with no CLEAR since the IOmcu started is refused with NOT_ARMED; a CHAN_CFG or OUTPUTS write as above is refused with BAD_VALUE while ARM is set |

The panel uses two transactions to arm. CLEAR travels first and alone: the
IOmcu checks ARM against its failsafe before it applies a CLEAR from the
same frame, so a frame carrying both is refused with NOT_ARMED whenever the
clear was needed. Then ARM, THROTTLE and MOTOR_POLES go as one three-register
frame from offset 0, so the IOmcu either starts the run with the pole count
sent by the panel or does not start it. Every 50ms poll after that writes ARM and
THROTTLE; a pole count edited during a run goes on a write of its own at the
next poll. The rules of the page (the throttle range, the pole count, the
CLEAR magic, ARM refused in failsafe, and a refusal storing nothing) are
`shared/link/link_control.c`, under `test_link_pages`. Whether the bench may
arm, and what sets and clears the latch, is `shared/safety/safety_gate.c`,
under `test_safety_gate`.

Before CLEAR the panel waits for the IOmcu to trust the heartbeat: 100ms
after the hold completes it reads STATUS register 1 once per 5ms pass until
bit 4 reads clear, for at most 200ms more. The IOmcu fills STATUS
registers 0 and 1 at the read.

### An arm for one role

From 4.18 the ARM register names the roles a switch to ARMED covers. A channel's role
is CHAN_CFG's: throttle or surface. A SERVO PWM programming port is a
surface, a DShot one a throttle (since 4.28).

| ARM | Name | Drives |
| ---: | --- | --- |
| 0x0000 | no name | nothing: a switch to SAFE |
| 0x0001 | `LINK_ARM_ALL` | every output, as an IOmcu before 4.18 does for any value but 0 |
| 0x0002 | `LINK_ARM_THROTTLE` | the slots whose channels are throttles: motors and ESCs; and the DShot programming ports (since 4.28) |
| 0x0004 | `LINK_ARM_SURFACE` | the slots whose channels are surfaces, and the SERVO PWM programming ports whose `PWM` bit is set |
| 0x0006 | both role bits | every output, as 0x0001 |

Any other value is refused with BAD_VALUE and changes nothing. It is
checked ahead of the failsafe, so it sets no arm latch. A channel of a role
the ARM does not cover stays at its rest and its slot renders no pulse: a
PWM pin stays low, a DShot (digital shot) slot sends no frame. A PPM
(pulse-position modulation) slot carries all its channels in one frame; it
runs while the ARM covers one of them, with the others at their rest.

Changing the armed roles requires a switch to SAFE first. While ARM holds a value other than
0, a write of a different value other than 0 is refused with BAD_VALUE and
changes nothing; a write of the same value is taken. The panel writes ARM = 0
first, then the new value after the line has settled, 100ms at the
earliest. An output that leaves the ARM goes to its rest at once, with no
slew.

STOP, a heartbeat that is not trusted, link silence and the failsafe zero
ARM whatever roles it named, and the whole bank goes to rest. The arm latch,
CLEAR and the frame that switches to ARMED are as in [Compatibility](#compatibility).

What the screens write:

| Screen | ARM |
| --- | --- |
| MOTOR & ESC, its PROGRAM included (the stick run) | 0x0002 |
| SERVO | 0x0004 |

A SWEEP, HOLD or RESUME of the SERVO page and a SERVO_SENSE capture need
the surfaces ARMED: under 0x0002 they are refused with NOT_ARMED. A KST
session takes no port while the bank is ARMED for any role.

The rules are `link_arm_value_ok()` and `link_control_write()` in
`shared/link/link_control.c`, `outputs_arm_roles()` in
`shared/outputs/outputs.c`, and `arming_request_arm_roles()` in
`shared/safety/arming.c`, under `test_link_pages`, `test_outputs`,
`test_safety_gate` and `test_arming`.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.18 | 4.18 | as above |
| 4.18 | 4.17 or older | the panel writes 0x0001 and the IOmcu switches its whole bank to ARMED, as before 4.18: ARM on the SERVO screen also drives the throttle channels at their rest, and ARM on MOTOR & ESC also drives the surfaces and a pulsing programming port |
| 4.17 or older | 4.18 | that panel writes 1, and every output is ARMED |

### A pulse no longer than its frame

From 4.16 every endpoint a PWM (pulse-width modulation) output renders fits
its frame. The longest pulse a frame carries is the period minus 1µs,
rounded down: the counter's last count at 1MHz, which leaves the pin low
for 1µs. The rule is `out_pwm_pulse_max()` in
`shared/outputs/out_pwm_map.c`.

| Rate | Period | Longest endpoint |
| ---: | ---: | ---: |
| 560Hz | 1785µs | 1784µs |
| 500Hz | 2000µs | 1999µs |
| 400Hz | 2500µs | 2499µs |
| 399Hz and below | 2506µs and more | 2500µs, CHAN_CFG's ceiling |

The check uses the rate at which the output runs: SERVO's register 0 for a
slot whose first channel is a surface while that register is not 0 and the
standard servo ports are the target, the slot's own OUTPUTS rate otherwise;
for the programming port `TARGET` names SERVO's register 0, or 50Hz while
that reads 0, and 50Hz for every other port
([The target's frame rate](#the-targets-frame-rate)). A channel is judged by the longer of
its two endpoints, so a reversed pair counts the same. PPM (pulse-position
modulation) and DShot slots are not judged: their drivers build their own
frames.

A write that would leave a longer endpoint is refused with BAD_VALUE and
changes nothing:

| Write | Refused when |
| --- | --- |
| CHAN_CFG (0x23) | an endpoint of a channel a PWM slot renders is longer than that slot's frame |
| OUTPUTS (0x22) | a PWM slot's rate is too fast for its channel's endpoints |
| BIND (0x30) `COMMIT` | the prepared CHAN_CFG page, judged with the prepared OUTPUTS page, breaks the rule; either page alone may break it |
| SERVO (0x29) register 0 | the rate would leave the target (a surface, or the target programming port with its `PWM` bit set) with an endpoint longer than its frame. 0 is judged as well with the standard servo ports as target: it sends each surface back to its slot's own rate |
| PROG (0x33) `TARGET` | the change leaves the standard servo ports while SERVO's register 0 is not 0, and a PWM slot back at its own OUTPUTS rate would have an endpoint longer than that frame |
| PROG (0x33) `PWM`, `MIN_US`, `MAX_US` | a port whose `PWM` bit is set after the write has an endpoint longer than the frame of that port's rate |

The checks are `outputs_pulse_check()`, `outputs_chan_cfg_pulse_check()`
and `outputs_slots_pulse_check()` in `shared/outputs/outputs_pages.c`, and
`prog_port_write()` in `shared/outputs/prog_port.c`, under `test_outputs`,
`test_servo_page` and `test_prog_port`.

A standard servo range of 1000 to 2000µs is accepted at 499Hz and refused at
500Hz and 560Hz. SERVO's rate applies to its target alone, so with a programming
port as target 560Hz is refused only while that port's pulse is on with an
endpoint over 1784µs; a bound PWM surface keeps its own rate and is not
judged.

At start the IOmcu restores CHAN_CFG and OUTPUTS from its flash. A
stored PWM slot whose channel has an endpoint longer than the frame of the
slot's own rate starts unbound: OUTPUTS reads driver 0 for it, as for a
stored slot on the ports' channels. SERVO's register 0 and PROG's `PWM` bits
are not kept and start at 0, so nothing else is judged at start.

The PWM driver (`firmware/iomcu/src/out_pwm.c`) clamps a level above
the frame's last count to that count. The page checks prevent such a value
from reaching it.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.16 | 4.16 | as above. The panel's SERVO screen keeps a pause of at least 1000µs between pulses (500µs for a heli servo) and raises the rate only after the narrower range landed, so with OUTPUTS as its target it asks for no refused combination. With a programming port as its target it writes only the port's range, and its rate is refused while a bound PWM surface has an endpoint longer than the frame; the screen then shows REFUSED. Before a write that switches a port's pulse on, the panel writes the port the range the screen names |
| 4.16 | 4.15 or older | the IOmcu takes a longer endpoint. Its PWM driver cuts the pulse to the frame's last count, 1784µs at 560Hz, while the page, the panel and the log show the endpoint written. The range the panel writes ahead of a pulse is taken as any range write |
| 4.15 or older | 4.16 | the SERVO screen behaves as above. A port's `PWM` write is refused while the port keeps a range from an earlier profile that does not fit the port rate; that panel reads PROG again and writes it again on its next pass, and the port renders no pulse until a command has written it a range that fits |

### The target's frame rate

From 4.19 SERVO's register 0 drives the PWM target alone, the output that
PROG's `TARGET` names for the servo tester:

| `TARGET` | Runs at SERVO's rate | Runs at its own rate |
| --- | --- | --- |
| 0, the standard servo ports | every PWM slot whose first channel is a surface | every other slot at its OUTPUTS rate; every programming port at 50Hz |
| n + 1, programming port n | port n's pin; 0 means 50Hz | every slot at its OUTPUTS rate; every other port at 50Hz |

A SERVO rate change therefore changes no throttle, other slot or other
port. A change of `TARGET` sets register 0 to 0: the new target starts at
its own rate, and the old one goes back to its own. The panel writes the
rate again with the next position.

The RP2350 runs both channels of a PWM slice from one clock divider and one
wrap register, so the two pins of one slice cannot run at two rates. The
rules that keep a slice at one rate:

- A slot pin shares no slice with a port pin ([The programming ports](#the-programming-ports)).
- With the standard servo ports as target, a rate that would put a surface
  and a slot at another rate on one slice is refused with BAD_VALUE, as
  since 4.1.
- A port whose pin shares its slice with another held port's pin takes a
  SERVO rate of 0 or 50Hz only; any other is refused with BAD_VALUE.
- While the target port runs at a rate other than 50Hz, a `PIN` write
  that moves another port onto the target's slice is refused with
  BAD_VALUE.

The rules are `servo_page_write()` in `shared/outputs/servo_page.c` and
`prog_port_write()` in `shared/outputs/prog_port.c`; the IOmcu binds
the rates in `ports_apply()` and `target_sync()` in
`firmware/iomcu/src/iomcu_pages.c`.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.19 | 4.19 | as above. The panel tracks `TARGET` on PROG: a change it reads or writes acknowledged counts as rate 0, and a `TARGET` write without an answer counts as an unknown rate until a rate write lands. The SERVO screen shows the rate as not sent until the next position carries it |
| 4.19 | 4.16 to 4.18 | the IOmcu runs every PWM surface and every programming port at SERVO's rate, whatever `TARGET` names, and keeps it across a `TARGET` change. The panel tracks no `TARGET` change below minor 19, and its SERVO screen says every PWM surface runs at the rate. With a programming port as target, the rate is refused while a bound PWM surface has an endpoint longer than the frame |
| 4.18 or older | 4.19 | the IOmcu sets the rate to 0 on a `TARGET` change, while the panel counts the rate it wrote last. The panel then counts a rate at least as fast as the one in force, the side on which no pulse is sent too wide for its frame, and writes the rate again with its next position |

`test_servo_page`, `test_prog_port`, `test_prog_link` and `test_link_pages`
hold the rate independent of the slots, a port target at 39, 40, 499, 500,
560 and 561Hz against the PWM range and its endpoints, a shared slice that
takes 0 and 50Hz and refuses 40, 300 and 560Hz, a target change while
ARMED, and the panel's tracking of a `TARGET` change.

### The board drawing

From 4.20 the IOmcu serves a drawing of its own board on ARTWORK
(0x26) and ART_DATA (0x27): the outline, the parts as flat shapes and every
pad with what it is. OUTPUTS draws the board from it to scale. Each board
carries its drawing in its IOmcu image; adding a board does not require
a change to the panel. The RP2350-CAN's drawing is 1,560 bytes in 26 blocks: 40 pads and
102 shapes on an outline of 51.00 × 21.00mm.

The payload is little-endian, in 0.01mm, with its origin at the top-left
corner of the outline seen from the component side, x along the pad rows.

| Part | Bytes | Fields |
| --- | --- | --- |
| header | 16 | version (1), pads (1 to 64), shapes (0 to 400, 16 bit), outline width and height, board colour and pad ring colour in RGB565, the outline's corner radius, the ring radius, the hole radius (below the ring radius), 0 |
| a pad | 8 | pad number (1 to 63, ascending), kind (1 ground, 2 a rail, 3 neither, 4 a GPIO), value (the GPIO number of a GPIO pad, a rail's voltage in 0.1V, else 0), flags (bit 0 a square ring), x and y of the center |
| a shape | 12 | kind (1 rectangle, 2 rounded rectangle, 3 disc, 4 line), the corner radius of a rounded rectangle or the width of a line (else 0), colour in RGB565, then four coordinates: left, top, width and height of a rectangle; center and radius of a disc; both ends of a line |

The longest payload is 5,328 bytes, 86 blocks. Every ring and shape
must lie inside the outline, and the length must equal the combined size of
the header, pads and shapes. Otherwise, the panel rejects the entire drawing
and uses SHAPE (0x25) instead. The layout is `LINK_DRAW_*` in
`shared/link/include/link_pages_artwork.h`; `link_drawing_parse()` in
`shared/link/link_drawing.c` is the panel's check.

The panel also refuses a drawing that disagrees with the board's other pages:
an outline other than SHAPE's, a pad that is not on SHAPE's grid, or a pad
whose kind or value differs from CATALOGUE (0x24) and PADS (0x28). CATALOGUE and PADS remain
the sources of pin information; the drawing supplies their positions.

The panel keeps a fetched drawing in its `boardart` flash partition under the
board ID, with every ARTWORK register from register 1 on. At link-up it reads
ARTWORK and shows the kept drawing only when all of them match: format,
outline, length, CRC and hash. Any other drawing for the same board ID is
fetched again, so an IOmcu flashed with a changed drawing is never shown
with the old one. A fetch checks the payload against the CRC and the hash
before it is shown or kept.

`tools/gen_board_drawing.py` writes the IOmcu's drawing,
`firmware/iomcu/src/board_drawing_rp2350_can.c`, from the configurator's
`configurator/drawings/panel.json`, and refuses a drawing the panel would
refuse. CI (continuous integration) runs it with `--check`.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.20 | 4.20 | as above |
| 4.20 | 4.19 or older | the panel does not read ARTWORK and draws the board from SHAPE. The log says `hardware 1 serves no board drawing (protocol 4.19); OUTPUTS draws its shape` |
| 4.19 or older | 4.20 | the panel reads seven ARTWORK registers, finds format 2 and fetches nothing: `no photograph from hardware 1: it describes a photograph that cannot be one`. A photograph it kept before still shows |

`test_link_drawing`, `test_board_drawing`, `test_link_artxfer`,
`test_art_fetch`, `test_art_store` and `test_picker_screen` hold the layout
at its limits (64 pads, 400 shapes, a ring touching the edge, one past each),
a truncated, malformed or wrongly checksummed payload, a hash that differs in
either half, a link lost at every transaction of a fetch, a kept drawing
under the same board ID with another hash, and a board the panel's build
does not know. `test/tools/test_gen_board_drawing.py` holds the generator to
the same rules.

### The logic analyser pages

From 4.43 the LA image (`rcbench-iomcu-la`, IDENTITY's capabilities
`LINK_CAP_LA_IMAGE` alone) serves LA_CTL (0x46) and LA_DATA (0x47). They
start a capture of the bench logic analyser (LA), report it, and carry it
to the panel ([The bench logic analyser](LogicAnalyser.md#the-la-image)).
The normal images have no LA code and refuse both pages with BAD_PAGE, as
any page they do not serve. The pages hold no capture. A capture source
does, behind the interface `la_src_t` in
`shared/outputs/include/la_page.h`; in the LA image that is the session
of `firmware/iomcu/src/la_hw.c` (`shared/outputs/la_page_run.c`). Pages
without a source read `IDLE`, clear `FLAGS` bit 0 and refuse ARM with
`NO_SOURCE`. The rules in code are `shared/outputs/la_page.c`; the
panel's side is `shared/outputs/la_xfer.c`.

LA_CTL, read. A 32-bit value takes two registers, the low word first.

| Register | Name | Meaning |
| --- | --- | --- |
| 0 | `STATE` | 0 `IDLE` nothing held or running, 1 `WAIT` running and waiting for the trigger, 2 `RUN` the trigger fired, 3 `DONE` a capture ended and is held |
| 1 | `SEQ` | the SEQ of the last command taken |
| 2 | `REF` | why the last command started nothing: 0 it started or had nothing to do, 1 `ARMED`, 2 `UPDATE`, 3 `NO_SOURCE`, 4 `RUNNING`, 5 `STAGED`, 6 `RANGE`, 7 `CONFIG`, 8 `NO_ROOM` |
| 3 | `CFG` | low byte the configuration check's refusal of the last ARM (`la_err_t`), high byte the GPIO it names, 0xFF none |
| 4 | `END` | why the capture held ended: 1 the buffer filled, 2 STOP, 3 the bank switched to ARMED, 4 the timeout, 5 a pin found driving |
| 5 | `FORMAT` | the layout LA_DATA serves: 1 edge (5 bytes an event), 2 wide edge (8 bytes), 3 raw at 4 bits a sample, 4 raw at 1 byte |
| 6 | `SPAN` | low byte the GPIO of state bit 0, high byte the span's width |
| 7, 8 | `MASK` | the selected pins' bits in a state |
| 9, 10 | `RATE` | raw mode the sample rate, edge mode the stamp clock, Hz |
| 11, 12 | `COUNT` | events or samples held |
| 13, 14 | `TRIG` | the event or sample of the trigger; 0xFFFFFFFF none |
| 15, 16 | `BYTES` | the capture's length, bytes |
| 17, 18 | `CRC` | CRC-32 over the bytes, as ZIP takes it (`la_crc32()` on the IOmcu, `base_crc32_small()` on the panel) |
| 19 | `BLOCKS` | blocks of 62 bytes |
| 20 | `GEN` | the capture's number: 1 more for every capture started, modulo 65536 |
| 21 | `FLAGS` | bit 0 a capture source, bit 1 the capture dropped a state, bit 2 a selected pin is one the bench holds |

`FORMAT`, `SPAN`, `MASK` and `RATE` describe the capture from its start.
`END`, `COUNT`, `BYTES`, `CRC` and `BLOCKS` read 0 until it is held. The
layouts are those of `protocols/la/include/la_fmt.h`, with event or sample
0 at byte 0 and a capacity of `COUNT`.

LA_CTL, write. Registers 0 to 3 are one frame, a command: the operation (1
ARM, 2 STOP, 3 CLEAR), its SEQ, for ARM `link_regs_crc()` of registers 4 to
19, and 0. A window that starts inside the frame or holds part of it is
refused with BAD_RANGE. Registers 4 to 19 stage the request of an ARM:

| Register | Staged |
| --- | --- |
| 4, 5 | the GPIOs of pins 0 to 3, a byte each, pin 0 in register 4's low byte; 0xFF none, and no pin after a 0xFF |
| 6 | low byte the mode (0 edge, 1 raw), high byte the pull (0 none, 1 up, 2 down) |
| 7, 8 | the raw sample rate asked for, Hz |
| 9 | low byte the trigger (0 none, 1 first edge, 2 level, 3 UART pattern), high byte its GPIO |
| 10 | low byte the level, high byte the share before the trigger, percent |
| 11, 12 | the timeout, ms |
| 13, 14 | the UART trigger's baud rate |
| 15 | bytes of the pattern, 0 to 8 |
| 16 to 19 | the pattern, 2 bytes a register, the first in the low byte |

A command whose SEQ is `SEQ` + 1 modulo 65536 is taken. The same SEQ with
the same operation is a repeat: acknowledged and not done again, so a
lost acknowledgement never arms twice. Any other SEQ, an unknown
operation or a register 3 other than 0 is refused with BAD_VALUE. A
command taken that starts nothing is acknowledged, and `REF` says why.

| Command | Rule |
| --- | --- |
| ARM | refused while the bank is ARMED or asked to arm (`ARMED`; in the LA image a non-zero ARM written to CONTROL since the last pass), while a firmware update session or an image on trial holds the IOmcu (`UPDATE`), without a source, while a capture runs (`RUNNING`), when register 2 is not the CRC of the staged registers (`STAGED`), for staged registers that cannot be a request (`RANGE`), when the configuration check refuses it (`CONFIG`, `CFG` names the refusal) and when no PIO block, state machine or DMA channel is free (`NO_ROOM`). Taken, it drops the capture held and names block 0 |
| STOP | ends a capture that waits or runs; the data is kept and `END` reads 2. With nothing running it does nothing |
| CLEAR | drops the capture held; refused while one runs (`RUNNING`) |

An ARM ends a capture that waits or runs in the pass that takes it, and
the data is kept: `END` reads 3. In the LA image CONTROL refuses every
non-zero ARM with NOT_ARMED, and that ARM still ends the capture. The LA
drives no pin, so the link's failsafe leaves a capture running.
A capture that ended reads `RUN` until its CRC-32 covers the data (the
session computes it in slices of 512 bytes a pass), then `DONE`.

LA_DATA. A write of register 0 names the block; registers 1 to 31 refuse
writes with READ_ONLY. The block number is refused with BUSY while no
capture is held and with BAD_VALUE at or past `BLOCKS`. A read gives the
block number and its 62 bytes, the low byte of a register first; the bytes
past the capture read 0. While no capture is held register 0 reads 0xFFFF
and the rest 0. The longest capture the pages carry is 65,535 blocks,
4,063,170 bytes; a longer one reads `BLOCKS` 0 and is not served.

The panel fetches a capture as it fetches the board drawing: it names a
block, reads the page in a READ and a READ_HELD, and places the block only
when register 0 is the block it named. A transaction not answered, or a
block with another number, is asked for again, up to 4 times in a row;
after that the fetch stops and carries on from the last good block when
the link is back. At the end the panel reads LA_CTL again and refuses a
capture whose `GEN`, `BYTES` or `CRC` changed. A capture that does not
match its CRC is fetched once more from block 0 and then refused. A block
takes 3 exchanges; the fetch's rate on the bench is not measured.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.43 or later | 4.43 or later | as above |
| 4.43 | 4.43, normal image | the IOmcu refuses both pages with BAD_PAGE; the panel sends them to an IOmcu that reports `LINK_CAP_LA_IMAGE` only |
| 4.43 | 4.42 or older | the IOmcu refuses both pages with BAD_PAGE |
| 4.42 or older | 4.43, LA image | the panel never reads or writes the pages; it sees an IOmcu with no output |

`test_la_page` holds the pages to these rules against a source in memory,
and `test_la_page_run` against the LA's session (`protocols/la/la_run.c`)
on a model of the pins and the engine.
`test_la_xfer` fetches a capture of 17 blocks through the link's own code
(`link_host`, `link_port`, the CAN frames, `link_dev`) with the request or
the reply of each exchange lost in turn, with frames lost at random, with a
link that stays lost, with a block changed on the way, with a CRC that
does not match, and with the capture replaced or cleared during the fetch.

### Boards with soldered pins

IDENTITY register 5 names the board an IOmcu image is built for. The image
is built per board (CMake `IOMCU_BOARD`), so the value is fixed in the
image.

| Value | Board | Image | Pins |
|---|---|---|---|
| 1 | RP2350-CAN module wired by hand | `rcbench-iomcu.*` | chosen on the panel |
| 2 | rbmod carrier: the same module on a carrier board | `rcbench-iomcu-rbmod.*` | soldered; each role on one pin |
| 3 | servo node with a Waveshare Core2350B (RP2350B) on its carrier | `rcbench-iomcu-rsn.*` | soldered; each role on one pin ([The servo node's Core2350B](#the-servo-nodes-core2350b)) |
| 4 | servo node(9x): an RP2354B soldered on its carrier | `rcbench-iomcu-rsn9.*` | soldered; each role on one pin ([The servo node(9x)](#the-servo-node9x)) |

The rbmod carrier's pins and connectors are in [The rbmod carrier](Carrier.md)
(`shared/outputs/out_board_rbmod.c`).

On board 2 the IOmcu holds every role to its pin:

- CATALOGUE lists the module's 26 header pins. The role pins are free; every
  other pin is reserved and refused to every page.
- OUTPUTS and BIND_OUT: a slot with a driver sits on J2-1 to J2-4
  (GPIO 1, 2, 4 or 5). A page with a driven slot on any other pin is refused
  with BAD_VALUE. A slot with driver NONE is not judged.
- PROG: each port's PIN is its own pin (port 0 GPIO 0, port 1 GPIO 13,
  port 2 GPIO 14, port 3 GPIO 15; J1 positions 4 to 1). With [BOARD](#board)
  at V1 they are GPIO 15, 0, 13 and 14. FUNC is NONE from every start; from 4.36
  it takes NONE or SERVO PWM, the servo tester's pulse
  ([Carrier: The programming port](Carrier.md#the-programming-port)). A
  PIN write of another pin, `LINK_PG_PIN_NONE` included, and a FUNC write
  of a DShot rate are refused with BAD_VALUE; a 4.35 or older carrier
  refuses SERVO PWM as well. SERVO PWM on the port on GPIO 0 is refused while
  J2-1 (GPIO 1, slice 0) carries a PWM slot, as on any board, and a PWM
  slot bound on that slice lets the port go first. An OUTPUTS write or a
  BIND commit that puts a PWM slot on a SERVO PWM port's slice is taken:
  the port goes back to FUNC NONE, its PWM bit to 0, and TARGET to 0 where
  it names the port. A port a KST or HITEC session holds does not go back,
  and such a write is refused with BAD_VALUE.
- SUPPLY TX and RX are GPIO 7 and GPIO 6, SENSE SDA and SCL GPIO 16 and
  GPIO 17, TONE's pin GPIO 22. A write of another pin is refused with
  BAD_VALUE. The other registers of the pages take their own rules.
- SENSE_MAP (since 4.33): the INA3221 at 0x40 is fitted, CH1 watches 0x31
  (servo rail B), CH2 0x30 (servo rail A) and CH3 0x32 (the programming
  ports' 5V). The write is merged into the map and judged whole: a map
  without bit 0 in `ENABLE` or with another `WATCH` on one of the three
  channels is refused with BAD_VALUE. Shunts, `FAST` and the parts at 0x41
  to 0x43 take the page's own rules.
- At boot each role starts on its pin, whatever the flash kept. A record a
  module's image wrote keeps its enables, ranges, rates and endpoints. A
  slot with a driver on a pin that is no servo output is cleared, and every
  port starts as NONE. The kept map gets bit 0 in `ENABLE` and the three
  `WATCH` values and is in force; a part whose three shunts are 0 gets
  100.0mΩ (1000) on each.

GPIO 21 is driven low from the first statement of `main()`; from the main
loop on the PROG_SUPPLY page (0x39, since 4.32) drives it, off until a KST
or Hitec session switches it on. M7's EN has a pull-down, so the
programming ports' supply is off while the IOmcu does not drive GPIO 21:
in reset, in BOOTSEL and unpowered. On the carrier the KST and Hitec ports
cycle this supply in place of the PD mini, and no port holds the SUPPLY
page.

The panel offers each IOmcu an image for its reported board. The release
panel carries the images of boards 1 and 2. If it has no image for a board, it offers no update,
and UPDATES reads `This panel has no IOmcu firmware for this board: install a panel release.`.

`test/host/test_board_fix.c` holds the carrier's catalogue against its
roles, each page's pins at the role pin and the pins either side of it, a
module's record put on the carrier's pins, the INA3221's map judged and
kept, and the image chosen per board.

#### BOARD

From 4.61 page 0x50 holds the version of the rbmod carrier. Board 2's normal
image serves it; its logic analyser image and every other board refuse it with
BAD_PAGE.

| Register | Name | Access | Holds |
| --- | --- | --- | --- |
| 0 | `REV` | read, write | 1 V1 (rev 1), 2 V2 (rev 2). Read back: the version in force |

A write is taken as a whole, and the values below are in force before its
answer:

| Written | Answer |
| --- | --- |
| the version in force | taken, nothing changes; the flash record is written again where its last save failed |
| the other version | taken: PROG port n (from 0) is J1 position 4 - n of that version, the ports' slew and endpoints and the watches 0x10 to 0x13 move to the port on the same GPIO, every port's FUNC is NONE, and the flash record is written with `order` 1 (V2) or 2 (V1) |
| the other version while ARMED or asked to arm, with a programming session or a receiver line on a port, with the PD mini's output or PROG 5V asked on, or during a firmware update | BUSY, nothing changes |
| any other value | BAD_VALUE, nothing changes |
| the other version, and the silicon does not give the ports their pins | BAD_VALUE. The version, the pins and the watches stay; PWM and TARGET of PROG are 0 |

The panel reads the page at each link-up before it reads PROG and SENSE_MAP,
and reads those two again after a change
([Carrier: V1 or V2](Carrier.md#v1-or-v2)).

<a id="the-remote-servo-node"></a>

### The servo node's Core2350B

Board 3 is the Waveshare Core2350B (RP2350B, 16MB flash) of the
servo node, image `rcbench-iomcu-rsn.*` (CMake `IOMCU_BOARD=rsn`, on the
default `PICO_BOARD` `pimoroni_pico_plus2_rp2350`: an RP2350B with 16MB
flash and the PSRAM (pseudo-static RAM) chip select on GPIO 47). One image
serves carriers with and without the port switches. The board has no CAN
controller: GPIO 8 to 12 are port switch enables, and the image starts no
XL2515 driver and no link transport.

| Signal | GPIO | In the catalogue |
|---|---|---|
| S1 to S9, the servo outputs | 16, 18, 20, 22, 24, 26, 28, 30, 32 (PWM slices 0 to 8, channel A) | free |
| IN1 to IN9, the receiver inputs | 17, 19, 21, 23, 25, 27, 29, 31, 33 | reserved |
| PD mini TX, RX | 34, 35 | free |
| UART to the ES3C28P, TX and RX | 0, 1 | reserved |
| RAIL_EN, the master rail switch | 2 | reserved |
| HEARTBEAT | 3 | reserved |
| SENSE SDA, SCL | 4, 5 | free |
| PORT_EN1 to PORT_EN9 | 6 to 14 | not listed |
| SW_FITTED strap | 15 | not listed |
| CRIT_N, the INA3221s' critical alert | 36 | not listed |
| LED | 39 | reserved |

On board 3 the IOmcu holds every role to its pin (`shared/outputs/out_board_rsn.c`):

- CATALOGUE lists the 27 pins of the table above that are listed. Header P1
  pin n is pad n, P2 pin n pad 16 + n, P3 pin n pad 32 + n, P4 pin n pad
  48 + n. A pin not listed is reserved. SHAPE, ARTWORK and PADS read 0: the
  pads sit on 4 edges.
- OUTPUTS and BIND_OUT: a slot with a driver sits on S1 to S9.
- PROG: a port's PIN is one of S1 to S9 or `LINK_PG_PIN_NONE`; FUNC is NONE,
  SERVO PWM or a DShot rate. Another PIN, an input pin among them, is
  refused with BAD_VALUE. Every port starts without a pin and on NONE.
- SUPPLY TX and RX are GPIO 34 and 35. A set point above 8400mV is refused
  with BAD_VALUE: the 9.1V clamp on the rail starts at 8.65V. The same
  ceiling holds for a programming port's ON (ESC_WIRE, KST, Hitec): the
  port's ON above 8400mV is refused, and ESC_WIRE refuses such an `ENTER`
  with RANGE.
- SENSE SDA and SCL are GPIO 4 and 5. An `ENABLE` with the AS5600 bit is
  refused with BAD_VALUE. TONE refuses every write with BAD_VALUE: no phase
  tap is fitted. PROG_SUPPLY has no switch and refuses ON with BAD_VALUE.
- SENSE_MAP: the INA3221s at 0x40, 0x41 and 0x42 are fitted, channel k (0
  to 8) watches output k + 1 (`WATCH` 0x01 to 0x08, 0x40 for S9), each on a
  shunt of 20.0mΩ (200). A map that differs in one of these is refused
  with BAD_VALUE; `FAST` and the part at 0x43 take the page's own rules. At
  boot the kept map is set so and in force.
- Each of the 9 channels gets a critical alert limit: 4000mA (80mV over
  20mΩ), or its SENSE_LIMIT where that is lower and not 0. The IOmcu
  writes the three limits and Mask/Enable with CEN (the alert latch) at
  every probe of a part and reads them back; a part that does not hold
  them stays offline. A changed limit sets the sensor bus up anew.

#### The chip's stepping

The node's outputs have no external pull-down: only an RP2350 A4 pad holds
low on its own pull-down (erratum E9 fixed). At boot, before any output is
restored, the board 3 IOmcu reads `rp2350_chip_version()` and
`rp2350_rom_version()` into IDENTITY registers 7 and 8. It takes the chip
with a revision of 3 or more and a ROM version of 4 or more. On any other
chip it drives nothing:

- RAIL_EN and PORT_EN1 to 9 stay low, and no output is bound: every output
  pad stays in its reset state;
- STATUS fault bit 8 is set from the start;
- ARM, SUPPLY ON, POWER's `RAIL` 1 and `PORT_WANT` bits, every write to KST,
  HITEC, ESC_WIRE and YGE_PROG, a PROG FUNC other than NONE, an OUTPUTS, OUTPUTS_HI,
  BIND_OUT or BIND_OUT_HI slot with a driver and a PASS `SOURCE` other than
  BENCH are refused with NOT_ARMED
  before their page sees them (`shared/link/link_gate.c`). Every OFF is
  taken.

The LED on GPIO 39 blinks 500ms on and 500ms off on an A4 chip, 100ms on
and 100ms off on a refused one.

#### The POWER page

POWER (0x43) drives the master rail switch on RAIL_EN and the 9 port
switches on PORT_EN1 to 9 (`shared/outputs/power_page.c`). The carrier
also ANDs RAIL_EN with the heartbeat's monostable and CRIT_N, so the rail
is off whenever the IOmcu does not run, the heartbeat stops or an INA3221
holds its critical alert.

- `RAIL` 1 and a new `PORT_WANT` bit are refused with NOT_ARMED without a
  live heartbeat or on a refused chip. `RAIL` 1 is refused with BUSY until
  all three INA3221s answer with their critical limits written. A port's
  output is a throttle when an OUTPUTS slot on its pin is DShot or
  bidirectional DShot, or renders a throttle channel, or when a programming port holds its pin as DSHOT150, DSHOT300
  or DSHOT600 or with a throttle channel, or when its PASS `SOURCE` is
  PASS-THROUGH and channel k is a throttle in CHAN_CFG. A new `PORT_WANT` bit for such a
  port, and `RAIL` 1 with such a bit kept, are refused with BAD_VALUE;
  without the switches `RAIL` 1 is refused with BAD_VALUE while any port
  is a throttle. `RAIL` above 1 and a bit past port 9 are refused with
  BAD_VALUE.
- A write that would switch on a port whose `BEC` bit is set is refused
  with BAD_VALUE: a new `PORT_WANT` bit with `RAIL` 1, or `RAIL` 1 with
  the bit kept; without the switches `RAIL` 1 while any `BEC` bit is set.
  A port that is on already stays on. That port has a source of its own,
  an ESC's BEC or a battery.
- `RAIL` 0 and a cleared `PORT_WANT` bit are always taken. A write that
  starts with `RAIL` 0 switches the rail off before anything else is
  judged: refused for another register, it returns the refusal with the
  rail off and `PORT_WANT` as it was. `RAIL` 0 keeps `PORT_WANT`. A taken
  `RAIL` 1 clears `TRIPPED`.
- `PORT_SET` and `PORT_CLR` (4.45, boards 3 and 4) change `PORT_WANT` bit
  by bit, so a writer does not read it first. Each is written alone, one
  register, or the write is refused with BAD_RANGE; a bit past port 9 is
  refused with BAD_VALUE. Both read 0. `PORT_SET` is taken as a write of
  `PORT_WANT` as it reads (a session's claimed bit included) with its bits
  added: every new bit meets the rules above and those of
  [Programming on the common rail](#programming-on-the-common-rail) and
  [POWER on board 4](#power-on-board-4), and a refusal of one refuses the
  whole write with the same code. `PORT_CLR` is always taken: the bits
  clear, a session's claimed bit cleared is the panel's OFF of that output,
  and a port held on for a session's write stays on until the write ends,
  as for any OFF. A `PORT_SET` with bits counts as a write that drives for
  the chip gate; `PORT_CLR` never does. `RAIL` 0 still switches every port
  off.
- A port that is on when its output becomes a throttle goes off in the
  write that makes it one (OUTPUTS, BIND, CHAN_CFG, PROG or PASS), before the
  next main-loop pass renders a frame: with the switches its `PORT_WANT`
  bit is cleared, without them `RAIL` goes to 0 and `PORT_WANT` stays.
  `TRIPPED` is not set. The output an ESC wire or YGE session holds as its
  target is no throttle while held
  ([Programming on the common rail](#programming-on-the-common-rail)).
- With the port switches (SW_FITTED low at boot, `FITTED` 0x1FF) `PORT_ON`
  is `PORT_WANT` while `RAIL` is 1. Without them (`FITTED` 0) every
  `PORT_ON` bit is `RAIL`, `PORT_WANT` is kept and reported, and PORT_EN1
  to 9 stay low.
- An error trips: CRIT_N low on a main-loop pass; a critical alert flag
  (CF1 to CF3) in a Mask/Enable read newer than the last one judged; a
  SENSE_LIMIT trip on channels 0 to 8 newer than the last one judged; a
  port read under half the PD mini's output voltage on 2 SENSE windows of
  50ms in a row, each closed wholly after the port came on. A trip sets its
  `TRIPPED` bits, clears `RAIL`, `PORT_ON` and `PORT_WANT`, and makes the
  bench SAFE with the arm latch set. Without the switches the
  thermal-shutdown check on every port finds the master switch's shutdown.
  Once the first window wholly after the change has closed, every later
  window counts, however long the port stays on. When the sensor bus is
  set up again (a changed critical limit), its windows are numbered from 0:
  the checks count from the new series' first window and each run starts
  anew.
- A lost heartbeat and the link failsafe clear `RAIL`, `PORT_ON` and
  `PORT_WANT`; a restart starts with them clear.
- The BEC check: with `RAIL` 0 and every port off, each SENSE window closed
  wholly after that sets port k's `BEC` bit at 500mV or more and clears it
  under. A port without a reading keeps its bit; with the rail or a port on,
  `BEC` keeps the last check.

#### POWER on board 4

On board 4, the servo node(9x), the page drives a rail controller in place
of the pins (`firmware/iomcu/src/iomcu_rsn9.c`,
`shared/rsn9/include/rsn9_rail.h`): `RAIL` asks it for the rail at `RAIL_MV`,
each `PORT_ON` bit for that port. The rules of registers 0 to 5 above
hold, with these differences:

- `RAIL` 1 needs no INA3221 answer first: the controller writes the
  critical limits (`CRIT_MA`, 4.0A a port by default) at each start and fails INA SETUP without
  them. `RAIL` 1 is refused with BAD_VALUE without port switches
  (SW_FITTED high, or none found by the port check), while a failed
  start-up test holds the controller, while a bench console test run is
  under way (`TEST RUNNING`), and while a failure that no `RAIL` 0 has
  cleared yet stands (a failed console test's); `REASON` then says why.
- A write that starts with `RAIL` 0 switches the rail off first, also when
  a later register refuses the write (READ_ONLY for registers 7 to 12,
  BAD_VALUE for `RAIL_MV`). That OFF reaches the controller also when
  `RAIL` already reads 0: with a lost heartbeat, the link failsafe and a
  STOP it ends a bench console test run with the rail off and clears a
  failure that does not hold.
- `FITTED` is 0x1FF with SW_FITTED low and 0 with it high until the port
  check has run, then the ports it found. `PORT_ON` is the ports the
  controller drives: a port comes on in RUN with RAIL at 2.7V or more.
- The controller's own failures trip the page with `TRIPPED` bit 12
  (`LINK_PW_TRIP_RAIL`), and a critical alert with bit 9 and the port's
  bit as well: `RAIL` 0, the bench SAFE with the arm latch set.
- `RAIL_MA` (15, from 4.49, read only) is the converter's output current
  limit in mA, the TPS55285's IOUT_LIMIT as the controller wrote it last.
  The controller sets it from the PD contract: (contract power − 3.9W) ×
  0.9 / 8.4V, with VIN × 3A in place of the contract when none is read,
  6350mA on a pack (no USB source attached), 500mA at least and 6350mA at
  most (`rsn9_ilim_ma()`, `shared/rsn9/rsn9_parts.c`), again at every PD
  poll. It reads 0 before the first write. A write to it is refused
  with READ_ONLY, also as part of a longer write. Nothing sets it from the
  link.
- `CRIT_MA` (16 to 24, port k at 16 + k, from 4.49) is each port's INA3221
  critical limit in force, mA. The INA3221s' alert line CRIT_N cuts the
  converter in hardware when a port's current passes its limit. Every
  start of the IOmcu sets 4000mA on every port; nothing is kept. A write
  takes 0 (back to 4000mA) or 100 to 4000mA, in any bank state, whole or
  not at all; any other value is refused with BAD_VALUE and a write past
  register 24 with BAD_RANGE. 100mA is 50 steps of the part's 40µV over
  the 20mΩ shunt (2mA a step). While the rail runs the controller writes a
  changed limit to the part within its next steps, one port a millisecond,
  and stops the rail with `REASON` INA SETUP when the part does not hold
  it; in any other state the next start writes every port's. A limit
  under the port's current trips as any critical alert. A programming
  session on a port reports that port's `CRIT_MA` as its current limit.
- The INA3221s' set-up is the controller's. SENSE reads their shunt and
  bus registers only, and the rail controller's transactions on I2C0 go
  through core 1's queue ahead of SENSE's
  ([Parts another master sets up](LinkSensors.md#parts-another-master-sets-up)).
- `BEC` is the controller's BEC check, not SENSE windows: every 50ms
  outside a start and its tests, each port whose PORT_EN has been low for
  20ms is read on its switched side (the INA3221 bus voltage, 8mV a
  step). 500mV or more sets its bit, a lower reading clears it, a silent
  part keeps it; a port on keeps its last bit. The controller switches a
  port on only with its bit clear and a reading taken since its PORT_EN
  last went low, whatever it is asked, so every port waits 20ms to 70ms
  after an OFF before it can come on again. A start, its tests and the
  port check clear every port's reading, so the first switch-on in RUN
  waits for one as well. A port whose read fails is not switched on. In
  RUN each INA3221 is read at least once a round, on its first channel
  when none of its ports is due, so a part with every port on is checked
  too. An INA3221 that fails 10 read rounds in a row (500ms), counted
  from the rail's entry into RUN, stops the rail with `REASON` `INA LOST` (26): every port off and
  `RAIL` 0, a trip like any other fault in RUN. A write that adds a
  `PORT_WANT` bit whose `BEC` bit is set, or `RAIL` 1 with the bit kept,
  is refused with BAD_VALUE. A write taken before the first reading after
  an OFF is not refused; the port stays off if that reading is 500mV or
  more. CONNECT, ESC wire's OPEN and a session's ON are refused as on
  board 3, with one exception. After a session's own OFF of the output it
  holds (its switch seen open), the session's next ON of that output
  waits instead of being refused: the output is switched on only after a
  reading taken since that OFF is under 500mV. The ON then runs the usual
  wait from that reading. Without such a reading within 3000ms of the
  OFF, the ON is refused, `REASON` reads `PORT STILL LIVE` (25), and the
  output stays off. `BEC` always shows the bit as read.
  A target whose input capacitance holds its port at 500mV or more for
  more than 3000ms after the session's OFF ends the session's power
  cycle this way: KST and Hitec report the supply not on in time, ESC
  wire and YGE end ENTER with the result SUPPLY. The ON of every session
  comes after its own minimum OFF time (KST 1000ms, Hitec the staged OFF
  time, ESC wire and YGE 250ms plus 50ms), and each session gives its
  supply 3000ms from its ON to read on. A Hitec OFF time under 100ms
  with a charge that needs nearly 3000ms to fall can end the cycle with
  the supply not on in time. A source on a port at the first start after the
  IOmcu starts fails the port check with `PORT SHORT`.
- Once the port check has found switches, `FITTED` and the page's own
  mask are the ports it found. A write that adds a `PORT_WANT` bit for
  another port is refused with BAD_VALUE, and so are CONNECT, ESC wire's
  OPEN and a session's ON on it. `REASON` reads `PORT NOT FOUND` (24)
  after a refused OPEN or ON. A refused CONNECT shows on the KST or Hitec
  page and leaves `REASON` as it is. A session's claimed `PORT_WANT` bit
  is not judged as a panel's new bit.
  A session's wait that ends refused leaves the controller's or the port
  check's reason in `REASON`.
- A programming session's supply is the rail through its output's switch
  ([Programming on board 4's rail](#programming-on-board-4s-rail)): while
  a session holds its output, a `RAIL_MV` write that changes the set point
  is refused with BUSY, and `PORT_WANT` bit k reads set as on board 3.

| Register | Name | Meaning |
| --- | --- | --- |
| 6 | `RAIL_MV` | the set point, 800 to 8400mV, 5000 at the start; another value is refused with BAD_VALUE. Taken while the rail runs, the converter moves to it at once |
| 7 | `STATE` | 0 OFF, 1 ACK, 2 RAMP, 3 F7, 4 F8, 5 F9A, 6 F9B, 7 PORTS, 8 RUN, 9 HOLD, 10 FAULT |
| 8 | `REASON` | the last failure (`rsn9_reason_t`, `rsn9_reason_name()`), kept until the next `RAIL` 1 is taken |
| 9 | `VIN_MV` | VIN, mV |
| 10 | `RAIL_V_MV` | RAIL as measured, mV |
| 11 | `HB_PAUSE` | the heartbeat pause of F8: bits 15 to 12 count the requests, bits 11 to 0 the pause, ms (300) |
| 12 | `CHECK` | bits 8 to 0 the ports whose switch the port check found; bit 9 the check has run; bit 10 the ports found differ from SW_FITTED; bit 11 every start-up test passed since the IOmcu started |

The first start after the IOmcu starts runs, at 5.0V and before any
port: F7 step 1, F8, F9a, F9b and the port check; every later start F7
step 1 only. A gate test or port check that fails holds the controller
until the IOmcu restarts.

The port check reads each port's INA3221 bus voltage, the switched side
of the port. With every PORT_EN low each port reads under 0.5V; a port at
0.5V or more is a switch that conducts with EN low (`PORT SHORT`). Then
one port at a time: EN high, 4ms later a reading over 80% of RAIL is a
switch, under it a missing or open one; EN low, 4ms later under 0.5V or
under 90% of the on reading (still falling) is off, else `PORT SHORT`.
The ports found are the only ones switched on, whatever SW_FITTED says.

F8 needs the display: the controller asks for a 300ms pause through
`HB_PAUSE`, and the servo node reads POWER every 10ms from a board 4,
holds HEARTBEAT low for the pause, 500ms at most, once per new count, and
drives it again after. The rail must be
under 1.0V within 251ms of the request: the monostable's 211ms, 20ms of
fall and 20ms for the link. While the controller is in F8 a lost heartbeat
does not clear `RAIL`; the controller fails NO HEARTBEAT when it does not
return within 800ms. The bank's outputs go off on the loss as on every
board, so an armed bench goes SAFE at the first rail start after a
restart.

No flash window opens while the controller starts, tests or retries: a
window takes RAIL_EN low and a test would read that as its own block. A
window while the rail runs takes RAIL_EN low (above); the controller
switches every port off, holds (`STATE` 9) and starts again every 100ms
with F7 step 1 before any port.

| Servo node | IOmcu | POWER |
| --- | --- | --- |
| 4.44 | board 4, 4.44 | 13 registers every 10ms; F8 runs |
| 4.44 | board 4, 4.43 or older | 6 registers; the IOmcu's image holds RAIL_EN low |
| 4.43 or older | board 4, 4.44 | 6 registers every 100ms; the pause request is not read, so F8 fails with F8 HEARTBEAT at the first start and holds the controller until the IOmcu restarts |
| 4.45 | board 3 or 4, 4.45 | the screen switches a port with `PORT_SET` and `PORT_CLR` |
| 4.45 | board 3 or 4, 4.44 or older | the screen reads `PORT_WANT` and writes it back with the port's bit changed |

`test/host/test_rsn9_rail.c` holds the controller and the port check to
these rules on a model of the board, `test/host/test_rsn9_rail_test.c`
the console test runs, `test/host/test_rsn9_power.c` the
registers, the trip and the refusals, and `test/host/test_node_srv_poll.c`
the servo node's pause and poll.

#### Throttle outputs on board 3

Every output driver runs on S1 to S9: SERVO PWM and MOTOR PWM on the PWM
slices, PPM, DShot150, DShot300, DShot600 and bidirectional DShot on PIO.
A throttle output follows the rules of [DShot](DShot.md) as on the other
boards: a frame every 1ms while ARMED for the throttle, the pin low at
rest, a bidirectional line released to its pull-up before the first frame
and between frames. SAFE, STOP, an error, the link failsafe (200ms of
silence) and a lost heartbeat (150ms) stop every DShot frame and PPM frame
and every PWM pulse in the pass that sees them; the pins rest low. A
bidirectional output's telemetry fills BENCH as on the bench, whichever
slot it is on, slot 9 on OUTPUTS_HI included.

The PIO blocks are placed by fixed rules (`shared/outputs/rsn_pio.c`), the
ones `tools/pio_budget.py` holds for board 3:

| Block | Takes |
|---|---|
| PIO0 | the PD mini UART (12 words, 2 state machines), MIRROR and CAPTURE; nothing else |
| PIO1, PIO2 | the PIO outputs and the one programming session's line; a line holds its block whole |

- Every block runs at GPIO base 16, set at boot before any program is
  loaded.
- An output goes into PIO2 first and into PIO1 once PIO2 is full: up to 8
  plain DShot or PPM outputs, 4 bidirectional ones (2 a block), or a mix
  of them in 8 state machines. An output that finds no block is refused
  with `WHY` SILICON (12).
- No output goes into the block of a session's line. A KST, ESC wire or
  Hitec line goes into PIO1 when PIO1 holds no output, else into PIO2 when
  PIO2 holds none; with an output in each block the session is refused. A
  Hitec D line with its precharge sampler goes into PIO2 when PIO2 holds
  no output, else into PIO1, and the sampler takes a state machine and 12
  words of the other block. During a session the outputs share the other
  block: 4 plain DShot, 2 bidirectional, or 1 bidirectional and 2 plain;
  beside the Hitec D sampler 3 plain or 1 bidirectional and 1 plain.
- At most 6 PPM outputs: 3 DMA channels are fixed (CAPTURE 2, the UART
  link's receive 1) and a PPM output takes 2 of the 16. The 7th is
  refused with SILICON.
- The placement works through the claims: before a driver binds, every
  free state machine of the blocks the use may not take is claimed, and
  after the bind those claims are let go. The drivers' own search (PIO2
  down to PIO0, a free state machine, or a free adjacent pair for
  bidirectional DShot) then finds only the blocks the rules allow.
- A plain DShot or PPM pad has its input enable cleared while its block
  drives it, on every board: CAPTURE sees none of its edges. A
  bidirectional pad keeps its input for the reply.

SENSE on board 3: the INA228 sits on J26, on the sensor bus of the three
INA3221. An INA228 address that a fitted INA3221 holds is refused with
BAD_VALUE: 0x40, 0x41 and 0x42 always, 0x43 when SENSE_MAP fits a fourth
part. The others up to 0x4F are taken, the MATEK I2C-INA-BM's 0x45 and
0x44 among them. The schedule reads the 9 channels and the
INA228 on the 400kHz bus every 1ms tick:

| Read | Without a FAST channel | With S1 as FAST |
|---|---|---|
| each channel's current | 111 or 112 a second (1000 / 9) | S1 1000 a second, each other 125 (1000 / 8) |
| each channel's bus voltage | 41 or 42 a second | 41 or 42 a second |
| INA228 CURRENT, VBUS | 500 a second each | 500 a second each |
| INA228 ENERGY, CHARGE | 50 a second each | 50 a second each |
| the longest tick's bus time | 570µs (228 clocks of 2.5µs) | 690µs (276 clocks) |

`test/host/test_board_fix_rsn.c` holds board 3's catalogue, roles, pages
and critical limits; `test/host/test_chip_gate.c` the stepping check and
the writes it refuses; `test/host/test_power_page.c` the POWER page, its
trips and the BEC check; `test/host/test_rsn_pio.c` the block placement
against a model of the 3 blocks, board 3's table of `tools/pio_budget.py`
and every order of up to 9 outputs with each session;
`test/host/test_rsn_throttle.c` the outputs on S1, S3, S5 and S9 at rest
on SAFE, STOP, an error, the failsafe and a lost heartbeat, BENCH from
S9's telemetry, the INA228's addresses and the schedule;
`test/host/test_out_dshot.c` a bidirectional line on S9 idling high
between frames and a plain pad's input off while its block drives it.

#### Programming on the common rail

On board 3 a KST, Hitec, ESC wire or YGE session runs on any of the 9 outputs.
Its servo's supply is the PD mini through the output's switch
(`shared/outputs/prog_rail.c`). The session's output is the one whose pin
its programming port holds, or the ESC wire line's pin. The servo's
programming voltage is the PD mini's set point, so it is the rail's
voltage for every port.

| Case | Without the port switches (`FITTED` 0) | With them (`FITTED` 0x1FF) |
| --- | --- | --- |
| the session's power cycle (KST 1000ms, classic Hitec entry 500ms) | `RAIL` 0 and 1: every servo on the rail cycles | `PORT_WANT` bit k only; `RAIL` and the other ports stay |
| CONNECT (KST ENTER and REBOOT from PWM, Hitec OPEN) while another channel is active | refused: KST BUSY, Hitec HELD | taken |
| a write that activates another channel while a session is open | refused with BUSY (below) | taken |
| a session voltage other than the PD mini's set point | the rail moves for every port; the other channels are OFF by the rule above | every other port's `PORT_WANT` bit is cleared before the PD mini moves; a new bit is refused with BUSY until the session lets go, then it needs the panel's 2s hold |
| a BEC found (any `BEC` bit) | CONNECT refused: KST BUSY, Hitec HELD, ESC wire OPEN HELD | the same |

- A channel is active while an OUTPUTS slot, or a programming port with a
  function other than NONE, is bound to its output's pin, or while its
  PASS `SOURCE` is PASS-THROUGH. A BENCH channel counts through its slot.
- Without the switches every other channel stays off for the whole
  session: from CONNECT (ESC wire OPEN) until the session lets go, a write
  that activates a channel on another output is refused with BUSY, judged
  at the write against the sessions as they stand then
  (`shared/outputs/rail_bind.c`). That is an OUTPUTS or OUTPUTS_HI write
  or a BIND commit that binds a driver on an output no slot drove (`WHY`
  6, a programming port), a PROG write that gives a port with a pin a
  function other than NONE or moves such a port to another output, and a
  PASS write that sets a `SOURCE` to PASS-THROUGH. A write that leaves
  the channels as they are or switches one off is taken. With the
  switches these writes follow their pages' own rules.
- The ports a session switches off for another voltage have their PASS
  `SOURCE` set to OFF, except a BENCH channel whose pin a slot holds. A
  channel comes back on PASS-THROUGH only with a new PASS write.
- One programming session at a time on the node: while a KST, Hitec or
  ESC wire session holds a port, CONNECT on every other port is refused
  (KST BUSY, Hitec HELD, ESC wire HELD). Each CONNECT is judged against
  the channels as they stand at its own frame: a PROG or OUTPUTS write
  earlier in the same batch of frames counts. ESC wire's OPEN is judged on its
  target's output before anything switches: refused with `NO_PIN` while a
  KST or Hitec session holds a port, with a BEC found, and without the
  switches while another channel is active.
- The session's OFF is always taken and leaves the PD mini as it is. Its
  ON is refused (KST result 32 `SUPPLY`, or 19 in a cycle's off time for
  the panel's OFF with nothing at fault beside it, Hitec `RESULT` 3) while
  `TRIPPED` stands (until the panel's `RAIL` 1 clears it), without a live
  heartbeat, on a refused chip, before the critical limits are held, on a
  throttle output (below for an ESC wire or YGE target), with a BEC found, without the switches while another
  channel is active, and after the panel's OFF (`RAIL` 0, `PORT_WANT`
  without the session's bit, or the SUPPLY page's OUTPUT 0) or a
  timed-out ON until the session lets go. A trip also ends the session's hold on the rail: no
  later ON of that session is taken.
- With the PD mini on at the session's voltage and another port on, the
  session's ON leaves the PD mini's voltage and the other ports as they
  are. Otherwise the PD mini is set to the session's voltage: off and on
  again while the session's output is off, and with the output on only to
  a voltage no higher than the one it runs at
  ([A programming port's supply](Safety.md#a-programming-ports-supply)).
- The current limit: while the PD mini powers a servo (the session's
  output on, or another port on at the session's voltage), the session's
  limit is applied only when it is lower than the PD mini's, and then for
  every port the PD mini feeds; a higher one is not applied. With nothing
  powered it is taken as asked.
- With the session's output off, its ON waits for the PD mini: the output
  (and without the switches the rail) is switched on only on fresh
  samples of the PD mini's output, taken after the ON (`SAMPLES`
  advanced; when the ON moved the PD mini, the first sample after it is
  not counted). Each counts with the PD mini online, read on, its set
  point asked and read back at the session's voltage, and its output from
  300mV under to 150mV over it. One such sample switches the output on
  when the ON did not move the PD mini; when it did, 2 or more in a row
  spanning 100ms. A sample out of that band, or no sample for 250ms,
  starts the window anew. Every rule above is judged again at each pass
  of the wait and before the output is switched on, so every OFF that
  stands ends the wait: `RAIL` 0, `PORT_WANT` without the session's bit,
  the SUPPLY page's OUTPUT 0 (also while the PD mini stays on for a
  running write), a trip, a lost heartbeat and the session's own OFF.
  Not so within 2500ms: the PD mini is switched off when the ON moved it,
  the output stays off, and the session's ON stands refused. While it
  waits the session's supply reads asked on, neither on nor off. Each
  session times what depends on the servo's power from the pass its
  supply first reads on: a Hitec POWER starts its listen then (on board 3
  only; elsewhere at the ON), a KST cycle its 1000ms wait, ESC wire its
  entry. Their own supply timeouts of 3000ms bound the whole wait; a
  Hitec POWER whose supply is asked off before it reads on, or does not
  read on within 3000ms, asks it off and ends with `RESULT` 3.
- A session ON from `RAIL` 0 clears the other `PORT_WANT` bits: the other
  ports come on with the panel's own write only.
- While a session holds its output, a panel write that would switch that
  output on is refused with BUSY. A write that starts with `RAIL` 0 is
  still taken for `RAIL`. With the switches, `PORT_WANT` bit k is the
  session's while it holds output k: it reads set, a write's bit k never
  switches the output on, and a write without it is the panel's OFF of
  that output, as `RAIL` 0 is.
- The panel's OFF (`RAIL` 0, or `PORT_WANT` without the session's bit)
  reads in the registers at once and switches every other port off at
  once. It stands as the session's OFF however the rest of the write is
  answered, also in the session's own off time, and ends a waiting ON:
  the session's ON is refused and it ends with result `SUPPLY`. While the session writes to its device's memory (a KST WRITE,
  RESTORE or RELEASE, a Hitec write and its 150ms tail, an ESC wire write,
  a YGE write from its first frame to the end of its read after, as for
  the SUPPLY page), the session's output stays on and `PORT_ON` shows it, until the
  write ends and 10000ms after the OFF at most. From that OFF the
  session's own ON is refused until it lets go.
- A lost heartbeat, the link failsafe and a trip are not held: the
  rail and every port go off in that pass, the write is cut, and the
  servo holds the frames written before the cut. A KST session ends in
  PWM with result `ABORTED`, and the next CONNECT reads the servo before
  anything else.
- An ESC wire or YGE target output that the session holds is no throttle
  to the session's rules, to the panel's POWER writes or to the per-pass
  throttle hold: the session holds its generator, so no throttle pulse
  reaches it. Its target is a throttle by its binding (ESC wire takes a
  THROTTLE slot only), so without this exception every switched ENTER
  would end with result `SUPPLY`. From the pass in which the session
  lets go, the output is a throttle again. Every other throttle output
  keeps the rules. The target is the session's own: the ESC wire target's
  pin from OPEN until the page is free again (STOPPING and `NOT_BACK`
  included, while the line holds no pin), or the pin of the port YGE_PROG
  holds. A pin another page asks for meanwhile, such as a refused KST
  ENTER's, moves neither the exclusion nor the session's output. Board 4
  finds the session's output the same way.

`test/host/test_prog_rail.c` holds the rules; `test_prog_rail_kst.c` and
`test_prog_rail_hitec.c` run a KST and a Hitec session on them with and
without the switches, `test_prog_rail_esc.c` and `test_prog_rail_yge.c`
an ESC wire and a YGE session on a throttle output; `test_prog_rail_off.c` puts each OFF against a
waiting ON; `test_rail_bind.c` puts each activating write before, during
and after a session, and a throttle bind against a powered port.

#### Programming on board 4's rail

On board 4 a KST, Hitec, ESC wire or YGE session's supply is the rail
controller's converter through the output's switch
(`shared/rsn9/rsn9_prog.c`, `firmware/iomcu/src/iomcu_rsn9.c`). The
session's output is found as on board 3. Every rule of
[Programming on the common rail](#programming-on-the-common-rail) holds
with the converter in the PD mini's place:

| Board 3 | Board 4 |
| --- | --- |
| the PD mini's set point | `RAIL_MV`, the converter's set point; the session's voltage is clamped to 800mV .. 8400mV, and the controller clamps REF to 063Fh (F13) |
| the PD mini on, `RAIL` 1 | `RAIL` 1: the controller runs |
| port k's switch | `PORT_WANT` bit k, which drives the controller's port enable |
| fresh samples of the PD mini's output (`SAMPLES`) | the controller's RAIL readings, one each 1ms step |
| a sample in the band: the PD mini online, read on, its set point asked and read back | the controller in RUN, its set point asked and written to REF (read back, F13), RAIL from 300mV under to 150mV over the voltage |
| the PD mini switched off after a wait that moved it | `RAIL` 0 |
| the session's current limit | not applied: the converter's IOUT_LIMIT and the port's INA3221 critical limit (4.0A) stand; the session's view reports 4000mA |
| the PD mini's input voltage (the 1.0V headroom rule) | not reported: the buck-boost converter needs no headroom |

- A session's ON from `RAIL` 0 sets `RAIL` 1 with every other port off:
  the controller runs its start, on the first start after the IOmcu
  starts with every start-up test (F7 step 1, F8, F9a, F9b, the port
  check), and the output comes on only once RAIL reads the voltage for
  100ms in RUN. On the board model of `test/host/rsn9_fake.h` that is
  616ms from the ON for a first start and 128ms for a later one; not
  measured on hardware. The wait ends refused at 2500ms, as on board 3,
  under the sessions' own 3000ms supply timeouts.
- The ON is also refused while the controller cannot start: no port
  switches, a failed start-up test that holds it, a bench console test
  run, a failure that no `RAIL` 0 has cleared. `REASON` then keeps the
  controller's reason, as for a refused `RAIL` 1. The session's supply
  reads latched before it asks, so ESC wire and YGE refuse ENTER with
  `SUPPLY_OFF`.
- The SUPPLY page's OUTPUT 0 that the session holds is the panel's OFF of
  the session's output: it waits for a running write as `PORT_WANT`
  without bit k does, and the session's ON stands refused until it lets
  go.
- During F8 the controller pauses the heartbeat itself: a waiting ON is
  judged with the heartbeat taken as live, as the page is. When F8 ends
  without it, the page and the session go off.
- In the F8 of a start that the holding session's own ON began, the
  session's page (KST, Hitec, ESC wire, YGE) is stepped with the heartbeat
  taken as live and without the heartbeat's stop edge, so ENTER outlives
  the 300ms pause. The link failsafe stops it at once, as always. A STOP
  or a heartbeat lost in that F8 cannot be told from the pause on the
  IOmcu, so it reaches the session when F8 ends: at most 800ms after the
  pause began (the 300ms pause and up to 500ms for the heartbeat to
  return), else the controller fails NO HEARTBEAT and the page goes off.
  The rail is under 1.0V for that whole F8 (the gate blocks it), so
  nothing is powered in that window. A heartbeat lost outside that F8
  stops the session at once.
- The panel's `RAIL` 0 during a session's write reaches the controller
  when the write hold ends (10000ms after the OFF at most): the converter
  and the session's output stay on until then, every other port goes off
  at once.
- A failure while the session's rail runs trips the page as any
  controller failure does: every port off, the bench SAFE, and no ON of
  that session until it lets go and the panel's `RAIL` 1 clears
  `TRIPPED`. The write hold does not defer it: `INA LOST` during a write
  ends the write, since a silent INA3221 has lost its port's overcurrent
  stop. The servo may need the write repeated.

`test/host/test_rsn9_prog.c` holds these rules on the controller and the
board model; `test_rsn9_prog_esc.c` and `test_rsn9_prog_yge.c` run an
ESC wire and a YGE session on them.

#### The PASS and PASS_STAT pages

PASS (0x41) sets each of the node's 9 channels' output source and reports
the pulses the capture measures; PASS_STAT (0x42) holds the counts
(`shared/outputs/pass_page.c`, the decoder in `protocols/passthru`).
Board 3 serves them from 4.41, board 4 from 4.46. Channel k is servo
output S(k + 1) and its receiver input IN(k + 1). The capture's pins come
in 9 pairs, an output on GPIO 16 + 2j and its input on GPIO 17 + 2j; each
board puts every channel on one pair, in its own order:

| Board | S1 to S9, output GPIO | IN1 to IN9, input GPIO |
| --- | --- | --- |
| 3, the Core2350B | 16, 18, 20, 22, 24, 26, 28, 30, 32 | 17, 19, 21, 23, 25, 27, 29, 31, 33 |
| 4, the servo node(9x) | 20, 16, 18, 24, 22, 26, 28, 30, 32 | 21, 17, 19, 25, 23, 27, 29, 31, 33 |

On board 4 the receiver inputs reach the RP2354B through the carrier's
buffers. The order is the board's OUTBIND table (`out[]` of
`shared/outputs/out_board_rsn.c` and `out_board_rsn9.c`); a table whose
pins are no permutation of the 9 pairs leaves PASS-THROUGH refused and
`FLAGS` bit 3 set (`pass_page_outs()`). Every rule below holds on both
boards alike.

Two PIO (programmable input/output) programs run in PIO0 from boot,
before any output slot binds. MIRROR copies each input to its output
every cycle (6.7ns at 150MHz): an edge reaches the output pad 2 to 3
cycles, 13.3 to 20ns, after it reaches the input pin, before the
carrier's input buffer and output resistor, whose delays are not known.
CAPTURE pushes the state of all 18 pins on every change; two chained DMA
(direct memory access) channels write each state and the 1µs timer into a
64KiB ring of 8192 events, which the main loop drains every pass.

| `SOURCE` | Output pad | Output |
| --- | --- | --- |
| 1 PASS-THROUGH | PIO0 (MIRROR) while the bank is armed for channel k's role; driven low otherwise and while SAFE | the receiver's pulse |
| 2 BENCH | the output slot bound on the pin, if any | the bank's output, as on the bench |
| 0 OFF | driven low | nothing |

- Board 3 starts with BENCH on every channel. Board 4 (the servo node(9x), from 4.49)
  starts with PASS-THROUGH on every channel whose output pin no kept
  OUTPUTS slot and no programming port holds, once those are restored
  (`thru_default()`); a held channel starts with BENCH. Without the
  capture (`FLAGS` bit 3) every channel stays BENCH. The bank is SAFE at
  the start, so no pad is MIRROR's before an ARM for the channel's role.
  `SOURCE` is not kept across a restart.
- A write that changes a `SOURCE` while the bank is ARMED is refused with
  BUSY; a write of the `SOURCE`s in force is taken. Values above 2 are
  refused with BAD_VALUE. A write is taken whole or not at all.
- OFF and PASS-THROUGH hold the output pin: from BENCH to either is
  refused with BUSY while an output slot, a programming port, the supply,
  the sensor bus, the phase tap or the ESC wire holds it, and an OUTPUTS
  or PROG write naming a held pin is refused as for a reserved pin. A
  programming port counts from its PIN write on, a SERVO PWM port bound
  before its session included.
- Every main-loop pass sets each held pad again, MIRROR's or low, so a pad
  another driver touched meanwhile is back within one pass.
- Without the port switches (POWER `FITTED` 0) a `SOURCE` moving to
  PASS-THROUGH is refused with BUSY while a programming session is open
  ([Programming on the common rail](#programming-on-the-common-rail)).
- PASS-THROUGH is refused with BAD_VALUE when the capture does not run
  (`FLAGS` bit 3). On a chip before the A4 stepping nothing starts and
  every `SOURCE` other than BENCH is refused with NOT_ARMED.
- Channel k's role is channel k's in CHAN_CFG. With surfaces armed
  alone (ARM 0x0004) a throttle channel on PASS-THROUGH stays low, and a
  surface channel with throttles armed alone (ARM 0x0002). A role
  disarmed, or a role changed to one not armed, takes the channel's pad
  low on the next main-loop pass.
- A PASS-THROUGH pad goes low on the main-loop pass that sees SAFE: a
  STOP, the failsafe, a lost heartbeat and every error. A throttle channel
  on PASS-THROUGH passes the receiver's throttle pulse; a lost receiver
  signal leaves the output low and the ESC's own failsafe acts.
- The capture runs in every state, SAFE included.

The decoder's rules, on every input and output pin:

| Figure | Rule |
| --- | --- |
| pulse width | fall stamp less rise stamp, 1µs resolution |
| glitch | a high under 400µs or over 2600µs: counted, not taken as a pulse |
| frame period | rise to rise of two pulses taken; a period over 1s is not learnt |
| missed frames | a gap over 1.5 periods counts round(gap / period) - 1; two such gaps in a row within 1/8 of each other are a new rate, the second counting nothing |
| lost signal | no pulse for 3 periods or 100ms, whichever is longer: the width and the period read 0, and the gap that ends the loss counts no missed frame |

A bidirectional DShot output is not decoded: its own receiver reads the
line, and `OUT_US` reads 0. A plain DShot output's highs are glitches.

The figures are published in windows of 50ms. `WINDOW` counts the windows
modulo 65536; `IN_US`, `OUT_US`, `LOST`, `GLITCH` and PASS_STAT are those
of the last window closed. `FLAGS` says what made its figures not known,
a measurement gap and not an error:

| Bit | Meaning |
| ---: | --- |
| 0 | the DMA lapped the ring: the reader dropped what was in it, kept the figures from before that drain, and started again at the newest state |
| 1 | a programming session was open: KST or Hitec on a programming port, or ESC wire on a programming port or an output slot; its line's edges flood the ring |
| 2 | CAPTURE's FIFO was full and dropped a state: handled as a lap, the drain undone and the decoder restarted, so no pulse is paired across the gap |
| 3 | the capture does not run; every figure reads 0 |

The ring holds 42ms, the longest flash window, below 195,000 events/s.
`tools/pio_budget.py` lists the output mixes above it.

PASS_STAT: `MISSED` saturates at 65535, `FRAMES` counts modulo 65536 and
`GLITCHES` (all inputs) saturates at 65535. A write of 1 to `RESET` takes
the decoder's counts as the new zero at once; 0 is taken and does
nothing; above 1 is refused with BAD_VALUE. `PERIOD` is no count and stays.

`test/host/test_pass_page.c` holds the pages,
`test/host/test_pass_page_rsn9.c` board 4's channel order, its figures
and pads, `test/host/test_pass_decode.c` the decoder, `test/host/test_pass_ring.c`
the ring and its lap, and `test/host/test_pass_pio.c` both PIO programs in
a model of the state machine, end to end into the decoder.

<a id="the-rsn9-carrier"></a>

### The servo node(9x)

Board 4 is the servo node(9x): an RP2354B (the RP2350B die with a 2MB
W25Q16JV flash in the QFN-80 package, no PSRAM) soldered on its
carrier, image `rcbench-iomcu-rsn9.*` (CMake
`IOMCU_BOARD=rsn9`, board header `firmware/iomcu/boards/rcbench_rsn9.h`,
partition table `firmware/iomcu/partitions-rsn9.json`). The pins are in
`shared/outputs/include/rsn9_pins.h` and the catalogue in
`shared/outputs/out_board_rsn9.c`; the source is the servo node(9x) integration
notes, section 10.1, rules F1 to F13.

| Signal | GPIO | In the catalogue |
|---|---|---|
| S1 to S9, the servo outputs | 20, 16, 18, 24, 22, 26, 28, 30, 32 (PWM slices 2, 0, 1, 4, 3, 5, 6, 7, 8, channel A) | free, pad 1 to 9 |
| IN1 to IN9, the receiver inputs | one GPIO above each output | reserved, pad 1 to 9 |
| I2C0 SCL, SDA: INA3221 0x40 to 0x42, HUSB238 0x08, J826 | 1, 4 | free, pad 2 and 3 (J826 pins) |
| UART0 TX, RX to the ES3C28P (UART aux function) | 2, 3 | not listed |
| PORT_EN1 to PORT_EN9 | 5, 7, 8, 9, 10, 11, 12, 13, 14 | not listed |
| CRIT_N | 6 | not listed |
| LED_STATUS, active high | 15 | not listed |
| I2C1 SDA, SCL: TPS55285 0x75 | 34, 39 | not listed |
| RAIL_EN | 35 | not listed |
| TPS_INT_N | 36 | not listed |
| HB_MCU, HEARTBEAT through 22kΩ | 37 | not listed |
| VIN_SENSE (ADC input 2), RAIL_SENSE (ADC input 6) | 42, 46 | not listed |
| SW_FITTED, low with the port switches fitted | 47 | not listed |
| not connected | 0, 38, 40, 41, 43, 44, 45 | not listed |

- CATALOGUE lists the 18 servo outputs and receiver inputs and the sensor
  bus, 20 pins. The pad of a channel is the number printed beside both
  headers, so S3 and IN3 are both pad 3; SCL and SDA carry their J826 pin
  numbers, 2 and 3. Every pin not listed is reserved. SHAPE, ARTWORK and
  PADS read 0.
- OUTPUTS and BIND_OUT: a slot with a driver sits on S1 to S9. PROG: a
  port's PIN is one of S1 to S9 or `LINK_PG_PIN_NONE`.
- SENSE is on I2C0, SDA GPIO 4 and SCL GPIO 1, one I2C block's pair; a
  SENSE write of other pins is refused with BAD_VALUE. SENSE_MAP holds the
  three INA3221s at 0x40 to 0x42 fitted, channel c watching S(c + 1), 20mΩ
  shunts, read only: SENSE reads their shunt and bus registers and writes
  nothing to them. The J826 module's INA228 is SENSE's
  ([Parts another master sets up](LinkSensors.md#parts-another-master-sets-up)).
- The image reserves every GPIO but S1 to S9 and GPIO 4 and GPIO 1 at boot
  (`RSN9_RESERVED_MASK`, the catalogue's mask). SENSE's pins are judged
  against that set, so the stored SENSE and SENSE_MAP are taken at boot and
  SENSE_WIN_A and SENSE_WIN_B fill from the first window.
- SUPPLY and TONE hold no pin (`OUTBIND_NO_GPIO`): the HUSB238 and the
  TPS55285 belong to the rail. A write of a pin is refused with
  BAD_VALUE.
- The PIO blocks run at GPIO base 16, as on board 3, and an output on PIO
  goes into PIO1 or PIO2 (`shared/outputs/include/rsn_pio.h`). PIO0 holds MIRROR
  and CAPTURE alone, 6 of its 32 words and 2 of its 4 state machines: no
  PD mini UART. Its 2 free state machines take nothing, as every bind of
  an output or a line claims them first. The fixed DMA channels are
  board 3's 3 (CAPTURE 2, the UART link's receive 1); the VIN and RAIL
  sampler reads the ADC FIFO from its interrupt and takes none. The
  outputs, sessions and PPM limit of
  [Throttle outputs on board 3](#throttle-outputs-on-board-3) hold
  unchanged; `tools/pio_budget.py --board 4` holds them.
- PASS and PASS_STAT (4.46): the pass-through of board 3 on the pairs of
  [The PASS and PASS_STAT pages](#the-pass-and-pass_stat-pages), its 64KiB
  rings in SRAM. The image runs from SRAM: its DMA rings sit at the top of
  the 512KiB, from 0x2006C000, and from the end of its `.bss` to them
  15,840 bytes stay free (board 3: 38,940;
  [Performance: IOmcu SRAM](Performance.md#iomcu-sram)). The servo node(9x) console
  image leaves the pass-through out: with the console's code the rings
  overflow SRAM by 8,396 bytes, and that image refuses PASS and PASS_STAT
  with BAD_PAGE.
- The link runs on UART0 at 1Mbaud, TX GPIO 2 and RX GPIO 3, through the
  UART aux function. The heartbeat is GPIO 37.
- The chip's stepping is judged as on board 3: before A4 nothing is driven,
  and STATUS carries the fault bit.

The image sets the pads at the first statement of `main()`
(`firmware/iomcu/src/iomcu_rsn9_hw.c`):

| Rule | Pads |
|---|---|
| F2 | GPIO 42 and 46 analogue: no pulls, input buffer off |
| F3 | CRIT_N's pull-down on. GPIO 37's pull-down on while UART0 is silent (no frame yet, or none for 200ms), off while the link runs |
| F4 | no pulls on GPIO 1, 4, 34, 39 and 36 |
| F5 | 12mA on GPIO 1, 4, 34 and 39 |
| F12 | 12mA on S1 to S9 |
| other | RAIL_EN and PORT_EN1 to 9 outputs, low; SW_FITTED an input with its pull-up; the pins not connected inputs with their pull-downs |

The VIN and RAIL sampler (F1). The ADC converts VIN_SENSE and RAIL_SENSE
in round robin at 20,000 conversions a second, one pair every 100µs. Its
FIFO interrupt, at the highest priority on core 0, reads each pair.
VIN = count × 3.31V / 4096 × 37.7 / 4.7 and RAIL = count × 3.31V / 4096 ×
133 / 33. A VIN under 8.0V (count under 1235) or a RAIL over 9.0V (count
over 2763, F13) while the rail is on takes RAIL_EN low in the interrupt and
latches the cut until the rail enable is set low. From the conversion to
RAIL_EN low: at most 200µs plus the interrupt's entry. Before every flash
window, which holds interrupts off for up to 42ms, RAIL_EN goes low while
the rail is on.

The rail enable takes RAIL_EN high only on an A4 chip, with the sampler
running, the watchdog enabled (F10), no cut latched, VIN at 8.0V or more
and RAIL at 9.0V or less, and answers whether it did. The rail controller
runs from POWER ([POWER on board 4](#power-on-board-4)). The bench console
build of this board enables the watchdog as the released image does.

Current limitations:

- The counts take ADC_AVDD as 3.31V, the typical of 3.16V to 3.42V. With
  ADC_AVDD at its ends the 8.0V cutoff falls between 7.64V and 8.27V of
  VIN; the divider's 1% resistors add ±1.5%. Not measured on hardware. The
  bench console's `rsn9 adc avdd` sets the measured ADC_AVDD until the
  next restart ([Bring-up of the servo node(9x)](BenchConsole.md#bring-up-of-the-servo-node9x)).

`test/host/test_board_fix_rsn9.c` holds the board's entry, the catalogue,
the slices, the port enable table, the pages' pins, the counts of the
cutoffs and the heartbeat pull-down's rule.

#### The USB status line

The servo node(9x) image prints one status line of key=value pairs on its USB port
(`shared/rsn9/include/rsn9_kv.h`, `firmware/iomcu/src/iomcu_report.c`), for a
program such as the Android app to read:

- every 500ms while a USB host has the port open (`stdio_usb_connected()`),
  and at once when it opens the port;
- only when the USB transmit buffer (2048 bytes) has room for the whole
  line in that pass. A line without room is dropped, so the write never waits for
  a host that does not read;
- output only: the image reads nothing from USB.

The console image prints the same line on `rsn9 status kv`
([Bring-up of the servo node(9x)](BenchConsole.md#bring-up-of-the-servo-node9x)).

```text
rsn9 kv v=1 state=RUN reason=0 kept=0 latch=0 ask=1 set_mv=5000 vin_mv=12000 rail_mv=4990 en=1 cut=0 on=1 want=1 fit=1FF bec=0 trip=0 hb=1 crit=1 tint=1 swf=1 chk=1 rst=0
```

The keys come in this order, one space between pairs. Values are
decimal; `cut`, `on`, `want`, `fit`, `bec` and `trip` are hexadecimal
without a prefix. The longest line is 196 characters, 198 bytes with the
CR LF the USB port ends it with (197 with the console's LF).

| Key | Value |
|---|---|
| `v` | the line's version, 1 |
| `state` | the controller's state: OFF, ACK, RAMP, F7, F8, F9A, F9B, PORTS, RUN, HOLD, FAULT |
| `reason` | the controller's last failure, as POWER `REASON` numbers it (0 none, 1 to 26) |
| `kept` | the failure `REASON` keeps until the next `RAIL` 1 is taken |
| `latch` | 1: a start-up test failed; held until the IOmcu restarts |
| `ask` | 1: the POWER page asks for the rail |
| `set_mv` | the set point, mV |
| `vin_mv` | VIN, mV |
| `rail_mv` | RAIL as measured, mV |
| `en` | RAIL_EN's level, 1 high |
| `cut` | the sampler's latched cuts |
| `on` | POWER `PORT_ON`: bit k is port k+1 |
| `want` | POWER `PORT_WANT` |
| `fit` | POWER `FITTED` |
| `bec` | POWER `BEC` |
| `trip` | POWER `TRIPPED` |
| `hb` | 1: the display's heartbeat runs |
| `crit` | CRIT_N's level, 1 high (no critical alert) |
| `tint` | TPS_INT_N's level, 1 high (no converter fault) |
| `swf` | 1: SW_FITTED reads the port switches fitted |
| `chk` | 1: the port check has run to its end |
| `rst` | starts from HOLD since the IOmcu started |

A reader takes whole lines only, ended by LF: `rsn9_kv_parse()` reads up
to the first CR, LF or 0, refuses another version, a missing or misplaced
key and a value out of range, and ignores pairs after `rst`, of any
length. A line cut inside the digits of `rst` is not
seen as cut. `test/host/test_rsn9_kv.c` holds the line's round trip, its
length and the 500ms pace.

### Refused frames

From 4.21 the IOmcu counts the CAN frames it receives and refuses to
decode, and publishes the count in STATUS (0x01) registers 8 and 9
(`LINK_ST_REFUSED_LO` and `LINK_ST_REFUSED_HI`), low half first. A frame is
refused at one of two steps, on the UART at one of three:

| Step | Refused | Code |
| --- | --- | --- |
| receive buffer | an 11-bit identifier, a remote frame (RTR, remote transmission request), a DLC (data length code) above 8 | `mcp2515_recv_next()` in `shared/can/mcp2515.c` |
| link decode | an unknown op, a count past the end of a page, a DLC that disagrees with the count (a READ with a payload, a DATA whose payload is not 2 bytes a register) | `link_can_decode_counted()` in `shared/link/link_can.c` |
| UART decoder, boards 3 and 4 | a bad CRC-16, a DLC over 8, a COBS error, a length that disagrees with the DLC, an identifier over 29 bits, more than 16 bytes before a 0x00, bytes before the first 0x00 ([The UART transport](#the-uart-transport)) | `link_uart_feed()` in `shared/link/link_uart.c` |

The CAN self-test frames are answered, not refused, and are not counted. A
READ that a panel on ESP-IDF v5.5.0 or v5.5.1 sends as DLC 8 instead of
DLC 0 is refused at the link decode and counted.

The count is a 32-bit unsigned integer. It is 0 at power-up and at every
restart of the IOmcu, nothing over the link clears it, and it wraps
from 4,294,967,295 to 0.

The panel reads STATUS every 500ms, and at every 50ms poll while the band
shows HWSTOP (`status_poll.h`, [Hardware stop button](Safety.md#hardware-stop-button)).
A read of 10 registers is one request and 3 replies, so the fast reads add
18 reads, 72 frames a second, while HWSTOP stands. It asks a 4.21 IOmcu for 10
registers and an older one for the 8 its page has: a 4.20 page refuses a
10-register read with BAD_RANGE, which would prevent reading any STATUS counter. The
panel clears its local count at each link-up and fills it from the first
subsequent STATUS read.

MOTOR & ESC shows the count in its header strip, after the poll rate and the
CAN error level, while the link is up and the count is above 0: `Rejected link frames: 37`, in German `Abgelehnte Verbindungsframes: 37`. No other screen shows
it. The bring-up log line `iomcu  frames ... refused N` carries it as well.
`ui_link_refused_label()` in `shared/ui/frame/ui_band.c` builds the label.

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.21 | 4.21 | as above |
| 4.21 | 4.20 or older | the panel reads 8 STATUS registers; the count reads 0 and MOTOR & ESC shows no label |
| 4.20 or older | 4.21 | the panel reads 8 STATUS registers and does not see the count |

`test_mcp2515` and `test_link_can` hold the count at each step, a frame taken
that adds nothing, and the wrap at 2^32. `test_link_bringup` carries the count
from an IOmcu's page to the panel over CAN frames, including a refused
DLC 8 READ, 0x0001FFFF and the wrap, and reads a 4.20 page without it.
`test_text` holds the label: hidden at 0 and with the link down, shown above
0 in English and German. The screenshot `docs/img/motor-refused.png` shows a
count of 37.

### Firmware update over the link

From 4.22 the panel writes a new IOmcu image over CAN. The IOmcu
is an RP2350; its boot ROM uses two equal image slots defined by a partition
table and starts a new image on trial with TBYB (try before you buy). The
bench has no separate bootloader.

The IOmcu's flash (4MB module, RP2350A):

| Range | Size | Before 4.22 | From 4.22 |
| --- | ---: | --- | --- |
| 0x000000 to 0x001FFF | 8KiB | image | partition table |
| 0x002000 to 0x1FEFFF | 2036KiB | image | slot A (partition 0) |
| 0x1FF000 to 0x3FBFFF | 2036KiB | image space, unused | slot B (partition 1) |
| 0x3FC000 to 0x3FDFFF | 8KiB | unused | output store, data partition `store` (partition 2) |
| 0x3FE000 to 0x3FFFFF | 8KiB | output store | unused: read once for old bindings, never written |

A slot is 2,084,864 bytes, 509 sectors of 4KiB. The default image is
346,752 bytes, 17% of a slot, at 0.24.1-rc8. The last sector stays unused because the RP2350-E10
workaround of an A2 chip's UF2 (USB Flashing Format) load can erase it.
`firmware/iomcu/partitions.json` is the table; the build passes its offsets
to the code, and the build fails when the image does not fit one slot.

The store is read by its storage address through the XIP (execute in place)
window that neither translates nor caches (0x1C000000 + offset): the boot ROM
maps the running slot to 0x10000000, so 0x10000000 + offset is an address in
the slot, not the store. A store with no record yet reads the old store at
0x3FE000 once, so the bindings survive the USB load that installs the table.
The first save goes to the new store.

An IOmcu without the table (a build before 4.22, or a 4.22 image
loaded alone over USB onto a board without it) keeps running and reports
no slots: the panel then says a USB load is needed. The one USB load that
installs the table is in [First run](FirstRun.md#the-iomcus-partition-table).

#### The pages

UPDATE_CTL (0xF0), 32 registers:

| Register | Name | Meaning |
| ---: | --- | --- |
| 0 | `VERSION` | the update registers' own version, 1; it grows when a register or command is added at the end |
| 1 | `STATE` | 0 idle, 1 hashing the running slot, 2 receiving, 3 received, 4 verifying, 5 verified, 6 failed, 7 activated |
| 2 | `ERROR` | why the last refusal: 0 none, 1 no slots, 2 gate shut, 3 size, 4 order, 5 CRC, 6 flash, 7 digest, 8 state, 9 an image on trial, 10 link silent, 11 BUY refused, 12 no such command |
| 3 | `SLOT` | the running slot in bits 0 to 3 (0A, 1B, 15 none); bit 8 the running image is on trial and waits for BUY; bit 9 the other slot's first sector waits for its erase |
| 4 | `SLOT_SECTORS` | 4KiB sectors in one slot, 509; 0 without a table |
| 5 | `NEXT_BLOCK` | the block COMMIT takes next |
| 6, 7 | `SIZE` | bytes of the session's image, or of the running slot hashed by HASH_RUNNING, low half first |
| 8 | `CMD` | a write is a command; a read gives the last one taken |
| 9 to 11 | `ARG0` to `ARG2` | the command's arguments |
| 12 | `DIGEST_OF` | what `DIGEST` holds: 0 nothing, 1 the running slot, 2 the image written |
| 13 to 15 | | read 0 |
| 16 to 31 | `DIGEST` | a SHA-256 (Secure Hash Algorithm) digest, 32 bytes, low byte first in each register |

A command is one frame: a write of 1 to 4 registers that starts at register
8, the arguments after it. Any other write to UPDATE_CTL is refused with
READ_ONLY. A command invalid in the current state is refused with BAD_VALUE;
`ERROR` reports the reason.

| Command | Value | Arguments | Does |
| --- | ---: | --- | --- |
| `HASH_RUNNING` | 1 | bytes, low and high half | SHA-256 of the running slot's first bytes, the TBYB flag read as clear; idle only |
| `BEGIN` | 2 | image bytes, low and high half | starts a session: 1 byte to one slot, erases the other slot's first sector |
| `COMMIT` | 3 | block number, CRC-16 | UPDATE_DATA is that block |
| `FINISH` | 4 | | compares the slot's SHA-256 with UPDATE_DATA registers 0 to 15 |
| `ACTIVATE` | 5 | | writes the first sector, reads it back and restarts into the slot |
| `ABORT` | 6 | | ends the session; the slot holds no image |
| `BUY` | 7 | | keeps the image on trial; acknowledged with nothing to do when none is |

UPDATE_DATA (0xF1) holds the 64 bytes of one block in 32 registers, low byte
first in each register. Nothing on either page is kept over a restart.

#### The transfer

1. The panel reads IDENTITY, then UPDATE_CTL. BAD_PAGE on UPDATE_CTL, or
   `SLOT` 15, ends here: the IOmcu takes images over USB only.
2. The panel hashes the image it carries, 8KiB a step, and sends BEGIN with
   its size.
3. For each 64-byte block, in order from block 0: 8 data frames into
   UPDATE_DATA, then COMMIT with the block number and its CRC-16 (cyclic
   redundancy check, CCITT polynomial 0x1021 seeded 0xFFFF, over the block's
   bytes). The last block is the image's remainder and its CRC covers those
   bytes only. Each frame waits for its acknowledgement; nothing else is in
   flight.
4. The IOmcu buffers 64 blocks and writes a 4KiB sector when the
   last of them commits. That COMMIT is answered only after the sector is
   erased and programmed, about 19.2ms.
5. FINISH: the IOmcu hashes the slot as written, with the first
   sector as it will be, 1KiB a pass, and compares the digest.
6. ACTIVATE: the IOmcu writes the first sector last, reads it back,
   answers, and 20ms later restarts as a flash update boot of the new slot.
7. The boot ROM checks the image's SHA-256 and starts it on trial under its
   16.7s watchdog; the IOmcu leaves its own 500ms loop watchdog off until
   the BUY ([Safety](Safety.md#iomcu-loop-watchdog)). The panel waits 500ms, reads IDENTITY until the new
   image answers, and writes BUY. The boot ROM clears the TBYB flag in flash.
   The IOmcu then erases the first sector of the slot it came from, so
   the boot ROM has one image to choose at the next start. The BUY is
   acknowledged once the boot ROM took it. An erase that fails, or waits for
   the store's gate, is owed: `SLOT` bit 9 is set, the IOmcu tries
   again once a second while the gate is open, and a start that finds the
   other slot's first sector written outside a session or a trial owes the
   erase again. The panel shows nothing for it. An IOmcu without a
   partition table it writes has no other slot and erases nothing.

A block before `NEXT_BLOCK` is acknowledged and not written again: a COMMIT
whose acknowledgement was lost is sent again harmlessly. Any other block
number is refused with ORDER. A block that fails its CRC is refused and sent
again, up to 3 times. A slot written in part holds no image the boot ROM
starts: the first sector is erased at BEGIN and written at ACTIVATE.

The image the panel sends carries the TBYB flag. Each build's binary carries
none, so an image loaded over USB starts as a normal boot. The panel sets the
flag in its copy as it sends it. The boot ROM's picobin version of the image
is 1000 x major + minor and patch, so 0.18.0 is version 18.0.

#### Limits and failure

| Condition | IOmcu | Panel |
| --- | --- | --- |
| a session or an image on trial | refuses ARM with NOT_ARMED; SAFE is never refused | shows the progress screen, no band |
| store gate shut (bank driving, supply output on, servo programming session) | refuses BEGIN, COMMIT and ACTIVATE with BUSY | asks again, gives up after 10s |
| 5s without a request to UPDATE_CTL or UPDATE_DATA in a session; requests to other pages do not count | ends it with error 10 | starts again from block 0 |
| a session found at the check, left by this panel before a restart or a lost link | ended with ABORT | checks on: the check reads the state again and asks for the hash |
| ACTIVATED found at the check | restarts within 20ms | reads again until the restart, gives up after 10s |
| a restart mid-transfer | the session is gone | starts again from block 0, at most 3 times |
| no answer for 4s | | gives up: `no response` |
| SHA-256 mismatch at FINISH | state failed, error 7 | `arrived damaged, try again`, the old image runs |
| no BUY within 16.7s of the restart | the boot ROM restarts into the old slot | gives up at 12s: `did not start, try again` |
| hash of the running slot or the image | | gives up after 10s |

A failed or abandoned update leaves the old image running and no bootable
image in the other slot. The next update starts again at block 0.

#### Checking which build runs

Versions alone do not identify a development build. At link-up the panel
compares the SHA-256 of the image it carries, the TBYB flag read as clear,
with the IOmcu's HASH_RUNNING over the same number of bytes.

| Result | Panel |
| --- | --- |
| same | nothing |
| different | the alert `IOmcu runs a different build. Update it on UPDATES.`, or the line naming what holds the opening back ([Screens](Screens-setup.md#iomcu-update)); UPDATES opens on the menu at step 2 (IOMCU) while the bench is SAFE, the supply output off, the panel's Wi-Fi radio wholly off and no panel install under way |
| an image on trial | writes BUY at once and says `New IOmcu firmware kept.` |
| BAD_PAGE or no slots | the alert `IOmcu cannot update over CAN. Install firmware once via USB.` |

The check runs at a protocol major mismatch as well: the identity registers
and the update pages answer across majors, and the update moves the
IOmcu to the panel's own major. SKIP THIS STEP on step 2, or the home tag
that leaves UPDATES, declines the offer for that IOmcu version until the
panel restarts. If a lost link brings up the fault screen over UPDATES,
the offer remains unanswered and is made again at the next link-up. An
older carried image is offered too; step 2's card then says so.
[Screens](Screens-setup.md#iomcu-update) shows the offer and the progress.

A panel built without `RCBENCH_IOMCU_BIN` carries no image, runs no check and
offers nothing.

#### Time

For the 0.18 image, 191,592 bytes: 2,994 blocks, 9 exchanges a block,
26,946 exchanges and 47 sectors. A frame takes 131 to 160µs at 1Mbit/s,
so the bus time of request and acknowledgement is 7.1 to 8.6s, and the
sector writes add 0.9s. With the 334 to 1400µs round trip quoted under
[Budget](#budget) the exchanges take 9.0 to 37.7s. The whole update, the
IOmcu's hashes and its restart are not measured.

The host suite's simulated IOmcu runs a full-size update of the 0.18.0
image (184,872 bytes, 2,889 blocks) in 26,104 exchanges.

#### Update compatibility

| Panel | IOmcu | Behaviour |
| --- | --- | --- |
| 4.22 with an image | 4.21 or older | BAD_PAGE: the USB alert; the link keeps running |
| 4.22 with an image | 4.22, no table | no slots: the USB alert |
| 4.22 with an image | 4.22 or later minor, table | check, offer, update |
| 4.22 with an image | another major, 4.22 or later | the link stays down; check, offer, update over the frozen pages |
| 4.21 or older | 4.22 | the update pages are never asked; the IOmcu runs as a 4.21 one |

`test_link_update` runs the IOmcu's pages and the panel's engine over
the link layer against a simulated flash and boot ROM: block 0, the last
partial block, an image of exactly one slot and one byte over, a CRC error,
blocks out of order and repeated, a restart mid-transfer, NACKs, a link drop,
ARM during the session, a shut gate, a digest mismatch, a missing BUY, a
4.21 IOmcu's BAD_PAGE, and another minor and major. It also runs a
panel restart that leaves the session in each of RECEIVING, RECEIVED,
VERIFYING and VERIFIED with the ordinary poll running, a session that only
the ordinary poll talks to, a check that finds the restart due or a restart
that never comes, an ABORT at the check lost, refused or not taking, and an
erase after BUY that fails or waits for the gate, across a restart.
`test_base_sha256` holds the hash against the FIPS 180-4 vectors.
`test_link_pages` holds the frozen register numbers.

### Bit timing

`shared/can/can_timing.c` solves the segmentation for each controller's clock
and requires the bit rate to come out exact. Both ends sample at 75% of the
bit:

| Controller | Clock | Prescaler | Quanta per bit | tseg1 | tseg2 | sjw |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| TWAI (ESP32-P4) | 40MHz crystal | 2 | 20 | 14 | 5 | 4 |
| XL2515 | 16MHz crystal, halved internally | 1 | 8 | 5 | 2 | 2 |

Eight quanta is the minimum a bit may have. That is why the XL2515 needs a 16MHz crystal for 1Mbit/s and why its sample point is fixed at 75%; the TWAI
timing is chosen to match. `test_can_timing` pins the XL2515 row. For the TWAI it checks
the 75% sample point and a jump width of at least 2, not the values of the row.

### The UART transport

Board 3, the servo node's Core2350B, carries the link on a UART
(universal asynchronous receiver-transmitter) to the node's ES3C28P in
place of CAN. The frames, the pages, the exchange numbers, the 50ms repeat,
the 1000ms timeout and the 200ms silence failsafe are the ones above; only
the wire differs. `firmware/iomcu/src/iomcu_link.h` holds the one
interface both transports serve, and the board chooses it when the image is
built: CAN on boards 1 and 2, the UART on boards 3 and 4. CMake's `IOMCU_LINK`
(`can` or `uart`) overrides the board's choice for a bring-up.

| | |
| --- | --- |
| Line | UART0, 1,000,000 baud, 8N1, no flow control; TX GPIO 0, RX GPIO 1 (pulled up) |
| Frame | COBS (consistent overhead byte stuffing) of the 29-bit identifier (4 bytes, little-endian), the DLC (data length code), 0 to 8 data bytes and a CRC-16 (polynomial 0x1021, seed 0xFFFF), then 0x00: 9 to 17 bytes, 90 to 170us (`shared/link/link_uart.c`) |
| Mapping | one UART frame carries one CAN frame as `link_can_encode()` builds it; `link_can_decode_counted()` reads it |
| Receive | one DMA (direct memory access) channel copies every byte into a 1KiB ring in SRAM and re-triggers itself every 268,434,432 bytes; it runs through a 42ms flash window, which the UART's 32-byte FIFO (first in, first out buffer) alone would hold for 320us (`shared/link/link_uart_dev.c`) |
| Transmit | a reply queued whole in 512 bytes, three replies of 8 frames, and moved into the 32-byte FIFO twice a pass; no call waits for the line |
| Start | the IOmcu's decoder starts as after a 0x00, and the IOmcu sends one 0x00 so the node's decoder starts at a frame boundary |

A frame with a bad CRC, a DLC over 8, a COBS error, a length that
disagrees with its DLC, an identifier over 29 bits, more than 16 bytes
before its 0x00 or bytes before the first 0x00 is dropped and counted in
STATUS registers 8 and 9 ([Refused frames](#refused-frames)). Bytes not
ended by a 0x00 run into the frame after them, so noise without a 0x00 at
its end costs that frame as well; the repeat 50ms later recovers it.

A reader more than 960 bytes behind the DMA has lost bytes: it counts one
lap, keeps the last 960 bytes and drops them up to the next 0x00. A lap is
counted as a CAN receive overrun is, not as a refused frame. With one
request in flight the node sends at most 34 bytes in any 42ms window, so
only noise laps the ring.

STATUS registers 6 and 7 carry the UART's own counts, each modulo 65536:
register 6 the frames refused for their CRC, register 7 the resyncs (bytes
before the first 0x00, a frame over 16 bytes, a COBS error, a lap). On CAN
they carry the controller's receive and transmit error counters.

`test_link_uart` holds the framing. `test_link_uart_loopback` runs the
node's link host against the IOmcu's ring, queue and dispatcher over a
modelled UART in steps of 10us: the DMA count across its reload and across
2^32, the lap at 960 and 961 bytes, a queue that takes a reply whole or
not at all, the widest reply of 136 bytes through the 32-byte FIFO, a
flipped byte each way and a boot message in front of the first request.
`test_link_uart_retry` holds the 50ms repeat and the 1000ms timeout against
a reader stalled for 42ms, 5ms of delay each way on top of it, an answer
at 48ms and at 50ms, lost answers, noise that laps the ring during the
stall with and without a 0x00 at its end, and the 32-bit ms wrap.

### The servo node's page tunnel

The panel reaches the servo node's IOmcu without a wire of its
own: the node runs the panel's link frames on its UART and answers them
over Bluetooth LE ([The page tunnel](Nodes-servo.md#the-page-tunnel),
[The panel's page tunnel](Nodes-servo.md#the-panels-page-tunnel)). The
frames are the CAN frames above, 13 bytes each (identifier 4, DLC 1,
data 8), up to 18 in one SRV_TUN write.

| | CAN (the local IOmcu) | The page tunnel (the node's IOmcu) |
| --- | --- | --- |
| Caller | the control task, every 5ms | the panel's task `rio`; the control task never waits for it |
| Port | `exchange`: one request, its answer frames as they arrive | `link_batch_port()`: every frame of one call in one job (`link_batch_exchange()`) |
| A write of 32 registers | 8 requests of 4, each acknowledged before the next (`link_write_acked()`) | 1 job of 8 frames; the node runs them one at a time and stops at the first NACK |
| A read of 32 registers | one request of 16 and a `READ_HELD` of 16, one state of the page (`link_read_split()`) | 8 reads of 4 in one job, run back to back at the node: not one state of the page |
| Exchange numbers, 50ms repeat | from 4.37 | the node's own on its UART; the panel's frames carry the host's number back and are never repeated by the panel |
| No answer | 1000ms, the request abandoned | 1000ms from the acknowledged write: TIMEOUT |
| Write filter | none | the node's allowed list; CONTROL's ARM, THROTTLE, CLEAR, POWER, SUPPLY, PASS, SERVO, CHANNELS and every page not on the list are REFUSED |

The answers go through `link_host_accept()` as CAN's answer frames do, so
the same link code (`bind_link.c`, `kst_link.c` and the others) returns the
same ACK, DATA or NACK over either transport. `test_link_port_batch` holds
that for writes and reads of 1 to 32 registers, a NACK at a middle frame,
a refusal at a later frame of a read and answers that run out.

### Budget

A bench-page poll is one request frame and four data frames (13 registers). At
20Hz that is 1.55% of the bus. While a current monitor is enabled, the panel
reads SENSE's registers 12 to 25 (14 registers, one request and four data
frames) at 20Hz, about 1.6%, with the output encoder enabled registers 12 to 31
(20 registers, one request and five data frames), about 1.9%, and while the
INA3221 is, SERVO_SENSE's
registers 0 to 13 at 20Hz, every 50ms window, about 1.6%: about 3.2%
together.

On a 4.11 IOmcu with the INA3221 enabled on CH1 the panel also reads
SERVO_WIN's registers 0 to 15 at 20Hz (16 registers, one request and four
data frames, 0.78ms of bus time a poll, about 1.6%), and SENSE's read goes
to register 31 for `RESETS` (one data frame more, 0.16ms, about 0.3%). The
three reads are then 16 frames a poll, 2.5ms, about 5.0% of the bus,
against 10 frames and 3.1% without the ring. A poll that starts 100ms or
more after the last read that left no window owed reads the whole page
instead, 28 registers, one request and seven data frames: 19 frames,
2.9ms. A read of registers 0 to 15 followed by the whole page, after a
ring that started again, is 24 frames, 3.7ms, once. With the BENCH read
and the TONE read a poll's reads are at most 34 frames, 5.3ms of bus time
in the 50ms poll, and SERVO_WIN is one exchange more in it. The ring holds
200ms, so the windows survive a poll that takes four times its period.
`test_sense_windows` holds the frame counts. The time one exchange takes on
the bench is not measured.

While the tap is enabled, a read of TONE's registers 8 to 23 (16
registers, one request and four data frames, as the BENCH read) at 20Hz is
about 1.7% more, under 2%, and 4.9% for the three pages together, and a read of EVT_SEL
and registers 14 to 21 for each new beep is a write frame, a request and two
data frames. Each read is one
more exchange in the 50ms poll. Worst-case classic CAN payload at 1Mbit/s with
29-bit identifiers and full bit stuffing is about 52kB/s; the expected traffic
is 12 to 30kB/s.

### Tests

The identifier layout is checked bit by bit across the 29-bit space; the timing
solver is checked against hand-verified examples; `test_link_loopback` runs the host
poller against the device dispatcher over a bus that drops, delays and reorders
frames: split replies arriving in reverse, refused writes, lost pieces leaving
a request unanswered rather than half-answered, and the device watchdog firing
on a quiet bus. `test_link_retry` runs the repeat of a lost answer
([A lost answer](#a-lost-answer)). `test_bind_link` runs a binding's write and read sequences
against the IOmcu's page rules over a bus with the XL2515's 2-frame
buffer: see [A binding taken whole](#a-binding-taken-whole).
