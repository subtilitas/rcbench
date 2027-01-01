# Balance a propeller

<sub>**English** · [Deutsch](FirstBalance-de.md)</sub>

Does my propeller run true? If one blade is heavier than the other, the propeller
shakes the motor. The RCbench measures this shaking (the vibration) and tells you
on which blade how much tape goes. After that it runs more smoothly.

**You need the [balance node](Nodes.md) for it, an add-on.** Without the node,
BALANCE shows example values only and the word SIMULATED.

**Attention, a propeller turns here:** the motor mount is screwed to the table. You
stand behind the motor, STOP within reach. Nobody stands beside or in front of the
propeller. Touch the propeller only when it stands still and the battery is off.

![The set-up from the side: the motor mount is screwed firmly to the table, the sensor sits on the motor mount, its cable goes to the box of the node. You stand behind the motor with STOP within reach. Nobody stands beside or in front of the propeller](img/first-balance-rig.png)

**What else you need:**

- the motor with its ESC, mounted solid and run once **without a propeller**:
  [Connect and test a motor](FirstMotor.md)
- a propeller with two blades
- strips of tape, all the same length. You need no scale.

## Connect

The battery of the ESC is off. The ESC is plugged in as in the motor test: servo
port (J2), second place from the left.

1. **Screw on the sensor:** screw the sensor firmly to the motor mount, as close to
   the motor as possible. The arrow on its lid points across the motor shaft. Why:
   the propeller shakes across the shaft. Foam or tape in between swallows the
   shaking.
2. **Fix the cable:** it must not flutter in the airflow nor reach the propeller.
   The box of the node lies behind the motor.
3. **Screw on the propeller,** last and still without the battery.

