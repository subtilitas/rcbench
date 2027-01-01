# Safety

<sub>**English** · [Deutsch](Safety-de.md)</sub>

This page describes how the bench stops, which external circuit the design
requires, and which behaviours are intentional.

The project is under development. The State column below names what is
built.

## Stop mechanisms

| Mechanism | Covers | State |
| --- | --- | --- |
| Heartbeat stops | the panel is wedged, reset, browned out or unplugged; a pressed STOP | generated and monitored at both ends; the monostable it gates is not fitted |
| IOmcu silence watchdog, 200ms | the link is dead in either direction | built and tested |
| IOmcu loop watchdog, 500ms | core 0 of the IOmcu stops passing its main loop: a fault, a `panic()`, a loop that does not end | built; the decisions are host-tested (`test_loop_watch`, `test_reset_cause`) |
| STOP command over the link | a deliberate stop, acknowledged and reported | written |
| Render-loop watchdog, 1000ms | the panel's render loop stops passing while the bench is ARMED, a SERVO run on a servo node port asks or runs, a SERVO NODE TEST run is past PREP, the servo node reads ARMED, ARM ASK or switching or its ARM card waits whatever started it (ARM NODE included), the supply output is on or the carrier's programming-port 5V is live | built; the decision is host-tested (`test_frame_watch`) |

A pressed STOP stops the heartbeat, switches the panel's own output model to SAFE
and writes ARM = 0 to the control page. While the link is up the panel
writes ARM and THROTTLE at every 50ms poll; an explicit switch to ARMED waits until the
IOmcu reports the heartbeat trusted, writes CLEAR (0x5AFE) on its own,
then ARM, THROTTLE and MOTOR_POLES in one frame, and a NACK (negative
acknowledge) from the IOmcu to either leaves the panel SAFE.


One touch of STOP latches it, a hold of 2s resets it
([STOP: stop and reset](Stop.md)).

### IOmcu loop watchdog

