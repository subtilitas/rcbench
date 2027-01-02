# Open measurements

What no instrument or bench run has answered yet, with the next step for
each. [STATUS.md](../STATUS.md) has the state of each feature in short. The
host suite holds the rules; this page is about the hardware. The parts and
the wiring of a bench are in [README.md](README.md) and
[WIRING.md](WIRING.md).

## MOVE SERVO on the rbmod carrier

MOVE SERVO and FIND STOP are refused on the rbmod carrier:
`hitec_prog_move_gate()` (`shared/bench/hitec_move.c`) asks for a PD mini
that answers the HITEC page with its output on and a reading, and the
carrier's fixed 5V reaches the page as on or off only. The carrier measures
that rail on INA3221 0x40 CH3 ([Carrier](../docs/Carrier.md)); the current
judge of a pass does not read it. The storyboard `hitec-rbmod` shows MOVE
SERVO on the carrier all the same: its views come from a host rig whose
fixed 5V carries a reading (`g_fixed_reads` in `test/host/hitec_prog_rig.h`),
which no firmware gives. `test_hitec_move` holds the refusal.

**Next step:** the gate and the current judge of
[MOVE SERVO](../docs/HitecMove.md) take INA3221 0x40 CH3 on the carrier, with
the stall level of the session's current limit; the refusal row of
`docs/HitecMove.md` and `move_servo_is_refused_on_the_carriers_fixed_5v`
change with it; then `hitec-rbmod` is drawn without `g_fixed_reads`.

## A telemetry sensor on a programming port

[BUSTEL_CTL and BUSTEL_DATA](../docs/LinkTelemetry.md) poll an FrSky S.Port
sensor. The host suite feeds them built frames and a line model; no capture of
a sensor is in the tree.

**Next step:** with a FAS40 ADV and a UniSens-E set to FrSky:

- the idle level of the wire before the bench drives it;
- the delay from a poll to the answer, and whether values come in turn
  (`tools/bus_capture.py` turns the analyser's recording into a fixture);
- the sensor's minus against the pack's minus, so that no motor current returns
  through J1;
- current and voltage against the INA228 at 0A, 10A and 30A;
- the interval between new values over 60s;
- 4 bidirectional DShot outputs with the sensor open;
- STOP on the wire, and the current PROG 5V gives the sensor.

## The control page under measurement

The paths a session has to provoke rather than pass through are the failsafe clear, a STOP
mid-throttle, the link unplugged while ARMED, an IOmcu reset while ARMED, a panel in ARMED
with the IOmcu unpowered and then powered, the first switch to ARMED after a STOP, and a
switch refused for each of its five reasons (a servo release still owed, the servo frame
rate not known, the throttle's pulse range still owed or not taken by the IOmcu (refused
read, inverted pair, refused write, another pair stored), the heartbeat not reported trusted
within 300ms, a NACK from the IOmcu).

The arm latch and the panel's stop on a lost link are host-tested in `test_safety_gate`, the
refusal for an owed pulse range in `test_endpoints_link`.

**Next step:** a session with both boards that provokes them one at a time, and writes down what the band
said. For the reset: a motor channel on GPIO 0, a scope on GPIO 0 and GPIO 3, ARMED at 70%,
the RUN pin held low for 100ms; pulses must not return on GPIO 0 until ARM is held again.

## Output driver timing

No timing has been seen on an instrument. What a host test cannot reach: every bit timing,
the DMA ring that plays a PPM frame, the PIO turnaround from a bidirectional DShot frame to
its reply, the low rest of a stopped bidirectional DShot pin and its release 500µs to 1000µs
before the first frame on a real ESC, the DShot frame rate and gaps on a pin with the
due-time grid, and whether an ESC other than the one AM32 2.21 ESC on a
tester's bench (#172) answers.

