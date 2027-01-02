# Let a servo run on its own

<sub>**English** · [Deutsch](FirstSweep-de.md)</sub>

Is my servo all right? On the SWEEP page it runs back and forth on its own, and you
watch. That is how you find a broken tooth in the gears and a worn potentiometer, for
example after a gear change. You can set how far and how fast it runs.

![Three lines: clean moves evenly from end to end. With a broken tooth the servo horn jumps. With a worn potentiometer it trembles or catches](img/first-sweep-faults.png)

**This is how it has to be:** it must run clean from end to end, without wobbling,
trembling or catching.

- **A tooth is broken:** the servo horn jumps, always at the same place. With a weight
  on the servo horn you see it more clearly.
- **The potentiometer is worn:** the servo horn trembles or hangs for a moment. The
  potentiometer is a small variable resistor in the servo. It tells the electronics
  where the servo horn is.

![Flow: plug the servo in, start SWEEP. Does it run clean, no wobble? No: if it jumps, it is a tooth; if it trembles or catches, it is the potentiometer. Yes: hang the water bottle on. Does it lift it without a jump? No: if it jumps, it is a tooth; if it stops, take less water. Yes: the servo is all right](img/first-sweep-flow.png)

## Connect

You need:

- the RCbench with its USB-C charger
- a servo with a servo horn. It lies loose on the table.
- for the water bottle: a strip with holes, a clamp and a full bottle of 1.5 liters

Plug the USB-C charger into the wall socket, then its USB-C cable into the RCbench. The
start page appears on the panel. On the RCbench only the charger is plugged in. The servo
lies ready.

## Set up

**The first time only:** prepare the servo port (J2) as
[Connect and test a servo](FirstServo.md#set-up) shows. The RCbench remembers it.

![The way: tap SERVO on the start page, tap SWEEP on the SERVO page](img/first-sweep-way.png)

1. Tap SERVO on the start page, then SWEEP.
2. PORT at the top right must read J2-1. If it reads something else, tap it and choose
   J2 SERVO OUTPUTS.
3. You set the voltage at the servo port yourself, from 1V to about 14V: tap SET V,
   enter 5.0 and tap OK. 5.0V suits most servos. Never set more than it says on your
   servo. Each time the RCbench is switched on, it reads 6.0V again.

## Example: lift a bottle of water

First the servo runs empty, then with a weight.

**Without a weight:**

1. ![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

   Plug the servo into the servo port (J2), the place at the far left. The pulse is on
   top (orange, yellow or white), + in the middle, - at the bottom (brown or black).
2. Hold ARM (switch on) at the bottom for 2 seconds. The servo moves to its center.
3. ![SWEEP, switched on: 1 points at the button SWEEP, 2 at the current, 3 at DISARM](img/first-sweep-run.png)

   Tap SWEEP on the right. It starts to run, there and back in a little over
   2 seconds.
4. Look and listen. Compare it with the first picture of this page: does it wobble,
   tremble or catch?
5. Tap DISARM (switch off).

**With the bottle:**

![A servo is held to the table with a clamp. A full water bottle of 1.5kg hangs on its extended servo horn: hole at 2cm 3kg·cm, at 5cm 7.5kg·cm, at 10cm 15kg·cm](img/first-sweep-load.png)

6. Extend the servo horn with the strip to 5 to 10cm and clamp the servo to the table.
7. Choose the hole: stay below the torque in the data sheet. It holds for the voltage
   that stands beside it. At 5cm the servo needs 7.5kg·cm, at 10cm 15kg·cm. Use less
   water for a small servo.
8. ![The options of SWEEP: 1 points at minus beside Speed 0.20Hz, 2 at minus beside Range 30%, 3 at SAVE](img/first-sweep-options.png)

   **Make it slow:** tap OPTIONS. Set Speed to 0.20 and Range to 30. Tap SAVE, then
   SWEEP at the top left.
9. Hold ARM for 2 seconds. The servo holds its position. Hang the bottle on. **Keep your feet away.**
10. Tap SWEEP. The servo lifts and lowers the bottle, there and back in a little over
    5 seconds. If it jumps, a tooth of the gears is usually broken. If it gets stuck,
    press STOP at once.
11. Tap PAUSE and take the bottle off. Then tap DISARM. Without voltage the servo does
    not hold the bottle.
12. Set both back under OPTIONS: Speed 0.50, Range 80. Tap SAVE. TEST uses this range
    too.

**What you see:** with the bottle the servo draws more current, most of all while it
lifts. How much is normal differs from servo to servo. Best compare it with a second
one of the same type.

**In the browser:** the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en) has
all the buttons, but the button SWEEP stays gray. The servo runs only on the real
RCbench. PORT reads J2-2 there.

## Extensions

You need none of this at the start:

- **Run the whole travel:** set Range to 100 under OPTIONS. From the factory the servo
  runs 80% of it.
- **Wait at the ends:** Dwell time under OPTIONS, 200ms from the factory.
- **Look at the current afterwards:** the RCbench writes every run to the SD memory
  card: [Look at saved measurements](FirstLogs.md).
- **The buttons PAUSE and RELEASE and the SPEED slider:**
  [Sweep and SPEED](Servo.md#sweep-and-speed)

Next comes TEST, which measures the servo at several voltages:
[Check a servo automatically](FirstServoTest.md).

**Something does not work?**

- Nothing moves:
  [A servo on J2 does not move](Problems.md#a-servo-on-j2-of-the-rbmod-carrier-does-not-move).
- Your servo needs more than 6.0V: [More than 6.0V](Servo.md#more-than-60v).
- The panel reports 1.64A at most:
  [the current is higher](Problems.md#ina3221-0x40-ch2-shows-164a-at-most-the-current-is-higher-fit-a-smaller-shunt).
