# Connect and test a servo

<sub>**English** · [Deutsch](FirstServo-de.md)</sub>

Does my servo work? Here you plug it in, move it from the panel and see how much
current it draws and how long its control pulse is. Some servos you can program
too. There are two ports to plug it in: J1 and J2.

![The closed RCbench from the front, on the left the USB-C input for the charger. On the right the ports for servos: first the servo port (J2) to move and test servos, on its right the programming port (J1) to change settings in the servo. Both enlarged, the places 1 to 4 from the left](img/first-servo-ports.png)

This is how you find your way around SERVO on the panel. You do what stands in the
green frame once before, step by step under [Set up](#set-up). Then you begin with
LIVE:

![The plan of SERVO. Once before, for the servo port (J2): SUPPLY, OPTIONS, PD mini ON, SAVE; then SETUP, OUTPUTS, SERVO PWM, J2-1. After that it goes from the start page to SERVO and there to the pages. To begin with: LIVE, SWEEP. Test and measure: TEST, LIMIT RUN. Set up a servo: PLANE, KST, HITEC. With an extra device: RUDDER, RUDDER AUTO, SERVO NODE. Then the button OPTIONS. Beside each page stands what it is for and where the servo goes](img/menu-plan-servo.png)

It starts with port 2, the **servo port (J2)**: it is there to move and test
servos and is the left one, seen from the front. The programming port (J1) on its
right stays free.

## Connect

You need:

- the finished RCbench with its USB-C charger
- a servo with a servo horn, so that you see it move. It lies loose on the table.
- the voltage your servo takes. It is on the servo or in the data sheet, for
  example "4.8 to 6V".

![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

1. Plug the USB-C charger into the wall socket, then its USB-C cable into the
   RCbench. The start page appears on the panel.
2. The servo goes into the servo port, the place at the far left. The signal wire
   (orange, yellow or white) is on top, minus (brown or black) at the bottom. Only
   on the older carrier V1 is it [the other way
   round](Carrier.md#connectors-j1-and-j2).

**Do not plug the servo in yet.** The settings come first.

## Set up

You do this the first time only: the servo port (J2) has to be supplied with
voltage. The RCbench remembers the settings. **No servo** may be plugged in yet.

1. ![The way in 4 steps: SUPPLY on the start page, OPTIONS, PD mini to ON, SAVE](img/first-servo-supply.png)

   **Enable the supply unit:** the servo port gets its voltage from the PD mini, the
   adjustable supply unit. Tap SUPPLY, then OPTIONS. Push the list up until PD MINI
   appears. Set PD mini to ON and tap SAVE.
2. Tap SUPPLY at the top left until you are back on the start page.
3. ![The way in 4 steps: SETUP on the start page, OUTPUTS, protocol SERVO PWM, J2-1](img/first-servo-outputs.png)

   **Assign the place:** this tells the RCbench that a servo is on J2-1. Tap SETUP,
   then OUTPUTS. Tap the field under PROTOCOL and choose SERVO PWM. Then tap J2-1.
   It is the place at the far left. There is no need to save: the RCbench does
   that by itself. What the other entries mean: [What you choose for
   PROTOCOL](Glossary.md#what-you-choose-for-protocol).

   Does the panel ask whether to move the pin? Then the place was assigned to
   another device, for example an ESC (motor controller). Unplug that one and tap
   MOVE PIN.
4. Tap OUTPUTS at the top left, then SETUP. You are back on the start page.

**Up to 4 servos:** in step 3, tap J2-2, J2-3 and J2-4 the same way. On LIVE they
all move together then. They get the same voltage.

## Example: move a servo

![The start page with a frame around SERVO, beside it the SERVO page with a frame around LIVE](img/first-servo-way.png)

Tap SERVO, then LIVE. On this page you move a servo from the panel.

![LIVE before it is switched on: 1 points at SAFE, 2 at J2-1 in PORT, 3 at SET V, 4 at the green button ARM](img/first-servo-arm.png)

1. **Check the connector:** PORT at the top right reads J2-1. If it reads something
   else, tap it and choose J2 SERVO OUTPUTS.
2. **Set the voltage:** tap SET V, enter 5.0 and tap OK. 5.0V suits most servos.
   Never set more than it says on your servo.
3. **Plug it in:** plug the servo into the servo port, the place at the far
   left, the signal wire on top.
4. **Switch the servo on:** the top of the screen reads SAFE (at rest, no signal).
   Take your fingers off the servo. Then hold the green button ARM (switch on) at
   the bottom for 2 seconds. After that the top reads ARMED (switched on) in red.
   The servo gets its voltage and moves to its center.
5. ![LIVE, switched on: 1 points at ARMED, 2 at the drawn servo horn, 3 at the current, 4 at DISARM, 5 at STOP](img/first-servo-live.png)

   **Move it:** put your finger on the drawn servo horn and drag up or down. The
   real servo follows.
6. **Look at the current:** it is at the bottom under CURRENT, in amperes (A). It
   goes up while the servo moves and down again at rest.
7. **Switch it off:** tap DISARM (switch off) at the bottom. The servo port has no
   voltage any more.
8. **Unplug it:** pull the servo's plug off.

**Does the current stay high at rest?** Then something is stuck, or the servo
pushes against a stop. A servo holds its position even when you do nothing. If it
has to push against something, it takes a lot of current and gets warm.

**STOP** switches everything off at once. After that hold STOP for 2 seconds to go
on.

If nothing moves:
[A servo on J2 does not move](Problems.md#a-servo-on-j2-of-the-rbmod-carrier-does-not-move).
If your servo needs more than 6.0V: [More than 6.0V](Servo.md#more-than-60v).

### Does it run smoothly?

![SWEEP, switched on: 1 points at the button SWEEP, 2 at the current, 3 at DISARM](img/first-servo-sweep.png)

On the SWEEP page the servo runs evenly back and forth on its own. It shows whether
the servo runs smoothly, for example after a gear change. The servo is plugged into
the servo port again, far left.

1. Tap LIVE at the top left. You are back on the SERVO page.
2. Tap SWEEP. PORT reads J2-1, SET V your voltage. If RCbench was off in the
   meantime, SET V is back at 6.0V: set your voltage again.
3. Hold ARM at the bottom for 2 seconds.
4. Tap SWEEP on the right. The servo starts to run.
5. Look and listen: no wobble, no trembling, no catching. If it always jumps at the
   same place, the potentiometer is usually worn. That is a small variable resistor
   in the servo. It tells the electronics where the servo horn is.
6. Tap DISARM.

**Tip:** how much current is normal differs from servo to servo. Best compare it
with a second one of the same type.

### Does it hold a bottle of water?

![A servo is held to the table with a clamp. A full water bottle of 1.5kg hangs on its extended servo horn: hole at 2cm 3kg·cm, at 5cm 7.5kg·cm, at 10cm 15kg·cm](img/first-servo-load.png)

Extend the servo horn with a strip that has holes, hang a full 1.5-liter bottle on
it and run SWEEP. If the servo slips or jumps only with the bottle, a tooth of its
gears is usually broken.

So that nothing breaks:

- **Hole:** stay below the torque in the data sheet. It holds for the voltage that
  stands beside it. Use less water for a small servo.
- **Way:** on SWEEP set Range to 30% and Speed to 0.20Hz under OPTIONS before you
  switch on. Then it lifts the bottle slowly and not too far. Afterwards set them
  back to 80% and 0.50Hz.
- **Order:** first hold ARM, then hang the bottle on, then SWEEP. At the end tap
  PAUSE, take the bottle off, then DISARM. Without voltage the servo does not hold
  the bottle.
- **Keep your feet away.** If the servo gets stuck, press STOP at once.

## Extensions

You need none of this at the start:

| You want to | This is how |
| --- | --- |
| measure how far a control surface moves | with the angle node, a small extra device: [The angle node on the panel](Nodes-angle.md) |
| see whether the servo uses its travel in the model | with the angle node too: [Does my linkage fit?](FirstLinkage.md) |
| change the settings in the servo | at the programming port (J1), with a programmable servo: [KST and Chaservo](ServoProgrammer.md), [Hitec](HitecProgrammer.md) |
| print a label for your servo | with a label printer: [Printer files for label printers](Printers.md) |
| connect 9 more servos | with the servo node, without a cable to the RCbench: [The servo node](RemoteServo.md) |

The [list of all tiles](Servo.md#what-else-servo-does) shows what else SERVO does,
each with a picture.
