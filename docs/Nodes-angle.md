# The angle node on the panel

<sub>**English** · [Deutsch](Nodes-angle-de.md)</sub>

![Computer picture: the angle node in its case, below it the blue clip](../hardware/mechanical/renders/casing/lcd169_case_assembled.png)

The angle node measures how far a control surface turns. You clip it onto the
surface, move the surface and read the angle in degrees. That way you set both
ailerons to the same throw, for example. It is an extra: you can move and set
servos without the node.

## What you need

- **The node** with a charged battery. It charges over its USB-C socket. There is a
  rectangular and a round version; both measure alike.
- **The clip** that fits your surface: 2 to 5mm or 5 to 9mm thick. The number is on
  the clip.
- **A model with its hinge level.** The node measures against gravity. For a rudder
  you lay the model on its side.

## Prepare it once, on the node

1. Hold the PWR key until the screen lights up.
2. Tap SETUP within 10s.
3. Round version only: tap NODE, then ROLE and choose ANGLE. Tap SAVE. The node
   restarts; tap SETUP again within 10s.
4. Tap CALIBRATE. Lay the node on its 6 sides one after the other, as the screen
   says, and hold it still for 2s each time. After that it measures more precisely.

## Connect it to the panel once

![SETUP > WIRELESS, ANGLE NODE chosen on the left, its rows on the right](img/setup-wireless-ang.png)

1. On the panel open SETUP > WIRELESS in the menu. Tap ANGLE NODE on the left.
2. Set Angle node to ON with `>`. Wait until the left list stops showing BLUETOOTH
   STARTING.
3. Tap Scan for node and wait 10s.
4. Tap your node, then BIND.
5. Tap SEARCH at the top left, then SAVE. The left list shows SENDING ANGLES.

## Measure the first angle

![RUDDER: the deflection at the top left, ZERO below it, the row ANGLE on the right](img/servo-rudder.png)

You need no servo on the RCbench for this. You move the surface by hand.

1. Clip the node flat onto the surface, one edge parallel to the hinge.
2. Open SERVO in the menu, then RUDDER.
3. Tap the row ANGLE on the right and choose your node.
4. Set the surface straight and tap ZERO. After it is switched on the node warms
   up, and its angle drifts by up to 0.5°. So wait 2min before you tap ZERO.
5. Move the surface. DEFLECTION shows the angle in degrees.

If the angle hardly changes though the surface turns, the hinge runs along the
other edge of the node. Then set SETUP > WIRELESS > ANGLE NODE > Node axis from X
to Y.

## What else you can do with it

- **RUDDER** moves the servo and shows the angle and the travel of the surface:
  [Servo procedures](Servo.md).
