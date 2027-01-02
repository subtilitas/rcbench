# Find where a servo hits a stop

<sub>**English** · [Deutsch](FirstLimitRun-de.md)</sub>

How far may my servo move in the model? LIMIT RUN finds the place on both sides where
the control surface or the linkage hits a stop, and gives you two numbers. With them
you set the servo travel in the transmitter. There is nothing to set here.

**Why?** A servo that pushes against a stop draws a lot of current all the time. It
gets hot, drains the battery and can burn out.

![At the top the servo in the wing, the pushrod and the surface between two red stops. Below it the current: flat in the middle, it rises at the low end and at the high end](img/first-limit-stops.png)

The RCbench moves the servo in small steps from the center outwards and measures the
current. When it rises, the end is found. Then it stops at once.

![Flow: start LIMIT RUN. Does it say FOUND? No: if it says FREE, it hits nothing; if it says ABORTED, read the reason and start again. Yes: are both ends far from 1500us? No: usually the linkage jams, make it move freely and start again. Yes: set both values in the transmitter](img/first-limit-flow.png)

## Connect

The servo is **installed in the model**, the pushrod is connected. You also need:

- the RCbench with its USB-C charger
- usually a servo extension cable to reach the model

1. In the model, unplug the battery and pull the servo cable off the receiver.
2. Plug the USB-C charger into the wall socket, then its USB-C cable into the RCbench.
   The start page appears on the panel.

On the RCbench only the charger is plugged in. The servo cable lies ready.

## Set up

**The first time only:** prepare the servo port (J2) as
[Connect and test a servo](FirstServo.md#set-up) shows. The RCbench remembers it. There
is no voltage to set: LIMIT RUN always feeds the servo with 5.0V.

**Why the servo port (J2)?** There the RCbench only searches and changes nothing in
the servo. That suits every servo. At the programming port (J1) it first reads the
settings in the servo. You need that one only for the [extension](#extensions).

## Example: the aileron of a model

![The way: tap SERVO on the start page, tap LIMIT RUN on the SERVO page](img/first-limit-way.png)

1. Tap SERVO on the start page, then LIMIT RUN.
2. ![LIMIT RUN before the start: 1 points at J2-1 in PORT, 2 at SEARCH ONLY, 3 at the green button ARM + START](img/first-limit-ready.png)

   **Check:** PORT reads J2-1. If it reads something else, tap it and choose J2 SERVO
   OUTPUTS. If a line has a red cross, tap the line: the panel names the reason.
3. ![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

   **Plug it in:** check that the surface is free to move. Then plug the servo into the
   servo port (J2), the place at the far left. The pulse is on top (orange, yellow or
   white), + in the middle, - at the bottom (brown or black). The other places there stay
   empty: all servos there move together, and their current counts together.
4. Let go of the surface. Hold ARM + START (switch on and start) at the bottom for 2
   seconds. The surface goes to its center, then slowly to one side, back and to the
   other. It takes about half a minute. If it hums or something bends, press STOP at
   once.
5. ![The result: 1 low end 1205us, 2 high end 1845us, 3 LIMITS FOUND, 4 GRAPH](img/first-limit-found.png)

   **Read it:** the two large numbers are the ends. After that everything is off
   again.
6. Write both numbers down and pull the servo's plug off.

**What do the numbers mean?** The unit `us` is a millionth of a second. That is how long
the pulse is that tells the servo its position. 1500us is usually the center. In the
picture the pulse may go from 1205us to 1845us. A small distance to the stop, 25us, is
taken off already.

**Set the transmitter:** set the servo travel of this channel so that it stays
between the two numbers on both sides. Many transmitters show `us`. If yours shows only
percent, read the pulse on the RECEIVER page:
[Connect and check a receiver](FirstReceiver.md).

| It says | It means |
| --- | --- |
| LIMITS FOUND | It hits a stop on at least one side. |
| FREE at one end | On this side it hits nothing up to 1000us or 2000us. |
| a number close to 1500us | The linkage jams, or something is in the way. Disconnect it and move the surface with your hand: it has to move freely. Then start again. |
| LIMITS ABORTED | The reason stands below it. The ends are not found then: remove the reason and start again. |

**In the browser:** the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en)
shows the page, but the start ends with a message after a short time. LIMIT RUN works
only on the real RCbench. PORT reads J2-2 there.

## Extensions

**Write the limits into the servo:** servos from KST, Chaservo and some from Hitec
remember their ends themselves. Then the surface does not hit a stop even with a wrong
setting in the transmitter.

[Installed mechanical limit](Servo.md#installed-mechanical-limit) shows which servos can
do it and how you get the old values back. With an SD memory card in the panel the
RCbench saves the old values there before it writes. If your servo can do it, do this:

1. Plug the servo into the programming port (J1), the place at the far left. It always
   has 5V there.
2. Tap PORT and choose J1-1.
3. Tap OPTIONS. Set your make at SERVO, and MODE to SEARCH + PROGRAM. Tap SAVE.
4. Start as above in step 4.

Next comes the throw in degrees and millimeters:
[Measure how far a control surface moves](FirstRudder.md).

**Something does not work?**

- Nothing moves:
  [A servo on J2 does not move](Problems.md#a-servo-on-j2-of-the-rbmod-carrier-does-not-move).
- The run ends early: [What ends a limit run](Servo.md#what-ends-a-limit-run).