Every fail-safe of the IOmcu is polled from the main loop of its core 0:
the heartbeat monitor, the link's 200ms silence, the step of the outputs
and the supply's pass. A PWM output and a PPM frame repeat without the
processor, and the PD mini's output and the programming ports' 5V stay as
last commanded. The RP2350's watchdog ends a core 0 that stops passing the
loop: it resets the chip 500ms (`LOOP_WATCH_PERIOD_MS`) after the last
feed. The rules are in
[`loop_watch.h`](https://github.com/subtilitas/rcbench/blob/main/shared/safety/include/loop_watch.h).

| | |
| --- | --- |
| Feed points | the top of a pass of the main loop, once a pass, and right before every flash window (an erase or a program of the output store or of the update), so a reset does not fall into a write; nowhere else. Only the first 6 windows of a pass are fed, the most a pass holds: a loop that keeps opening windows gets no further feed and is reset 500ms after the sixth |
| Enabled | at the first pass, after the boot path |
| Not enabled | while the image runs on trial after an update, until its BUY: the boot ROM owns the watchdog for 16.7s then. Never in the bench console build (`IOMCU_CONSOLE=ON`), except that of the servo node(9x), which always runs it ([its console image](#the-servo-node9xs-console-image)) |
| A debugger | a core halted by a debugger pauses the count |
| Not watched | the boot path before the first pass, 3,500ms at most for the PD mini's switch-off; core 1, which reads the sensor bus |

What the reset does to the outputs:

| Output | After the reset |
| --- | --- |
| PWM, PPM, DShot and the programming ports' lines | every pad is released at the reset: no pulse, no frame. An ESC (electronic speed controller) stops on its own signal timeout, a servo holds no position |
| Programming ports' 5V (rbmod carrier, GPIO 21) | released at the reset, driven low as the first act of the start |
| PD mini output | stays on through the reset; the start switches it off within 3,500ms (`SUPPLY_PAGE_BOOT_OFF_MS`) when its wiring is saved |
| Arm latch | set from the start until a CLEAR: nothing drives before the operator holds ARM |

The longest time from the stop of core 0 to the pads' release is 500ms.

The wired bench and the rbmod carrier use the Waveshare RP2350-CAN module.
Waveshare's [product page](https://www.waveshare.com/rp2350-can.htm) names
its flash as P25Q32SH-UXH-IR; the firmware does not read the part out. The
Puya P25Q32SH datasheet, V1.8 of 2023-10-27, table 5-4, gives a sector
erase of 16ms typical and 30ms maximum and a page program of 1.6ms typical
and 2.5ms maximum. The longest window is the update's 4KiB sector, 16
pages: 40,000µs, and 2,000µs taken for the way into and out of the flash's
command mode.

The period against the longest time between two feeds, 108,250µs:

| From the feed before a flash window to the top of the next pass | µs |
| --- | --- |
| the window's wait for core 1 to stop, `OUT_STORE_LOCKOUT_MS` | 10,000 |
| the window at the part's maximum | 42,000 |
| its wait for core 1 to start again | 10,000 |
| 2 TONE rewires, `TONE_CORE1_WAIT_US` each | 10,000 |
| `can_drain()` before the update's restart | 35,000 |
| the store's console line | 1,000 |
| the rest of a pass, measured maximum | 250 |

500ms is 4.6 times that sum. One window may take 433,750µs before the
reset falls into it, 10 times the part's maximum. A window measured
19,178µs on the bring-up module (an erase and a page program, 1 sample). A
pass holds 6 windows at most; no pass with all of them was measured.

A restart by this watchdog prints `reset LOOP_WATCHDOG` on the IOmcu's
console ([Bringing up the link](Bringup.md)) and sets STATUS fault bit 7
(`LINK_FAULT_WATCHDOG`, link protocol 4.39) until a CLEAR. The panel treats
the bit as an error at the read that first shows it: the bench goes to SAFE
and the supply's output off, the band shows `FAULT 80` and the alert
`THE IOMCU HUNG AND RESTARTED ITSELF. HOLD ARM TO GO ON; REPORT IT IF IT RETURNS`. The bit goes with the next ARM, ARM + START's
FAILSAFE CLEAR or STOP's reset. The boot ROM's own 16.7s timer on an update
that is not bought, and a restart asked over USB, do not set it.

### Render-loop watchdog

The control task reads touch, tests STOP's rectangle and beats the heartbeat
without the render loop. A render loop that stops leaves STOP working and
nothing else. DISARM, the throttle slider, the servo dial and OUTPUT OFF are
the render loop's, and the outputs keep their last command.

The render loop increments a counter once per pass. The control task reads it in
every 5ms pass and inside every link exchange's wait. While the bench is
ARMED, while a SERVO run on a servo node port asks or runs
(`snl_watched()`), while a SERVO NODE TEST run is past PREP, from its
ARM until the node reads SAFE after its end (`snt_watched()`), while the
servo node reads ARMED, ARM ASK or switching or the pair holds or waits
for an ARM of it, whatever started it, ARM NODE alone included
(`srv_pair_node_live()`), while the supply output is on, or, on the rbmod
carrier, while the
programming ports' 5V counts as live for the gates
([The carrier's programming-port 5V](#the-carriers-programming-port-5v)),
a counter that has not moved for
1000ms (`FRAME_WATCH_MS`, `shared/safety/include/frame_watch.h`) is a stop
of the bench's own, through the path STOP takes:

- the heartbeat drops in the same pass, and the IOmcu fails safe within
  150ms;
- the supply output switches off in the same pass;
- a SERVO run on a servo node port ends with the STOP: no command goes to
  the node after it;
- the alert `The screen stood still for 1s, so all is off. Hold ARM to go on; report it if it returns.`
  shows when the render loop draws again. A loop that never draws again
  shows nothing new.

The stop latches as STOP does. A loop that recovers arms nothing and switches
nothing on; only the next switch to ARMED or STOP's reset clears the latch. One stall makes
one stop, and the next stall starts at the counter's next move.

The clock starts at the counter's last move, not at the arm. A loop that
froze after it posted ARM or ON stops the bench in the first pass that finds
it ARMED or the output on. The watchdog does not stop a SAFE bench when both the supply output and
the programming-port 5V are inactive. Installing a panel update, loading a
log on LOGS or saving settings can stall the loop in this state. The install starts only on a SAFE
bench with the supply off and withholds the heartbeat on purpose while it
writes. At start-up the bench is SAFE with the supply off.

The timeout is 1000ms because of the longest passes the render loop makes
on a screen that drives an output:

| Call in the pass | Longest |
| --- | --- |
| PPA (Pixel-Processing Accelerator) copy for Screen rotation 180° | 50ms budget (`GFX_TURN_BUDGET_US`), then a copy of the 1,228,800-byte frame on a timeout, not measured |
| Flip: the wait for the frame-done event | 200ms (`FLIP_WAIT_MS`) |
| Paint, a full repaint included (a keypad opening, a screen change) | not measured on the ESP32-P4 |
| A command to the control task into a full queue | 5ms per command |
| The console line every 300 frames | about 11ms at 115200 baud, not measured |
| Settings save | never on an ARMED bench, with an arm waiting, or with the supply on or an ON queued (`flash_gate_open()`) |
| The servo programmer's look at the card (SERVO > KST) | one card status command or a mount, then the read of its record (`KST.TXT`); each card command is bounded by the driver's 1000ms, not measured |
| LOGS: the list, a log's open and its plot | counted as progress per directory entry and per read (`panel_card.c`); one read is bounded by the card driver, not measured |

The bounded part, 50ms + 200ms + the copy + the paint, is about 300ms.
1000ms is about three times that, and twice the 500ms after which a silent
touch controller switches the bench to SAFE.

Current limitations:

- A display that stops sending frame-done events makes every flip wait
  200ms. The loop then passes about 4 times a second, and the watchdog does
  not fire: DISARM and the other controls still act, on a picture that does
  not change.
- The servo programmer looks at the card on the render task, with the
  supply output on during a session. A status command or a mount that takes
  1000ms or more, for example behind another task's write on the same card,
  stops the bench and ends the session.
- Leaving SERVO while an open session of a programming port holds the supply
  keeps the output, or the carrier's programming-port 5V, on until the port
  is released. A single card read of 1000ms or more on LOGS then stops the bench and
  ends the port's session.

## A supply belongs to the screen that switched it on

Every ON of a voltage is a 2s hold on a control that names it, and every OFF
acts on the press. Leaving the screen that switched the PD mini's output on
switches it off: SUPPLY, SERVO, ESC STICK and RECEIVER (`supply_by_t`), and the
same holds for the carrier's programming-port 5V. The leave counts for an ON
that is asked, on its way or without an answer yet. An output another screen
switched on stays as it is, one no screen switched on goes off (below). While a programming port holds the supply the OFF
is owed and goes when the port lets go. RECEIVER's servo supply feeds the
outputs the receiver drives: leaving it sends the DISARM and the OFF in the
same frame ([The servo supply](Receivers.md#the-servo-supply);
`test_analyser_supply`).

DISARM on LIVE, SWEEP, RUDDER and RECEIVER switches every output off on the
press: the bench to SAFE, PROG 5V and the PD mini's output off, whichever
screen switched them on, an ON on its way included (`svs_all_off()`,
`analyser_supply_all_off()`). On RECEIVER the receiver on PROG 5V loses its
supply with the servos.

## Errors

The rule: an error switches every output off and the bench to SAFE. An
error is a fault that ends what the bench drives. The operator's own OFF,
DISARM and edits are not errors.

The outputs are the bank's servo PWM slots and DShot throttle channels, the
four programming ports (servo PWM, DShot, the KST line, the Hitec line), the
PD (Power Delivery) mini's output, and on the rbmod carrier the programming
ports' own 5V on GPIO 21 ([The carrier's programming-port 5V](#the-carriers-programming-port-5v)). The phase tap on the TONE page is an
input and drives nothing. The panel has no wire to any output: it acts
through the link and the heartbeat, and the IOmcu acts on its own when
either goes.

| Fault | Servo PWM and DShot, on the bank and the ports | KST and Hitec sessions | PD mini output | Who acts |
| --- | --- | --- | --- | --- |
| Link silent 200ms, the IOmcu running | no pulse from the same pass | cut, line released | asked off in the same pass, an OFF held for a write included | the IOmcu (`safety_gate_step()`); the panel latches a stop when ARMED |
| The IOmcu held in reset or BOOTSEL | pins are inputs | pins are inputs | stays as it was | nobody: [Hardware limits](#hardware-limits) |
| The IOmcu restarted | latched SAFE until CLEAR and ARM | none open | read and switched off before the rest of the start-up | the IOmcu (`supply_boot_off()`) |
| Heartbeat lost at the IOmcu | no pulse within 150ms | cut | asked off, an OFF held for a write included | the IOmcu |
| The panel restarted, wedged or unplugged | no pulse within 150ms | cut | asked off | the IOmcu, by the heartbeat |
| The panel's render loop stopped 1000ms | no pulse within 150ms more | cut | off | the panel's control task (`frame_watch.h`), then the IOmcu |
| STOP | no pulse within 150ms | cut | off | the panel, then the IOmcu |
| A run's meter or supply fails (`no INA3221 window for 0.2s` and the other errors in [Servo, What ends a run](Servo.md#what-ends-a-run)) | SAFE | none open: a run is ARMED | off | the SERVO screen |
| A run's AS5600 output encoder, in use from the start, not answering for more than 300ms, or again less than 10s after the start of the last time (`AS5600 not answering`, `AS5600 dropped out twice in 10s`); with ANGLE SOURCE IMU the same gaps of the IMU's readings (`IMU not answering`, `IMU dropped out twice in 10s`), with ANGLE SOURCE NODE of the angle node's (`NODE not answering`, `NODE dropped out twice in 10s`); a shorter, rarer gap does not end the run ([Servo, The output encoder](Servo.md#the-output-encoder)) | SAFE | none open: a session is SAFE already | off | the SERVO screen |
| A session cut by the link or the heartbeat | as in the rows above | transaction cut | off, after a frame on the wire, 12ms at most | the IOmcu |
| A card write fails during a run, or the final commit or close of the run log or of the automatic test's CSV (comma-separated values) file after it, once a run | SAFE | the port's supply off, after a write that runs ([below](#a-programming-ports-supply)) | off; a port's after its write, 10000ms at most | the panel (`card_faults_follow()`), the IOmcu for the write |
| The panel's supply trip (CURRENT TRIP or VOLTAGE TRIP on SUPPLY) | SAFE | the port's supply off, after a write that runs | off; a port's after its write, 10000ms at most | the panel, the IOmcu for the write |
| An INA3221 channel over its limit | SAFE | the port's supply off, after a write that runs | off; a port's after its write, 10000ms at most | the panel, at the 200ms read of `OVER`, with one console line a channel ([Screens](Screens-setup.md#sensors-the-ina3221-parts)); the IOmcu for the write |
| The carrier's programming-port 5V missing or lost under an ON, the panel's or a session's: no INA3221 window of 4750mV or more by 200ms after the ON, or 2 new windows under 3000mV 500ms or more after it ([Carrier, PROG 5V missing or lost](Carrier.md#prog-5v-missing-or-lost)) | SAFE | the session's 5V off, after a write that runs; under a session the finding waits for a page read that still reads GPIO 21 on | off | the panel, with one alert and one console line; the IOmcu for the PROG_SUPPLY OFF |
| A run's current limit: Stall threshold, constant current, 3.0A, 1.0A for 400ms | SAFE | none open: a search is ARMED | off | the SERVO screen |
| A step of SERVO's start sequence fails on LIVE, SWEEP, RUDDER or RUDDER AUTO: PORT PWM, PROG 5V or the PD mini not read back within 1000ms, not ARMED within 500ms, a tap on the hold, a STOP ([Servo: AUTO end points](Servo.md#auto-end-points)) | SAFE | none open: ARM is refused while a session holds a port | off; PROG 5V off as well | the SERVO screen (`svs_all_off()`) |
| The PD mini's own protection, its input sagging, no answer, no reading, an ON refused or let go, an output or set point that would not take, an ON taken across lost touch events | SAFE | the port's supply off, after a write that runs | off where it can be switched: the module's protection and a sagging input at once, a write included; the rest after a port's write, 10000ms at most | the IOmcu's driver for the output, the panel for SAFE |
| A KST or Hitec operation ends in a fault of the servo or the wire (`kst_link_outcome_fault()`, `hitec_prog_ses_fault()`), or the ESC_WIRE page reports `FAULT` or reaches `NOT_BACK` (`page_req_faults()`) | SAFE already: a session runs on a SAFE bench | the port's supply off; the operation has ended | off | the panel (`prog_faults_follow()`) |
| The M5Stack Dial lost while ARMED, while an arm waits, or while a SERVO run on a servo node port asks or runs, a SERVO NODE TEST run is past PREP, or the servo node is armed or its ARM card waits whatever started it, ARM NODE alone included (`snl_dial_live()`, `srv_pair_node_live()`; the STOP reaches the node): 1000ms without an EVENT after its first one, or the disconnect ([The M5Stack Dial](Dial.md#the-link)); each loss one error | SAFE | none open: a session runs on a SAFE bench | off | the panel's control task (`dial_faults_follow()`), from the count the Bluetooth task keeps |
| The power node's readings lost in a run that reads BENCH, MOTOR & ESC's or ESC STICK's, while ARMED or while its arm waits, with INA228 SOURCE NODE: no reading for more than 300ms, or a second gap less than 10s after the start of the last, the rule of the measurement sensors; a SERVO or OUTPUTS run reads no INA228 and does not end on the node; such an ARM is refused while the node is OFF or sent no reading in the last 100ms ([The sensor nodes](Nodes.md#the-panel)); the readings feed no protection | SAFE | none open: a session runs on a SAFE bench | off | the panel's control task (`pnode_faults_follow()`), from the count the Bluetooth task keeps |

SAFE means the panel asks DISARM. The request withholds the heartbeat while
it stands, so the IOmcu fails safe within 150ms even when the panel's
control task waits in an exchange. A bench that is SAFE already gets no
second DISARM: on a SAFE bench the withheld heartbeat would end a
programming port's session for no output it drives. The rule is
`error_stop()` in `shared/safety/error_stop.c`, under `test_error_stop`.
The control task applies it where it finds an error through
`shared/safety/error_sites.c`, under `test_error_sites`.

Nothing comes on after an error by a command given before it. Every ON of a
supply, every ARM, throttle and servo command and every FAILSAFE CLEAR
carries the count of errors from before its hold ended. A run asks some of
its ONs and ARMs seconds later: those of an automatic test, a LIMIT RUN, a
RUDDER AUTO, a batch's centering, SERVO NODE > TEST and an ESC STICK run
carry the count from the hold that started the run (`run_span_on()`). The
control task refuses a command whose count has moved (`cmd_on_judge()`,
`cmd_judge()` in `shared/safety/cmd_judge.c`, under `test_cmd_judge`) and
compares an ARM's counts again after the last drain of the touch queue. The
error's own alert stands, and the screen reads SAFE. An ARM or an ON
refused because a pressed STOP, its reset, a DISARM, an OFF or a lost touch
came after it names that in the band (`cmd_say_arm()`, `cmd_say_on()`). A stop
the bench made itself, for a lost link or a refused ARM write, has an alert of
its own, and that one stands. A target that changed since the press has its own words
([An order goes to the target it was pressed for](#an-order-goes-to-the-target-it-was-pressed-for)).

The IOmcu switches a programming port's supply on by itself once a session
starts there, so a start carries the count too: CONNECT of KST, Hitec, ESC
wire and YGE, on a programming port of the bench and on a servo node's port,
from its tap or hold to the ENTER that ends it. The count is the one read as
the frame before began (`cmd_asked_step()`), older than a touch still in the
queue and than a hold a page acts on one frame later. A start with an older
count is refused (`kst_prog_cmd_late()` and its three siblings), one not yet taken by
the IOmcu or the node is dropped at the error (`kst_link_error()` and its
siblings), and the page reads `An error switched the outputs off before the
start. Try again.` An operation of an open session goes on, a WRITE among
them, and so does LEAVE.

A KST or Hitec CONNECT that asks whether a servo is there takes a silent
servo as the answer, not as a fault: the CONNECT of a run that reads the
maker from the servo while it has another maker to try, under
`test_servo_run_search`, and each CONNECT of SERVO NODE's READ ALL 9. With no
servo at the last maker's CONNECT the run ends as an error. A supply that
does not switch and a lost link are errors at every CONNECT, and so is a
wrong or cut answer to Hitec's. KST's entry cannot tell an answer it cannot
read from silence: a cut answer, a wrong one and a line held high end it with
the same result, no servo answered (`enter_advance()` in
`protocols/kst/kst_session.c`), and a CONNECT that asks takes them as silence.

The rows above are an IOmcu of link 4.31 or later. With an older IOmcu a
programming port that holds the supply keeps it through an error the panel
finds: the panel asks DISARM and sends no OFF, since that IOmcu would cut a
write to the servo's memory in the middle (`error_sites_keeps()`). That
covers every error above that the panel finds, among them a supply that
stops answering or gives no reading, an ON taken across lost touch events,
and an ON the SUPPLY page refuses while a port's ON is on it. The following still switch the supply off, regardless of who holds it:

- the heartbeat or the link going: the IOmcu cuts it;
- the panel's own supply trips, CURRENT TRIP and VOLTAGE TRIP: the panel
  switches the output off first (`error_sites_cut()`);
- the PD mini's own protection and a sagging input: the module or the
  IOmcu has switched the output off already, and the panel follows
  (`error_sites_page_keeps()`). An ON the page let go is followed off the
  same way; the page lets an ON go only with no port holding it.

A port holds the supply while two words say so: the SUPPLY page's FLAGS
bit 11 (`LINK_SP_PORT`) as the panel last read it, and a KST or Hitec
session with a port as the panel last read the KST or HITEC page
(`supply_link_port_holds()`). The hold ends at the first of the two that
says it ended. On an IOmcu older than 4.29 a Hitec session holds the supply
from a POWER's OFF to the end of its listen, and an error between two
POWERs switches it off. An IOmcu older than 4.13 has no such bit, and no
port holds the supply there. The panel reads the SUPPLY page every 100ms
while the PD mini is in use, the KST page every 50ms while its port is out
of PWM, and the HITEC page every 100ms while it holds a port and every 5ms
while a request runs. A port that takes the supply between two reads of
the SUPPLY page gets the OFF of an error in that gap. A port that lets go
counts until the first answered read of either page that shows it gone. An error between the IOmcu letting go and that read leaves the
output on (current limitation, IOmcu older than 4.31 only); the gap grows
while the reads go unanswered. From 4.31 the hold changes nothing: the
panel writes the OFF either way, and the IOmcu holds it for a write that
runs.

The carrier's programming-port 5V has no such exemption. Its page, PROG_SUPPLY,
exists from 4.32, and every IOmcu that serves it holds the OFF for a write; its
own port bit (`LINK_PS_PORT`) does not enter the rule. On the carrier a KST or
Hitec session leaves the SUPPLY page's bit clear, since the ports run from the
5V and not from the PD mini (`ports_tell_supply()`). Such a session does not
keep the operator off the PD mini either: SUPPLY takes OUTPUT ON and set points
through it (`supply_link_session_blocks()`), and the IOmcu takes them. An ESC
session sets the bit on every board, the carrier too, since SWITCHED powers the
ESC from the PD mini. SUPPLY then refuses set points and ON and says the ESC
programmer holds them (`SUP_HELD_REFUSED_ESC`). On any other board a session
with a port keeps both off the PD mini, and only OUTPUT OFF works.

A port holds the PD mini's output only. The panel's model has no port on
it, and an error switches it off. A supply that stops answering or gives
no reading with no port holding it is switched off, so that it does not
come back on by itself when it answers again. With a port keeping it, the
fault is acted on and named once while it stands, again when it turns
into the other fault, and once more when the port lets go, which switches
the output off. An ON the page refuses for a wiring the settings name and
the page refused is the port's again while the port holds the page
(`supply_link_keep()`); when the port lets go, the ON is refused and
switched off.

### A programming port's supply

A KST or Hitec session holds the PD mini's output while it has a port, on
a board without the programming ports' own 5V. On
an error the panel writes the supply's OFF to the IOmcu whoever holds it,
and whether it reads the output on or not (`supply_link_cut()`). The IOmcu
decides whether a write to the servo's memory runs, from its own state
(`supply_page.h`):

- No write runs: the OFF reaches the PD mini in the IOmcu's next pass.
- A write runs: OUTPUT reads 0 at once; the PD mini and the port's view of
  it stay on until the write ends, and the OFF reaches the PD mini in the
  pass after, 10000ms after the OFF at the latest
  (`SUPPLY_PAGE_WRITE_WAIT_MS`). The port does not cut itself in the
  middle of the write.
- A KST write is a WRITE, a RESTORE or a RELEASE of the session, from the
  gap before its first write frame to the end of the read-backs of its
  last, and 150ms after (`KST_PORT_WRITE_TAIL_MS`, `kst_port_writing()`).
  Its planning and the full reads before the first and after the last
  write frame send no write and are cut at once. An ENTER, a READ_ALL, a
  VERIFY, a power cycle and a LEAVE write nothing.
- A Hitec write runs while a SEND whose frame writes runs and for 150ms
  after it (`HITEC_PORT_WRITE_TAIL_MS`), or while the last command of the
  HITEC page started its step with `MORE` (`CMD` bit 4,
  `hitec_port_writing()`). The IOmcu tells a writing frame from its bytes:
  a classic WRITE_EEPROM or WRITE_RAM, a D series write request, the save
  and the restart included, with or without `MORE`. A read and a LISTEN
  write nothing, and an OFF during them is not held. How long a servo
  needs its supply after a writing frame is not measured; the 150ms are
  above the longest gap a vendor programmer leaves after one, 128ms
  ([An OFF during a write](LinkHitec.md#an-off-during-a-write)). The
  panel's programmer marks every step of a write but the last (`hitec_ses_step_t.more`): a plan step before the
  last, and a classic try that may be tried again. The bench console marks
  a step with `more` ([The bench console](BenchConsole.md)).
- An ESC wire write and a YGE write hold the OFF in the same way. A YGE
  write runs from its first frame to the end of its read after
  (`yge_port_writing()`); a STOP, ABORT or an error still cuts it at
  once ([What each event does](LinkYge.md#what-each-event-does)). The
  supply of an ESC wire or YGE session is the PD mini on every board, never
  PROG_SUPPLY.
- The heartbeat lost or the link silent is not held: off at once, after a
  frame on the wire, 12ms at most.

The OFF a screen asks goes the same way to an IOmcu of link 4.31 or later
(`supply_link_ask_off()`): in a session's power cycle the panel reads the
output off up to 100ms after the port switched it on again. SERVO left while
a session holds the port owes its OFF. It goes once in the off time of the
session's cycle and once more as the port lets go (`supply_own.h`), so the
output goes off, or stays off, once the session has ended.

From the panel's OFF until the port lets go of the supply, the IOmcu
refuses the port's own ON: a KST power cycle in its off time ends in PWM
with result 19 and the supply off, or with 32 (`SUPPLY`), an error, when
anything else was at fault under the hold; a Hitec POWER switches it
off and its ON is refused (`RESULT` 3), and the port stays held without
supply until CLOSE. A KST port that finds the output off after a write
keeps it off 1000ms and returns to PWM.

After an OFF no programmer switches a supply on without a new CONNECT. The
panel counts every OFF asked there, of the PD mini's output, of PROG 5V and
of a servo node's port or rail (`prog_offs_asked()`), and a CONNECT carries
the count of its tap. The next command of a CONNECT is not sent once the
count has moved: the KST ENTER after its power cycle, the Hitec entry, the
ESC wire and YGE ENTER after their OPEN. A start still on its way is dropped
as at an error (above), and the page reads `The supply was switched off after
CONNECT and stays off. Connect again.` The suites `test_supply_cycle_kst`,
`_hitec`, `_esc` and `_yge` press OUTPUT OFF at every phase of a CONNECT, the
first two at every phase of a LEAVE as well.

An OFF pressed on the servo node itself, `PORT OFF`, `RAIL OFF` or `ALL OFF`
on its BOND screen, is in the count too. The node counts them modulo 4 in
bits 14 and 15 of its frame (`RCNODE_SF_OFFS_MASK`), and the panel adds the
difference of two frames of a link (`srv_node_offs()`): the first frame of a
link is the start, so a lost frame or a node that started again adds no OFF
of its own. The frame comes every 100ms. A start the node's IOmcu took before
it could switch the port on after the OFF, so the panel asks the port's OFF
too while a CONNECT is under way (`prog_node_off_pressed()`), and the IOmcu
holds it against the session's own ON. Four presses between two frames that arrive read as
none. An OFF a central asks and one the node makes by itself are not in it.
A panel or a node without these bits does not know the count: there an
OFF on the node does not last through a CONNECT from the panel, and a STOP
on the node does (`node_srv_pol_power_on()`, under `test_node_srv_power`).

The node itself refuses what was on its way as the OFF was pressed: a
central's ON of that output, a programmer's command that switches the supply
on, and the next port of a row, until 2500ms after the press, the time a new
2s hold takes and 500ms, and under a run's grant until the next one. The
panel ends every hold that runs as the node counts the press. A throttle of the
output goes to 0 and stays there until a new ARM
([An OFF pressed on the node](Nodes-servo.md#an-off-pressed-on-the-node)). The
suite `test_plane_batch_node_off` presses it every 20ms of a set-up over a
link of 0 to 100ms each way, with an ON sent again up to 200ms late: no ON of
that output follows. It presses it every 100ms inside the 2s hold too, every
20ms in the last 500ms: nothing of that hold starts.

A run ends by an OFF a person pressed since its start (`off_press.h`):
`PROG 5V OFF`, `OUTPUT OFF`, a red supply row on READY, `RAIL OFF`,
`PORT OFF` and `ALL OFF` at the panel, and those on the servo node. That is
AUTOMATIC TEST, LIMIT RUN, RUDDER AUTO, CENTER, SERVO NODE > TEST, READ
ALL 9 and the ports of a batch, the time between two runs of one hold
included. The run asks its own OFFs and does not switch on again; the bench
goes SAFE. `test_servo_run_carrier_stop` and `test_servo_run_node_stop` press
one on a grid over a whole run.

A supply output that is on, held by no programming port and owned by no
screen goes off as a screen of it is left (`supply_own_nobodys()`): after a
restart of the panel alone the output can be on without a screen that
switched it on. The rule holds for the PD mini's output as SUPPLY, SERVO,
MOTOR & ESC (ESC STICK) or RECEIVER is left, and for PROG 5V on a board that
switches it as SUPPLY, SERVO or RECEIVER is left. The band then reads `The supply was on without a screen asking, so it is off now. Report it if it returns.`, the same with
`PROG 5V off`, or names both in one line. Either stays on while a run is under
way (a test, CENTER, a batch, a stick run) or PASS-THROUGH is on; the next
leave after them switches it off.

The longest calculated write sequences finish within 10000ms. These times
are computed, not measured: a KST write of 33 steps is 1.93s on the wire after its planning;
a classic Hitec write of 56 steps with its read-back of 36 cells is 2.9s
and a D series write of 21 registers with its save, its 1000ms reboot wait
and its read-back 3.5s, at 32ms a step on the panel's host loopback.
The second read before a Hitec write's plan ([The second read](HitecProgrammer.md#the-second-read)) writes nothing and holds up no OFF.

When a port releases the supply with the output on, its set points remain in effect. Your set points return at the next OFF, or when you answer YES to SERVO's question after LEAVE. The question appears only after LEAVE, not after other ways of releasing the supply. Choosing YES above 6.0V requires HV SERVOS ONLY and its 2s hold ([Servo programmer, The supply](ServoProgrammer.md#the-supply)).

A session fault ends an operation because of a problem with the servo or
the wire. KST: no servo, a register without 3 equal reads, a servo that changed
under the plan, a write that failed, was rolled back, was torn or changed
another register, a verify that differs, a driver fault, a supply that did
not switch. Hitec: no servo, a wrong entry answer, a failed read, a classic
write without its answer, a read-back that differs, a step the decoder
refused. Not a fault: a refusal, a plan that sends nothing, ABORT, and a
step cut by a stop or a lost link, which end the session themselves.

#### The servo node's common rail

On the servo node with board 3 the session's servo runs from the PD
mini through its output's switch, and the panel's OFF of that output
(POWER's `RAIL` 0 or its `PORT_WANT` bit cleared) waits for a write as the
PD mini's OFF does: every other port goes off at once, the session's
output when the write ends, 10000ms after the OFF at most. A lost
heartbeat, the link failsafe and a trip cut the rail and every port at
once, and no session switches them on again until the panel's `RAIL` 1
clears `TRIPPED`. One programming session runs at a time. Without the
port switches CONNECT is refused while another channel is active, and
while the session is open every write that would activate another
channel (an OUTPUTS slot, a programming port's function, PASS-THROUGH) is
refused with BUSY; with them, a session at another voltage than the rail's switches every other
port off. The session's output is switched on only once the PD mini reads
the session's voltage, 150mV over it at most, and every OFF that stands
(`RAIL` 0, the `PORT_WANT` bit cleared, the SUPPLY page's OFF, a trip, a
lost heartbeat) ends that wait. CONNECT is refused while
the BEC check finds 500mV or more on any port, and the panel's POWER write
that would switch on a port whose `BEC` bit is set is refused with
BAD_VALUE. The output an ESC wire or YGE session holds as its target is
no throttle to these rules while the session holds it; every other
throttle output keeps the interlock
([Link, Programming on the common rail](Link.md#programming-on-the-common-rail)).

On the servo node(9x) (board 4) the session's servo runs from the rail
controller's converter through its output's switch, under the same rules
with the converter's set point as the session's voltage. A session's ON
from `RAIL` 0 starts the rail with the controller's start-up tests before
any port, and is refused while the controller cannot start (no port
switches, a failed start-up test, a console test run), with the reason
in POWER's `REASON`. The SUPPLY page's OFF the session holds is the
panel's OFF of the session's output. No port is switched on without a
reading under 500mV taken since its switch last opened. After the
session's own OFF, its next ON waits for that reading, 3000ms at most,
and is then refused with `REASON` PORT STILL LIVE. An INA3221 that stops
answering for 500ms in RUN stops the rail with `REASON` INA LOST, also
during a write: the part's overcurrent stop is gone, and the servo may
need the write repeated
([Link, Programming on board 4's rail](Link.md#programming-on-board-4s-rail)).

#### The carrier's programming-port 5V

On the [rbmod carrier](Carrier.md#power) the programming ports run from
the 5V buck M7, switched by GPIO 21 (link 4.32, the PROG_SUPPLY page). The
PD mini feeds the servo rails only. The KST and Hitec programmers switch
the 5V on and off for a session, and the PROG 5V box on SUPPLY and on
RECEIVER switches it by hand ([Carrier, The PROG 5V box](Carrier.md#the-prog-5v-box)).
ARM on SERVO's LIVE, SWEEP and RUDDER switches it on before the bench
arms, and DISARM there switches it off. The
programmers take no reading of the PD mini on the carrier: its set point
neither refuses a CONNECT under 4.8V nor sets the voltage of a power
cycle, and the SUPPLY screen's limits bound the servo rails only, not a
CONNECT. With the 5V read on, CONNECT and LEAVE after a write switch it
off and on, as they do the PD mini's output; with it off, CONNECT powers
the servo up. The page follows the SUPPLY page's rules for a port:

- An error writes the page's OFF, whoever holds it and whatever the panel
  reads of it (`error_sites.c`, `prog_supply_link_cut()`). A write to the
  servo's memory keeps it on until the write ends, 10000ms at most; from
  the OFF until the port lets go, the port's own ON is refused.
- The heartbeat lost or the link silent switches it off at once, after a
  frame on the wire, 12ms at most.
- It is off at every start of the IOmcu, driven low from the first
  statement of `main()`; the pull-down on M7's EN holds it off while the
  IOmcu does not drive GPIO 21.
- An ON from the panel is refused with NOT_ARMED without a live heartbeat
  and with BAD_VALUE while a port holds the supply.
- A port switches it on only after the panel has written the page's
  register 4 (PANEL) since the heartbeat last went. A panel before link
  4.32, which knows neither this supply nor its gates, never writes it, so
  its programmers never get the 5V.
- A firmware install, an IOmcu update, a write to the panel's flash and
  the panel's Wi-Fi wait while the 5V is on, not read since the
  link came up or since an unanswered read, held by a port, or while an
  ON or OFF is owed, as they wait for the PD mini's output
  (`prog_supply_link_live()`).
- After every ON, the box's, ARM's and a session's, INA3221 0x40 CH3
  must read 4750mV or more within 200ms, and a later drop under 3000mV
  for two windows is the same error: every output off
  ([Carrier, PROG 5V missing or lost](Carrier.md#prog-5v-missing-or-lost)).
- M7 runs from the +15V net, the carrier's input through the PD trigger
  M6. While the PD mini on the same input reads it under 13.5V, PROG 5V
  ON, a KST or Hitec CONNECT and ARM + START of LIMIT RUN and RUDDER AUTO
  are refused with `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`, and
  nothing is switched ([Carrier, The input supply](Carrier.md#the-input-supply)).
  Without a PD mini reading only the check after the ON applies.
- With SETUP > PANEL > 4S LiPo watch ON the same refusals stand under 6.0V,
  M7's least input. The watch itself warns at 12.0V, 3.00V a cell. It is not
  an error: no output goes off and nothing is refused. It does not disconnect
  the pack, reads no single cells and needs a PD mini that answers
  ([Carrier, A 4S LiPo as the input](Carrier.md#a-4s-lipo-as-the-input)).
  Never connect a charger and a pack at the same time.

SUPPLY shows its state under OUTPUT: `PROG PORTS 5V, GPIO 21: ON`, `OFF`,
or `UNKNOWN` when the last read went unanswered. The core is
`shared/outputs/prog_supply.c` under `test_prog_supply`; the panel's end
is `shared/bench/prog_supply_link.c` under `test_prog_supply_link`, the
box `shared/ui/supply/prog5v_box.c` under `test_prog5v_box`.

Current limitations:

- An error during a write keeps the servo powered until the write ends,
  10000ms at most. A write still running then, with retries, on a slow
  link or typed step by step on the bench console, is cut in the middle.
- Every OFF the panel writes is held for a write the same way: the
  operator's OFF on SUPPLY and the panel's own trips (CURRENT TRIP,
  VOLTAGE TRIP) as well as an error's. The PD mini's own protection and
  the IOmcu's cut for a sagging input act at once, a write included.
- A Hitec write that ends in a fault after a step with `MORE` keeps the
  OFF held until the next command of the HITEC page or 10000ms.
- A session fault ends the session with the supply. After a KST write that
  failed, the session's own backup ends with it; the record made before
  the write stands, and the read after CONNECT compares the servo with it
  ([An interrupted write](ServoProgrammer.md#an-interrupted-write)).
- The IOmcu's STATUS fault bits for overcurrent, over-temperature and stall
  (`LINK_FAULT_OVERCURRENT`, `LINK_FAULT_OVERTEMP`, `LINK_FAULT_STALL`) are
  defined, but no code sets them.
- The alerts name the error and do not say that the bench switched to SAFE;
  the band shows SAFE.
- With an IOmcu older than 4.31, a supply a port keeps through a supply
  that stopped answering or gives no reading stays on until the port lets
  go. The panel has no valid reading of it meanwhile, so CURRENT TRIP and
  VOLTAGE TRIP do not act on it; the PD mini's own protection and the
  IOmcu's cut for a sagging input do.

### Hardware limits

Firmware cannot cover a board that does not run:

- The IOmcu held in reset or in BOOTSEL. Its pins are inputs, so the bank
  and the ports send no pulse, but a servo or ESC (electronic speed
  controller) input that floats can read a level. The PD mini has its UART
  on the IOmcu alone and keeps its output as it was until the IOmcu runs
  again. The monostable below does not cover it: the panel goes on
  beating. A pull-down on each signal line covers the pulses; a second
  monostable that the IOmcu's own main loop retriggers, gating the same
  switches and a switch after the PD mini, would cover the rest. Neither is
  specified.
- The panel and the IOmcu both gone. Nothing switches the PD mini or the
  power path. Covered by the monostable.
- The PD mini not answering on its UART. The IOmcu sends OFF blind only to
  a module that has answered with a known OFF argument. The monostable
  does not cover it while both boards run. A load switch after the PD
  mini's output, open unless an IOmcu pin holds it closed, would; it is not
  specified.

On the bring-up bench the PD mini's output stayed on through a 15s outage
of the IOmcu in BOOTSEL, and a power-on reset drops the IOmcu's USB for
14.5 to 15s. How long a real reset leaves the PD mini on before the start-up's OFF
is not measured.

## ESC settings over the signal wire

[The ESC settings pages](LinkEsc.md#what-each-event-does) state the line and the supply
for each of ARMED, STOP, a lost link, an error and a restart. While the page holds a pin
the bank does not arm, and an error parks the line and switches the PD mini off.

A stopped DShot pin is driven low in both modes, bidirectional DShot included: from
the bind, at SAFE, STOP, an error, a lost link and the failsafe edge, until the next
ARM ([DShot](DShot.md#a-stopped-pin-is-driven-low)). A bidirectional line high with no
frames on it would be the entry condition of the family S, Bluejay and AM32
bootloaders. A pin the ESC settings session holds is released to the session and
is not driven low.

## Required external circuit: the monostable

The safety line is panel GPIO28 (general-purpose input/output pin 28), a free
pin of the 7-inch ESP32-P4 display board: IO28 of the 12-pin header P3
(`PANEL_HEARTBEAT_PIN` in `board_pins.h`). It carries edges, not a level. The
IOmcu's output enable and the servo and ESC (electronic speed controller)
power path must be gated by a retriggerable monostable that stays energised
only while edges keep arriving. A crash, a wedged task, a reset, a brown-out
and an unplugged cable then all produce the same result: no edges, no output,
independent of firmware at both ends.

Monostable window: about 150ms. The heartbeat comes from the panel's control
task, which runs every 5ms on the core that does not draw, so its period does
not depend on what a frame costs. The 150ms window is within the
IOmcu's 200ms link failsafe. Its margin over the task period accommodates
late task passes.

The monostable is on the carriers of the servo node, board 3 and
board 4 (the servo node(9x)): there it gates the servo rail with RAIL_EN and CRIT_N.
The RP2350-CAN module and the rbmod carrier carry none. On the bring-up bench the edges reach the
IOmcu's GPIO 3 by a direct wire from the panel's heartbeat pin, which is what lets that bench switch to ARMED.
On the servo node(9x) the display's heartbeat reaches the IOmcu's GPIO 37
through 22kΩ ([Link: The servo node(9x)](Link.md#the-servo-node9x)).

The monostable is retriggered by the panel's edges and removes the outputs
when they stop. What it adds over the direct wire is that it does this without
the IOmcu's firmware doing anything. Three cases, and the middle one is
the gap:

| | Direct wire and firmware | With the monostable |
|---|---|---|
| The panel stops beating, the IOmcu is healthy | switches to SAFE after HEARTBEAT_MAX_GAP_MS | the same, and sooner or later by its own timing |
| The panel stops beating and the IOmcu cannot act (wedged, or not servicing its monitor) | the IOmcu's loop watchdog resets it 500ms after its last pass: every pad is released, the PD mini goes off within 3,500ms of the start | the outputs are removed anyway, without the 500ms |
| The panel is healthy and the IOmcu misbehaves | a core 0 that stops passing its loop is reset by the loop watchdog; for one that passes the loop and drives wrongly, the panel's STOP and the link watchdog are what is left | **no help**: the panel is still beating, so the monostable stays energised |

The third row is not a case the monostable is for. The
[IOmcu loop watchdog](#iomcu-loop-watchdog) covers the stopped core in rows
two and three; it is a part of the same chip and runs on the same clock and
supply, so it is no second channel. An IOmcu that passes its loop and
drives wrongly is covered by no hardware in this design. Until the
monostable is fitted, firmware at both ends and the chip's watchdog are the
whole of the interlock.

## Heartbeat monitor

The IOmcu also checks the heartbeat in firmware, because a monostable
cannot distinguish a heartbeat from noise. Constants from
[`heartbeat.h`](https://github.com/subtilitas/rcbench/blob/main/shared/safety/include/heartbeat.h):

| | Value | |
| --- | ---: | --- |
| Panel edge interval | 20ms | `HEARTBEAT_PERIOD_MS`, one edge every 20ms, 4 control-task periods of 5ms, not one per frame |
| Accepted interval | 4–150ms | shorter is noise; longer means the loop that owns STOP has stopped |
| Good intervals before the line is trusted | 4 | 80ms at the panel's rate |

The check is asymmetric: four good intervals before the line is trusted, one
bad interval or one silent window to distrust it. The IOmcu refuses to
switch to ARMED while the line is not trusted, and switches its outputs to SAFE and sets its arm
latch when it stops. A flash window (17 to 25ms) stops the loop that samples the line. The loop tells the monitor each window's length (`heartbeat_mon_window()`); the monitor adds it to the two intervals beside the edge sampled next before the 4ms comparison. The line stays trusted: no FAULT 10, no arm latch, no refused ARM or supply ON. The 150ms ceiling stays.

The heartbeat is generated by the control task, which owns STOP and runs
every 5ms on core 1, the core that does not draw. It is not generated by a
timer or a peripheral, and not by the loop that draws: a panel that has
stopped drawing can still be stopped. The touch controller is read by a task
of its own, priority 5 on core 0, the core that draws. The control task takes
that task's events from a queue and judges the controller by the time since
it last answered: 500ms without an answer switches the bench to SAFE and stops the
heartbeat. The IOmcu's input is pulled down, so an unpowered or
unplugged panel produces no edges at that input.

## Hardware stop button

A stop button on the bench sits in series with the heartbeat line, between
panel GPIO28 and IOmcu GPIO 3. Pressed, it opens the line. A broken or
unplugged cable opens it the same way, and the IOmcu cannot tell the two
apart: both are a line with no edges.

| Step | What happens |
| --- | --- |
| The line opens | no edge for 150ms (`HEARTBEAT_MAX_GAP_MS`): the IOmcu stops trusting the line, switches its outputs to SAFE, sets its arm latch and sets STATUS bit 10, LINK_FAULT_HEARTBEAT. The PD mini output goes off |
| The band | FAULT 10; with SETUP > PANEL > Hardware stop ON, a red HWSTOP chip in FAULT's place. The setting changes the band and the word a run ends with, nothing else |
| Pressed while ARMED | the IOmcu refuses the panel's next write of ARM with NOT_ARMED, 50 to 55ms after it stops trusting the line. The panel latches a stop from the far end: its bank SAFE, the command at 0, a run ended, every output off, the arm chip SAFE. It withholds its own heartbeat for 300ms (`ARMING_STOP_WITHHOLD_MS`), then edges the line again; the stop stays latched, so nothing switches to ARMED without a new hold. The run's `event` cell: with the setting ON the panel reads STATUS after the outputs are off, and bit 10 without bit 01 logs `STOP`; any other answer, no answer, or the setting OFF logs `ERROR LINK` ([Events in a run file](Screens-bench.md#events-in-a-run-file)) |
| The line closes | the first edge ends a gap over 150ms and counts as a bad interval; 4 good intervals of 20ms later the IOmcu trusts the line and clears bit 10, 80 to 100ms after the line closes. The bit is not latched |
| The band again | the panel reads STATUS every 500ms, at the first 50ms poll past 500ms, so reads are 500 to 555ms apart. While the band shows HWSTOP it reads STATUS at every 50ms poll instead, 50 to 55ms apart, and the first read without bit 10 ends that (`status_poll.h`). The frame after the read draws the band without the bit, at about 60Hz. HWSTOP goes 80 to about 180ms after the line closes; FAULT 10, with the setting OFF, 80 to about 680ms |
| ARM | refused until an operator holds ARM for 2s: the IOmcu's arm latch stays set until CLEAR, which the panel writes once STATUS reads bit 10 clear ([The first switch to ARMED after a stop](#the-first-switch-to-armed-after-a-stop)) |

The 80 to 180ms and the 80 to 680ms are computed from these periods: 100ms
for the IOmcu, 55ms or 555ms to the next read, 3ms of the bench read ahead
of it and 17ms to the next frame. They are not measured. Until a read
carries bit 10 the reads stay 500ms apart, so HWSTOP shows 150 to about
730ms after the button is pressed. The fast reads add 18 STATUS reads a
second, 72 CAN frames, while HWSTOP stands ([Link](Link.md#refused-frames)). A
button's contact bounce adds its own length: each bounce interval under 4ms
counts as noise and starts the 4 good intervals again. The bounce of a
given button is not measured.

Pressed while ARMED, the panel's 300ms window starts up to about 210ms
after the press: 150ms for the IOmcu, 55ms to the next write of ARM, a 5ms
pass. A button released before the window ends, up to about 510ms after the
press, leaves HWSTOP until about 700ms after the press. These times are
computed, not measured. A press shorter than 150ms, less the time since the
last edge, leaves no gap the IOmcu sees, and nothing stops. Host-tested in
`test_safety_gate`, the press held 200ms to 2s at 55 phases of the poll.

While the panel's own STOP is latched, while its reset runs and for 1000ms
after it (`STOP_LATCH_GRACE_MS`), the panel withholds the line itself and
the band leaves out bit 10 in both forms ([STOP: stop and
reset](Stop.md)). A button pressed in that time shows once the grace ends.
While the link is down the band shows no fault bits, so neither FAULT 10
nor HWSTOP shows. Host-tested in `test_band_hwstop`.

## Arm latch

The IOmcu holds an arm latch. While it is set, a write of ARM is
refused with NOT_ARMED and the bank stays SAFE whatever the ARM register
holds.

| Sets the latch | Condition |
| --- | --- |
| An IOmcu start | power-on, a reset, the RUN pin, a reflash |
| Link silence | 200ms without a request, together with the link failsafe |
| The heartbeat stops being trusted | on a trusted line: one interval under 4ms or over 150ms, or 150ms without an edge. A line that is not trusted sets no latch when an interval is rejected |
| A refused ARM | an ARM answered NOT_ARMED, so a CLEAR followed by a refused ARM leaves the latch set |

One thing clears it: a write of 0x5AFE to CLEAR on the control page. The
same write leaves the link failsafe (FAULT 01). It does not touch the
heartbeat's fault (FAULT 10), which clears only when the line edges again.
The panel writes CLEAR in four places, each an operator's 2s hold:

| Writer | Condition |
| --- | --- |
| The switch to ARMED | ARM held 2s; CLEAR once the IOmcu trusts the heartbeat, then the frame that arms |
| STOP's reset | the STOP latch released and the IOmcu reporting every output off ([STOP: stop and reset](Stop.md)) |
| FAILSAFE CLEAR, the first of ARM's steps on SERVO | ARM or ARM + START held 2s on a SAFE bench while STATUS shows FAULT 01 and not FAULT 10; not while a pressed STOP stands, a programmer holds a port or the link is down. FAULT 01 has to read clear within 500ms (`SERVO_SEQ_CLEAR_MS`), or the steps end with every output off |
| FAILSAFE CLEAR ahead of a supply's own ON: OUTPUT ON and PROG 5V ON on SUPPLY, the servo supply and PROG 5V ON on RECEIVER | the ON held 2s on a SAFE bench while STATUS shows FAULT 01 and no other fault; not while a STOP is latched, a programmer holds a port or the link is down. FAULT 01 has to read clear within 500ms, or the ON is not sent |

FAILSAFE CLEAR exists because the IOmcu refuses every supply's ON in its
failsafe, and ARM's steps switch PROG 5V or the PD mini on before they arm.
It writes no ARM and switches nothing on. Each output still needs its own ON
or ARM.

Ahead of a supply's own ON the panel checks the conditions at the end of the
hold, on every frame of the wait, and against a STATUS read directly before
the write. The ON goes once FAULT 01 reads clear. A STOP, an OFF, leaving the
screen, a touch loss or an error in the wait drops the ON, and a CLEAR still queued is not
written. A condition that is
missing or lost shows its reason in the alert band, and the ON is not sent.

A PASS-THROUGH ON that still waits for the receiver's line ends on an error
as on a stop (`rx_pass_link_error()`); a pass-through that runs stays on.

Every CLEAR goes through one function (`start_clear_write()`). It ends a
PASS-THROUGH ON that still waits for the receiver's line: the IOmcu closes
the line in its failsafe, and without this the outputs would follow the
receiver by the CLEAR alone. RECEIVER then shows `NOT TAKEN: TAP AGAIN`. The
receiver's line opens again by itself; it is an input. A pass-through that
already runs stays on.

Host-tested in `test_servo_start_seq`, `test_servo_drive_ready`,
`test_servo_rauto_seq`, `test_start_clear`, `test_on_clear` and
`test_supply_refused`; the control task that calls them is not host-tested.

The ARM the panel writes at every 50ms poll while the
bench is ARMED carries no CLEAR, so it never brings a latched IOmcu back.

The latch is separate from the link failsafe. The supply's ON and the STATUS
page read the failsafe and the heartbeat and not the latch: after a start
STATUS reads idle with no fault bit, and a supply ON is taken before the
first switch to ARMED. The latch is not on STATUS. A latched IOmcu shows as the
refused ARM, which the panel reports as `IOmcu switched to SAFE. Hold ARM again.`. With a servo node ARMED or its ARM card
open it reads `IOmcu switched to SAFE, the servo node too. Press STOP, then hold it 2s, then ARM.`:
an ARM of the node is refused until the reset of STOP.

The panel has its own rule for the same events. When the IOmcu stops
answering while the bench is ARMED, or while a switch to ARMED is waiting for the line,
the panel latches a stop on that poll: its own bank is switched to SAFE, the throttle
goes to zero, a held servo position is let go and the heartbeat stops. A
missing answer is noticed after the 1000ms exchange timeout, or at once
when the panel's CAN (Controller Area Network) controller is bus-off. Every
exchange counts, not only the poll's read of the bench page: the write of
ARM and THROTTLE that follows it, a page service, a servo refresh, the
status read. One that ends unanswered takes the link down on the control
task's next pass, and until then the panel sends nothing more on it. While
the bench is ARMED or a switch to ARMED is waiting, the stop is latched as that
exchange ends, without waiting for the pass. A bank
in ARMED with no IOmcu connected, the simulated bench, is stopped the
same way on the poll where an IOmcu first answers, before any ARM is
written to it.

### An IOmcu restart during a run

The IOmcu restores its output binding from flash and starts latched,
with no command. The panel's bank is still ARMED for up to 1000ms. Two
cases:

- The panel notices the outage. It latches a stop and writes ARM = 0 from
  then on.
- The panel does not notice it, because the request was retransmitted until
  the restarted IOmcu answered. Its next write of ARM is refused
  with NOT_ARMED, and the panel latches a stop on that answer.

In both the outputs stay off until an operator holds ARM. Host-tested in
`test_safety_gate` for outages of 5, 30, 50, 60, 300, 1000 and 5000ms at 55
reset phases each and three models of the wire. How long
the IOmcu takes from reset to its first answered frame is not measured.

The PD mini's output is switched off first. Right after the wiring is
restored, and before the sensor bus, the store's erases, core 1 and the CAN
controller, the IOmcu reads the module and writes OFF to an output that
reads on (`supply_boot_off()`). WHO_AM_I goes again as soon as one fails
(`pdmini_hurry()`), 415ms a try, so under AUTO all seven rates are tried in
2.9s. The wait ends when the module reads off or after 3500ms
(`SUPPLY_PAGE_BOOT_OFF_MS`); a module that does not answer delays the link
by that much at every start. Host-tested in `test_supply_boot`: a module
left on at a set rate is off within 100ms of the wait's start, and at
each AUTO rate within 3500ms.

### The first switch to ARMED after a stop

The heartbeat is withheld while a stop is latched. A stop from the IOmcu's
refusal of ARM alone withholds it for 300ms (`ARMING_STOP_WITHHOLD_MS`),
twice the IOmcu's 150ms ceiling, then the line edges again while the stop
stays latched ([Hardware stop button](#hardware-stop-button)). A switch to
ARMED clears the panel's
latch, the heartbeat resumes, and the IOmcu's monitor needs five edges
before it trusts the line: 100 to 125ms at the control task's 5ms period.
The panel waits 100ms, then reads the STATUS fault register once per pass
until the heartbeat bit reads clear, and only then writes CLEAR and the frame
that switches to ARMED. If the bit has not cleared 300ms after the hold completed, the
panel gives the switch up and writes nothing,
so the IOmcu's latch stays set. An answer that comes back later than
those 300ms is not used, whatever it says.

The alert names the cause from the IOmcu's fault bits at the refusal
([Screens, An ARM the IOmcu refuses](Screens.md#an-arm-the-iomcu-refuses)).

The same 300ms deadline applies to the writes that follow. The panel asks the
deadline again before CLEAR and before the frame that switches to ARMED, because the
servo release ahead of them and the CLEAR itself can be answered late. Past
the deadline before CLEAR, the switch is given up as above with nothing
written. Past it after an acknowledged CLEAR, no frame is written and the
panel latches a stop: the CLEAR released the IOmcu's latch and no
register sets it again, so the stop withholds the heartbeat and the
IOmcu sets its latch when it stops trusting the line, within 150ms.
The limit of the bound is the frame that switches to ARMED itself. It is written at or
before the deadline, and its acknowledgement can arrive up to the 1000ms
exchange timeout (`LINK_HOST_TIMEOUT_MS`) later; the IOmcu has then
switched the role it was asked for to ARMED, at rest: throttle 0 for MOTOR & ESC and
its stick runs, surfaces centered for SERVO. The panel does not
undo it. An exchange of the switch that nobody
answers (the STATUS read, the servo release, CLEAR or the frame that switches to ARMED)
has waited the 1000ms exchange timeout or did not reach the wire: that is
the link going quiet under a switch to ARMED, and the panel latches a stop as above. A
refusal is an answer and leaves the panel SAFE with no stop. With no
IOmcu connected the panel switches its own bank to ARMED after the 100ms.

### A pulse range on its way

The frame that switches to ARMED carries ARM, THROTTLE and the pole count,
but no CHAN_CFG. Idle pulse and Full pulse are sent to the IOmcu separately.
An edit, a binding written on OUTPUTS, a link-up edge or panel start marks
this pair as pending. An IOmcu restart or update also produces a link-up
edge. The panel sends the pending pair at a 50ms poll after ARM = 0 has
been acknowledged and at least 300ms (`ENDPOINTS_SETTLE_MS`) have passed
since the last edit. It reads CHAN_CFG, assigns the pair to the throttle
channels and writes the page if it differs. The IOmcu applies a CHAN_CFG
write to its outputs before acknowledging it. The acknowledgement contains
the values it stored.

| Synchronization result | Pending pair | A switch to ARMED with the link up |
| --- | --- | --- |
| the page already holds the pair | cleared, nothing written | goes on |
| the write is acknowledged and every throttle channel stored the pair | cleared | goes on |
| the read or the write is not answered | pending, retried at the next poll | `Pulse range not yet sent to the IOmcu. Hold ARM again.` |
| the read is refused | ended, `The IOmcu does not tell its pulse range. Update it on UPDATES.` | `No pulse range from the IOmcu. Update the IOmcu firmware, then hold ARM again.` |
| Idle pulse is less than 100us below Full pulse | ended, nothing sent, `Not sent: Idle pulse is less than 100us below Full pulse. Lower Idle pulse.` | `Idle pulse less than 100us below Full pulse. Change one, then hold ARM again.` |
| the write is refused | ended, `The IOmcu does not take this pulse range. Change Idle pulse or Full pulse.` | `IOmcu rejected the pulse range. Change Idle pulse, Full pulse or TARGET.` |
| the write is acknowledged and a throttle channel stored another pair | ended | `The IOmcu has a different pulse range. Change Idle pulse or Full pulse.` |

The alert of a refused or an inverted pair leaves the band when a later
synchronization attempt finds the requested pair on the page, or a write of it is
acknowledged, before its 30s are up. The same holds for `The IOmcu does not take the pole count. Change Motor poles in OPTIONS on MOTOR & ESC.`: it leaves the band when a later pole count is
taken.

The panel checks the pulse-range state before CLEAR, after the servo
release and frame-rate update. If the range is blocked or still pending,
it writes nothing, including CLEAR; the bench stays SAFE with the outputs
at rest. It checks again after CLEAR is acknowledged. If an edit arrived
while CLEAR was on the wire, it sends no frame to switch to ARMED. It checks
a third time after the ARMED frame is acknowledged. If an edit arrived
during that frame, it writes ARM = 0 in the next exchange: the IOmcu is ARMED at rest
on the range it held for that one exchange (time not measured), and the
panel's bank does not switch to ARMED. The panel's own screens cannot
publish an edit there: the two OPTIONS rows lock while ARM is held and
while an ARM waits for its answer. SETUP's DISCARD, which can revert an
unsaved value, is on another screen and takes no tap while the bench is
ARMED, and leaving MOTOR & ESC or SERVO switches the bench to SAFE.

The control task handles both pulse-range synchronization and the switch
to ARMED, so they cannot run concurrently on the wire. A refused switch is
not retried automatically; hold ARM again. STOP is unaffected. A refused
pair, or a pair stored differently from the request, is not retried
automatically either. After an edit, binding change or link-up, the block
remains until a synchronization attempt confirms the requested pair. A
new refusal keeps the block and reports its reason.

An operator with an IOmcu that refuses the page reads `The IOmcu does not tell its pulse range. Update it on UPDATES.` at the link-up, and `No pulse range from the
IOmcu. Update the IOmcu firmware, then hold ARM again.` at every hold of
ARM. The bench does not switch to ARMED with that IOmcu connected. The
panel offers the IOmcu image it carries at the link-up, after its own 2s
hold; the IOmcu restarts after the update, and the link-up that follows
marks the pair pending again. Without an IOmcu, the panel's own bank switches to
ARMED.

An edit at time 0 is synchronized at the first poll at or after 300ms: a
poll at 299ms leaves it pending; a poll at 300ms processes it. The time is taken modulo
2^32ms, so the rest runs across the wrap of the millisecond clock. The
OPTIONS rows for the two values lock while ARM is held, and the hold takes
2s, so an edit made before the press is normally synchronized during the hold.

With no link the panel's own bank switches to ARMED and nothing is written.
When the link returns, the pair is marked pending again and the IOmcu stays
SAFE until an answer, so a refusal from before the link-up lasts until the first
poll after it, and then only if that poll is refused again. Host-tested in
`test_endpoints_link` and `test_arming`. The panel's control task, which
reads the state and shows the alert, is not in the coverage figure.

## An order goes to the target it was pressed for

What drives or powers a servo or an ESC is asked on the screen and carried
out by another task of the panel, the control task for the bench and the
Bluetooth task for a servo node's port. The target can change in between: a
settings backup read late from a slow card, a port bound to another pin.
The command carries its target (`shared/base/include/order_target.h`), and
the task that carries it out compares it with the target of that moment.

| Order | Target taken | Another target as it is carried out |
| --- | --- | --- |
| ARM of LIVE, SWEEP, RUDDER, and the ARM of a run | at the start of the 2s hold, for a run at its start | refused, SAFE, `REFUSED: THE SERVO PORT CHANGED SINCE THE PRESS. CHECK PORT, THEN PRESS AGAIN` |
| A position, CENTER, a sweep | at the press, in a run the run's | nothing moves, the same words; a sweep that runs stops where it is (HOLD), on the bench and on the node |
| CONNECT of KST and HITEC | at CONNECT | nothing is powered, `The port changed after CONNECT, nothing started. Check PORT, then connect again.` |
| CONNECT of ESC WIRE and YGE | at CONNECT, the port picked on the page | nothing is powered; YGE says the same, ESC WIRE names its TARGET row |
| STOP, DISARM, OUTPUT OFF, a release, a halt, an abort, LEAVE | none | carried out at once, never compared |

What is compared:

| Order | Compared |
| --- | --- |
| SERVO's orders on the bench | the output: OUTPUTS or PORT 1 to 4; for a port also its GPIO |
| SERVO's orders on a servo node | the port S1 to S9 and the board of the node's IOmcu |
| CONNECT of KST and HITEC on the bench | the port and its GPIO |
| CONNECT of KST and HITEC on a servo node | the port S1 to S9; KST also its programming port on the node |
| CONNECT of ESC WIRE and YGE | the servo node's port, or that it is the bench's. The bench's output goes by its number in the command; its GPIO is not compared |

For OUTPUTS no GPIO is compared: the servo channels can have several. An
error or an OFF of a supply since the press is named before a changed port.

With the target unchanged an order is carried out in the pass that takes it,
with no wait and no refusal. A board or a pin that one side does not know decides nothing.

While a run on a servo node's port is ARMED, SERVO and the Dial show ARMED
and offer DISARM whatever the target is. DISARM goes to the bench and, while
such a run or an order for it lives, to the node as well; a HOLD and a RELEASE
go to the node then, and to the bench as well when the target is the
bench's. A position, CENTER or a sweep for another output than the ARMED port
moves nothing and stops the sweep that runs: `REFUSED: ANOTHER PORT OF THE
SERVO NODE IS ARMED. DISARM, THEN ARM THIS PORT`.
ABORT and LEAVE of KST and HITEC go to the board that holds the session. A
settings backup is not loaded while a run on a servo node's port is ARMED,
as on an ARMED bench. The target stays as it is while a KST or HITEC session
holds a port.

The orders that carry their own port or have one output are not in the
table: the PD mini's ON, PROG 5V, RECEIVER's ARM, the requests of the
SERVO NODE screen. A servo node of the same board bound in place of another
is not told apart.

Host-tested in `test_order_target`, `test_cmd_judge`, `test_servo_order_at`,
and with the panel's own tasks in `test_panel_arm_order`,
`test_panel_prog_order` and `test_panel_snode`.

## Two IOmcus: the bench and the servo node

With a servo node linked (SETUP > WIRELESS > SERVO NODE) the panel drives
two IOmcus: its own over CAN (LOCAL) and the node's over Bluetooth LE
(NODE). They share one bench state (`shared/safety/bench_pair.c`, run
once a control-task pass by `firmware/panel/main/panel_pair.c`). The local
arm is `arming.c`'s; with no node linked it runs alone.

| Rule | What the panel does |
| --- | --- |
| Every ARM of the node | goes through the pair, whoever asks it (ARM NODE on SETUP > WIRELESS, the SERVO NODE screen, the SERVO screen's run on a node port): one SRV_ARM a 2s hold, none while the node's card waits, none while the node is ARMED for the roles the run needs |
| One hold per run on the RUN card (LIMIT RUN, RUDDER AUTO on a node port without the panel's grant) | from the run's ARM + START sequence to its end every ARM goes as SRV_RUN: the first opens the node's RUN card, whose 2s hold grants the run to the panel and the run's roles; the ARMs after each programmer session take no card. The grant ends with the run (SRV_RUN end), a STOP, every error (the panel's STOP), a latch, PANEL LOST, the link, the IOmcu silent 1000ms, an ARM or ACCEPT outside the run, and 30000ms of SAFE. Every granted ARM is checked as an ARM; SAFE, the port OFF and the rail OFF on every end are unchanged ([The run grant](Nodes-servo.md#the-run-grant)) |
| One hold for a run on a servo node(9x): a batch's, and SERVO's LIMIT RUN and RUDDER AUTO | the 2s hold on the panel alone, on a bonded link with APP MODE on: SRV_GRANT names one run, one port, its roles and its set points (without port switches the rail powers every servo plugged in), and the node refuses every other ON, raise and ARM while it stands. It ends with the run, a STOP on either side, every error, the link, APP MODE off, a restart of either side and 30000ms without a word from the run. After an end before the run's own the node refuses every ON, raise and THROTTLE of the panel until a new grant, ARM or card ([The panel's grant](Nodes-servo.md#the-panels-grant)) |
| A servo programmer session | every ARM of the node refused while a session holds a local programming port or a node port (`panel_rio_prog_held()`), as a local ARM is: `Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.`, nothing written |
| The ARM's roles | the ones the asker names (`srv_pair_ask_need()`): ARM NODE every role (`LINK_ARM_ALL`), board 3 or 4; the SERVO screen's LIVE, SWEEP, RUDDER, LIMIT RUN and RUDDER AUTO on a node port and SERVO NODE's TEST surfaces only (`LINK_ARM_SURFACE`), board 4, so a channel bound as a motor or as PASS-through throttle is not armed by a servo run |
| ARM readiness | the node's frame within 500ms, its channel packet within 300ms, its IOmcu taken and answering, board 3 or 4 (board 4 for a run of a bench screen), no STOP on the panel. A run that switches the node's rail or a port on also needs the set point the node reports: read, 6000mV or less, and the run's own. A refusal writes nothing to either IOmcu |
| Order | the node first, then the local bench. The local arm starts only after the node's frame reads ARMED |
| The node's card | given up 11000ms after the SRV_ARM (the node closes it at 10000ms). The deadline is judged before an ARMED frame is taken. ASK END, ARM FAILED, a STOP or PANEL LOST on the node, the node's frame older than 500ms, its channel packet 300ms old, the link's end, a STOP, a dead touch or DISARM end the wait; every end sends SRV_SAFE |
| Node ARMED, then a local run | the local arm as always; the node stays ARMED |
| Local ARMED, then a run that needs the node | refused, nothing written: `DISARM FIRST: THE SERVO NODE ARMS BEFORE THE BENCH` |
| A run that needs other node roles | the node to SAFE, then its card again with the union of the roles |
| DISARM, a run's end, a leave that switches to SAFE | SRV_SAFE and the local DISARM in the same control-task pass, and an OFF of the rail and ports the ARM switched on. A local arm refused after the node read ARMED sends the same SRV_SAFE and OFF. A SAFE asked of the node (SAFE NODE, the SERVO NODE screen) switches the local bench to SAFE too |
| STOP, any error on either side | the panel's STOP latches: SRV_STOP first, the STOP flag on every KEEPALIVE, every local output off |
| The run's rail and ports | switched on after both IOmcus read ARMED, by the ARM's own 2s hold: only the run's ports, never a set point over 6000mV. The rail must read RUN with the ports on under 3000ms after the node acknowledged the POWER ON write; 3000ms or more, or an ON not acknowledged within 1000ms, is an error |

A node ARMED with ARM NODE alone stays ARMED while the local bench is SAFE
and a screen is left: leaving SETUP > WIRELESS sends nothing. The SERVO
NODE screen sends SAFE when it is left with the node ARMED or its card
open, and that SAFE switches both to SAFE. A local switch to SAFE takes
the node only while the local bench is ARMED or arming, while an ARM's
sequence runs, or while the node is held for a run that armed the local
bench too.

While the node is involved (held ARMED by the pair, or its last frame
showed an output live), each of these is one error, once until the node
is idle again: a STOP taken on the node, PANEL LOST or a KEEPALIVE older
than 300ms on the node, its IOmcu silent, ARM FAILED, the node leaving
ARMED without the panel's SAFE, a new TRIPPED bit, a new FAULTS bit while
ARMED, board 4's STATE turning FAULT, the run's rail or port off, a
throttle that aged out on the node (the servo frame's flag 0x0100 set
where the frame before had it clear: no THROTTLE for 150ms, written as 0).
A STOP taken on the node while the local bench is ARMED is an error as
well. A STOP the panel caused is none: the panel stood stopped, the node's
last KEEPALIVE carried the STOP flag, or a stop of the panel came within
the last 1000ms. A stall stop on the node (event 0x80) is an error while
the node is involved or the local bench is ARMED, whatever the panel's own
stops; its alert names the stall, not a STOP. A frame that reads
ARMED, or a switch to it, while the pair holds no ARM of the node is
SRV_SAFE and an error; frames within 1000ms of the panel's own SAFE or
stop are the node catching up and no error. The band's arm chip reads the
node from its own frame: `ARMED MOTOR + NODE`, `ARMED NODE`,
`CONFIRM ON NODE` (amber), `NODE RAIL ON` (red with a bolt, the
bench SAFE with the node's power on), `NODE PORT ON` (amber, a port's switch on
with the rail off) and `NODE LOST` on the latched STOP
of a node's error ([The status band](Screens.md#the-status-band)).

A measuring run may lose one channel packet window: a gap of 2 periods
plus 50ms (150ms at 50ms packets, 250ms at 100ms) rides once in 10000ms
and is counted; a second within 10000ms is an error. A packet 300ms old
while the node is ARMED is an error at once (the node controller's rule
above). SERVO NODE's TEST run and SERVO's LIMIT RUN and RUDDER AUTO on a
node port measure on node channels and keep this rule themselves
([Servo, SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels),
[Servo, TEST, LIMIT RUN and RUDDER AUTO on a node port](Servo.md#test-limit-run-and-rudder-auto-on-a-node-port));
no screen hands it to the pair.

Board 4's STATE and the node's set point come from the rail packet
(RCNODE_T_SRV_PW), read while it is younger than 500ms. The node sends it
every 100ms, once a link, from the first time SERVO NODE is on top, a
screen needs the page tunnel or SERVO's target is a node port.

### Both IOmcus side by side

[The servo node in the bench's screens](RemoteServo.md) lists the screens
that drive the node.

| Subject | The bench's IOmcu (LOCAL) | The node's IOmcu (NODE) |
| --- | --- | --- |
| Reached by | the panel over CAN; an exchange is repeated after 50ms and given up after 1000ms (`LINK_HOST_TIMEOUT_MS`) | the ES3C28P over a UART at 1,000,000 baud, with the same repeat and give-up; the ES3C28P hears the panel over Bluetooth LE, a KEEPALIVE every 50ms |
| Heartbeat wire | the panel's, an edge every 20ms; none while the panel's STOP is latched | the ES3C28P's IO21, an edge every 20ms while KEEPALIVEs without the STOP flag arrive on a link that took a hold on the node's card |
| Fails safe on its own | link silent 200ms; no heartbeat edge for 150ms | the same rules on its UART and IO21 |
| The panel stops (wedged, restarting, its control task still 100ms) | its heartbeat stops: the IOmcu fails safe within 150ms | no KEEPALIVE: 300ms after the last one, or at once on a disconnect, the ES3C28P latches PANEL LOST, IO21 stops and the all-off writes go (ARM 0, THROTTLE 0, RAIL 0, PORT_WANT 0, OUTPUT 0) |
| The ES3C28P loses its IOmcu | | no answer for 1000ms: IOMCU LOST, SAFE; 3000ms: one RUN pulse restarts the IOmcu with its arm latch set |
| Who arms | the panel's 2s ARM hold, then the arm sequence of [The first switch to ARMED after a stop](#the-first-switch-to-armed-after-a-stop) | the node's ARM card: the panel's SRV_ARM opens it, a 2s hold on the node's screen within 10s arms; the panel gives the card up at 11000ms. A bonded central's SRV_ARM while the node's APP MODE is on arms without the card ([The ARM card](Nodes-servo.md#the-arm-card)) |
| Roles | the screen's run | ARM NODE and SERVO NODE's `HOLD 2s: ARM NODE`: every role (`LINK_ARM_ALL`), board 3 or 4; SERVO LIVE, SWEEP, RUDDER, LIMIT RUN, RUDDER AUTO and SERVO NODE's TEST: surfaces only (`LINK_ARM_SURFACE`), board 4 |
| Order | second: a local arm joins a node ARMED before; a run that needs the node while the local bench is ARMED is refused | first |
| Holds per run | the panel's ARM hold | the panel's hold, and a 2s hold on the node's card: for a run of a batch, LIMIT RUN and RUDDER AUTO the panel's hold alone on a paired node with APP MODE on ([The panel's grant](Nodes-servo.md#the-panels-grant)); without that grant one hold on the RUN card for the whole run (SRV_RUN, [The run grant](Nodes-servo.md#the-run-grant)); for every other run the ARM card's hold for each ARM of the node. The grant ends with the run, a STOP, every error, a latch, PANEL LOST, the link's end, the IOmcu silent 1000ms, an ARM or ACCEPT outside the run, and 30000ms of SAFE |
| ACCEPT | none | SRV_ACCEPT: a paired panel is accepted at once while APP MODE is on, on a servo node(9x) that takes the panel's grant; else a 2s hold on the node accepts the link and ends a STOP or PANEL LOST latch, and arms nothing and switches nothing on. APP MODE off ends an acceptance without a hold at once, a run with it. OUTPUTS, every SERVO function screen on a node port, SERVO NODE's TEST and BUS tabs, ESC wire and YGE ask it ([The panel's ACCEPT](Nodes-servo.md#the-panels-accept)) |
| STOP | the panel's STOP, the hardware STOP button: the heartbeat drops in the same control-task pass | the panel's STOP reaches it as SRV_STOP, the first write to go, and as the STOP flag on every KEEPALIVE until the STOP's reset; the node drops every ARM and ON that came before the STOP ([The panel's link](Nodes-servo.md#the-panels-link)); on the node's own screen RAIL OFF and PORT OFF act on the press; the stall rule (SRV_STALL) of a run stops it on the node: SERVO NODE's TEST at its Stall threshold for 20 windows of 50ms, LIMIT RUN and RUDDER AUTO at 1.00A for 8 windows (400ms), and the panel stops the run 2 windows past the node's rule |
| DISARM, SAFE | ARM 0 on the control page | SRV_SAFE in the same control-task pass as the local DISARM, under the rules above |
| Errors that end a run | every row of [Errors](#errors) | the node lost with an output live (link end, frames 500ms old); an OFF of its rail, a port or a source not taken by the node for 1000ms, after which no ARM is taken until it is ([An OFF the node does not take](Nodes-servo.md#an-off-the-node-does-not-take)); its channel stream 300ms old while ARMED; no channel command taken by the node for 450ms while ARMED and commanded off the center, or for 4000ms at it, and the bond lost under commands (LIVE, SWEEP, RUDDER, SERVO NODE's TEST); a page tunnel job of a session without an answer for 1000ms; the node's STOP, PANEL LOST, IOmcu loss, trip or fault while it is involved; the node ARMED without the panel's ARM; in a TEST, LIMIT RUN or RUDDER AUTO on node ports also a second late window within 10000ms and the panel's own stall judgment, and in LIMIT RUN and RUDDER AUTO a clipped current sample (the window's clip bit) and a pulse past the node channel's CHAN_CFG range. Each latches the panel's STOP: both SAFE, every output off |
| Render-loop watchdog, 1000ms | while ARMED, the supply output on, the carrier's programming-port 5V live | while a SERVO run on a node port asks or runs, a TEST run from its ARM until the node reads SAFE, and while the node reads ARMED, ARM ASK or switching or its ARM card waits, whatever started it, ARM NODE alone with the bench SAFE included (`srv_pair_node_live()`) |
| M5Stack Dial lost (1000ms without an EVENT, or the disconnect) | an error while ARMED or an arm waits | an error while a SERVO run on a node port asks or runs, a TEST run is past PREP, or the node reads ARMED, ARM ASK or switching or its ARM card waits, whatever started it, ARM NODE alone included |
| A command's age | ARM and THROTTLE written every 50ms | a channel command (SRV_CMD) 150ms old is neither sent by the panel nor written by the node; the node's IOmcu lets a channel go 500ms after its last write, and the panel ends the run as an error 450ms after it sent the last one the node took, 4000ms while every servo is commanded to its center |
| After a STOP | STOP's 2s hold resets the latch ([STOP](Stop.md)) | a hold on the node's ARM or ACCEPT card ends its latch, or a bonded central's SRV_ARM or SRV_ACCEPT in APP MODE; a STOP on a servo node(9x) that asks nobody latches the panel's own STOP too, and the ACCEPT goes only once a person has reset that by its 2s hold; no row, set-up or batch step goes on after it, and every run needs a new hold; a KEEPALIVE never does; the page tunnel's reads stay open until the link ends |

Current limitations: no screen asks one ARM of both IOmcus, and none
asks the ARM to switch the node's rail or ports. The order
node-then-local within one ARM, the run's power by the ARM and the RUN
deadline are host-tested only (`test_bench_pair`,
`test_bench_pair_halts`, `test_bench_pair_acts`, `test_srv_pair`). Not measured on hardware.

## The servo node(9x)'s console image

A release carries the servo node(9x)'s console image as an asset of its own,
`rcbench-iomcu-rsn9-console-vX.Y.Z.zip`
([The bench console](BenchConsole.md#bring-up-of-the-servo-node9x)). It adds
two ways to write the bench:

- any host on the carrier's USB port (J301) writes every link page,
  CONTROL and ARM included, and switches the servo rail with
  `rsn9 rail <V>` and `rsn9 port <k> on`;
- the display, the master on the carrier's link, sends the same lines
  through the CONSOLE page (0xE0), as on every console image. The servo
  node firmware sends none.

The carrier asks no confirmation: a terminal on a PC sends a line as typed.

Every page rule stays in force for both, as for the display's own page
writes:

- the display's live heartbeat: without it RAIL 1 and every port ON are
  refused, and a lost heartbeat switches the rail off;
- a chip of the A4 stepping;
- SW_FITTED or the switches the port check found;
- the BEC check: a port with 500mV or more on its switched side is not
  switched on;
- the stop paths: STOP, the link failsafe and the arm latch;
- the loop watchdog (rule F10): the rail enable in
  `firmware/iomcu/src/iomcu_rsn9_hw.c` reads WATCHDOG_CTRL_ENABLE and takes
  RAIL_EN high only with it set.

The servo node(9x) release image, `rcbench-iomcu-rsn9-vX.Y.Z.zip`, reads nothing from
USB: it only prints its report and its status line
([Link: The USB status line](Link.md#the-usb-status-line)). CI fails when
the release image holds a console word or the console image lacks its
words. A `_Static_assert` in `firmware/iomcu/src/main.c` fails a servo node(9x)
build, the console image included, that would pass the bench console's
"watchdog off" to `loop_watch_init()`
(`LOOP_WATCH_CONSOLE_OFF()`, `test/host/test_loop_watch.c`).

Current limitations:

- A program on the USB port, a remote debug session included, sends a
  switching line with no confirmation by the carrier. Load the console
  image only on a carrier whose servos are clear of anything they could
  hit.

## The web flasher and the IOmcu's flash

The servo node(9x)'s RP2354B has 2MB of flash; the other IOmcu boards have
4MB. On a 2MB part an address past 2MB wraps to the flash start, so a 4MB
board's install (it erases slot B, 2044KiB to 4080KiB) would erase the
partition table and slot A and then write another board's image with its
pin map. The web flasher holds every write and erase to the chosen board's
flash, refuses a local file whose partition table reaches past it, and
before the first erase reads the flash on the cable: FLASH_DEVINFO from
OTP (one-time programmable memory), else whether the first 512 bytes repeat at 2MB
([flasher/README.md](../flasher/README.md)). A mismatch stops the write
with nothing erased.

Current limitations:

- On a part with no FLASH_DEVINFO in OTP and a blank or uniform start, the
  flasher cannot tell 2MB from 4MB and writes the chosen board's image.
  Whether an RP2354B comes with FLASH_DEVINFO in OTP is not known.
- The Android app's USB FLASH does not make this check.

## Deliberate behaviours

- STOP latches. The bench stays SAFE, and refuses ARM and every ON, until
  STOP is held for 2s and the IOmcu confirms everything off
  ([STOP: stop and reset](Stop.md)).
- STOP closes the OUTPUT IS ON question on SUPPLY and SERVO. Each screen
  counts the stops it is told of, and a question stands only under the count
  it was asked with, so an APPLY tapped in the same frame as STOP changes no
  set point, though the supply reports its output off a sample later.
- The PD mini's wiring (SUPPLY's PD mini settings) changes, once the module has
  answered, only on a state read sent after the change that shows the output
  off. A module that switched itself on in the 500ms between two reads keeps
  its pins and so its OFF path; the IOmcu switches it off.
- A live PD mini output whose input reads under the set point plus 0.5V on
  2 input reads in a row is switched off by the IOmcu, which tells the
  panel afterwards. The 0.5V margin is not measured: the rule may
  cut a run that would have survived. Set points are capped 0.7V under the
  input voltage, 0.2V above that line, so an input voltage dropping less
  than 0.2V under load cuts nothing. An ON asked while the input voltage
  reads under 1.5V is not written.
- Switching to ARMED is a two-second hold on ARM, and the command goes when the hold
  completes rather than when the finger lifts. Switching to SAFE (DISARM) is a press.
- The panel writes its own flash only while the bench is SAFE, with no
  switch to ARMED waiting, and with the supply output off and no ON queued. An
  output that a programming port keeps on after its OFF was asked counts as on;
  a settings save waits and is made up for when the port lets go. Flash
  auto-suspend is off, so each erase or write stalls both of the panel's
  cores, the control task with its heartbeat, STOP, OUTPUT OFF and the
  supply trips included. The rule is `flash_gate_open()` in
  `shared/safety/flash_gate.c`, under `test_flash_gate`. An ARM queued by
  a screen and not yet taken by the control task counts as a switch to
  ARMED waiting (`flash_gate_arm()`). It holds back the
  settings save and the board drawing's keep. Switching to ARMED and the supply are
  never refused for a write: the write waits. The Bluetooth keys of the servo
  node's bond are the exception, because the host stores them when the node
  answers. `Pair node`, `Forget bond` and UNBIND are refused while the bench or
  the node is ARMED, an ARM waits, or a supply is on, an output that a
  programming port holds with its OFF owed included, or a programmer holds a
  port. While a pairing runs, 90s at most, switching to ARMED, OUTPUT ON, PROG 5V
  ON and the start of a programmer session are refused with an alert; STOP, DISARM and OUTPUT OFF act as always. `Not the same number`
  ends the pairing on the press. The host reaches the store only through this
  gate (`flash_gate_keys()`, `srvb_holds_keys()`, under `test_flash_gate` and
  `test_srv_bond`). The keep (2 erases of 4kB and
  2 writes for the RP2350-CAN's 1,560-byte drawing) runs one sector per 5ms
  control pass and stops between two sectors when the bench is ARMED or the
  supply comes on. It resumes from the same sector on the first safe pass.
  Its header is erased first and written last, so a keep that is paused or
  cut by a power loss leaves no drawing findable for the board, and the next
  link-up fetches it again. The duration of
  one erase on the panel's flash is not measured.
- A stick run on MOTOR & ESC > PROGRAM switches to ARMED through the same policy, after its warning
  (PROPELLER REMOVED? MOTOR SECURED?) is held for 2s. It then sets the throttle
  to the profile's entry position before it switches the supply on, which
  for most ESCs is the stick at MAX: that is how their menu is entered. The
  ESC then sounds its programming menu and does not drive, but in rare
  cases a motor may start and run, so the warning asks for a resistor load
  in place of the motor, or a motor mounted solid with no propeller. The
  hold's ARM waits one frame in
  the screen; a STOP or a lost touch event in that frame takes it back and
  ends the run, so it cannot clear the stop. STOP, a switch to SAFE, a lost link,
  ABORT and leaving the screen end the run with the throttle at minimum, the
  supply off and the bench SAFE, in one step. A run that ends as planned
  switches the supply off first and moves the stick once the supply itself
  reports the output off. [Stick programming](StickProgramming.md).
- A hold is credited at most 250ms per frame, so it spans at least eight
  frames with the press standing. A frame's duration is measured at its top
  and applied at its end, and without the cap one late frame credits a hold
  that began while that same frame was dispatching its touch events. Both
  the ARM hold and the bus-fault acknowledgement take the cap.
  Both are the one hold every screen uses (`ui_hold_t`): a change of screen
  and an OFF pressed on the servo node end it, and a new report on the
  bus-fault screen asks for a new press.
- A frame that lost touch events cancels the gesture in progress. A full
  touch queue drops its oldest entry to take the newest, and no choice there
  is safe on its own: a release that never arrives leaves a screen holding a
  press, a press that never arrives orphans the release after it, and the
  movement where a finger leaves a button is what abandons the hold. The
  render task drains the queue from the other core, so inspecting an entry
  does not decide which one is removed. Instead each queue's one producer
  numbers every event it offers, whether or not the queue keeps it, and the
  consumer finds a loss as a gap in the numbers: on the first event after it,
  before that event is handled, or, at the end of a drain, against the number
  the producer published before the drain began. No count raised on one core
  has to be read in time on the other. The render task then tells every
  screen that its record of the glass is stale, not only the one on top,
  because an event that survived the loss can have navigated away from the
  screen holding the press; each screen drops any gesture in progress. That
  asks for nothing, exactly as letting go early does, with the one exception
  below. Both queues are numbered: the driver's own event queue evicts its
  oldest for the same reason, and a gap the control task finds there travels
  to the render task as an item of its own, ahead of the events that followed
  it. The render task drains once more right before the frame's tick, so an
  event lost while the loop is running is answered in that frame rather than
  the next. The frame log carries the events found missing in each queue as
  `TOUCHLOST <panel>/<driver>`.
- Every control that holds state between a press and its release cancels.
  MOTOR & ESC, SERVO and CAN BUS FAULT have a gesture that completes on a
  timer, so, without cancellation, a lost release would switch to ARMED or acknowledge on its own; the
  overview's tiles, the keys and cells of OUTPUTS, the settings
  screen's keys, the log viewer's buttons, rows and DELETE question and the
  tab rows of MOTOR & ESC, RECEIVER and BALANCE act on the release instead,
  and a press left latched owns a track id the controller reuses, so a later
  contact that began elsewhere is taken for the missing release. The DELETE
  question stays open through a cancel and takes the next fresh press. HOME
  and STOP are the router's own gesture and it cancels those itself.
- A contact has one owner from its press to its release, and the router
  decides it. A screen is handed a move or a release only for a contact whose
  press it was handed. A contact that comes down on the status band (the top
  60px) or on the alert band is the router's until it lifts, wherever it
  travels. The exception is a press on a control that stops what the bench
  drives (DISARM, OUTPUT OFF, PROG 5V OFF while the ports' 5V reads ON, a
  stick run's ABORT, STOP TEST, STOP RUN),
  which the screen names to the router (`safe_at` in ui_screen.h): under the
  alert band, with a chip's help box open or with the screen guide open it
  is the screen's, and the band, the box or the guide closes. ARM is never
  named, so a press on ARM under any of them starts no hold.
- The screen guide never changes SAFE or ARMED and sends no command. A press on
  STOP with the guide open closes it and stops at the press, on every page and
  with an alert showing. Opening the guide releases the contacts the screen owns
  as a press on the band does, so a hold on ARM is abandoned and a throttle drag
  ends. While the guide is open a knob turn moves nothing
  (`ui_router_take_knob()`). While ARMED the guide offers only pages whose dock
  covers no control the screen names in `safe_at` and no rect it must keep in
  view, such as the TARGET row; `test_help_pages` sweeps each such page's dock
  on an 8px grid. SUPPLY and SERVO also leave out, SAFE or ARMED, every page
  whose dock would cover OUTPUT OFF while the supply's output is on or PROG 5V
  OFF while the ports' 5V reads ON, and SERVO every page whose dock covers the
  left card while a test, a limit run or AUTO runs. SERVO offers no page while
  ARMED: either dock covers part of DISARM in the footer; `test_help_guides`
  sweeps every offered page. A contact that was down when the screen changed or
  when touch events were lost is nobody's until it lifts and comes down again. A
  contact the screen owns that reaches the status band is released for the
  screen at the last point the screen was handed, and is the router's from
  there: a slider's or the dial's drag ends with the value from that point, a
  hold is abandoned, and the distance travelled on the band is not applied.
  Without that release the drag stays latched to its track id, and a later
  contact with the same id that crosses from the band into the body moves the
  value by its own distance from the first drag's origin. The release carries a
  mark (`TOUCH_FLAG_NO_TAP`), and so does the release the tracker makes for a
  contact that is more than 120px from where the previous report had it. A
  marked release ends a press or a drag and activates no control: the finger did
  not lift there. One control takes it all the same, because it stops something:
  OUTPUT OFF. STOP, DISARM on MOTOR & ESC and on SERVO, and STOP TEST in TEST's
  footer have acted on the press already, and their release does nothing. STOP
  and the home tag answer to a press that lands on them: a contact that slides
  onto STOP from the body presses nothing. A press the router keeps from the
  screen (on the band, STOP, the home tag, a chip or the alert band) releases
  the contacts the screen owns in the same way, at their last point in the body,
  marked: a dial or slider drag under way ends at that press, and nothing it
  drove is commanded after it. The table holds 5 contacts, the number the GT911
  reports; a sixth is handed to no screen.
- A control that changes a setting acts on a tap, not on the press. On SETUP
  a `-` or `+` key steps when the finger that pressed it lifts inside it, no
  more than 8px from the press in x and in y; the list scrolls from
  anywhere, the keys included, and a scroll changes no value. A key held
  steps from 0.45s after the press. ESC STICK's controls follow the same
  rule, DEFAULTS and the stick timing's keys included. ABORT of a stick run
  acts on the press, and so does every stop on the bench screens, STOP and
  DISARM included: stopping never waits for a lift that may not come. A
  press on DISARM takes no hold, so a finger left on the button arms nothing
  when it reads ARM again; ARM stays a 2s hold.
- The screens do not rely on the router for it. A press with the track id
  of a drag on a slider or on the SERVO dial that is still latched ends that
  drag, wherever the press lands, and leaving SERVO ends a dial drag. A
  press with another track id is a second finger and leaves the drag
  running: one finger drags the SERVO dial while another drags SPEED. SUPPLY
  holds one press at a time; a press with the track id of the one it holds
  says that contact has gone, and the held press is dropped as a touch loss
  drops it. Not measured on a panel: whether the GT911 gives a lone finger
  the same track id on successive touches.
- A stop acts on the press and counts whatever other fingers hold: the
  first contact, and each further one while others hold presses of their
  own. The stops are DISARM, STOP TEST, ARM + START while a run or its
  steps are under way, every ABORT, the KST and Hitec supply row while it
  reads ON, OUTPUT OFF, PROG 5V OFF, PORT PWM OFF, and Hitec's MOVE SERVO
  ON and searching FIND STOP key. A slide off the control or a touch loss
  under the press has stopped already. An ON or ARM asked by a hold and not
  answered counts as on: the button reads OUTPUT OFF, PROG 5V OFF or DISARM,
  and a press takes it back. A release never switches on what a stop switched off: a
  finger held on that Hitec row loses its tap, and a hold on OUTPUT ON or
  PROG 5V ON ends when the OFF reads back.
- ABORT of the ESC wire and YGE sessions ends every other press with it: a
  finger held on POWER IS ON sends nothing on its release. Until the ABORT has
  gone to the control task, no other command is taken. The page with ABORT
  covers a keypad, a list or a question left open, and ABORT closes them.
  One condition says for both sessions where a press is ABORT
  (`esc_abort_at()`). On HITEC the keypad of a position covers MOVE SERVO and
  FIND STOP while the horn follows: there STOP in the band acts, or the row
  once the keypad is closed.
- The control task tests STOP's rectangle on every press itself,
  independently of the screens and of the frame, and stops the bench at the
  press: the heartbeat drops in the same pass and the IOmcu fails safe within
  150ms. A press that lands on STOP and is carried off it before lifting
  stops the bench all the same. A touch stream that breaks while STOP is held
  asks nothing more: the press has stopped the bench.
- A press on DISARM switches to SAFE at the press, so a release lost to a
  full queue loses nothing. A cancel while ARMED with a press of ARM still
  down whose hold did not fire switches to SAFE as well: the button under
  that finger reads DISARM. ARM has already sent its command by the time the finger
  lifts, so an ARM cancelled part way asks for nothing. A
  cancel also drops an ARM the screen has posted and the application has not
  yet collected. An ARM already handed to the control task carries how many
  times the render task had dropped gestures and the number of the last
  event it had taken. The control task drains the driver's queue first, then
  drops the ARM when the render task has dropped gestures since, or has a
  loss notice it had not yet taken. An ARM for a servo node port carries the
  same two numbers to the Bluetooth task, which refuses it by the same
  rule before the node is asked (`snl_touch_ok()`). It judges that ARM after the
  control task has drained the driver's queue once since the ARM was posted, 5ms
  to 10ms later, and refuses it after 100ms without a drain or with a DISARM
  behind it (`arm_pump_judge()`). Once the ARM is applied, any loss (the
  render task dropping gestures, or a gap in the driver's stream) undoes it
  until the render task acknowledges the ARMED bench, which a frame does
  only when it began ARMED and found the stream whole. The control task
  looks inside every link exchange's wait, not only once a pass, and stops
  the bench from there as it does for STOP: the heartbeat drops at once and
  the IOmcu fails safe within 150ms, however long the exchange
  backlog behind the ARM. A frame that
  began before the ARM was published cancels screens that still believe the
  bench is SAFE, which posts no DISARM, so the control task has to.
  After the acknowledgement a loss is seen by the screens while the bench is
  ARMED. Nothing switches to ARMED across a loss. A posted DISARM stays.
- The throttle moves by how far a finger travels, not to where it lands. A
  press on the track commands nothing, so a touch at the far end asks for
  nothing; a drag across the whole track asks for the whole span, and one
  completed inside a 50ms poll is a 0 to 100% step at the pin. Sliders that
  command nothing dangerous, such as the servo screen's sweep speed, keep
  tap-to-set.
- An output value changes only while the bench is ARMED, on MOTOR & ESC and on
  SERVO alike. While the bench is SAFE, no control on either screen
  changes the value it commands: nothing is posted, the value and its
  readout stay, the control is drawn dimmed and the screen reads
  `ARM FIRST`. A turn of the rotary knob made then is not kept. The
  refusal runs from the DISARM until the bench reports ARMED, so it covers the time
  between a completed ARM hold and the bench's answer. From a DISARM a
  screen asks for, or a STOP while the bench is ARMED, until the bench reports
  SAFE the controls are refused
  too and drawn dimmed, while the DISARM waits to be collected and after
  it. On SERVO a sweep, a pause, a held position and a run of the automatic
  test end where the DISARM or the STOP is asked, and a RELEASE in that time is sent and moves no
  value. A drag
  under way ends at an ARM, a DISARM and a stop, and a finger resting on the
  control moves nothing until it lifts and presses again. A value the screen
  has posted and the application has not collected at a DISARM or a stop is
  dropped. The one exception is a Hitec servo inside its programming
  session ([A Hitec servo moved while SAFE](#a-hitec-servo-moved-while-safe)).
- Every switch to ARMED starts from the channel's rest, not from where the last run left
  the control.
  - MOTOR & ESC: the throttle slider, its `-1` and `+1` steps and the knob
    are the controls. A switch to SAFE returns the throttle to 0%, and it stays
    there until the next switch to ARMED, so the first step after it posts 1.0%.
    The ARM hold returns the slider to 0% when it asks, and so does the
    change to ARMED for a switch the hold did not ask for, as for a stick run
    on PROGRAM.
  - SERVO: the dial, the knob, CENTER and SWEEP are the controls. While SAFE,
    the horn and the pulse width shown stay at the position last driven. At
    a switch to ARMED the value becomes the surface's rest, which the pins drive once
    the switch has completed its release step: the midpoint of the channel's endpoints,
    1500us across 1000 to 2000us and 760us across 660 to 860us. The
    first input after a switch to ARMED starts from there.
- RELEASE on SERVO is not a position and is taken while the bench is SAFE, where
  it moves no value. While ARMED it puts the pins at the rest and the
  value shown becomes that rest, as at a switch to ARMED: a drag under way ends, and
  the first input after it starts from the rest. The release that ends a run
  of the automatic test does the same.
- Leaving a bench screen switches the bench to SAFE.
- The rotary knob (an MT6701 angle sensor at 0x06; SETUP, PANEL, Rotary knob,
  OFF by default) moves the throttle on MOTOR & ESC and the horn on SERVO by how
  far it turns, under the slider's rules. It never switches to ARMED: only the
  ARM hold does. On both screens a turn while the bench is SAFE moves nothing
  and is not kept; after a switch to ARMED the knob goes on from 0% on MOTOR &
  ESC and from the rest on SERVO. Leaving the screen switches the bench to SAFE.
  The first reading after power-up, a reading that does not arrive (a NACK or a
  5ms timeout) and a step over 90deg between two readings each set the reference
  again and move nothing, so a knob that stops answering stops contributing and
  holds no last value as a command. A finger on the track or dial owns the value
  for the whole frame in which it touched the control; on SERVO a sweep, a test
  run and the settings panel own the horn. A frame that lost touch events, or in
  which the router navigated at all, drops the knob's motion. The knob's command
  goes out with the next frame; if that frame finds lost touch events first, the
  command is withdrawn and the value returns to what it was before the knob. The
  knob replaces only a throttle or a horn position waiting for the frame: a
  completed ARM, a DISARM, a release and a peak reset stay, and its motion is
  dropped. A task of its own reads the knob, on the renderer's core, never the
  control task, with a 5ms bus timeout on each transaction of a poll: a probe
  while it has no reference, then three reads. A failed transaction also costs
  the driver's recovery: a controller reset and a bus clear that waits up to
  50ms more while SDA is held low. The knob has an I2C controller of its own
  (I2C_NUM_1, IO30 and IO31 of header P3) with nothing else on that bus, so a
  sensor that holds SDA low delays the knob task only. The touch controller is
  on the other one (I2C_NUM_0, GPIO7 and GPIO8); silent for 500ms, it switches
  the bench to SAFE (`ARMING_TOUCH_DEAD_MS`). The touch read is not on the
  heartbeat's path: the control task generates the heartbeat and uses neither
  I2C bus. The touch bus holds the GT911 at 0x5D and, in a build with it, the
  touch injector at 0x14. The panel refuses to put the knob, or any other device
  of the builder's, at those two addresses or at the ones the I2C specification
  reserves, 0x00 to 0x03 and 0x78 to 0x7F (`shared/bench/include/panel_i2c.h`).
  That nothing answers at 0x06 on the knob's bus rests on the bus being the
  knob's alone; what answers on the board is not measured.
- The M5Stack Dial, a second knob over Bluetooth LE, takes the rotary knob's
  path and rules; no Dial event switches anything on, a Dial lost while ARMED
  or during a SERVO run on a servo node port is an error ([Errors](#errors)), and no Dial scan runs while ARMED ([The
  M5Stack Dial](Dial.md#safety)).
- If the touch controller stops answering for 500ms, the bench switches to SAFE and
  refuses to switch to ARMED. The panel is the only place a STOP button exists.
- After a link failsafe the IOmcu does not switch back to ARMED when traffic returns.
  Leaving the failsafe takes a write of a defined value (0x5AFE) to the control
  page. The same holds after an IOmcu start and after a distrusted
  heartbeat: see [Arm latch](#arm-latch).
- A link lost while ARMED is a stop at the panel. It latches and is cleared
  by the next switch to ARMED or by STOP's reset.
- While the bench is ARMED the IOmcu refuses, with BAD_VALUE, an OUTPUTS
  write that changes a slot and a CHAN_CFG write that changes a channel's
  role or anything of a throttle channel. A surface's slew and pulse range are
  taken while ARMED: the SERVO screen writes them with every position. The panel
  writes a binding and the throttle's pulse range only while SAFE.
- The IOmcu acts on a lost link, a lost heartbeat and the PD mini's
  sagging input on its own authority and reports the fault at the next
  poll. Its fault bits for overcurrent, over-temperature and stall are set
  by nothing ([Errors](#errors)).
- A switch to ARMED names the roles it drives ([Link, An arm for one
  role](Link.md#an-arm-for-one-role)). MOTOR & ESC's ARM and a stick
  run on its PROGRAM switch the throttle outputs to ARMED, ARM 0x0002. SERVO switches the surfaces and the
  PROG PORT pin to ARMED, ARM 0x0004. A pin of a role the ARM does not name sends no
  pulse, as while SAFE. An IOmcu older than protocol 4.18
  takes any non-zero ARM as the whole bank, so on it every bound pin drives.
- The servo node's pass-through follows the same rule per channel:
  a channel on PASS-THROUGH passes the receiver's pulse only while the ARM
  names its channel's role (CHAN_CFG). With ARM 0x0004 a throttle channel's
  pad stays low, so a receiver never drives an ESC during a surfaces-only
  run, and the reverse with ARM 0x0002. The IOmcu judges this every
  main-loop pass ([Link, The PASS and PASS_STAT
  pages](Link.md#the-pass-and-pass_stat-pages)).
- The servo node(9x) (board 4) starts every free channel on
  PASS-THROUGH, and its node puts BENCH channels back to PASS-THROUGH when
  no central keeps it linked (the link's end, PANEL LOST, a STOP). The
  rule above still decides the pads: the bank starts SAFE, a
  PASS-THROUGH pad is low until an ARM names the channel's role, and STOP,
  an error, the failsafe and PANEL LOST drop it. The node writes the
  source back only while SAFE. Nothing of it is kept across a power cycle
  ([Servo node: The default source on board
  4](Nodes-servo.md#the-default-source-on-board-4)).
- A switch to ARMED for the other role goes through SAFE. The panel writes ARM = 0,
  waits at least 100ms, then writes the new roles; the IOmcu refuses
  a change from one non-zero ARM to another with BAD_VALUE.
- STOP, the heartbeat stopping, link silence and a switch to SAFE each zero the
  whole ARM, whatever roles it named, and every output stops.
- A bench in ARMED drives every bound pin of the roles it armed, whether or not
  anything is commanding it. A channel that has had no command for 500ms is rendered at its role's
  rest: stopped for a throttle, centered for a surface. Centered is the midpoint
  of that channel's own endpoints — 1500us across the default 1000 to 2000us,
  and 760us across the 660 to 860us of a narrow servo. The timeout moves the
  channel to that rest and leaves the pin driving; switching to SAFE is what stops the
  edges.
- A receiver output of 1500us is about half throttle. What an ESC that has
  seen no pulses does when it is then handed 1500us is not measured on this
  bench: it may run at about half throttle, and it may refuse to arm until it
  has seen a stop. A pin bound as a servo output can therefore carry a running
  motor.
- The throttle does not reach a channel bound as a surface, because it
  commands the pins the binding calls motors. A write to the CHANNELS page
  does, because that page addresses channels by index rather than by role.
- For the first 500ms after a switch to ARMED, a channel is not at its rest. The switch
  stamps every channel's clock, so a command given while the bench was
  SAFE is not overdue and is rendered until it goes overdue. What is
  rendered depends on the channel's slew: with no slew the first step is the
  whole distance, so the channel is at that command; with a slew set, the
  switch to SAFE has already put it at rest and it ramps from there, covering at most
  `slew_per_s * 500 / 1000` before the timeout takes it back. Either way it is
  driving, and a switch to SAFE is what stops it.
- The limit while balancing (`shared/bench/rpm_limit.c`) lowers the throttle the
  panel sends to the throttle of a finished BASELINE run, at every throttle
  command and once in each pass of the control task. It is the smaller of two
  values and never more than the bar. STOP, DISARM, the heartbeat, the link's
  watchdog and every error set the throttle to 0 as without it. A BASELINE run
  cleared while ARMED leaves the limit until the bench is SAFE
  ([Balancing](Balance.md#the-limit-of-the-trial-runs)).
- The `Ramp limit` setting, 5 to 300%/s, governs the panel's own throttle
  bank. That bank is the modelled bench: its slewed value is read by the
  telemetry simulator and by nothing else, and only while the link is down. An
  IOmcu that is answering is sent the raw command instead, and
  `outbind_to_chan_cfg()` writes no slew for any channel, so a pin bound as a
  throttle steps to it on the next 1ms pass. The physical throttle is not
  ramped, by decision: the bank ramps a throttle upward only, so a ramp on
  the wire would slow the rise and nothing else. [STATUS.md, Not
  planned](https://github.com/subtilitas/rcbench/blob/main/STATUS.md#not-planned).

### A Hitec servo moved while SAFE

A Hitec servo may move while the bench is SAFE, inside a held programming
session only. This is the one exception to the rule that an output value
changes only while ARMED. The bench cannot switch to ARMED while the HITEC
page holds a port ([LinkHitec, STOP](LinkHitec.md#stop-a-switch-to-safe-heartbeat-loss-and-link-loss)),
and a Hitec servo takes its target over the programming wire, not as a
pulse width.

The rule:

- A move needs an entered session (`hitec_session_move()`; refused with
  `HITEC_SES_ERR_NOT_IN_MODE` otherwise). D series: a target of 0 to 6000
  written to register 0x1E, then register 0x0C, the position, read back.
  Classic: `66` with a target of 3600 to 8400 (900 to 2100us), then `65`.
  A target outside the range is refused (`HITEC_SES_ERR_ARG`).
- A move writes to the servo's RAM only: no EEPROM cell, no save
  (0x70), no reboot. No step of a move carries `MORE`, so an OFF of the
  supply during a move is not held for a write
  ([A programming port's supply](#a-programming-ports-supply)). A value
  reaches the servo's non-volatile memory only through a write with its
  backup, record and read-back.
- The commanded position moves at most 150 counts (2.0deg) a pass and stays
  inside the reach of the servo's stored end points: the positions of
  targets 0 and 6000, 2606 to 13743 on a factory D485HW
  (`hitec_live_d_command()`).
- Each pass is judged (`hitec_live_judge()`). It binds when the position
  read lies more than 150 counts from a command that stands still or moves
  outward on 2 passes in a row, when the supply current stays at or above
  80% of the session's current limit for 400ms (800mA of the default
  1000mA), or when the AS5600 angle, while fitted, moved less than half of
  a commanded change of 3deg or more. A bind moves the command back to the
  last free position less 75 counts (1.0deg) toward the neutral.
- The mapping takes a servo set to CW only (`hitec_live_d_ends()`).
- Moves are switched on by MOVE SERVO on the TRAVEL tab
  ([MOVE SERVO on the Hitec programmer](HitecMove.md), `hitec_move.h`) with a 2s
  hold, and only with a PD mini answering with its output on and read:
  STOP switches the PD mini off, and with it the servo. The PD mini's own
  current limit is the hard ceiling. The rbmod carrier's fixed 5V has no
  current reading: MOVE SERVO is refused there.
- The band's arm chip reads `SAFE MOVE` in red with a bolt on every screen while MOVE
  SERVO is on, `SAFE PROG n` while a KST, HITEC, YGE or ESC wire session holds
  a programming port (`SAFE J1-n` on the rbmod carrier), `SAFE PROG` while it holds another pin or a port of the
  servo node (`ui_band_safe_drives()`, `prog_hold.h`).
- The knob moves nothing while MOVE SERVO is on: the `-`/`+` keys and the
  keypad edit the position, the knob rule of a SAFE bench stays.
- FIND STOP runs inside MOVE SERVO's loop and its consent: it drives the
  horn outward from the neutral, 37 counts every 2 passes, until a judge
  binds, up to the reach's edge and for 40s at most. It looks for the
  bind, so the bind is no error; the stall level and the PD mini's own
  current limit bound the force against the stop as for every pass. It
  writes nothing: the end point found goes into the draft only.
- A bind moves the horn back and ends the loop with its end sequence:
  0x1E = 3000, the servo's restart (0x46 = 1) and a read held against the
  loop's start. A bind is no error; the supply stays on.
- A STOP, a switch to SAFE at the bench, a lost link, the PD mini's output
  read off or not read, an AS5600 reading at the start that goes away and
  a failed position read end the loop at once, with no end sequence. Each
  is an error: the programmer counts a session fault
  (`hitec_prog_gate_faults()`), and every output goes off, the servo's
  supply included ([Errors](#errors)). A reading that feeds a judge gets
  no dropout allowance. ABORT before the end runs the end sequence and is
  no error.
- Every pass writes 0x1E, a D series write frame. The IOmcu holds an
  error's OFF for 150ms after it (`HITEC_PORT_WRITE_TAIL_MS`,
  [A programming port's supply](#a-programming-ports-supply)). The loop
  sends no frame once the panel reads the output off, so the OFF reaches
  the PD mini at most 150ms after the last frame of the pass under way.

Current limitations:

- Every threshold of the judges is chosen, not measured with a horn
  against a block. The stall current of a D485HW is not known.
- Whether the servo follows the target line below 400 and above 5600 or
  stops at its end points is not measured; the reach assumes the line
  goes on.
- Whether a D series servo holds its last target with no frames is not
  measured. A switch to SAFE at the bench alone stops the port and leaves
  the supply on ([LinkHitec, STOP](LinkHitec.md#stop-a-switch-to-safe-heartbeat-loss-and-link-loss));
  during MOVE SERVO the panel then turns every output off itself.
- The time from a STOP during MOVE SERVO to the servo's supply off is not
  measured (station step L0.5 of the Hitec plan asks for 500ms or less).
- Whether a reboot discards a RAM write that was not saved is not
  measured.
- The mapping of a servo set to CCW is not measured.

## Heartbeat rather than enable level

A static enable level fails when firmware wedges with the pin high. Edges
expire on their own. The period check in firmware rejects a shorted or ringing
line, which a monostable alone would accept.

The panel has no wire to any output.