- **RUDDER AUTO** sets a programmable servo so that the surface reaches your angle:
  [AUTO end points](Servo.md#auto-end-points).
- **PLANE** does that for all surfaces of a model, one after the other:
  [Planes](Planes.md).

## Extras

- **Measure without the panel:** The node shows the angle on its own screen too,
  with its own ZERO button: [The round node's screens](Nodes-round.md).
- **Build it yourself:** Parts, case and clips are under
  [Parts and mounting](#parts-and-mounting).

## Details

The angle node is a Waveshare ESP32-S3-Touch-LCD-1.85
([The round node's screens](Nodes-round.md)) or ESP32-S3-Touch-LCD-1.69
([The 1.69 node](Nodes-ws169.md)) in the ANGLE role (role 4), clamped flat to a control surface. Its QMI8658 accelerometer measures gravity in the surface's frame; the node sends the
angles about its X and Y axes in 0.01° steps every 20ms in
`RCNODE_T_ANG` (`protocols/rcnode`), with q, the gravity in the plane each
angle is read in, and its flags. It sends no yaw: a rotation about the
gravity vector does not change it. The angles arrive signed for the
node's mount: the board's sign (`NC_ANG_SIGN`, +1 on both) is applied on the node.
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
| warm-up | the angle drifts while the board warms after power-up: 0.5° in the first 3min on one node (about 9mg of offset); ZERO on the node, on LIVE and in SETUP waits until the die temperature moves 0.2°C/min or less, at most 10min; RUDDER takes ZERO at once ([The warm-up](#the-warm-up)) |

SETUP > WIRELESS > ANGLE NODE binds it, shows its angles, its cell and its
calibration, and takes its ZERO ([Screens](Screens-setup.md#wireless-the-angle-node)).
The panel's controller is `shared/ui/wireless/ang_node.c` on the rcnode central,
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
link is not authenticated ([Release signatures](ReleaseSignatures.md)).

## Parts and mounting

The parts of the node on the 1.85:

| Part | Value |
| --- | --- |
| board | Waveshare ESP32-S3-Touch-LCD-1.85 with the QMI8658, glass 47.0mm across |
| cell | one lithium polymer cell, type 102642 (1000mAh, 26.0 x 42.5 x 10.0mm). Check its polarity before you plug it in for the first time: the red wire on the side with the print + ([Check the polarity](AmazonParts.md#check-the-polarity-of-the-battery)). The board protects against reversed polarity only from the print 2.0 on its back |
| case | `lcd185_case`, 59.6 x 59.5 x 21.3mm: 3 columns for M2 screws into the board's inserts, a boss for an M3 insert, 3 flexures for PWR, BOOT and RST, a window for the USB-C socket ([STEP](../hardware/mechanical/models/casing/lcd185_case.step), [STL](../hardware/mechanical/models/casing/lcd185_case.stl)) |
| clip, 5 to 9mm | `lcd185_clip`, 55.4 x 24.0 x 17.2mm, one M3 x 6 countersunk screw into the case: clamps on a surface 5 to 9mm thick, "5-9" engraved ([STEP](../hardware/mechanical/models/casing/lcd185_clip.step), [STL](../hardware/mechanical/models/casing/lcd185_clip.stl)) |
| clip, 2 to 5mm | `lcd185_clip_2_5`, the same size and mount: clamps on a surface 2 to 5mm thick, "2-5" engraved ([STEP](../hardware/mechanical/models/casing/lcd185_clip_2_5.step), [STL](../hardware/mechanical/models/casing/lcd185_clip_2_5.stl)) |
| felt pad | one for each clip, 14.0 x 8.0 x 1.0mm, on the nose ([Mounting the clip](#mounting-the-clip)) |
| screw and insert | one M3 x 6 countersunk screw (DIN 7991) and one threaded insert ruthex RX-M3Sx4.0 for each clip mount |
| light pipes | `lcd185_light_pipe`, 2 pieces in clear PETG (polyethylene terephthalate glycol) for the LEDs CHG and PWR ([STEP](../hardware/mechanical/models/casing/lcd185_light_pipe.step), [STL](../hardware/mechanical/models/casing/lcd185_light_pipe.stl)) |
| calibration plate | `lcd185_cal_plate` ([The calibration plate](#the-calibration-plate)) |
| firmware | `rcbench-node-ws185-merged-<version>.bin` at 0x0 over USB, from the [web flasher](../flasher/README.md) ([Flashing over USB](Nodes-round.md#flashing-over-usb)) |

The length of the M2 screws is not stated. The image starts in the POWER
role: set ROLE to ANGLE in the node's SETUP > NODE, or type `role ang` on
its console. The node restarts in the new role. Then bind it on the panel in
SETUP > WIRELESS > ANGLE NODE and run CALIBRATE
([CALIBRATE](Nodes-round.md#calibrate)).

The parts of the node on the 1.69:

| Part | Value |
| --- | --- |
| board | Waveshare ESP32-S3-Touch-LCD-1.69 V2.x with the QMI8658 |
| cell | one lithium polymer cell, type 702030 (380mAh). It stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards ([The charger](Nodes-ws169.md#the-charger)). Check its polarity before you plug it in for the first time: the red wire on the side with the print + ([Check the polarity](AmazonParts.md#check-the-polarity-of-the-battery)). The board has no protection against reversed polarity |
| case | `lcd169_case_back` and `lcd169_case_front`, 47.1 x 39.1mm, 4 thread-forming screws 2.0 x 10 ([STEP, back](../hardware/mechanical/models/casing/lcd169_case_back.step), [STL, back](../hardware/mechanical/models/casing/lcd169_case_back.stl), [STEP, front](../hardware/mechanical/models/casing/lcd169_case_front.step), [STL, front](../hardware/mechanical/models/casing/lcd169_case_front.stl)). `lcd169_case_back_closed` is the back without the slot for a sensor lead: it needs no plug ([STEP](../hardware/mechanical/models/casing/lcd169_case_back_closed.step), [STL](../hardware/mechanical/models/casing/lcd169_case_back_closed.stl)) |
| clip, 5 to 9mm | `lcd169_clip`, "5-9" engraved ([STEP](../hardware/mechanical/models/casing/lcd169_clip.step), [STL](../hardware/mechanical/models/casing/lcd169_clip.stl)) |
| clip, 2 to 5mm | `lcd169_clip_2_5`, "2-5" engraved ([STEP](../hardware/mechanical/models/casing/lcd169_clip_2_5.step), [STL](../hardware/mechanical/models/casing/lcd169_clip_2_5.stl)) |
| calibration plate | `lcd169_cal_plate` ([The calibration plate](#the-calibration-plate)) |
| firmware | `rcbench-node-ws169-merged-<version>.bin` at 0x0 over USB ([Building and flashing](Nodes-ws169.md#building-and-flashing)); it starts in the ANGLE role |

The front, the back with the slot and the back without the slot of the 1.69
are printed. The front fits the back with the slot. The plate is not printed.
Nothing is measured. Print the front with its flat rim on the bed: turn the file over in
the slicer. Give it a brim of 5mm outside only, no support. Press the case
shut by hand before you drive the screws: the rim lies 0.10mm over the
glass's edge.

The node's axes are engraved on the bottom of the case, the same on both
boards:

| Node axis | Direction on the board | Reads positive when |
| --- | --- | --- |
| X | from the board's middle away from USB-C | the +Y edge goes down (the angle about X) |
| Y | the right edge, seen from the screen with USB-C at the bottom | the USB-C end goes down (the angle about Y) |
| Z | out of the back, away from the screen | no angle: a rotation about it leaves gravity as it is |

The last column holds with the screen up.

Lay the node flat on the surface with one axis parallel to the hinge, and choose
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

### Mounting the clip

The clip has one flat jaw and one round nose. The flat jaw lies on the
case's bottom and alone sets the angle. The nose on the sprung tongue is
the only contact on the other side of the surface. The range is the
thickness under the nose: `lcd185_clip_2_5` takes 2 to 5mm, `lcd185_clip`
5 to 9mm.

Parts: one clip, one felt pad of 14.0 x 8.0 x 1.0mm, one M3 x 6 countersunk
screw (DIN 7991, 2.0mm hex key; an ISO 14581 screw with a T10 drive fits as
well) and one threaded insert ruthex RX-M3Sx4.0.

1. Melt the insert into the hole of the case's bottom at x 16.5, y 0.0 of
   the case's STEP file, flush with the bottom.
2. Glue the felt pad on the nose and let the glue dry. The pad is in the
   middle of the clip's width, its 14.0mm across the clip and its 8.0mm
   round the nose, from 30 degrees on the lead-in's side of the nose's top
   to 36 degrees on the loop's side. The flat jaw stays bare. Use a thin
   film of flexible contact adhesive on both faces: a thin cyanoacrylate
   soaks into felt and hardens it. The grip of each glue on felt and PETG
   is not measured.
3. Set the clip's two pyramids into the two holes of the case's bottom. The
   loop lies at the insert's end.
4. Bring the screw in from the side, between the flat jaw and the tongue,
   and set it into the bore of the jaw.
5. Drive it from below through the 4.0mm hole in the tongue, with the hex
   key, until the head ends 1.2mm above the flat jaw's face. The screw
   turns 3.6mm into the insert.

The case stands on the flat jaw's side of the control surface. Seen from
the screen with USB-C at the bottom, the loop lies at the right edge and
the opening points to the left. The loop's axis lies along the node's X
axis, the factory setting of both NODE AXIS settings. The board's sign
(`NC_ANG_SIGN`, +1), ZERO and CALIBRATE hold for this mount with either
clip.

The range is engraved, "2-5" or "5-9", 5.0mm high and 0.4mm deep on the
outside of the lead-in, past the nose, and shows from below when the clip
is on the node. The lead-in carries no clamping force.

The 3D print is PETG, 0.4mm nozzle, no support, 100% infill, the clip on its
side so that every layer is the clip's profile: the face at y +12 down, the
points of the round holes up. A clip weighs 9.3g (`lcd185_clip`) or 9.4g
(`lcd185_clip_2_5`), calculated from the volume (PETG 1.27g/cm3) and not
weighed; the node with a clip weighs about 73g, estimated. No clip is
printed.

### What the clip holds

The forces are calculated, none is measured. Force is the clamping force
on a surface of that thickness and stress the stress in the clip there.
Hold is the friction of both faces, less the push of the taper, divided by
the node's mass times the acceleration; under 1.0 the node slides off. The
first value takes a friction of 0.2, the second 0.3.

| Clip | Surface, mm | Force, N | Stress, MPa | Hold on a flat surface | Hold on a 5 degree taper |
| --- | --- | --- | --- | --- | --- |
| `lcd185_clip_2_5` | 2 | 5.2 | 8 | 1.7 / 2.6 | 1.3 / 2.2 |
| `lcd185_clip_2_5` | 4 | 9.5 | 15 | 3.2 / 4.7 | 2.5 / 4.0 |
| `lcd185_clip_2_5` | 5 | 11.7 | 18 | 3.9 / 5.8 | 3.0 / 5.0 |
| `lcd185_clip` | 5 | 5.4 | 8 | 1.8 / 2.7 | 1.4 / 2.3 |
| `lcd185_clip` | 7.5 | 10.9 | 17 | 3.6 / 5.4 | 2.8 / 4.6 |
| `lcd185_clip` | 9 | 14.1 | 22 | 4.7 / 7.0 | 3.7 / 6.0 |

Assumptions, none measured: modulus of PETG along the layers 2000MPa, of
the felt 0.5MPa (the force includes the pad's 1.0mm); friction 0.2 and 0.3;
acceleration 16.5m/s2, a servo's step at full speed on a model aircraft of
2m span, gravity included; mass 73g. The nose's contact is 3.8 to 5.5mm
wide, with a pressure of 0.27MPa at the most.

Limits:

- The range is the thickness under the nose, not at the trailing edge. With
  the edge at the loop's end of the flat jaw, the nose lies 27 to 29mm in
  front of it. A surface under 2mm at the nose is outside the range.
- Curved surfaces: the flat jaw rolls on them under a side load. 1N at the
  case's edge tilts the node by 0.5 to 1.7 degrees when both faces have a
  radius of 300mm, and by 1.0 to 3.2 degrees at 150mm. On a flat surface
  and on a 5 degree taper it is 0.03 degrees at the most. The clamping
  force brings the node back; friction can keep a part of the tilt.
- Steep taper: on 12 degrees the hold is 0.8 at a friction of 0.2, on 2mm
  with `lcd185_clip_2_5` and on 5mm with `lcd185_clip`.
- 1.4 to 1.6N straight up at the case's side lifts the flat jaw at the thin
  end of each range, 3.0N at 7.5mm.
- PETG creeps under load. The loss of force on a surface that stays clamped
  is not known.
- Whether the nose marks film over balsa or foam is not measured.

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
step asks for, with either clip (`lcd185_clip` or `lcd185_clip_2_5`) on it,
floor parallel to the underside, engraved with the step's number and name
as the node's screen shows it. A finger notch at the outer end of each
recess and one finger channel between the 2 recesses of a row lift the node
out. It prints underside down in PETG, 0.4mm nozzle, no support, 2 walls,
15% infill, and fits a bed of 170 x 170mm. It weighs about 146g, calculated
from the volume of 366.2cm3 and the surface, not weighed. An older
calibration plate of 172.8 x 180.2 x 20.0mm does not take the clips
`lcd185_clip` and `lcd185_clip_2_5`. No plate is printed.

| Plate | Node | Size (mm) | Files |
|---|---|---|---|
| `lcd185_cal_plate` | the 1.85 in `lcd185_case` with either clip | 158.4 x 168.9 x 20.0 | [STEP](../hardware/mechanical/models/casing/lcd185_cal_plate.step), [STL](../hardware/mechanical/models/casing/lcd185_cal_plate.stl) |
| `lcd169_cal_plate` | the 1.69 in `lcd169_case_back` and `lcd169_case_front` with either clip | 142.7 x 152.0 x 20.0 | [STEP](../hardware/mechanical/models/casing/lcd169_cal_plate.step), [STL](../hardware/mechanical/models/casing/lcd169_cal_plate.stl) |

| | |
|---|---|
| ![lcd185_cal_plate](../hardware/mechanical/renders/casing/lcd185_cal_plate_top.png) | ![lcd185_cal_plate with the node](../hardware/mechanical/renders/casing/lcd185_cal_plate_node.png) |

## The warm-up

The node takes its angle from the accelerometer alone, and the
accelerometer's offset moves while the board warms after power-up. The
node reads the QMI8658's die temperature once a second (256 LSB/°C,
QMI8658A Table 21) and judges the warm-up from it
(`nang_warm_add()` in `firmware/node/main/sensor/node_ang_policy.c`):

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