**Next step:** an oscilloscope, a servo, and an ESC that does bidirectional DShot. [What is
unconfirmed](../docs/DShot.md#what-has-not-been-confirmed-on-a-wire).

## The flash save costs CAN frames

Measured on the bring-up module: eight erase-and-program windows printed 19,174 to 19,186us,
and the XL2515's overrun count climbed from 2 to 8 while nine saves were taken. A frame at
1Mbit/s is about 130us and the controller holds two, so 19ms is about 150 frame times, or
seventy times over the 260us the two buffers hold, with nobody emptying them; the bus
reports no error, because the frames arrived and nobody collected them. A lost request is
sent once more after LINK_HOST_RETRY_MS (50ms) to a 4.37 IOmcu
([A lost answer](../docs/Link.md#a-lost-answer)). Lost twice, or lost on an older IOmcu, it
costs the panel LINK_HOST_TIMEOUT_MS (1000ms) of waiting, and that silence latches this
end's 200ms failsafe: `FAULT 01`.

The store reduces erase frequency: 16 record slots of two 256-byte pages in two sectors, one
erase per eight saves, taken ahead of the save that needs it. Every erase and program parks core 1
in RAM. A window core 1 does not stop for within 10ms writes nothing, prints `window refused` and is
tried again 1000ms on. A boot whose core 1 does not register for the lock-out within 100ms switches
the store off until a restart: set-ups run from RAM, STATUS fault bit 6 is set and the console says
so every 3s. A record of an unknown version reads as empty. A flash window can still exceed the
260us held by the two buffers. The recorded 19ms window combined an erase and a page program
in the single-sector store. Neither operation was measured separately. The program
is the window every save still pays, and 256 bytes against the erase's 4,096 puts it one to
two orders of magnitude below 19ms on serial NOR flash, or roughly 200 to 2,000us against a
260us budget.

**Next step:** a board: the page program and erase windows from the console lines, the overrun count across
sixteen saves, the heartbeat after a window, and a power cut mid-save.

## Betaflight logs are listed nowhere

The log viewer opens `.csv` and, as text, a report (`ATESTnnn.TXT`, `LIMITnnn.TXT`) only.
Nothing in the tree decodes a Betaflight blackbox log, so `.bfl` is neither offered on the
card nor named on the screen.

**Next step:** a BFL decoder, and the suffix back in `CARD_SUFFIXES` and in the viewer's empty-card line.

## IOmcu board file

The build uses `pimoroni_pico_plus2_rp2350` (RP2350B, 16MB flash); the bring-up module is a
Waveshare RP2350-CAN (RP2350A, 4MB flash).

**Next step:** a board header for the module, or a `-DPICO_BOARD` in CI. The IO board carries two RP2354B
(the RP2350B die with 2MB of flash in the package), a main and a measurement IOmcu (project,
2026-09-30); the draft pin map uses 44 and 32 of their 48 GPIO (general-purpose
input/output) each ([Pins](../hardware/docs/Pins.md)). The tree builds an image for each
of its 4 IOmcu boards; the IO board's two are not written. With 2MB, `firmware/iomcu/partitions.json` needs a
2MB layout: two slots of about 1012KiB, the store and the unused last 8KiB; the image guard
in `firmware/iomcu/CMakeLists.txt` takes the slot size from that file: [IO (input/output)
board research](../hardware/docs/Research.md#consequence-of-the-rp2354bs-2mb-flash).

## The console's USB-C socket

UART0 (universal asynchronous receiver-transmitter 0) is the primary console and
USB-Serial-JTAG (the ESP32-P4's built-in USB (Universal Serial Bus) serial and debug bridge)
the secondary (`firmware/panel/sdkconfig.defaults`); which of the board's two USB-C sockets
reaches which is not traced.

**Next step:** read off the board's schematic.

## S.BUS receiver

Built: the inverted 8E2 line at 100 kbaud is read by a PIO program, and two receivers have
been read on a bench ([Receivers on the bench](../docs/Receivers.md#receivers-on-the-bench)).

**Next step:** the latency from the frame to the pulse.

## Bus servo outputs: S.BUS only

Step 5 of the servo tester (#223): Feetech SCS/STS and Dynamixel 2.0 serial
servos, S.BUS and S.BUS2 output, and JETI EX Bus channel output, each from its
published specification. S.BUS output is built and host-tested
([S.BUS output](../docs/Link.md#sbus-output)). The rest is not started. A "ditec" bus servo on the project's list is unconfirmed,
possibly Hitec; a Hitec bus is taken up only if one is specified. S.BUS2
telemetry slots and configuration over EX Bus stay not planned.

**Next step:** the specifications, a servo of each, and a decision on the order.

## Monostable

On no board of the bench itself; the carriers of the servo node (boards 3 and 4) have one
([WIRING.md](WIRING.md)).

**Next step:** hardware.

## Rotary knob

An MT6701 magnetic angle sensor at 0x06 on the knob's own I2C bus, IO30 (SDA) and IO31 (SCL)
of the 12-pin header P3, which nothing else uses; read as 0x03, 0x04 and 0x03 again, one
byte each (14 bits; a poll whose two 0x03 bytes differ is no reading), after a probe while
it has no reference; the reader, the mapping to the throttle and the horn and the settings
are built and tested on the host (`test_knob`). The panel refuses an address taken on its
buses: the GT911 touch controller's 0x5D and 0x14, which the touch bus holds, and the
I2C-reserved 0x00 to 0x03 and 0x78 to 0x7F (`shared/bench/include/panel_i2c.h`,
`test_panel_i2c`).

The turn direction is the datasheet's. The sensor's I2C registers carry no magnet status.

**Next step:** an I2C bus scan with the sensor on IO30 and IO31, then a turn on a bench screen, and Rotary
knob ON with no sensor fitted: panel, touch and link stay up.

## Touch injector in the panel build

`RCBENCH_TOUCH_INJECTOR` defaults to ON, so every panel build, releases included, probes
0x14 once at start-up for an injector (`testbench/touch-injector`), told from the glass by
its product ID `9INJ`, not by its address: a GT911 at 0x14 with another product ID is the
glass, mirrored and turned, when nothing answers at 0x5D, and is not read beside it
(`touch_merge_role()`, `test_touch_map`); `-D RCBENCH_TOUCH_INJECTOR=OFF` leaves the code
out, and CI builds that as the extra panel build. Nothing at start-up: 0x14 is not read or
probed again until the next start. An injector that answered is merged with the glass,
detached after 1000ms silent and probed every 1000ms; the merge is tested on the host
(`test_touch_merge`, `test_touch_merge_multi`).

The injector runs up to 5 contacts at once (`test_inj_multi`); when the glass and the
injector together have more than 5, an injected contact is cut until the injector lifts it,
and its UP carries `TOUCH_FLAG_NO_TAP`. The injector's I2C driver half, `touch_inject.c`,
runs on the panel only and has no host test. A device answering at 0x14 on the touch bus
with the product ID `9INJ` is accepted as touch input ([Release signatures](../docs/ReleaseSignatures.md)).

**Next step:** a panel with an injector attached, and one without.

## Touch ownership on the panel

The router gives each contact one owner from its press to its release, and a contact that
leaves the screen body by the status band is released at its last point in the body; tested
on the host through the tracker. That release, and the one the tracker makes for a contact
more than 120px from its previous report, is marked (`TOUCH_FLAG_NO_TAP`) and activates no
control except OUTPUT OFF. STOP, DISARM and STOP TEST in TEST's footer act on the
press; a press the router keeps from the screen (band, STOP, home tag, chip, alert band)
releases the screen's contacts the same way, so a dial or slider drag ends at it and the
dial's filter commands nothing after it (`test_nav_stop`).

A press on a control that stops what the bench drives (DISARM, OUTPUT OFF, a stick run's
ABORT, STOP TEST, STOP RUN) reaches the screen under the alert band and with a chip's help
box open, and closes either; ARM and OUTPUT ON there start no hold (`test_safe_press`).
SETUP's keys, PROGRAMMER's controls and LOGS's buttons and rows act on a tap: a release by
the contact that pressed, inside the control, no more than 8px from the press in x and in y;
a swipe matrix of 3528 swipes down SETUP's key columns changes no setting
(`test_settings_gesture`). The track id the GT911 gives a lone finger on successive touches
is not measured: the host cases assume the same id each time, which is the condition under
which a latched drag takes a later contact for its own.

Not measured either: the GT911's report interval on the panel, and how often it leaves a
moving contact out of a report.

**Next step:** a log of the id of 20 successive lone touches, then the sequences of the ownership cases in
`test/host/test_nav_contact.c` and `test/host/test_nav_drag.c` replayed by a touch injector
under a camera; on a SETUP list, swipes down the `-` column at three speeds with every value
read before and after, a tap and a 1s hold.

## The automatic servo test's threshold

0.13.0 ran on the bench with the PD mini, from a tester, on three servos: the MS24 (moving
0.16 to 0.18A) passed; the MG90S (holding 0.001A, moving 0.04 to 0.077A) and the 1102HB
(holding 0.015 to 0.029A, peaking at 0.039 to 0.044A) moved but read FAIL, every move late,
because movement was a reading 0.10A from the level before the command. The threshold is per
step, max(0.020A, 3 x the idle noise), and a move with no movement is unseen, not late.
Replays of the MG90S's and the 1102HB's CSVs in the host suite (`test/host/fixtures/`) give
PASS, 41 and 41 moves timed at 771 to 989ms, and NOT MEASURABLE, 21 of 46 moves timed (those
to the low end) and none late.

A move has 3000ms plus the meter's lag to arrive: 3300ms on the PD mini. With SETTLING TIME
at 500ms the IDLE readings can still carry the move to the center, which raises the
threshold (0.026A on the 1102HB at 5.00V). The PD mini's travel times are an upper bound;
the command's delay from the panel to the pin is inside every one and is not measured.

**Next step:** a bench run on this build with the MG90S and the 1102HB, and a measurement of the
current-sensing path's timing and accuracy before using it to judge TRAVEL TIME.

## The PD mini

The driver, the IOmcu's SUPPLY page and PIO UART, and the panel's half of the page are
tested on the host against a modelled module. The protocol is the vendor's sheet and the
bench station's notes (#223); its timings are the vendor's Python driver's, not measured.
Not measured either: whether a live module goes to ERR when its input sags under the set
point, which the switch-off on 2 low input reads assumes; and whether its button or AUTO OUT
switch it on while the UART is attached, which the state read before a wiring change
assumes.

**Next step:** a bench run against the module: identify, set points read back, ON and OFF, a heartbeat
stop, a pulled cable, the input lowered under a live set point in 0.5V steps.

## IOmcu core 0's stack

`stack_check.py --iomcu` measures 1748 bytes for the deepest chain and 528 for one interrupt
on the 4096-byte stack, 1564 bytes above the 256-byte margin. The figures are those of the
image CI builds with arm-none-eabi-gcc 14.2.1, and `stack_check.py --iomcu --check-doc`
holds them. The depth is a lower bound: 338 calls through a register are not followed. The
stack has no guard (`PICO_USE_STACK_GUARDS` is off). Not measured on hardware. An image
built with another option set is measured only when CI builds it.

**Next step:** a high-water mark read on a board; a decision on stack guards.

## The panel on the board: frame times, stacks, internal RAM

The model of a frame's PSRAM traffic, the task table and the console lines that measure each
on a sample are in [Performance](../docs/Performance.md). The lines come with the build option
`RCBENCH_PERF_LOG`, ON by default, at most one line a frame: a rate line every 300 frames
(5.0s at 60.4fps), a window line on the frame after it, and the stack scan every 6th rate
line on a frame with the bench SAFE and the supply's output off. Measured on a station run:
SERVO > LIVE ARMED at 60.4fps at rest and 39 to 45fps sweeping in NORMAL, 30.2fps sweeping
at 180°, VSYNC 60.38Hz.

Not measured on the 7-inch ESP32-P4 board: the effective PSRAM bandwidth (`PROBE_CLEAR_US`
in `tools/frame_cost.py`), the window line's DRAW, WAIT and TURN per screen, the stack
scan's time, each task's high-water mark, and the internal RAM free at start-up and in each
Wi-Fi mode. The bench frame (`frame`, `sim`, `supply`) has no CI ceiling until the bandwidth
is measured.

**Next step:** a sample's console over every screen of the table of the board and every Wi-Fi mode.

## OpenYGE wire facts

Sixteen session unknowns (U1 to U16) and five frame checks (T1 to T5) require a capture or a
read with YGE's PC tool: transmit level, turnaround, address, write response, storage, parameter
meanings and source conflicts, write spacing, sequence echo, rpm scale, CRC (cyclic redundancy
check) seed, frame length, legacy header, `status2`.

**Next step:** a YGE ESC, YGE's USB adapter and a logic analyser;
[list](../docs/OpenYGE.md#8-open-measurements).

## The bench in a browser

Serving the interface to a browser on another machine is open; a browser on the panel is not
planned. The panel runs Wi-Fi through the board's ESP32-C6 and an HTTP (Hypertext Transfer
Protocol) server for the card's files and the firmware upload ([Screens:
Wi-Fi](../docs/Screens-setup.md#wi-fi)); no page shows the bench's numbers or takes a control. The
server's task runs on core 0 beside the UI (user interface) loop; the internal RAM free at
run time and the frame time during a page's request are not measured
([Performance](../docs/Performance.md#internal-ram)). The safety line is a heartbeat, and a
remote client cannot hold one: a browser that stops answering is indistinguishable from one
whose user is idle.

**Next step:** a read-only client (numbers, plots and logs out; ARM, throttle and STOP stay at the panel),
and before any code, a written answer to how a remote session proves it is still present.

## No ESC reports its kV

The ESC screen shows the rated kV, what the motor turns per volt, and the ratio of the two
as EFF, an estimate documented as such in [Screens](../docs/Screens-bench.md#eff-is-an-estimate). The rated value is
`SET_MOTOR_KV`, whatever the operator entered, and zero draws the field empty.

**Next step:** an ESC that reports its kV. No setting the bench reads over the link
carries one; BLHeli_32's parameters are not published.

## The heartbeat has no hardware backstop

The wire from the panel's heartbeat pin to the IOmcu's GPIO 3 is fitted on the bring-up
bench. What is not fitted is the retriggerable monostable the wire is supposed to pass
through, so firmware at both ends is the only thing gating the outputs. The wire covers a
panel that stops beating while the IOmcu is healthy: the monitor sees no edge for
HEARTBEAT_MAX_GAP_MS (150ms) and the loop switches to SAFE. Uncovered is a panel that stops
beating while the IOmcu cannot act: nothing then removes the outputs. That is what the
monostable does, retriggered by the panel's edges and needing no firmware.

A healthy panel beside a misbehaving IOmcu is covered by neither, and by no hardware in this
design.

**Next step:** the monostable specified in [Safety](../docs/Safety.md), on a board. `testbench/WIRING.md`
carries the specification and deliberately no part numbers.

## The control task has no test of its own

Touch, STOP, the ARMED state, the outputs, the link and the heartbeat run in a task on the
core that does not draw. Nothing exercises it deliberately: its files, `main.c`,
`panel_link.c`, `panel_poll.c`, `panel_services.c`, `panel_supply.c`, `panel_arm.c`,
`panel_art.c` and `panel_update.c` (the IOmcu's update), are not in the host suite. The
`runlog` task beside it (`panel_log.c`), which owns every write to the card, is in the same
position. The rules it drives are in `shared/safety/arming.c` under `test_arming`, the link-loss
stop, the wait for the far end's word on the heartbeat and the 300ms after which a disarm
nobody takes ends its request, or the end of that pass's disarm exchange (up to 1000ms) if later
(`disarm_hold_ends()`), included. The numbering and the eviction of the render
loop's touch queue are `touch_put_begin()` and `touch_put_next()` in
`shared/safety/touch_loss.c`, under `test_touch_loss`.

**Next step:** a session with both boards: press ARM, drag the throttle while the screen is busy, press
STOP, unplug the link, and confirm the heartbeat's period on a scope at the panel's
heartbeat pin. Both cores share PSRAM bandwidth with the display's scan-out, and a scan-out
that runs short is an underrun ESP-IDF's DPI driver logs. The control task touches no frame
buffer, which is the reason to expect it is clear, not evidence that it is.

## Screen rotation 180° on the board

The PPA copy of a turned frame is tested on the host with a fake engine (`test_gfx_turn`).
On SERVO LIVE sweeping, ARMED, a station run read `TURN` 3.8 to 4.8ms and 30.2fps at 180°,
against 39 to 45fps in NORMAL: with the copy every frame takes two panel frames. Not
measured: 180° at rest, and the fallback after a PPA timeout. The host copies 77,093px a
frame on average on SERVO LIVE sweeping and 192,911px on MOTOR & ESC LIVE ARMED.

**Next step:** a station check: 180° on SETUP > PANEL turns the picture on the next frame; touch lands
under the finger at the 4 corners and on STOP; STOP and DISARM work turned; the console's
fps and `TURN` on SERVO LIVE at rest and sweeping, NORMAL against 180°; 180° kept over a
restart.

## The clock on the board

The NTP request and its console line are not measured on the board. The RTC timer counts the
32.768kHz crystal Y3; its drift is at most about 30ppm, measured over 65min. On the internal
RC oscillator, the fallback, the drift is not a fixed figure: 584ppm over 2h04min in one
run, under 15ppm over 1h51min in another. The boot line naming the crystal is not measured,
nor the start-up time the crystal adds (about 183ms from ESP-IDF's counts); how long an
answer takes is not measured beyond one bench log, 7.2s after the address. A cell in the
board's RTC battery holder BAT1 keeps no time: the ESP32-P4 keeps its RTC timer on VBAT only
from deep sleep, which the panel never enters.

## Settings save disturbs the picture

`settings_save()` writes NVS while the panel scans. The scan-out reads PSRAM by DMA (direct
memory access) with no bounce buffer, and the DSI host's interrupt runs during the write
(`CONFIG_LCD_DSI_ISR_CACHE_SAFE`), so the picture is expected to stay; not measured.

**Next step:** a photo of the home screen after a settings save and after a board drawing's keep, with the
console's lines beside it.

## Stick programming's beep timing

The engine, ESC STICK on MOTOR & ESC > PROGRAM and the simulated ESC are tested on the host
only. A run counts the beeps from the phase tap while its capture runs, else from an INA3221
channel that watches SUPPLY, and is refused with neither; the PD mini's current, read every
100 to 152ms, is no source. The phase tap has heard one ESC, a Flycolor FlyDragon Lite 40A at
7.6V: short beeps of 127.9ms at 2090Hz and long beeps of 383.7ms at 1866Hz, no beep lost. On
2026-11-11 runs counted from the tap and stored item 5 twice and item 3 on that ESC; no run has
counted from an INA3221 channel. The defaults (BEEP MIN 200ms, LONG 500ms) do not fit that ESC; its
profile states the two lengths (`beep_ms` 128, `long_ms` 384), and a run on it takes BEEP MIN
64ms, LONG 256ms and LONG MAX 768ms from them, and GAP MIN 64ms, half the short beep, under the
default 200ms. GROUP GAP stays the setting's 700ms; a pause between groups of 700ms or less, or a
gap inside a group over 700ms, ends the run with TIMEOUT.

A recording of the same ESC on 2026-11-11 shows its 12321 melody, about 808ms, before every
pass of its item loop and none in a value loop, 146 to 150ms between the beeps of a group and
3.23s between groups. A run whose order rule does not know the melody never selects items 1 and
2: the melody stands between items 10 and 1, and the run ends with TIMEOUT after 180s. The
profile sets `loop_marker`, and the run lets that one sound pass in the item loop; this is held
on the host by `test_esc_stick_marker`, not by a run on the ESC.

The ESC's tones after a selection are not decoded, so DONE does not say the ESC stored
anything.

**Next step:** one stick run of the FlyDragon from the phase tap at the default
settings, checked afterwards with the ESC's program card; one run that selects item 1 or 2,
over the melody; the gaps between its beeps and
between its groups, for `gap_ms` and `group_gap_ms`; one run from an INA3221 channel in the
ESC's supply line.

## Figures not measured, by feature

| Feature | Not measured |
| --- | --- |
| [FILES](../docs/Screens-bench.md#files) | the copy rate, which the console logs after each copy; the stack left on the task `cardjob`; the times of the files the panel writes; the typing rate in the text editor |
| [Wi-Fi](../docs/Screens-setup.md#wi-fi) | the depth of the server's stack with a card read or a 1MiB write on it; the internal RAM a write takes; the rate of `/api/file`; the load time of the page (67,601 bytes in English, 68,185 in German on an empty card); the cause of its 4.2kB/s; the range; the time of an erase and a write, and what the glass shows during an erase; the free internal heap with the radio and the display up; a scan; the C6's firmware version |
| [Updates](../docs/Screens-setup.md#updates) | the API request of RELEASES on TESTING, the TLS (transport layer security) handshakes, the durations of the check and the download, the free internal heap while a TLS connection runs; the time an update of the IOmcu takes over CAN, whose bus time is 7.1 to 8.6s for the 0.18 image |
| [Screenshot](../docs/Screens.md#screenshot) | a shot with no card in the slot; a shot against the rendered frame, pixel by pixel; a glass contact together with an injector contact |
| [Dim after](../docs/Screens-setup.md#panel-dim-after) | the dim and the wake on a panel, and the light 20% duty gives |
| [LOGS](../docs/Screens-bench.md#logs) | RENAME LOG on a panel |
| [PLANE](../docs/Planes.md) | a batch on the bench's ports and one on a servo node |
| PD mini | the IOmcu's main loop pass, against the 4.2ms of reply its 8-byte receive FIFO holds at 19200 baud; the time from a start to the OFF of a module left on. The rule that switches off under the set point plus 0.5V is chosen, not measured: 0.2V of it covers 3000mA through 1m of 20 AWG cable out and back |
| [Balance node](../docs/Nodes.md#the-balance-node) | the ESP32-C6's ADC, the ADXL335 and the TCRT5000. A beta bench has balanced with the node; no figures of the run are recorded |
| [Receivers](../docs/Receivers.md#receivers-on-the-bench) | the pulse timing on a pin, the latency, a SUMD frame of 32 channels; any receiver with CRSF or EX Bus. A JETI receiver that sends channel packets only after a slave answers would read NO SIGNAL |
| OUTPUTS | whether one frame per exchange ends the `NO LINK` a tester's bench shows on 0.14.0 with an INA3221 enabled, and why a frame is lost there |
| [CH1's trace](../docs/FirstRun.md) | the 8.35 bytes a sample of the trace's text at 3-digit codes (9.35 above about 0.4A on the 0.1Ω shunt), which the generator gives; the time core 0's pass gains from writing the lines |
| AS5600 | what the blank STATUS bits read on a part, the sensor on the bus, the tolerance against a real servo's jitter, the delay of the command to the pin |
| [QR scanner](../docs/Screens-setup.md#sensors-the-qr-scanner) | the look-up of a scanned servo on the card; the console logs its time in us |
| [M5Stack Dial](../docs/Dial.md) | the battery: the pin that reads it is unknown |
| [Power node](../docs/Nodes.md#the-panel) | the latency from a window to the panel's read; the current against a known load on a board other than the MATEK |
| [Display node](../docs/Nodes.md#the-display-node) | the ILI9341V set-up, the touch and its orientation, the SPI clock of 20MHz on this board, the I2C socket's pin order, the RAM left for Bluetooth LE at run time; the LED strip's real draw, whose cap counts 20mA a channel and 2.1mA idle a LED |
| [1.69 node](../docs/Nodes-ws169.md) | the direction of the picture and of the touch |
| [Angle node](../docs/Nodes-angle.md) | a servo run with ANGLE SOURCE NODE |
| Update over Bluetooth LE | the rate and a rollback |
| [Phase tap](../protocols/phase_tap/README.md) | the PIO program's timing against the system timer, the 2-cycle input delay the model assumes, the DMA ring at 96,000 edges/s, the load on core 1 |
| [Pulse input](../protocols/pulse_in/README.md) | a known frequency from 4Hz to 20kHz against the value; the sensor's pulses in one electrical turn, its output type and level, its chatter and shortest low against the 5us hold-off |
| [Pass-through](../protocols/passthru/README.md) | the delay from input to output on the Core2350B, the 2-cycle input delay the model assumes, the stamp's lag behind the push, the load of the decode on core 0 |
| Rail of the servo node(9x) | the list in [its README](../shared/rsn9/README.md) |
| rpbb converter | the list in [its README](../firmware/rpbb/README.md#current-limitations) |
| LIMIT RUN | which register limits which pulse side on a real servo, and whether its travel is linear in the pulse |
| [MOVE SERVO](../docs/HitecMove.md) | the thresholds of its judges |
| [Servo label](../docs/Printers.md) | the print quality and the scan of a printed label; a print from the screen (step H3b); a label on the ORGSTA S001 and the reading of its codes at 3 dots a module; the fetch of the printer files (step H-P3) |
| German interface | a tester's pass over every screen in German on a panel |

## Measured on hardware

| What | Figures |
| --- | --- |
| Wi-Fi on a home network, 2026-10-23, panel build 408c43bd | a download of a 16MiB file at 688 to 757kB/s, the card read and the radio together; an upload of a 2.56MB image to `/update` at 556 to 599kB/s; a ping of 14.6ms on average; no SDIO error and 60fps during the downloads; the page with its card listing, 18.9kB, in 4.54s |
| Screenshot | the copy 25.8 to 31.6ms, a save 5.3 to 6.3s alone, its size 38,388 to 77,840B, 30 shots in a row; a second contact during a hold passed 6 of 6 checks |
| PD mini | baud rate 38.4 kbaud, which the automatic search finds; the module read every 102 to 106ms; a change of current in the readings 0.31s after the command (median) |
| Balance node | a beta bench has balanced with it |
| [Receivers](../docs/Receivers.md#receivers-on-the-bench), 2026-12-22, rbmod carrier | a Graupner GR-16 on S.BUS at 100Hz and on SUMD with 10 channels at 100Hz, a RadioLink R8XM on S.BUS at 124Hz, PPM; RX>PWM driving an 1102HB servo |
| Angle of a BWT901CL after servo steps, 2026-11-17 and 2026-11-18 | its creep curves are taken within 0.07° of their final value 6.5 to 10.4s after the surface arrives; the 500ms still test alone took them 0.8° to 2.7° off |
| [Label printer](../docs/Printers.md) T50M Pro (step H1) | the first link of a session 4.94s, later ones 0.1 to 0.8s, MTU 240, the build of a label 37 to 42ms, a 40x30mm label 4.2 to 6.7s from the request to its verdict; an IMU at 100Hz with the Dial linked lost no frame during a job |
| Guition K518 | the pattern of its encoder, which `test_dk518_enc` decodes |
| Hitec D series receive by precharge | one D485HW, with the bench reader it is built from |
| ESC telemetry | one AM32 2.21 ESC on a tester's bench (#172): the voltage correct, the current 72A at idle, which looks like an ESC with no current sensor |
| Flash store | eight saves of the single-sector store printed an erase-and-program window of 19,174 to 19,186us |

## Panel and IOmcu code outside the host suite

No host test runs these files. They gather facts and call the rules, which
the host suite holds.

| Code | What it does |
| --- | --- |
| `panel_card.c` | the walk of a folder for LOGS |
| `panel_poll.c`, `panel_link.c`, `panel_frame.c` | the calls that hand the throttle, the pulse and the angle to the run log |
| `panel_log.c`, `panel_log_rename.c` | the copy of the log folders and the open markers under a spinlock; the record of the last log and its rename under the card's job lock |
| `panel_files.c` | the task `cardjob` and its table over the storage component |
| `fw_ota.c` | the calls into NVS (non-volatile storage) |
| `panel_shot.c`, `panel_render.c` | the screenshot's copy; the backlight's duty |
| `panel_services.c` | the stamp of an AS5600's "none" reading, the take-back of its alert |
| `panel_supply.c`, `panel_limit.c`, `panel_sense.c` | the one-line calls into the rule for errors |
| `panel_frame.c` | the screens the panel opens by itself, the bus-fault screen among them |
| `panel_cu_images.c` | `panel_cu_ask()` and `panel_cu_rbmod_offer()`, which gather the facts for the IOmcu's offers |
| `panel_ports.c` | `board_rev_service()`, the carrier's version |
| `firmware/iomcu/src/update_hw.c` | the boot ROM's calls |
| `touch_inject.c` | the injector's I2C driver |

The browser's question before a page with an unsaved text is left is not run
by any test.
