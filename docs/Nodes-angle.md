# The angle node on the panel

<sub>**English** · [Deutsch](Nodes-angle-de.md)</sub>

The angle node is a Waveshare ESP32-S3-Touch-LCD-1.85
([The round node's screens](Nodes-round.md)) or a Waveshare
ESP32-C6-Touch-LCD-1.47 ([The C6-1.47 node](Nodes-c6147.md)) in the ANGLE
role (role 4), clamped flat to a control surface. Its QMI8658
accelerometer measures gravity in the surface's frame; the node sends the
angles about its X and Y axes in 0.01° steps every 20ms in
`RCNODE_T_ANG` (`protocols/rcnode`), with q, the gravity in the plane each
angle is read in, and its flags. It sends no yaw: a rotation about the
gravity vector does not change it. The angles arrive signed for the
node's mount: each board's sign (`NC_ANG_SIGN`, +1 on the 1.85, -1 on the
C6-1.47 in its clip) is applied on the node. The panel reads both boards
alike and applies only NODE SIGN.

| Item | Value |
| --- | --- |
| frames | every 20ms, 50Hz; stale 300ms after the last |
| the node's own screen | the angle and the travel redrawn with every frame, 50Hz; NO SENSOR 100ms after the last frame; the hinge's band (OK, STEEP, TOO STEEP at 0.87g and 0.50g) changes 0.01g past its threshold, so a q that wanders across one keeps its band and its lines |
| angle | about X and about Y, -180.00 to 179.99°, 0.01° steps |
| q | 1.00g with the axis level; under 0.50g the node flags the axis STEEP and reads no angle about it |
| calibration | 6 positions on the node's own screen, each held still 2s: the means of its 40ms blocks within 8mg per axis ([CALIBRATE](Nodes-round.md#calibrate)); without it the offset is up to 100mg and the scale up to 6% off |
| samples | the QMI8658's FIFO, whole 6-byte samples only: the count register is in words of 2 bytes; a count that is not whole samples resets the FIFO; `ang raw` on the node's console prints the next 20 batches ([The bench console](BenchConsole.md#the-angle-nodes-raw-samples-ang-raw)) |
| noise | 0.034° rms at q 1.00g, 0.069° at 0.50g (arithmetic from the datasheet, not measured) |
| a surface moving | the angle is wrong while it moves (r x α and r x ω² add to g) and right once it stops; the size is not measured |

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