Does your node have a second sensor that looks at the motor bell? Then it needs a
line on the bell: [Fit the sensors](Balance.md#fit-the-sensors).

## Set up

You do this the first time only. After that the panel finds the node by itself.

![The way in 6 steps: SETUP on the start page, WIRELESS, BALANCE NODE, the arrow to the right, Scan for node, SAVE](img/first-balance-node.png)

1. Press RESET on the node. Its light blinks blue: it waits for the panel.
2. On the panel tap SETUP, then WIRELESS, then BALANCE NODE on the left.
3. Set Balance node to ON with `>`. Wait until the left list stops showing
   BLUETOOTH STARTING.
4. Tap Scan for node and wait 10 seconds. Your node appears in the list.
5. Tap your node, then BIND.
6. Tap SEARCH at the top left, then SAVE. The left list reads REPORTING: the
   readings arrive.
7. Tap SETUP at the top left until you are back on the start page.

## Example: balance a propeller with two blades

You measure three times: without tape, with a strip on the first blade, with the
same strip on the second. The strip is the trial weight. The change tells the panel
which blade is too light and how much is missing.

![The 3 measurements: BARE without a strip, STRIP ON A with the strip on one blade, STRIP ON B with the same strip on the other blade](img/first-balance-strips.png)

**The first measurement**

1. ![BALANCE before it is switched on: 1 points at BALANCE, 2 at 3 RUNS, 3 at 2 BLADES, 4 at PROPELLER, 5 at ARM](img/first-balance-set.png)

   **Choose the measurement:** tap MOTOR & ESC, then BALANCE, then 3 RUNS. 2 BLADES
   and PROPELLER must be chosen.
2. **Plug in the battery,** then stand behind the motor.
3. **Switch on:** hold ARM (switch on) for 2 seconds. The top reads ARMED (switched
   on) in red. The throttle starts at 0. Wait for the tones of the ESC to end.
4. ![BALANCE, switched on: 1 points at the THROTTLE bar, 2 at the line with vibration and speed, 3 at BARE, 4 at DISARM, 5 at STOP](img/first-balance-bare.png)

   **Open the throttle:** drag THROTTLE slowly until the motor runs evenly. Note the
   speed, for example 6000rpm (revolutions per minute). NO ANGLE beside it is fine
   here.
5. **Measure:** tap BARE and wait 2 seconds. A number then stands under BARE, for
   example 0.42g. The smaller it is, the more smoothly the propeller runs. At 0.03g
   or less it runs true enough: then you are done after step 6.
6. **Switch off:** tap DISARM (switch off). Wait until the propeller stands still
   and unplug the battery. Touch the propeller only after that.

**The second and third measurement**

7. **Strip on blade A:** stick a strip on one blade and press it down well. This
   blade is blade A. Note how far it is from the center.
8. ![BALANCE with the strip on A: 1 points at the orange mark on the THROTTLE bar, 2 at the large figure, 3 at STRIP ON A, 4 at DISARM](img/first-balance-limit.png)

   Do steps 2 to 6 once more, with two differences: **open the throttle up to the
   orange mark,** and this time tap STRIP ON A. The mark is the limit: as much
   throttle as in the first measurement. The motor gets no more, even if you drag
   further. Why: the panel can only compare measurements at the same speed.
9. **Strip on blade B:** pull the strip off and stick it on the other blade, the
   same distance from the center.
10. Do steps 2 to 6 once more, again up to the mark, and tap STRIP ON B.

**The result**

11. ![The result: 1 points at the line DONE, 2 at the three measurements, 3 at CLEAR](img/first-balance-done.png)

    **Read it:** the top line reads for example `DONE: REMOVE THE STRIP, ADD 1.00g
    ON BLADE B (2.0x)`. 2.0x means: two strips on blade B. At 0.5x half a strip is
    enough.
12. **Balance it:** take the trial strip off. Stick that many strips on the blade it
    names, the same distance from the center as before.
13. **Measure again:** tap CLEAR and do steps 2 to 6 once more. The number under BARE
    is smaller than in the first measurement. Some often remains, because a weight on a
    blade does not reach every unbalance.

**STOP** switches everything off at once. After that hold STOP for 2 seconds to go
on. The word STOP in the green line only means: stop the motor. DISARM is enough
for that.

**In the browser** there is no node: under BALANCE it reads NO BALANCE NODE, and ARM
does not switch on.

## Extensions

- **Three blades and more, or a ducted fan:** choose 4 RUNS. After the measurement
  without a weight you stick the trial weight to three places around, one after the
  other. On a ducted fan (EDF) it goes on the hub.
  [How it works](Balance.md#measuring-with-the-balance-node)
- **With a line on the motor bell:** if your node has the second sensor, 2 RUNS are
  enough. It sees the line once per turn. So the panel also knows at which position
  of the propeller the shaking is strongest. This angle is called phase, on the
  panel ANGLE. [How it works](Balance.md#the-first-balancing)
- **On a finished model:** the sensor goes flat on the firewall, near the screws, not
  on the cowl. Tie the tail down. The tile BALANCE shows a picture under AIRCRAFT.
  [In detail](Balance.md#sensor-placement-on-a-complete-aircraft)
- **Without the limit:** tap OPTIONS on MOTOR & ESC and set Limit in BALANCE to OFF.
  Then you find the same speed yourself. [In
  detail](Balance.md#the-limit-of-the-trial-runs)
- **The result in grams:** weigh a strip and set its weight under SETUP > WIRELESS >
  BALANCE NODE at Trial mass, 0.50g from the factory. Then the grams are right too.
  The number of strips is always right.
- **Keep the results:** with an SD card in the panel, every result goes into the CSV
  file `BENCH/BALANCE/BALANCE.CSV`.
- **Other sensors:** the motion sensor (IMU) does not replace the balance node. It
  sends finished angles, not the shaking itself, and is too slow for it: 10,000rpm
  are 167 turns a second. [Sensor selection](Balance.md#sensor-selection)
- **Limit:** the balance node without a second sensor measures up to 38,400rpm.
  [Build the node yourself](Nodes-adxl345.md)

**Something does not work?** The line above the keys always names the next step.

- NOT BASELINE RPM: the speed may differ from the first measurement by 2% at most,
  at 6000rpm that is 120rpm. The line at the top says what helps. Too slow at the
  mark: the battery is emptier than in the first measurement, charge it. Too fast:
  take less throttle with `-1`. Then tap again.
- STRIP TOO LIGHT: take a longer strip, tap CLEAR and start again.
- BALANCE reads SIMULATED:
  [A tile of the menu reads SIMULATED](Problems.md#a-tile-of-the-menu-reads-simulated).
- The motor does not start:
  [Problem 69](Problems.md#the-esc-beeps-after-arm-and-the-motor-does-not-start).
