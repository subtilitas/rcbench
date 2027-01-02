# Check a servo automatically

<sub>**English** · [Deutsch](FirstServoTest-de.md)</sub>

Can I still trust this servo? TEST measures it in about 3 minutes and says PASS or
FAIL at the end. You need only the servo and the RCbench. You can set the voltages
it is checked at, and the current at which a servo fails.

**What is TEST for?** On LIVE and SWEEP you watch. TEST measures and writes down:

- **How long does it take from end to end?** The travel time, in milliseconds.
- **How much current does it draw** at rest, moving and holding?
- **Down to which voltage does it still move?** That is how far the voltage in the
  model may drop. The panel calls this part BROWN-OUT.

**When do you need it?** When you get a used servo, after a gear change, and when you
want to compare two servos. TEST does not look for a broken tooth or a tremble. You see
that on [SWEEP](FirstSweep.md). So do SWEEP first, then TEST.

![The voltage during TEST: 1 one minute back and forth at 4.8V, 2 one minute at 6.0V, 3 from 5.0V down in steps to 3.0V, until the servo stands still](img/first-test-stairs.png)

![Flow: servo horn free, start TEST. After 3min, does it say PASS? No, it says FAIL: read the reason in the result, free the servo horn and run TEST again. Again no PASS? Yes: compare it with one of the same type; if only the other passes, do not install yours. No, or PASS at once: the servo is all right, write the values down](img/first-test-flow.png)

## Connect

The servo is out of the model and lies on the table. Nothing hangs on the servo horn,
because TEST moves as fast as the servo can.

For the report you need an SD memory card in the panel. TEST runs without a card too,
then you see only the result.

Plug the USB-C charger into the wall socket, then its USB-C cable into the RCbench. The
start page appears on the panel. On the RCbench only the charger is plugged in. The servo
lies ready.

## Set up

**The first time only:** prepare the servo port (J2) as
[Connect and test a servo](FirstServo.md#set-up) shows. The RCbench remembers it.

**Why the servo port (J2)?** TEST changes the voltage itself. That works only there. The
programming port (J1) always has 5V.

**Does your servo take 6.0V?** It is on the servo or in the data sheet. From the
factory TEST uses 4.8V and 6.0V, whatever SET V reads. If your servo does not take
6.0V:

1. Tap SERVO on the start page, then TEST, then OPTIONS at the bottom.
2. Set Step 6.0V to OFF.
3. Tap SAVE, then at the top left TEST twice and SERVO once. You are back on the start
   page.

Otherwise there is nothing to set.

## Example: check a used servo

![The way: tap SERVO on the start page, tap TEST on the SERVO page](img/first-test-way.png)

1. Tap SERVO on the start page, then TEST.
2. ![TEST before the start: 1 points at J2-1 in PORT, 2 at the steps 4.8-6.0V, 3 at the range 1100-1900us, 4 at the green button ARM + START](img/first-test-ready.png)

   **Check:** PORT reads J2-1. If it reads something else, tap it and choose J2 SERVO
   OUTPUTS. RANGE reads 1100-1900us. If it is narrower, you changed the range on
   SWEEP: set it back to 80 under OPTIONS.
3. ![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

   **Plug it in:** plug the servo into the servo port (J2), the place at the far left.
   The pulse is on top (orange, yellow or white), + in the middle, - at the bottom
   (brown or black). The other places there stay empty: TEST measures the current of all
   of them together.
4. Take your fingers off the servo. Hold ARM + START (switch on and start) at the bottom
   for 2 seconds. The servo moves back and forth, with short pauses.
5. ![TEST is running: 1 points at STEP 1 OF 3, 2 at STOP TEST](img/first-test-run.png)

   **Wait:** it takes about 3 minutes. At the end the voltage drops step by step, the
   servo gets slower and may stand still. That is part of it.
6. After that everything is off again. Pull the servo's plug off.

### PASS

![TEST PASS: 1 the result, 2 the travel time 700ms, 3 the holding current 0.12A, 4 the files](img/first-test-pass.png)

The servo made every movement to its end and never drew too much current. Write down
the travel time and the holding current. The numbers tell you something when you
compare them: with a second one of the same type, or with the same servo a year later.
The travel time is a little too long, because the RCbench reads it from the current.

### FAIL

![TEST FAIL: 1 the result, 2 the reason, 3 the report with the ending .TXT](img/first-test-fail.png)

The reason stands right below it, with the reading and the limit. From the factory
there are two:

| It says | It means | What you do |
| --- | --- | --- |
| STALL | It drew more than 1.50A. | Did something hang on the servo horn? Take it off and start again. Otherwise it runs hard: look at the gears and grease them. A strong servo may draw that much and be healthy. Then compare it with a second one of the same type. |
| MOVES NOT FINISHED | It had not arrived after 3 seconds. | Look at the gears and the motor. |

Then run TEST again. If it does not pass again, and a servo of the same type does: do
not install it. If the servo of the same type draws as much current, that is normal for
this type, and your servo is all right. If both arrive late, TEST does not tell whether
yours is all right: watch it on [SWEEP](FirstSweep.md).

**Every reading** is in the report. On the start page tap LOGS, then USER at the top.
Tap the file ATEST with the ending .TXT, then OPEN.

### Something else

- **NOT MEASURABLE:** the servo needs so little current that TEST does not see every
  movement. That happens with small servos. It is not a fault. Watch it on SWEEP.
- **ABORTED:** the reason stands below it, for example STOP.

**In the browser:** in the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en) TEST
runs with an invented servo. PORT reads J2-2 there. There is no report. For a second
TEST, load the page again.

## Extensions

You need none of this at the start. You find it on TEST under OPTIONS.

- **A servo for more than 6.0V (HV servo):** set HV SERVO to ON, and TEST also
  checks at 7.4V and 8.4V. The button then reads TAP: HV WARNING. Each time the RCbench
  is switched on, it is OFF again.
- **Limits of your own:** under PASS/FAIL LIMITS you set how much current makes a servo fail.
- **Shorter or longer:** from the factory it moves for 60 seconds at each voltage. Test
  time changes that.
- **All about the method:** [Automatic test](Servo.md#automatic-test)

Next comes the servo in the model:
[Find where a servo hits a stop](FirstLimitRun.md).

**Something does not work?**

- Nothing moves:
  [A servo on J2 does not move](Problems.md#a-servo-on-j2-of-the-rbmod-carrier-does-not-move).
- TEST uses the wrong port:
  [The servo test drives the wrong connector](Problems.md#the-servo-test-drives-the-wrong-connector).
