# Measure how far a control surface moves

<sub>**English** · [Deutsch](FirstRudder-de.md)</sub>

How far does my control surface move, and are left and right the same? The RUDDER page
moves the servo in the model and shows the deflection in degrees and in millimeters.
So you set the values from the manual of your model. You need an extra device for it:
the angle node.

![A surface points up. The angle node is clipped to the surface. The deflection is the angle in degrees. The trailing edge shows the way in millimeters. The length goes from the hinge to the trailing edge](img/first-rudder-throw.png)

The angle node sits on the surface and sends its angle to the panel by radio. The
panel works out the millimeters from the length of the surface.

![Flow: tap 1000us and 2000us. Does the angle change? No: set Node axis from X to Y and do it again. Yes: is it as large as you want? No: hang the pushrod into another hole and do it again. Yes: write degrees and mm down](img/first-rudder-flow.png)

## Connect

The servo is **installed in the model**, the pushrod is connected. You also need:

- the RCbench with its USB-C charger
- the angle node with the clip that fits the thickness of your surface
- a ruler
- usually a servo extension cable to reach the model
- the two ends where your servo hits a stop in the model. You measure them with LIMIT
  RUN: [Find where a servo hits a stop](FirstLimitRun.md). 1000us and 2000us are the
  whole travel of a servo, in the model the surface may hit a stop before that.

1. In the model, unplug the battery and pull the servo cable off the receiver.
2. Put the model down so that the hinge of the surface is level. The node measures
   with gravity. For the rudder, lay the model on its side.
3. Plug the USB-C charger into the wall socket, then its USB-C cable into the RCbench.
   The start page appears on the panel.

On the RCbench only the charger is plugged in. The servo cable and the angle node
lie ready.

## Set up

**The first time only:**

1. Prepare the servo port (J2) as
   [Connect and test a servo](FirstServo.md#set-up) shows.
2. Prepare the angle node: [Prepare it once, on the node](Nodes-angle.md#prepare-it-once-on-the-node).
3. Connect it to the panel: [Connect it to the panel once](Nodes-angle.md#connect-it-to-the-panel-once).

The RCbench remembers all of it.

## Example: the throw of an aileron

![The way: tap SERVO on the start page, tap RUDDER on the SERVO page](img/first-rudder-way.png)

1. Switch the angle node on and clip it flat onto the surface, one edge parallel to the
   hinge. Wait 2 minutes. While it warms up, its angle drifts by
   up to 0.5°.
2. Tap SERVO on the start page, then RUDDER. PORT at the top right must read J2-1. If
   it reads something else, tap it and choose J2 SERVO OUTPUTS.
3. ![RUDDER before it is switched on: 1 points at the line ANGLE, 2 at LENGTH 50mm, 3 at SET V, 4 at the green button ARM](img/first-rudder-ready.png)

   **Choose the node:** tap the line ANGLE on the right and choose your node. The
   RCbench remembers it.
4. **Enter the length:** measure with the ruler from the hinge to the trailing edge,
   for example 50mm. Tap the field beside LENGTH, enter the number and tap OK. Without
   a length you see degrees only.
5. **Voltage:** at the servo port you set it yourself, from 1V to about 14V. Tap SET V,
   enter 5.0 and tap OK. Each time the RCbench is switched on, it reads 6.0V again.
6. ![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

   **Plug it in:** check that the surface is free to move. Then plug the servo into the
   servo port (J2), the place at the far left. The pulse is on top (orange, yellow or
   white), + in the middle, - at the bottom (brown or black).
7. Hold ARM (switch on) at the bottom for 2 seconds. The surface goes to its center.
8. ![RUDDER, switched on: 1 points at ZERO, 2 at 1000us, 3 at 2000us, 4 at the deflection in degrees, 5 at the trailing edge in millimeters, 6 at MAX](img/first-rudder-live.png)

   **Set zero:** tap ZERO while the surface is at its center. The deflection reads 0.
9. **Deflect it:** does your servo hit a stop before 1000us or 2000us? Then tap -10us
   several times up to the low end, after that +10us up to the high end. On a panel with
   a knob, turn the knob. If it hits no stop, tap 1000us, wait until the surface stands
   still, then tap 2000us.
10. **Read it:** beside MAX stands the largest deflection on both sides. In the picture
    it is 21.8° and 24.3°, at the trailing edge 18.6mm and 20.6mm. + and - only say to
    which side.
11. Tap DISARM (switch off) and pull the servo's plug off.

**Is the throw not right?** Too large: hang the pushrod further in on the servo horn.
Too small: further out. Then measure again. Small differences you set in the
transmitter.

**And the other side?** Move the angle node over, plug the second servo in and do
the same from step 7 on, ZERO included.

**In the browser:** in the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en) you
can try the buttons. There is no angle node, so no angle is shown. PORT reads J2-2
there.

## Extensions

You need none of this at the start:

- **Write the throw into the servo:** RUDDER AUTO moves a programmable servo, measures
  and sets it so that the surface reaches your angle:
  [AUTO end points](Servo.md#auto-end-points).
- **What is the button TRAVEL USED for?** It says whether the servo arm and the rudder
  horn fit each other: [Does my linkage fit?](FirstLinkage.md)
- **All surfaces of a model one after the other:** [Planes](Planes.md)
- **More about the measuring:** [Rudder deflection](Servo.md#rudder-deflection)

**Something does not work?**

- The angle hardly changes although the surface turns: set SETUP > WIRELESS > ANGLE
  NODE > Node axis from X to Y.
- The node does not appear: [The angle node on the panel](Nodes-angle.md).
- Nothing moves:
  [A servo on J2 does not move](Problems.md#a-servo-on-j2-of-the-rbmod-carrier-does-not-move).
