# DShot and the output drivers

<sub>**English** · [Deutsch](DShot-de.md)</sub>

The IOmcu has five output drivers: servo PWM (pulse-width modulation),
PPM (pulse-position modulation), DShot, bidirectional DShot and S.BUS. This page
describes the output signals of the first four and the replies they receive; the
fifth is in [S.BUS output](Link.md#sbus-output).

The rules every output obeys — travel, role, rest, slew, clamping, the ARMED state and
the silence timeout — are in `shared/outputs/` and are the same for all five.
This page is about the wire.

## Which board

IOmcu boards have different pin maps. Bring-up uses a Pico-form-factor
module wired by hand; boards with soldered output connections have
fixed assignments. A pin index on one board can mean a different pin,
or no pin, on another.

The IOmcu therefore says which board it is, in the hardware register of
the [identity page](Link.md#page-map), and the panel offers that board's pins
and no other. Changing board clears any selection, because a pin index on one
board means a different pin on another.

For a known board, the panel uses its built-in catalogue. This reviewed
catalogue identifies the signal occupying each reserved pin and remains
fixed while the bench runs.

An unknown board describes its pins on the
[catalogue page](Link.md#page-map): the exposed GPIOs, the pad number
printed beside each, and the use of pins reserved from outputs. This
lets the panel use an IOmcu that is newer than its built-in catalogue.

The [shape page](Link.md#page-map) adds the board outline, pad pitch and
the corner containing pad 1. With this information, the panel can draw
the board. If the shape page does not answer, the panel uses the
catalogue without a drawing. It does not guess a shape, because an
incorrect drawing could direct the operator to the wrong physical pad.

What a board cannot do is make one of its pins safe. The IOmcu reserves
its own set at its own end whatever the catalogue page says, so a catalogue
that is wrong costs a pin rather than the safety line. A board that neither
describes itself nor is known offers nothing: guessing a pin map is how an
output ends up on the safety line.

For a board with soldered outputs, the IOmcu configures the fixed
assignments. The panel displays the values it reads back and does not
allow edits that the board cannot support.

## Which pin

On a board that is wired by hand, no output pin is fixed in the firmware. A slot on the [OUTPUTS
page](Link.md#page-map) carries its pin number, so the pin is a setting rather
than a build.

The IOmcu refuses a pin it must not drive: GPIO 3 (the safety heartbeat),
GPIO 8 to GPIO 12 (the CAN (Controller Area Network) controller's SPI (Serial
Peripheral Interface) and interrupt), the four pins the bring-up module uses
and does not bring out — GPIO 23 (the MODE pin of the module's power converter),
GPIO 24 (VBUS sense), GPIO 25 (LED1) and GPIO 29 (VSYS sense) — and any number above
the last GPIO (general-purpose input/output) the module has: GPIO 30 and up, 29
being the top of the RP2350A. The set is the module's own and does not follow
the SDK board file the image is built for. The PD mini's pins on the SUPPLY
page are held to the same set. A write with a slot the IOmcu cannot bind is refused with BAD_VALUE and the
slots in force stay. From protocol 4.38 register `WHY` of the BIND page names
the cause ([page map](Link.md#page-map)), and OUTPUTS shows it on its reason
line.

A PIO (programmable input/output) block addresses 32 pins from a base
of 0 or 16. The base is fixed while the block holds a program. The
driver therefore selects a block when the slot is bound and its pin is
known. Binding is refused if no free block can reach that pin. On the
servo node (board 3) every block sits at base 16 and the blocks are
placed by fixed rules: PIO0 holds the fixed load, the outputs take PIO1
and PIO2, and a programming session's line holds one of them whole
([Link: Throttle outputs on board 3](Link.md#throttle-outputs-on-board-3)).

A plain DShot pad has its input enable cleared while its block drives it,
and gets it back at the stop, where the pad is the processor's and driven
low: nothing reads a plain line back. A bidirectional pad keeps its input,
because the receiver reads the reply on it.

## Servo PWM

Servo pulses use hardware PWM. The part provides 12 slices and
24 channels. Its counter runs at 1MHz, so the pulse count is in
microseconds and the frame period is 1,000,000 divided by the rate.

| | |
| --- | --- |
| Frame rate | 40 to 560Hz |
| Pulse | 400 to 2500µs and at most the period minus 1µs, refused outside |
| Resolution | 1µs |

A pulse is never as long as its frame. The longest one a frame carries is the
period minus 1µs, rounded down: the counter's last count, which leaves the
pin low for 1µs.

| Rate | Period | Longest pulse |
| ---: | ---: | ---: |
| 560Hz | 1785µs | 1784µs |
| 500Hz | 2000µs | 1999µs |
| 400Hz | 2500µs | 2499µs |
| 399Hz and below | 2506µs and more | 2500µs, the ceiling |

A CHAN_CFG, OUTPUTS, BIND, SERVO or PROG write that would leave a PWM output
with a longer endpoint is refused with BAD_VALUE, and nothing changes. The
rate judged is the one the output runs at: SERVO's for a surface while that is
not 0, the slot's own otherwise. A standard 1000 to 2000µs servo therefore
takes 499Hz and is refused at 500Hz and 560Hz. A stored slot whose endpoint
does not fit its own rate starts unbound. The rule is `out_pwm_pulse_max()`
and `outputs_pulse_check()`; [the link](Link.md#a-pulse-no-longer-than-its-frame)
has the pages' side.

A slice is two channels sharing one counter, so two pins on the same slice run
at the same frame rate. A second binding that asks for a different rate on a
slice already in use is refused rather than retimed, because retiming would
move an output that nobody touched.

The SERVO page sets one frame rate for its target. With the standard servo
ports as PROG's `TARGET` that is every PWM output whose first channel is a
surface, over the rate the binding gives the slot; with a programming port as
target it is that port's pin alone, and every slot keeps the rate its binding
gives it (protocol 4.19, [the link](Link.md#the-targets-frame-rate)). It is refused with
BAD_VALUE when it would move a surface away from the rate of the output beside
it on its slice, and while it holds a rate a CHAN_CFG or OUTPUTS write that
would do the same (a surface turned throttle, a throttle bound beside a
surface) is refused too. It is not kept: a restart runs each slot at its own
rate.

GPIO numbers fold onto the 12 slices. GPIO 0 to GPIO 31 take slice (pin / 2) modulo
8; GPIO 32 to GPIO 47 take slice 8 + (pin / 2) modulo 4; the channel is the low bit
of the pin number in both ranges. Two pins 16 apart below GPIO 32 are therefore
the same channel of the same slice, and above GPIO 32 the distance is 8. A
channel is one compare register and a compare register is one pulse width, so
the second pin of such a pair is refused rather than bound: binding it would
mux it onto the first pin's pulse width, and one lead would follow the other
with nothing on any screen to say so.

Six of those pairs are both free on the header the IOmcu offers: GPIO 0 and
GPIO 16, GPIO 1 and GPIO 17, GPIO 2 and GPIO 18, GPIO 4 and GPIO 20, GPIO 5 and GPIO 21, GPIO 6 and GPIO 22.
Either pin of a pair may be used; the two together may not.

## PPM

One pin, up to eight channels. A frame is a run of 300µs marks; the time from
the start of one mark to the start of the next is one channel's pulse width.
After the last channel comes a terminating mark and then the sync gap, and that
gap is what tells a receiver where the next frame starts.

Channels and frame rate are not independent. Eight channels at 2000µs already
spend 16ms of a 22.5ms frame. The bench refuses a frame whose sync gap would
fall below 3000µs, which is the shortest gap no receiver can read as a
channel: the channel ceiling is 2500µs.

The shortest frame that carries n channels whatever they are commanded to is

    n × 2500µs + 300µs + 3000µs

which is 23.3ms for eight channels — so eight channels at 50Hz is refused and
eight at 40Hz is not. The refusal happens when the slot is configured, not when
the sticks reach the end of their travel.

Polarity is a pad inversion, not a different program.

The frame plays from a pair of DMA (direct memory access) channels that
retrigger each other, so the processor is not in the timing path. The frame
buffer is rewritten in place while it is being played: a channel updated
mid-frame takes effect on the next frame, and the rest of that frame carries the
previous values.

## DShot

Sixteen bits: eleven of value, one asking for telemetry on the separate serial
wire, and four of checksum. Most significant bit first. There is no start bit
and no idle pattern — the bit period is the whole of the synchronisation, so
both ends agree on the rate by configuration.

| Bit | High for |
| --- | --- |
| 0 | 37.5% of the bit period |
| 1 | 75% |

The state machine runs at eight times the bit rate, because eight is the
smallest number of cycles that makes both those fractions whole. DShot600 is
therefore 4.8MHz.

The value is not a throttle across its whole range:

| Value | Meaning |
| ---: | --- |
| 0 | motor stop |
| 1 to 47 | commands: beeps, direction, 3D mode, save settings, extended telemetry |
| 48 to 2047 | throttle |

A command has to be repeated ten times before an ESC (electronic speed
controller) acts on it; sent once it does nothing, which looks exactly like a
driver that is not working.

The bench maps travel so that a command of zero is motor stop and everything
above it lands in 48 to 2047. A driver that mapped travel straight onto 0 to
2047 would send beeps and direction changes on its way up from idle. A command
above the span of 1000 maps to zero, motor stop, not to full throttle.

`out_dshot_bind()` returns false if the pin is already bound with a
different rate or mode. The existing output keeps running. Release the
pin before binding it with new settings.

Frames are due at 1kHz. That rate is not on the wire: the OUTPUTS page's rate
field is a bit rate for DShot rather than a frame rate, so the bench chooses it.
1kHz is twenty times the IOmcu's 50Hz sampling, fifty times the panel's 20Hz
poll, and well inside every ESC's own signal timeout.

The due times are a fixed grid, 1000µs apart (`OUT_RENDER_DSHOT_PERIOD_US`).
The IOmcu's main loop sends a frame on its first pass at or after the due
time, so a frame goes out late by up to one pass. A late frame moves no later
frame. Two rules bound the grid (`OUT_RENDER_DSHOT_MIN_US`, 500µs):

- a frame sent more than 500µs late puts the next due time 500µs after it;
- a pass after a stall of one period or more sends one frame, not one for
  each due time it missed, and the next due time is 500µs after it.

The gap between two frames is 1000µs plus the second frame's lateness minus
the first's, so gaps under 1000µs follow every late frame. At the due test the
gap is never under 500µs. On the pin it can be shorter by the time from the
due test to the frame reaching the PIO FIFO (first in first out): an interrupt
on core 0 taken in between, such as the USB (Universal Serial Bus) stack's,
delays that frame and not the next. `test_dshot_cadence` holds the grid, the
500µs, the stall and the wrap of the 32-bit microsecond clock.

The pins get 1000 frames a second while no pass is late by more than 500µs.
Two parts of a pass carry more work than the rest, and neither waits:

| Part of a pass | Length | Code |
| --- | --- | --- |
| A link request whose answer is more than one CAN frame, up to 8 frames for 32 registers | no wait for the bus: the answer is queued whole and leaves through the controller's 3 transmit buffers, oldest first, up to 3 frames per pump and up to 6 a pass (two pumps), each batch only after the one before it has left; a pump that loads 3 frames spends 51 SPI bytes, about 50µs at 10MHz, estimated from the byte counts, not measured | `can_service()` in `firmware/iomcu/src/iomcu_can.c`, `shared/can/can_txq.c` |
| The console report every 3s, up to 1,659 bytes in 12 lines | one line a pass, formatted only when the USB transmit buffer has room for 256 bytes; a host that stops reading costs one room check a pass; the cost of a line is not measured | `can_report()` in `firmware/iomcu/src/iomcu_report.c`, `shared/bench/report_steps.c` |

A pass longer than 500µs costs the frames due inside it. The report's last
line gives the longest pass, the passes over 500µs and the longest of each
of the two parts since the report before it
([Bringup](Bringup.md#iomcu)). Frames a second and the gaps between frames
on a pin are not measured with the grid.

**Nothing is sent while the bench is not driving.** No frames means no edges,
and an ESC stops on silence after its own timeout. Sending explicit zeros
instead would keep it armed and waiting, which is not what a bench that is SAFE
should look like from the ESC's side.

**A pin that sends no frames is driven low**, in both modes: from the bind to
the first frame, and from every stop to the next run. A stop is SAFE, STOP, an
error, a lost link and the failsafe edge; each one puts the bank to SAFE, and
the pass that does so calls `out_dshot_stop()`.

## Bidirectional DShot

The same frame with the line inverted and the checksum complemented, so an ESC
set up for one protocol ignores the other rather than acting on it. It is a
separate driver number on the [OUTPUTS page](Link.md#page-map), not a flag: the
two are different wires, not one wire with a setting.

After each frame the IOmcu releases the line and the ESC answers on it,
about 30µs later, with 21 bits at five quarters of the DShot rate. The
turnaround happens inside the PIO block — the transmitter releases the pin and
raises a flag, and the receiver starts on that flag — because 30µs is not a
deadline a loop can meet.

The reply is group-coded. Each nibble of a 16-bit value becomes a
five-bit code word chosen to produce frequent level changes. The
encoding is differential: each bit is the previous bit exclusive-ored
with the data. Decode it with `x ^ (x >> 1)`. The first transmitted bit
is zero, producing a falling edge from the idle level that marks the
start of the burst.

The 16 bits are twelve of payload and four of checksum, and the checksum is the
complement of the one on an outgoing frame. Every single-bit error is caught:
the check is the exclusive-or of the four nibbles, and a flipped bit changes
exactly one of them.

The payload is a period, not a speed:

    period_us = mantissa (9 bits) << exponent (3 bits)
    electrical rpm = 60,000,000 / period_us

A payload of 0x0FFF means the motor is not turning.

### The inversion lives on the pad, and it goes on last

The line is inverted by the pad's output override rather than by the PIO
program, so the same pin still reads the line's true level once the
transmitter has let go of it, and the pull-up holds the idle in between.

The override is applied **after** the state machine's initialisation, never
before. That initialisation begins with `pio_gpio_init()`, which is
`gpio_set_function()`, which assigns the pad's whole control register instead
of masking it. The override lives in that register and is lost. The pull-up is
not, because pulls are in the pad block, so a pin that lost its inversion still
idles high and looks like a protocol fault rather than a pin fault.

Binding reads the register back and fails if the required polarity
was not set. Initialisation order is therefore critical; no other
part of the driver detects the loss of inversion.

### A stopped pin is driven low

Between the frames of a run the line idles high on the pad's pull-up, 32 to
86kΩ at 3.3V. A pin that sends no frames does not: from the bind, and from
every stop, the IOmcu drives it low. A line high with no frames on it is the
bootloader entry condition of the family S (BLHeli_S), Bluejay and AM32 ESC
firmware.

The low is driven by the PIO block. The pin's output latch is set to 1, which
the pad's inverter turns into a low, and then its direction to output. The
latch goes first, so a pad driven high by a cut frame goes straight to low.
The pad stays on the block, so the inversion set and read back at the bind
stays in place. The pull-up goes on after the pin is driven low, so the bind
shows no high.

On ARM the line goes back to its high idle at least 500µs before the first
frame:

| Step | Time | Code |
| --- | --- | --- |
| The first due pass of the run releases the pin onto its pull-up and sends nothing | 0 | `service_dshot()` in `shared/outputs/out_render.c` calls `out_render_hw_dshot_wake()`, which calls `out_dshot_wake()` (`firmware/iomcu/src/outputs_hw.c`) |
| The first frame: the first of the ten `DSHOT_CMD_EDT_ENABLE` repeats at zero throttle | the next due time: 1000µs after the wake pass's due time (`OUT_RENDER_DSHOT_PERIOD_US`), and at least 500µs after the wake (`OUT_RENDER_DSHOT_MIN_US`) | `out_dshot_send()` |
| The command after the ask | 11ms into the run | `service_dshot()` |

The ESC sees the line high for 500µs or more before the first frame: 1000µs
minus the length of the pass that arms, because the wake pass's due time is
the clock of the last pass at SAFE. The wake pass
sends no frame, so the ask keeps all ten repeats. `out_dshot_send()` on a pin
still at its low rest releases it and sends nothing, so no frame starts from a
low line. `test_out_dshot` holds the pad's level at each step, `test_outputs_hw`
the 1000µs after an on-time wake, also across the wrap of the 32-bit
microsecond clock.

A pin handed to the ESC signal wire session is released first: it is a plain
input, the session sets the line, and the low rest does not apply to it.
After the session the pin is bound again and rests low.

While the pin rests low, a connected ESC runs its own firmware and sees no
signal. It is not armed: it gets frames only after ARM. Its tones in that
time are its own no-signal tones, not a bench fault:

| Firmware | Tone without a signal | Setting that changes it |
| --- | --- | --- |
| BLHeli_S, Bluejay | the beacon, after the beacon delay | Beacon Strength, Beacon Delay |
| AM32 | the start tune, after a restart every 2s | beep volume, 0 to 11, last row of the INPUT tab in the [ESC signal wire](EscWire.md) session; 0 silences every tone, also at power-up and at ARM |

The AM32 row follows the AM32 source (`Src/main.c`, the 2s signal timeout
while not armed); single AM32 versions are not checked.

Not measured: the rise time of the released line, which depends on the
pull-up and on the line's capacitance; which idle time an ESC needs before
its first frame; whether an ESC that restarts on a low line, as AM32 does
after 0.5s to 2s without frames, takes bidirectional DShot from the frames
that follow.

### The reply is sampled, not timed

The IOmcu samples the line at five times the reply's bit rate and decodes
in software. The ESC's bit rate comes from its own crystal, a percent or two
from the bench's, and 21 bits is long enough for that to walk a fixed sample
point off the end of a bit — so the decoder resets its phase at every
transition, the way a UART (universal asynchronous receiver-transmitter)
resynchronises on a start bit, and reads each bit from the middle of its window.
`test_dshot_telem` holds this against a reply laid down at 4.75 and 5.25 samples
a bit.

### Pole count

An ESC reports electrical periods and has no idea what it is bolted to, so
mechanical rpm (revolutions per minute) needs the motor's magnet count. That is
the one number the wire does not carry. The panel sends it from the `Motor
poles` setting when an IOmcu starts answering, again whenever the setting
changes, and again before the write that switches to ARMED if a change is still owed, on
the [CONTROL page](Link.md#page-map). A write nobody answers stays owed and
goes out again at the next 50ms poll; one the IOmcu refuses is not
retried, and waits for the next edit or link-up edge.

The IOmcu reports no speed until it receives the pole count. It leaves
the field empty because a guessed count could produce a plausible but
incorrect speed.

That covers zero only. Any even count between 2 and 42 is accepted and sets the
rpm valid bit. An odd one is refused, because a typo that reached the far end
would put a plausible wrong speed on the screen. So an IOmcu holding an
out-of-date count reports the actual speed times the motor's poles over the
count it holds. Fitting a 12-pole motor to a bench still holding 14 reads
14.3% low; leaving 12 in place for a 14-pole motor reads 16.7% high. The
direction follows the edit, and the ends of the range are a factor of 21
either way: a 42-pole motor converted as 2 reads
twenty-one times its speed, and a 2-pole motor converted as 42 reads a
twenty-first of it. The ordinary edit is the one to watch, because a factor of
21 is wrong on sight and 14% is not.

### Extended telemetry

An ESC sent command 13 interleaves temperature, voltage, current, stress and
status frames between the speed ones, marked by the top nibble of the payload.

The bench asks with command 13 and asks again until the ESC answers. One ask
is ten frames of command 13 in a row, 10ms at 1kHz. An ask goes out only in
place of a zero-throttle frame, so it never delays a throttle, and command 13
is inside the command range, so nothing turns while it goes out:

- the first ask starts at the first zero-throttle frame of a run;
- the next starts 500ms after the last repeat of the one before, while the
  throttle stays at zero;
- a throttle above zero goes out on its own frame, and an ask it interrupts
  starts again from its first repeat;
- asking stops at the first extended frame that comes back, or after 10 asks
  without one;
- every run asks again, because extended telemetry is a runtime setting an
  ESC forgets when it restarts, and an ESC can be swapped between runs.

The repetition is for ESCs with AM32 firmware. An ESC with AM32 2.21 takes a
command only while it is armed and its motor is stopped, and it arms itself
after 1s of zero throttle, counted from the first frame it hears (`Src/dshot.c:157`,
`Src/main.c:1353-1356`). A bench that is SAFE sends no frames, and the AM32
firmware restarts after 0.5s without one when armed and 2s when not, so
every run starts from an ESC that has not armed. An ask made only in a run's
first 10ms arrives before the ESC can take it. `test_dshot_edt` holds the
schedule against a model of those rules: an ESC with AM32 firmware starting
from silence at zero throttle takes the third ask, 1.02s into the run. Speed
does not depend on any of this: an ESC with AM32 firmware answers a
bidirectional frame with a period whether or not it was asked.

Each of the ten frames carries the telemetry bit set. On a value of 1 to 47
that bit is what marks the frame as a command for the BLHeli_S firmware
family (Bluejay): it discards a command whose telemetry bit is clear and zeroes its
repeat counter with it, so ten frames without the bit never reach the six
repeats its command handler counts. The AM32 firmware has no such gate and
acts on either.
On a bidirectional pin the frame is `0x01B5` with the bit and `0x01A4`
without it — a different payload and a different checksum nibble.
`test_dshot_frame` holds that word. The bit's other meaning is a request on
the separate serial telemetry wire, which nothing on this bench reads.

The two frame kinds cannot be told apart from the bits alone: the nibble that
marks an extended frame is an ordinary exponent and mantissa in a speed frame,
and only an ESC with extended telemetry enabled guarantees the normalisation
that separates them. The decoder therefore takes the mode as an argument
rather than inferring it, and `out_render.c` passes true from the first repeat
of the first ask on. An ESC with AM32 firmware answers command 13 once, with a
status frame
(`0xE00`) after the sixth repeat, and that frame read as a speed is a period
of zero and no answer.

An ESC that does not know command 13 ignores it and keeps sending periods.
Those still read as periods: a frame is taken for an extended one only when
the mantissa's top bit is clear and the type nibble is not zero, which an ESC
that normalises its exponent never sends. An ESC that does not normalise is
the case this cannot survive, and no such ESC has been tried.

These telemetry frames are the bench display's source of the ESC's
temperature. They give its voltage and current as well while no INA228 is
enabled on the SENSE page; with one, voltage, current and power are the
INA228's. Each telemetry value has a staleness window of 2000ms, compared with 200ms
for speed. Extended frames arrive a few times per second, while every
frame returns a period. Power is calculated from voltage and current
and remains empty until both have arrived.

## What has not been confirmed on a wire

The implementation is written from the published description of the protocol.
Everything below is exercised by the host suite against frames the same code
builds, which proves the arithmetic and not the wire.

The observation below comes from one ESC without an instrument on the
pin. It provides evidence of operation, not a wire measurement.

- **Bidirectional DShot600 against one ESC** (#172): a Skystars 35A running AM32 2.21, target `JUPITER_35A_F421` (the AM32
  configurator shows it cut to `JUPITER_35A_F42`), on a 4S pack, bound to
  GPIO 0. Release 0.8.2 decoded its speed (2593rpm). Release 0.9.1, with the
  repeated ask above, turned its extended telemetry on: at 0% throttle
  MOTOR & ESC showed 14.75V, 72.0A and an ESC temperature of 41°C. The
  tester reported the voltage as correct. The current and the temperature
  were decoded and checked against nothing: 72.0A at idle, and 81.00A read
  by DshotDisplay from the same ESC on another day, look like an input with
  no current sensor behind it rather than a measurement.

Nothing here has been on an oscilloscope, and every bidirectional item below
is unconfirmed beyond that one ESC:

- the reply rate of five quarters of the DShot rate;
- the leading-bit convention of the group code;
- the turnaround delay, and whether 30µs is what an ESC actually waits;
- the units of the extended-telemetry current (1A per count) and
  temperature (1°C per count) frames, and the stress, status and debug
  frames; only the voltage (0.25V per count) has been read against a value
  the tester knew;
- whether ESCs with firmware other than AM32 accept command 13 under the
  repeated ask: ESCs with Bluejay and BLHeli_32 firmware are not measured;
- whether the specification's "wait at least 35ms" note belongs to command
  13 or to command 12 (save settings). The table admits both readings, and
  the bench waits neither way: the frame after an ask's tenth repeat is the
  throttle, or another zero-throttle frame, at the next due time. Settling
  it needs the specification text rather than a board;
- every bit timing, against a real ESC's tolerance rather than against the
  specification;
- the low rest of a stopped bidirectional pin and the release 500µs to 1000µs
  before the first frame, and whether an ESC completes its arming after them;
- the frame rate and the gaps between frames on a pin with the due-time grid.

## Where the code is

| | |
| --- | --- |
| Frames, group code, checksum, speed, sampler | `protocols/dshot/` |
| PPM frame layout | `protocols/ppm/` |
| Travel, role, rest, slew, the ARMED state, timeout | `shared/outputs/` |
| Which PWM slice and channel a GPIO reaches | `shared/outputs/out_pwm_map.c` |
| PIO programs and their drivers for PPM and DShot | `protocols/ppm/rp2350/`, `protocols/dshot/rp2350/` |
| Hardware PWM backend | `firmware/iomcu/src/out_pwm.c` |
| Binding the bank to the pins, the order of binds and the frames | `shared/outputs/out_render.c` |
| The pin drivers behind the binding | `firmware/iomcu/src/outputs_hw.c` |
