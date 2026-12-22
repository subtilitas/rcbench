# The angle node on the panel

<sub>**English** · [Deutsch](Nodes-angle-de.md)</sub>

The angle node is a Waveshare ESP32-S3-Touch-LCD-1.85
([The round node's screens](Nodes-round.md)) in the ANGLE role (role 4),
clamped flat to a control surface. Its QMI8658 accelerometer measures gravity in the surface's frame; the node sends the
angles about its X and Y axes in 0.01° steps every 20ms in
`RCNODE_T_ANG` (`protocols/rcnode`), with q, the gravity in the plane each
angle is read in, and its flags. It sends no yaw: a rotation about the
gravity vector does not change it. The angles arrive signed for the
node's mount: the board's sign (`NC_ANG_SIGN`, +1) is applied on the node.
The panel applies only NODE SIGN.

| Item | Value |
| --- | --- |
| frames | every 20ms, 50Hz; stale 300ms after the last |
| the node's own screen | the angle and the travel redrawn with every frame, 50Hz; ZERO is always the one button of the strip, 56px high, no hidden buttons; SETUP opens only from the 10s boot screen's SETUP button, linked or not ([Boot screen](Nodes-round.md#boot-screen)); NO SENSOR 100ms after the last frame; the hinge's band (OK, STEEP, TOO STEEP at 0.87g and 0.50g) changes 0.01g past its threshold, so a q that wanders across one keeps its band and its lines |
| angle | about X and about Y, -180.00 to 179.99°, 0.01° steps |
| q | 1.00g with the axis level; under 0.50g the node flags the axis STEEP and reads no angle about it |
| calibration | 6 positions on the node's own screen, each held still 2s: the means of its 40ms blocks within 8mg per axis ([CALIBRATE](Nodes-round.md#calibrate)); without it the offset is up to 100mg and the scale up to 6% off |
| samples | the QMI8658's FIFO, whole 6-byte samples only: the count register is in words of 2 bytes; a count that is not whole samples resets the FIFO; `ang raw` on the node's console prints the next 20 batches ([The bench console](BenchConsole.md#the-angle-nodes-raw-samples-ang-raw)) |
| noise | 0.034° rms at q 1.00g, 0.069° at 0.50g (arithmetic from the datasheet, not measured) |
| a surface moving | the angle is wrong while it moves (r x α and r x ω² add to g) and right once it stops; the size is not measured |
| warm-up | the angle drifts while the board warms after power-up: 0.5° in the first 3min on the owner's node (about 9mg of offset); ZERO waits until the die temperature moves 0.2°C/min or less, at most 10min ([The warm-up](#the-warm-up)) |

SETUP > WIRELESS > ANGLE NODE binds it, shows its angles, its cell and its
calibration, and takes its ZERO ([Screens](Screens.md#wireless-the-angle-node)).
The panel's controller is `shared/ui/ang_node.c` on the rcnode central,
its `blec` task glue `firmware/panel/main/panel_ang.c`.

With ANGLE SOURCE NODE the servo test, the LIMIT RUN, RUDDER, RUDDER AUTO
and LIVE read the node as their angle
([Servo procedures](Servo.md#the-angle-node-as-the-angle-source)): every
frame goes into an IMU model of the node's own (`shared/bench/imu.c`), the
angle about X as roll, about Y as pitch, yaw 0.0, so the filter, the still
time, the rate and the stale time are the BWT901CL's code with the node's
settings. NODE AXIS picks X or Y; the node has no Z. A 9.1Hz chip filter
settles a step in about 52ms, and an accelerometer shows no creep of a
fusion filter, so NODE SETTLING TIME defaults to 0.5s against the IMU's
3.0s. A run that reads the node ends with `NODE not answering` after
300ms without a frame and with `NODE dropped out twice in 10s` on a second
gap within 10s; both are errors that switch every output off. The node's
link is not authenticated (`SECURITY.md`).

## Parts and mounting

| Part | Value |
| --- | --- |
| board | Waveshare ESP32-S3-Touch-LCD-1.85 with the QMI8658, glass 47.0mm across |
| cell | one lithium polymer cell, type 102540 |
| case | `lcd185_case`, 59.6 x 59.5 x 21.3mm: 3 columns for M2 screws into the board's inserts, a boss for an M3 insert, 3 flexures for PWR, BOOT and RST, a window for the USB-C socket ([STEP](../hardware/mechanical/models/casing/lcd185_case.step), [STL](../hardware/mechanical/models/casing/lcd185_case.stl)) |
| clip | `lcd185_clip`, 59.6 x 30.0 x 14.8mm, one M3 countersunk screw into the case: clamps on a surface 2 to 6mm thick ([STEP](../hardware/mechanical/models/casing/lcd185_clip.step), [STL](../hardware/mechanical/models/casing/lcd185_clip.stl)) |
| light pipes | `lcd185_light_pipe`, 2 pieces in clear PETG (polyethylene terephthalate glycol) for the LEDs CHG and PWR ([STEP](../hardware/mechanical/models/casing/lcd185_light_pipe.step), [STL](../hardware/mechanical/models/casing/lcd185_light_pipe.stl)) |
| calibration plate | `lcd185_cal_plate` ([The calibration plate](#the-calibration-plate)) |
| firmware | `rcbench-node-ws185-merged-<version>.bin` at 0x0 over USB, from the [web flasher](../flasher/README.md) ([Flashing over USB](Nodes-round.md#flashing-over-usb)) |

The length of the screws is not stated. The image starts in the POWER
role: set ROLE to ANGLE in the node's SETUP > NODE, or type `role ang` on
its console. The node restarts in the new role. Then bind it on the panel in
SETUP > WIRELESS > ANGLE NODE and run CALIBRATE
([CALIBRATE](Nodes-round.md#calibrate)).

The node's axes are engraved on the bottom of the case:

| Node axis | Direction on the board | Reads positive when |
| --- | --- | --- |
| X | from the board's middle away from USB-C | the +Y edge goes down (the angle about X) |
| Y | the right edge, seen from the screen with USB-C at the bottom | the USB-C end goes down (the angle about Y) |
| Z | out of the back, away from the screen | no angle: a rotation about it leaves gravity as it is |

The last column holds with the screen up.

Lay the node flat on the surface with one axis along the hinge, and choose
that axis in both settings below.

### The two axis settings

NODE AXIS exists twice, each X from the factory. Neither sets the other:

| Setting | Where | What reads it |
| --- | --- | --- |
| the panel's | SETUP > WIRELESS > ANGLE NODE > Node axis | the servo runs, RUDDER, RUDDER AUTO, LIVE and the reports |
| the node's | the node's SETUP > MOUNT > NODE AXIS, or the Android app | the large angle, the bar and the travel on the node's own screen |

The node sends both angles in every frame, so a run reads the panel's
axis whatever the node shows. With Y on the panel and X on the node the run
is right and the node's screen shows another angle. The panel gives no
warning: it does not read the node's axis.

To make both show the same angle, set the axis along the hinge in both
places:

1. On the panel: SETUP > WIRELESS > ANGLE NODE > Node axis.
2. On the node: SETUP > MOUNT > NODE AXIS, the same letter.
3. Tap Zero on the panel; it sets both to 0°. Then move the surface and
   compare the node's large angle with the panel's Angle X or Angle Y of
   that letter.

`-` in the panel's Node sign reverses the runs' angle only; the node's
screen keeps its sign.

## Settings and CALIBRATE from a central

A central, the Android app first, sets NODE AXIS, ARC SCALE and the
node's own LENGTH and runs the 6-face CALIBRATE over the link. It uses
the operations AXIS (0x0F), ARC (0x10), OWNLEN (0x11) and CAL (0x12),
and the report `RCNODE_T_ANG_SET` (0x41, 32 bytes) on STREAM. The byte
layouts and the session's steps are in
[protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md).

| Item | Value |
| --- | --- |
| settings | kept in NVS as the node's SETUP keeps them; the node's screen shows them at once |
| a face | the screen's rule: 2s held still, the 40ms means within 8mg per axis; begun again on a move, on 100ms without samples, and while the node warms up |
| one at a time | the node's screen, its console and the central gather alone; START is refused while another gathers, and the screen's CALIBRATE and `ang cal` are refused during a session |
| the node's screen | `REMOTE CALIBRATION` in its state lines during a session |
| the report | at once after each of these writes, on each change, every 200ms while a face is gathered |
| the link's end | cancels the session; the calibration in force stays |

The panel does not use these operations yet.

## The calibration plate

A printed plate holds the node, case and clip in each of the 6 positions
of CALIBRATE ([CALIBRATE](Nodes-round.md#calibrate)). It lies on a table,
underside down. Each recess takes the whole node in the one position its
step asks for, floor parallel to the underside, engraved with the step's
number and name as the node's screen shows it. A finger notch at each
end lifts the node out. It prints underside down in PETG, no support.

| Plate | Node | Size (mm) | Files |
|---|---|---|---|
| `lcd185_cal_plate` | the 1.85 in `lcd185_case` with its clip | 158.4 x 168.9 x 20.0 | [STEP](../hardware/mechanical/models/casing/lcd185_cal_plate.step), [STL](../hardware/mechanical/models/casing/lcd185_cal_plate.stl) |

| | |
|---|---|
| ![lcd185_cal_plate](../hardware/mechanical/renders/casing/lcd185_cal_plate_top.png) | ![lcd185_cal_plate with the node](../hardware/mechanical/renders/casing/lcd185_cal_plate_node.png) |

## The warm-up

The node takes its angle from the accelerometer alone, and the
accelerometer's offset moves while the board warms after power-up. The
node reads the QMI8658's die temperature once a second (256 LSB/°C,
QMI8658A Table 21) and judges the warm-up from it
(`nang_warm_add()` in `firmware/node/main/node_ang_policy.c`):

| Item | Value |
| --- | --- |
| rate | the least-squares slope of the readings of the last 120s, 1 reading a second |
| CALIBRATE | a face is not taken while the node warms up: it begins again, on the screen (`WARMING UP` under the bar) and from a central (why 3) |
| WARMING | from power-up until a full 120s window since the first reading, with 60 readings or more in it, reads 0.2°C/min or less, rising or falling |
| STABLE | 0.2°C/min or less; WARMING again only above 0.3°C/min |
| no temperature | UNKNOWN: treated as WARMING |
| cap | WARMING or UNKNOWN blocks ZERO for 10min (600s) at most at a stretch; then the node takes ZERO again, and STABLE follows once the rate falls to 0.2°C/min |
| on the link | `RCNODE_ANF_WARMING` (0x0040) in the frame's flags while WARMING or UNKNOWN, the rate in byte 18 in 0.1°C/min steps |

At 120s one step of 0.25°C in the window reads 0.19°C/min at most, under
the threshold: a coarse temperature reading alone does not hold WARMING
(a 60s window would read 0.375°C/min). Quantisation noise of 0.07°C rms
reads 0.011°C/min rms. The slope is the rate at the window's middle, 60s
back; while the warm-up slows, it reads high, and STABLE comes late rather
than early. A node that starts already warm waits the first 120s all the
same. The drift's size against the rate on other boards is not measured.

While the node warms up:

- its screen shows `WARMING UP +0.4°C/min` in amber
  ([The ANGLE home](Nodes-round.md#the-angle-home));
- its own ZERO (the face, the console's `ang zero`) is refused with
  `ZERO AFTER WARM-UP`; the panel's `RCNODE_OP_ZERO` is refused as well,
  and the node logs it;
- the panel's ZERO is locked with `NODE WARMING UP`, on SETUP > WIRELESS >
  ANGLE NODE and on LIVE's ZERO row with ANGLE SOURCE NODE; a ZERO write
  owed from before waits for a frame of the current link without the
  flag, and goes again when the node's frames newly carry
  `RCNODE_ANF_ZERO_REFUSED` (0x0080): the node took that write and refused
  it after its acknowledgement;
- runs on ANGLE SOURCE NODE are not refused: the READY row ANGLE reads
  `NODE WARMING UP` in amber, the band the whole text. Warming up is not
  an error, so no output switches off.

The console's `ang` line names the state (`unknown`, `WARMING`, `stable`,
`capped`) and the rate: `warm-up WARMING 0.4C/min`. A panel built before
the warm-up ignores the flag and byte 18; a node built before it sends
neither, and the panel reads it as warm.
