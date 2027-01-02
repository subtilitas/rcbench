# Does my linkage fit?

<sub>**English** · [Deutsch](FirstLinkage-de.md)</sub>

Does my servo use its travel? If a servo arm is too long, the servo turns only a
little for the full deflection. Then it gives away force, and the play of its gears
makes the control surface wobble more. The RCbench measures how much of its travel the
servo uses and tells you which lever to change. 80% to 100% is good.

![Two linkages with the same deflection of 20°. Above a long servo arm: the servo uses 44%, too little. Below half the servo arm: 98%, good. The parts: servo arm on the servo, pushrod to the control surface, rudder horn on the control surface](img/first-linkage-levers.png)

**You need the [angle node](Nodes-angle.md) for it, an add-on.** It is clipped onto the
control surface and measures its angle.

**What else you need:**

- a model with a servo from KST, Chaservo or Hitec that can be programmed. Another
  servo works too: [see Extensions](#extensions).
- the hinge of the control surface lies level. For a rudder, lay the model on its side.

## Connect

![A servo sits in the programming port (J1), the right one of the two connectors for servos, on the place at the far left. The orange signal wire is on top](img/first-servo-program.png)

1. Plug the servo into the **programming port (J1)**, the place at the far left. The
   signal wire (orange, yellow or white) is on top. Only on the older carrier V1 is it
   at the bottom.
2. Switch the angle node on and lay it ready. Do not clip it on yet.

## Set up

You do this the first time only: the panel has to know your angle node. How to do that
is shown in [Connect it to the panel once](Nodes-angle.md#connect-it-to-the-panel-once).

## Example: an aileron with 20° deflection

**Bring the servo to its center**

1. Tap SERVO on the start page, then LIVE.
2. Tap PORT at the top right and choose J1-1.
3. Take your fingers off the control surface. Hold ARM (switch on) at the bottom for
   2 seconds. The servo moves to its center.
4. Clip the angle node flat onto the control surface, one edge parallel to the hinge.

**Set up the run and start it**

5. Tap LIVE at the top left, then RUDDER AUTO.

   ![RUDDER AUTO before the start: 1 points at PORT, 2 at SERVO, 3 at ANGLE, 4 at the deflection at 1000us and 2000us, 5 at ZERO, 6 at HOLD 2s: ARM + START](img/first-linkage-set.png)

6. Tap the row SERVO and choose your maker. Tap the row ANGLE and choose your angle
   node.
7. Tap `1000us` and enter 20, then `2000us` and enter 20. That is how far the control
   surface is to move each way.
8. Wait until the angle node has been on for 2 minutes. While it warms up its angle
   drifts by up to 0.5°. Then tap ZERO with the control surface straight.
9. Hold `HOLD 2s: ARM + START` for 2 seconds. The servo moves the control surface back
   and forth several times. The RCbench writes the end points into the servo so that the
   control surface reaches 20°. At the end it switches everything off and the left side
   reads PASS.

**Read the result**

10. On the right TRAVEL USED appears.

    ![TRAVEL USED: 1 points at 44% TOO LITTLE, 2 at the servo arm, 3 at the rudder horn, 4 at the share after the change](img/first-linkage-result.png)

    Here the servo uses only 44%. SERVO ARM 0.5x means: hook the pushrod in at half the
    distance from the center of the servo arm. Or you take a rudder horn twice as long,
    2.0x. After that the servo uses 98%.
11. Unplug the servo and change **one** of the two levers, not both.
12. Start again at step 1. The RCbench measures the new linkage and sets the servo for it.

![The flow: let RUDDER AUTO run. Does it say PASS on the left? No: read the reason, remove it and run it again. Yes: 80% to 100% on the right? No: change one lever the way the panel says and let RUDDER AUTO run once more. Yes: the linkage fits](img/first-linkage-flow.png)

**TARGET NOT REACHED** means: the share is above 100%. The servo turns as far as it can
and the control surface still does not get there. Then the servo arm has to become longer
or the rudder horn shorter. The panel names this factor too.

**NO BETTER FACTOR** means: the next step of 0.1x would not be better. Leave the levers as
they are.

**STOP** switches everything off at once. After that hold STOP for 2 seconds to go on.

Does a row under READY stay red? Tap it: the panel says what is missing.

## Extensions

- **A servo that cannot be programmed:** plug it into the servo port (J2), open RUDDER
  and tap ZERO while the control surface stands straight. Hold ARM, tap 1000us, then
  2000us. Then tap TRAVEL USED. [In detail](Servo.md#travel-used-on-rudder)
- **All control surfaces of a model:** PLANE goes from one to the next and shows the
  travel used after each: [Planes](Planes.md)
- **How it is calculated,** and what FULL TRAVEL means: [Travel used](Servo.md#travel-used)
