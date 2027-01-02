# Connect and test a servo

<sub>**English** · [Deutsch](FirstServo-de.md)</sub>

Does my servo work? Here you plug it in, move it from the panel and see how much
current it draws and how long its control pulse is. Some servos you can program
too. There are two ports to plug it in: J1 and J2.

You can also save the servos of a complete aircraft with their values on an SD memory
card. With a label printer and a scanner each servo gets a QR code, and the RCbench
finds its values again by scanning. All of this is extra: [Planes](Planes.md).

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

Plug the USB-C charger into the wall socket, then its USB-C cable into the RCbench. The
start page appears on the panel. On the RCbench only the charger is plugged in. The servo
lies ready.

## Set up

You do this the first time only: the servo port (J2) has to be supplied with
voltage. The RCbench remembers the settings. The servo port is empty for this: if
something is plugged in there, for example an ESC (motor controller), unplug it.

1. ![The way in 4 steps: SUPPLY on the start page, OPTIONS, PD mini to ON, SAVE](img/first-servo-supply.png)

   **Enable the supply unit:** the servo port gets its voltage from the PD mini, the
   adjustable supply unit. Tap SUPPLY, then OPTIONS. Push the list up until PD MINI
   appears. Set PD mini to ON and tap SAVE.
2. Tap SUPPLY at the top left until you are back on the start page.
3. ![The way in 4 steps: SETUP on the start page, OUTPUTS, protocol SERVO PWM, J2-1](img/first-servo-outputs.png)

   **Assign the place:** this tells the RCbench that a servo goes on J2-1. Tap SETUP,
   then OUTPUTS. Tap the field under PROTOCOL and choose SERVO PWM. Then tap J2-1.
   It is the place at the far left. There is no need to save: the RCbench does
   that by itself. What the other entries mean: [What you choose for
   PROTOCOL](Glossary.md#what-you-choose-for-protocol).

   Does the panel ask whether to move the pin? Then the place was assigned to
   another device, for example an ESC. Tap MOVE PIN.
4. Tap OUTPUTS at the top left, then SETUP. You are back on the start page.

## Example: move a servo

![The start page with a frame around SERVO, beside it the SERVO page with a frame around LIVE](img/first-servo-way.png)

Tap SERVO, then LIVE. On this page you move a servo from the panel.

![LIVE before it is switched on: 1 points at SAFE, 2 at J2-1 in PORT, 3 at SET V, 4 at the green button ARM](img/first-servo-arm.png)

1. **Check the connector:** PORT at the top right reads J2-1. If it reads something
   else, tap it and choose J2 SERVO OUTPUTS.
2. **Set the voltage:** tap SET V, enter 5.0 and tap OK. 5.0V suits most servos.
   Never set more than it says on your servo.
3. ![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

   **Plug it in:** plug the servo into the servo port (J2), the place at the far left.
   The signal wire (orange, yellow or white) goes on top, minus (brown or black) at the
   bottom. Only on the older carrier V1 is it [the other way
   round](Carrier.md#connectors-j1-and-j2).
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

Does the servo also run smoothly on its own, and does it hold a bottle of water? That
is what you check next: [Let a servo run on its own](FirstSweep.md).

## Extensions

You need none of this at the start:

| You want to | This is how |
| --- | --- |
| know whether a used servo is all right | TEST measures it in 3 minutes: [Check a servo automatically](FirstServoTest.md) |
| know how far it may move in the model | LIMIT RUN: [Find where a servo hits a stop](FirstLimitRun.md) |
| measure how far a control surface moves | with the angle node, a small extra device: [Measure how far a control surface moves](FirstRudder.md) |
| see whether the servo uses its travel in the model | with the angle node too: [Does my linkage fit?](FirstLinkage.md) |
| change the settings in the servo | at the programming port (J1), with a programmable servo: [KST and Chaservo](ServoProgrammer.md), [Hitec](HitecProgrammer.md) |
| move up to 4 servos together | When you assign the place on OUTPUTS, tap J2-2, J2-3 and J2-4 too. On LIVE they all move together then, with the same voltage. |
| save the servos of a complete aircraft with their values | PLANE keeps on the SD memory card which servo sits where, how far its control surface is to move and what the measurement gave. It works without a printer and a scanner too: [Planes](Planes.md) |
| print a label for your servo | with a label printer: [Printer files for label printers](Printers.md) |
| connect 9 more servos | with the servo node, without a cable to the RCbench: [The servo node](RemoteServo.md) |

The [list of all tiles](Servo.md#what-else-servo-does) shows what else SERVO does,
each with a picture.
