# Servo rail controller of the servo node(9x)

`shared/rsn9` starts, tests, watches and stops the servo node(9x)'s servo
rail by the rules F1, F6 to F9, F11 and F13 of the servo node(9x) integration notes,
section 10.1. Every pin and bus goes through `rsn9_hw_t`; the servo node(9x)'s
image steps it once a millisecond behind the POWER page (link protocol
4.44: `RAIL_MV`, `STATE`, `REASON`, VIN, RAIL, `HB_PAUSE`, `CHECK`), and a
failure while the rail is asked for trips POWER and makes the bench SAFE.
A start reads the HUSB238 contract at 0x08,
sets the three INA3221 Critical limits (4.0A a port) and clears their
latched alerts, checks that 0x75 is silent with RAIL_EN low (F7 step 0),
sets RAIL_EN with VIN at 8.0V or more, the heartbeat running and CRIT_N
high, polls 0x75 for 10ms and writes IOUT_LIMIT, VOUT_FS, REF, VOUT_SR,
CDC and MODE (OE 0, then OE 1), each read back. At 5.0V with every port
off it runs F7 step 1 at every start, and F8 (300ms heartbeat pause),
F9a (OE 0, DISCHG 0 for 50ms), F9b and the port-switch check at the first
start after init. The port check reads each port's INA3221 bus voltage:
under 0.5V with every PORT_EN low, over 80% of RAIL 4ms after its EN goes
high, under 0.5V or still falling 4ms after it goes low; only the ports
found are switched on, a difference from SW_FITTED is reported, none found
refuses the rail. The servo node carries F8's pause request from POWER's
`HB_PAUSE` to IO21. `rsn9_rail_test()` runs a chosen test at 5.0V and
stops the rail after it, with the fall times measured: the servo node(9x) console
image's `rsn9 test`.
F9b sets port 1's Critical limit to 0008h (2mA); a port with no reading
over 2mA never alerts, so F9b is then skipped and reported, not failed (a
negative limit, `RSN9_F9B_NEGATIVE`, is a build option, default off); after each gate block it writes the converter
again from the acknowledge poll. In RUN it switches a port only with the
rail at 2.7V or more, selects FPWM only with no USB-C source attached and
VIN from 8.0V to 21.0V (HUSB238 read every 500ms), reads 00h to 06h back
every 100ms and before every converter write, rewrites IOUT_LIMIT when
the polled contract changes, and stops on VIN under 8.0V, RAIL over 9.0V, CRIT_N low, the
heartbeat lost, or STATUS SCP, OVP or TSD. A converter that stops
answering or reads back reset while RAIL_EN is commanded high (the
firmware drops RAIL_EN before a flash write and on a latched F1 or F13
cut) puts the machine in HOLD: every port off, a new enable every 100ms
while the rail stays requested on, F7 step 1 again before any port. REF never
exceeds 063Fh (8.40V); both bytes go in one I2C write, so the converter
never takes a new low byte beside the old high byte. IOUT_LIMIT is 6.35A from a pack and
(contract − 3.9W) × 0.90 / 8.40V from a USB-C source. A board without port
switches (SW_FITTED high) never starts the rail: every request is refused
with NO_SWITCHES before any bus access or gate test. Every failure sets
RAIL_EN and every PORT_EN low with a reason code; a gate-test failure holds
until init. A refused RAIL_EN high is EN REFUSED at a first start and a
new attempt from HOLD. `test_rsn9_parts` holds the drivers,
`test_rsn9_power` the POWER registers and the trip, `test_rsn9_rail` the
machine against a model of the board with the single-part faults of the
safety chain (gate stuck high, Q402 gate-drain short, discharge open or
shorted, monostable stuck high, CRIT_N input ignored). `test_rsn9_crit` holds each port's critical limit: its range
and default, its write in RUN and at a start, and the cut it makes.

## Not measured on hardware

Every threshold and time of the machine, the
converter's time from enable to its first acknowledge (reported as
`ack_ms`), and whether the INA3221 compares a negative Critical limit as a
signed value (SBOS576C does not state it).

## A programming session on the rail

A KST, Hitec, ESC wire or YGE session on board 4 runs from the converter
through its output's switch (`shared/rsn9/rsn9_prog.c` over
`prog_rail.c`): its voltage is `RAIL_MV`, clamped to 800mV .. 8400mV; an
ON from `RAIL` 0 starts the rail with the start-up tests before any port;
the output comes on after fresh RAIL readings in RUN within 300mV under
to 150mV over the voltage (one reading, or 100ms of them when the set
point moved); the ON is refused while the controller cannot start, with
its reason in `REASON`. Board 3's other rules hold as they are. The
session's current limit is not applied: IOUT_LIMIT and the port's 4.0A
critical limit stand. In the F8 of a start the session's own ON began, its
page is stepped with the heartbeat taken as live (the failsafe stops it at
once; a STOP in that F8 reaches it when F8 ends, at most 800ms, with the
rail under 1.0V meanwhile); an ESC wire or YGE target the session holds is no
throttle to its rules; the panel's `RAIL` 0 during a session's write
reaches the controller when the write hold ends. The controller's BEC
check reads each port off for 20ms every 50ms; a port is switched on only
with a reading under 500mV taken since its EN last went low (a start
clears every reading; a silent INA3221 keeps its ports off and stops a
running rail after 10 rounds with `REASON` INA LOST), and CONNECT,
OPEN, a session's ON and the panel's ON of a port at 500mV or more are
refused. After a session's own OFF of its output, the session's next ON
waits for such a reading, 3000ms after the OFF at most, and is then
refused with `REASON` PORT STILL LIVE.
After the port check, a port it found no switch on is refused for
CONNECT, OPEN, a session's ON and the panel's ON, with `REASON` PORT NOT
FOUND. The board-4 decisions are in
`shared/rsn9/rsn9_glue.c` (`test_rsn9_glue`); `iomcu_rsn9.c` only reads
and drives. POWER's `PORT_SET` and `PORT_CLR` (4.45) are held to their
rules on board 3 by `test_prog_rail_bits` (each rule of a new bit, all or
nothing, the claimed bit, a clear during a session's write, `RAIL` 0) and
on board 4 by `test_rsn9_portbits` (a port without a switch, a throttle,
the heartbeat, a BEC, the claimed bit, the write hold, `RAIL` 0). `test_rsn9_prog`, `test_rsn9_prog_off` holds the rules on the controller
and the board model, `test_rsn9_prog_esc` and `test_rsn9_prog_yge` run an
ESC wire and a YGE session on them. Not measured on hardware: the time
from a session's ON to its output on (616ms for a first start on the
model, 128ms for a later one), and how fast RAIL falls when a session
lowers the set point with no load.

## The shared I2C bus

On the servo node(9x) I2C0 (SDA GPIO 4, SCL GPIO 1) is the rail controller's
bus and SENSE's at once. Core 1's I2C queue owns the block; the
controller's transactions on bus 0 go through it ahead of SENSE's,
waited for at most 2,500us, and a wait without a result is a NACK
(`firmware/iomcu/src/sense_i2c.h`). SENSE reads the three INA3221s'
shunt and bus registers only and writes nothing to them; the J826
module's INA228 is SENSE's. The SENSE pages show the 9 port currents and
the J826 module as on board 3. The I2C pin pair rule takes any SDA and
SCL of one I2C block (`link_sn_pins_pair()`). `test_sense_ro`,
`test_sense_i2c_share` and `test_i2c_pair` hold these rules. Not
measured on hardware: core 1's time to reach its next serve point, and
the shared bus's waits.
