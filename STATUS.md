# Where rcbench stands

This page says what works, what is limited and under which condition. It is for
the decision whether to use a feature. The [wiki](https://github.com/subtilitas/rcbench/wiki)
is the manual, [README.md](README.md) the front page and
[CHANGELOG.md](CHANGELOG.md) the history.

"Host suite" means: the code runs in the tests on a PC against a model of the
servo, the ESC (electronic speed controller) or the module. It says nothing of
a time on a wire. Every figure measured on hardware, and every one that is not
measured yet, is in [testbench/OPEN.md](testbench/OPEN.md) with the next step.

Three points weigh on every use:

- No instrument has been on an output pin. Pulse widths, frame periods and
  DShot bit times come from the code and the host suite.
- The hardware monostable of [Safety](docs/Safety.md) is not fitted on the
  IOmcu boards for the panel. Firmware at both ends is what switches the outputs off.
- The servo programmers write into a servo's memory. What has been read from a
  real servo is in [KST](protocols/kst/README.md#what-is-measured-and-what-is-not)
  and [Hitec](protocols/hitec/README.md).

## Architecture

The IOmcu (RP2350) times every output and takes every measurement. The panel
(ESP32-P4 on the Waveshare ESP32-P4 7B, 1024 x 600px) has the screens, the
storage, the network and the safety heartbeat. The
ESP32-S3 panel's last release line is 0.22 ([README](README.md)).

| | Panel | IOmcu |
| --- | :---: | :---: |
| Screens, touch, settings, SD card, Wi-Fi, Bluetooth LE (Low Energy) | yes | |
| Stop | drives the heartbeat line; sends the STOP command | honours the line; times out the link |
| Servo outputs, PPM (pulse-position modulation), DShot, bidirectional DShot, S.BUS | | yes |
| Receiver buses: S.BUS, iBUS, SUMD, CRSF, EX Bus, SRXL2 (iBUS and SRXL2: bytes only) | | yes |
| One-wire programming | | yes |
| Current, voltage, speed, temperature | | yes |
| Balancing arithmetic, plots, verdicts | yes | |

The accelerometer and the index sensor for balancing are on a third board, the
wireless [balance node](docs/Nodes.md#the-balance-node).

**Link.** Classic CAN at 1Mbit/s; a UART at 1Mbaud inside a servo node.
Protocol version 4.61. The IOmcu transmits only when asked. A request whose
answer is lost is sent once more after 50ms. [Reference](docs/Link.md).

**Safety.** The panel's control task drives GPIO28 (`PANEL_HEARTBEAT_PIN`)
from the core that does not draw. The task runs every 5ms; the line edges every 20ms.
The IOmcu checks the line (4 to 150ms between edges, four good intervals before
it is trusted) and fails safe after 200ms of link silence; the panel escalates after 1s.
STOP latches on the touch. A hold of 2s resets it once the IOmcu reports
everything off, and the bench stays SAFE. Every error switches all outputs off
([Errors](docs/Safety.md#errors)). A watchdog of 500ms resets an IOmcu whose
main loop hangs. [Reference](docs/Safety.md).

**Outputs.** Every output has a role, throttle or surface. A bound pin is
driven while ARMED. A channel without a command for 500ms goes to its role's
rest and stays driven; SAFE stops it. The binding is kept in the IOmcu's flash
and drives nothing at a start. [Reference](docs/DShot.md).

**Measured or modelled.** An IOmcu that answers reports only what it measures,
with a valid bit per quantity. With no IOmcu the panel models the bench and
marks every screen that shows it. The two never appear on one screen.

**More than one IOmcu.** The IOmcu names its board, and the panel offers that
board's pins alone. An unknown board offers no pin.

## State

"Hardware" says what has run on a board or a bench.

### Motor and ESC

| Feature | State | Limits and conditions |
| --- | --- | --- |
| [MOTOR & ESC](docs/Screens-bench.md#motor--esc) | works; hardware: ESC telemetry read on one AM32 2.21 ESC | that ESC's voltage read correct, its current 72A at idle, which looks like an ESC with no current sensor (#172). EFF is an estimate from the rated kV entered by hand; no ESC reports its kV. The throttle moves only while ARMED and is not ramped by the bench |
| Output drivers (PWM, PPM, DShot, bidirectional DShot) | host suite; hardware: servos and ESCs move | no timing seen on an instrument; whether another ESC than the AM32 one answers bidirectional DShot is not known ([DShot](docs/DShot.md#what-has-not-been-confirmed-on-a-wire)) |
| [ESC signal wire](docs/EscWire.md): AM32, Bluejay, BLHeli_S, ESCape32 settings | host suite, against a simulated ESC | backup before each write. SimonK, VESC and [BLHeli_32](docs/BLHeli32.md) are not supported |
| OpenYGE codec and [YGE ESC programming](docs/YgeProgramming.md) | host suite, against a simulated ESC | 16 session unknowns and 5 frame checks need a capture or YGE's PC tool ([list](docs/OpenYGE.md#8-open-measurements)) |
| [ESC profiles](docs/EscProfiles.md) | 74 families, 462 models, from 155 manuals | every profile follows its manual; only 2 give beep lengths, measured on one FlyDragon Lite 40A |
| [ESC STICK](docs/StickProgramming.md): programming by throttle stick | works; hardware: values stored on one Flycolor FlyDragon Lite 40A at 7.6V on 2026-11-11 | runs 26 of the 74 profiles; one needs 22.8V. It needs the phase tap or an INA3221 channel in the ESC's supply line to hear the beeps; the PD mini's current is too slow, and no run has counted from an INA3221 channel. Refused on a simulated supply. DONE does not say the ESC stored anything: its tones after a selection are not decoded |
| Phase tap (ESC tones) | works; hardware: one ESC heard, no beep lost | the capture's timing on the pin is not measured |
| [Balancing](docs/Balance.md) | works; hardware: a beta bench has balanced with the balance node | no figures of that run are recorded. On synthetic signals the 1x reads within 0.1% and 0.1° with an index, 0.27% on an ADXL345 without one ([figures](shared/vibe/README.md)). The sensors themselves are not measured |

### Servo

| Feature | State | Limits and conditions |
| --- | --- | --- |
| [LIVE and SWEEP](docs/Screens-bench.md#servo) | work | an IOmcu older than protocol 4.6 starts a paused sweep over. A heli type or a rate above 60Hz needs a warning held 2s, and every restart is STANDARD PWM at 50Hz |
| [TEST](docs/Servo.md#automatic-test), the automatic servo test | works; hardware: three servos with the PD mini on 0.13.0 | that release judged two of them wrongly; replays of their files read PASS and NOT MEASURABLE with the threshold in force. Travel times are an upper bound (PD mini 0.3s lag, INA3221 50ms steps) and are reported, not judged. A run whose moves are too small to see reads NOT MEASURABLE. A supply in constant current for 1000ms ends the run |
| [LIMIT RUN](docs/Servo.md#installed-mechanical-limit) | host suite, against a servo model | needs an INA3221 on the servo rail; refused with the PD mini as the meter and under 3.0V. The ends found are not applied to PULSE MIN and MAX. A KST, Chaservo or classic Hitec write needs a supply the run can power-cycle, a D series servo does not. Which register limits which pulse side on a real servo is not known |
| [RUDDER](docs/Servo.md#rudder-deflection) and [RUDDER AUTO](docs/Servo.md#auto-end-points) | host suite; hardware: the settling of the IMU's angle after servo steps | needs an AS5600, the Bluetooth IMU or an angle node. AUTO writes at most 8 times a side, saves a backup first and verifies at the end. On the IMU a measure takes 6.5 to 10.4s after the surface arrives |
| Moves of LIMIT RUN and RUDDER AUTO | ramped, at most 500us in 1.0s | the servo's own move to PULSE CENTER at an ARM is not ramped; TEST commands steps |
| [PLANE](docs/Planes.md): every servo of a plane | host suite | on the bench's ports and on a servo node(9x). FILES may rename or delete in `Planes`. A plane whose name has a German letter is read on the Wi-Fi page and not written there |
| [KST and Chaservo programmer](docs/ServoProgrammer.md) | works; hardware: one Chaservo servo | what a register does to the motion is not measured. The servo enters programming from a power-up only, so CONNECT switches its supply |
| [Hitec programmer](docs/HitecProgrammer.md) | works for D series and classic servos | RESTORE asks for the unit, confirmed by a 2s hold, on a D series servo and on a classic one without a serial. Receive without a pull-up is measured on one D485HW |
| [MOVE SERVO and FIND STOP](docs/HitecMove.md) | host suite; D series alone | refused on the rbmod carrier, whose fixed 5V gives the judge no current. The thresholds are not measured |
| Servo synchronisation | host suite, against a servo model | |
| [Servo label](docs/Printers.md) | works; hardware: labels printed on a Supvan T50M Pro, 4.2 to 6.7s each | print quality and a scan of the label are not measured. No label has printed on the ORGSTA S001 |
| [QR scanner](docs/Screens-setup.md#sensors-the-qr-scanner) GM861 | host suite | off by default. Every feature works by typing the id |

### Supply and measurement

| Feature | State | Limits and conditions |
| --- | --- | --- |
| [SUPPLY](docs/Screens-bench.md#supply) with the PD mini | works; hardware: a module read every 102 to 106ms, a change of current seen 0.31s later | the set point is capped 0.7V under the input: above the input the module faults until a power cycle. An output whose input sags under the set point plus 0.5V is switched off; that rule is chosen, not measured. Whether the module's own button switches it on beside the bench is not measured |
| Current monitors (INA228, INA3221) | host suite, against a modelled bus; the rbmod carrier has an INA3221 | up to 4 INA3221 with 12 channels, one of them at 1000Hz. The current limits of the channels raise an alert and switch nothing off. An IOmcu older than protocol 4.25 takes one INA3221 |
| Output encoder (AS5600) | host suite | turns are not counted. Without a magnet the angle is no position. A gap of up to 300ms, once in 10s, ends no run; a longer one ends it as an error |
| [Bluetooth IMU](docs/IMU.md) | works; hardware: one WitMotion BWT901CL | other IMUs are not supported |
| Trace of CH1's 1ms samples | host suite | a build option, in no release |
| Measurement front end of the IO board | parts chosen, nothing fitted | [hardware record](hardware/STATUS.md) |

### Receivers and outputs

| Feature | State | Limits and conditions |
| --- | --- | --- |
| [RECEIVER](docs/Receivers.md): S.BUS, SUMD, PPM | work; hardware on 2026-12-22: a Graupner GR-16 (S.BUS, SUMD with 10 channels, PPM) and a RadioLink R8XM (S.BUS) | PPM has no failsafe flag: with the transmitter off the receiver's failsafe values drive the outputs and the state stays LIVE. A SUMD frame of 32 channels is not measured |
| RECEIVER: CRSF, EX Bus | host suite, from the published specifications | no receiver of either has been connected. CRSF has no failsafe flag. The bench does not answer on EX Bus, so a receiver that waits for a slave reads NO SIGNAL |
| Other receiver buses | iBUS and SRXL2: the bytes are shown | no decoder on the panel |
| RX>PWM, the pass-through to the outputs | works; hardware: an 1102HB servo followed SUMD and PPM | the pulse timing and the latency are not measured. After a SUMD failsafe the servo follows again without a new ARM |
| RECEIVER's servo supply | works; hardware: with the PD mini and PROG 5V | off as RECEIVER is left |
| [OUTPUTS](docs/Screens-setup.md#outputs) | works | a write is taken while SAFE. A boot reads a record of an unknown version as empty, and the binding has to be set again. On 0.14.0 a tester's bench showed `NO LINK` with an INA3221 enabled; the cause is not known |
| Output binding in the IOmcu's flash | works; hardware: a save stops the IOmcu for 19ms | the CAN controller holds 2 frames, 260us, so a save loses frames; a request lost twice reads FAULT 01. The bank has to be idle for a save |

### Panel

| Feature | State | Limits and conditions |
| --- | --- | --- |
| Screens in English and German | work; the panel's code draws the more than 1,500 committed screenshots | an alert already on the band, and the title of an open keypad or list, keep the language they were raised in |
| Speed | hardware: 60.4fps at rest, 39 to 45fps with a sweep on LIVE | [Performance](docs/Performance.md). The free internal RAM in each Wi-Fi mode is not measured |
| Screen rotation 180° | works; hardware: 30.2fps with a sweep | every frame takes two panel frames. Locked while ARMED |
| [LOGS and the logger](docs/Screens-bench.md#logs) | work | a power cut costs the rows since the last commit, 20 rows or 1000ms, and up to 4.20s with a slow card. Files of `ESC`, `KST` and the root's `RCBENCH.LOG` of 0.21.0 and older are not read. Betaflight logs (`.bfl`) are not read |
| [FILES](docs/Screens-bench.md#files) | works | writes only while SAFE with no log open; the text editor takes 1MiB and 65,536 line ends |
| [Settings and their backup](docs/Screens-setup.md#sd-card-the-settings-backup) | work | the backup leaves out the Wi-Fi secrets. Whether a save disturbs the picture is not measured |
| [Screenshot](docs/Screens.md#screenshot) | works; hardware: a save takes 5.3 to 6.3s | none while a password or code is on the display |
| [Screen guide](docs/Screens.md#the-screen-guide) | works on most screens | not offered where its dock would cover a control that stops an output |
| Dim after | host suite | the light at 20% duty is not measured |
| [Clock](docs/Screens-setup.md#panel-time-zone-and-the-clock) | works; hardware: at most about 30ppm drift on the crystal | unset at each power-on until the home network answers; a cell in BAT1 keeps no time |
| Rotary knob MT6701 | host suite | off by default; the turn direction is the datasheet's |
| Touch injector | in every panel build; hardware: 6 checks of 6 | a device at 0x14 with the product ID `9INJ` is accepted as touch input ([touch input](docs/ReleaseSignatures.md)) |

### Network and updates

| Feature | State | Limits and conditions |
| --- | --- | --- |
| [Wi-Fi](docs/Screens-setup.md#wi-fi): card files and panel image in a browser | works; hardware on 2026-10-23: downloads at 688 to 757kB/s, an upload at 556 to 599kB/s | the page itself arrived at 4.2kB/s, 4.54s; the cause is not measured. No page shows the bench's numbers or takes a control |
| [Updates](docs/Screens-setup.md#updates) from GitHub or the card | work | an image without a valid signature installs with a warning. The bench stays SAFE, and the supply's ON and a programmer's start are refused, while an update runs. The durations are not measured |
| IOmcu firmware update over CAN | works | an update never confirmed falls back to the old image after 16.7s. An IOmcu loaded before the partition table needs one USB load. The IOmcu refuses ARM for the whole update |
| Update of nodes and Dial over Bluetooth LE | host suite | the rate and a fall back to the old image are not measured |

### Nodes and Dial

| Feature | State | Limits and conditions |
| --- | --- | --- |
| [Power node](docs/Nodes.md#the-panel) | host suite | the current is checked against a known load on the MATEK board alone. A motor run rides through one gap of up to 300ms in 10s |
| Display node (ES3C28P) | host suite | the display set-up, the touch and the free RAM are not measured on the board. The LED strip is capped at 0.80A by calculation; its draw is not measured |
| [Round node](docs/Nodes-round.md) and [1.69 node](docs/Nodes-ws169.md) | host suite | the direction of picture and touch on the 1.69 is not measured |
| [Angle node](docs/Nodes-angle.md) | host suite; no servo run on hardware | refused with a hinge steeper than 60° |
| [Servo node](docs/Nodes-servo.md), 9 ports | host suite; its image is 778,368 bytes at 0.24.1-rc8, 49.5% of a slot | a lost link ends a run with the port off |
| [Pass-through on the servo node](protocols/passthru/README.md) | host suite | needs an RP2350 of stepping A4 or later; the delay is not measured |
| [Rail of the servo node(9x)](shared/rsn9/README.md) | host suite, against a model of the board | every threshold and time is calculated, none measured. A session's current limit is not applied: 6.35A for the rail and 4.0A a port stand |
| [M5Stack Dial and Guition K518](docs/Dial.md) | host suite; hardware: the K518's encoder measured | no battery reading on the M5Stack Dial: its pin is unknown. The programmers' screens take no focus from the Dial |
| [rpbb converter](firmware/rpbb/README.md) | host suite, against a plant simulator | nothing is measured on a board |

### Tests

The host suite is more than 1,000 binaries. What each one holds is in the
`@brief` of its file; `python3 tools/gen_status_suites.py` prints them, and
[test/host](test/host/README.md) says how they are built.
[Building: CI](docs/Building.md#ci) lists what runs when, and
[CONTRIBUTING.md](CONTRIBUTING.md) the coverage floors. No servo, ESC or radio
is connected to a host test. The panel's control task and card task are not in
the host suite; the rules they call are
([list](testbench/OPEN.md#panel-and-iomcu-code-outside-the-host-suite)).

## Open items

Each links to its evidence and its next step.

| Item | What it means for a user |
| --- | --- |
| [Output driver timing](testbench/OPEN.md#output-driver-timing) | no pulse, frame or bit time has been seen on an instrument |
| [The heartbeat has no hardware backstop](testbench/OPEN.md#the-heartbeat-has-no-hardware-backstop) | if the panel stops while the IOmcu cannot act, nothing removes the outputs. A healthy panel beside a misbehaving IOmcu is covered by nothing |
| [Monostable](testbench/OPEN.md#monostable) | not on a board of the bench; the specification is in [Safety](docs/Safety.md) |
| [The control page under measurement](testbench/OPEN.md#the-control-page-under-measurement) | an IOmcu reset or unplugged while ARMED is held by the host suite, not provoked on a bench |
| [The flash save costs CAN frames](testbench/OPEN.md#the-flash-save-costs-can-frames) | a save may read FAULT 01 |
| [IOmcu core 0's stack](testbench/OPEN.md#iomcu-core-0s-stack) | 1,564 bytes to spare by calculation; no guard |
| [MOVE SERVO on the rbmod carrier](testbench/OPEN.md#move-servo-on-the-rbmod-carrier) | refused there |
| [Bus servo outputs: S.BUS only](testbench/OPEN.md#bus-servo-outputs-sbus-only) | Feetech, Dynamixel, S.BUS2 and EX Bus servos are not driven |
| [Touch ownership on the panel](testbench/OPEN.md#touch-ownership-on-the-panel) | the touch controller's report interval and finger ids are not measured |
| [The PD mini](testbench/OPEN.md#the-pd-mini) | its behaviour with a sagging input is not measured |
| [IOmcu board file](testbench/OPEN.md#iomcu-board-file) | the IO board's two images are not written |
| [The bench in a browser](testbench/OPEN.md#the-bench-in-a-browser) | not available; ARM, throttle and STOP stay at the panel |

## Constraints

- The XL2515 module's crystal is 16MHz. An 8MHz part caps the bus at 500kbit/s.
- No 5V transceiver is in the path: the SIT65HVD230 is a 3.3V part. A 5V
  transceiver on RP2350 bank 0 needs a 2.2kΩ series resistor on RO, because
  the 3.3V rail comes up after the 5V rail on a module build.
- The panel's CAN pins, GPIO21 and GPIO22, are CAN's alone. The console is
  UART0 with USB-Serial-JTAG as secondary.
- The motor monitor is the INA228. The INA238 takes the same footprint, and
  DEVICE_ID (register 0x3F: 0x2281 or 0x2381) says which is fitted.
- The monostable window is 150ms.
- The display is scanned out of PSRAM at about 74MB/s with no bounce buffer.
  Whether a settings save or a second core's traffic starves it is not measured.
- There is no RS485 transceiver in the design.
- Every stop latches; nothing switches back to ARMED on its own. On the IOmcu
  a start, 200ms of link silence, a distrusted heartbeat and a refused ARM set
  a latch that only a CLEAR releases. On the panel a STOP, a refused ARM while
  ARMED and a link lost while ARMED latch a stop until a 2s hold on STOP. 500ms
  without a touch reading, and an ARM the IOmcu refuses at the hold, switch to
  SAFE without that latch.

## Not planned

- **Configuration over JETI EX Bus.** The specification restricts it to JETI
  products and does not document it.
- **Parameters of ESCs with BLHeli_32 firmware.** The information is not
  published; the rights holder declined in August 2026 ([details](docs/BLHeli32.md)).
- **Futaba S.BUS2 telemetry slots.** Answering in the 325µs slot without
  colliding with the receiver's own sensors is out of scope.
- **A web browser on the panel.** The leanest headless Chromium is over 100MB
  against an application slot of 7,936KiB, and it needs processes and a memory
  management unit the panel does not have.
- **A ramp on the physical throttle.** `Ramp limit` slews the modelled bench
  alone. A pin bound as a throttle steps to what the slider asked for on the
  next 1ms pass, so a swipe across the track is a step of 0 to 100% within one
  50ms poll. A ramp would slow the rise and nothing else. Decided 2026-09-10
  ([Safety](docs/Safety.md)).

Every protocol is implemented from its published specification or, where none
is published, from captures of the wire on hardware the project owns. Most open
implementations are under GPL (GNU General Public License) or AGPL (GNU Affero
General Public License) against this repository's MIT licence and are not used;
permissive ones are read for confirmation only. The specification in
[docs/OpenYGE.md](docs/OpenYGE.md) is what that implementation is written from:
the source material was supplied as GPL code and is kept outside the repository.
