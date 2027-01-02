# Look at saved measurements

<sub>**English** · [Deutsch](FirstLogs-de.md)</sub>

How much current did my servo draw a moment ago? The RCbench writes every
measurement to an SD card by itself. On the LOGS page you look at it as a curve,
compare it with others and get it onto the computer. You can set what is recorded
and into which folder.

![LOGS with 5 numbers: folders, recording, OPEN, FILES, OPTIONS](img/menu-logs.png)

## Connect

Nothing is plugged in here. You only need a **microSD card** in the panel. A new
card works as it comes from the pack, from 4GB to 2TB. A small one is enough: one
minute of measurement takes less than 0.2MB. If the panel does not read a card, it can
format it: [Make the card readable](FirstSetup.md#empty-the-sd-card-or-make-it-readable-sd-card).

![The back of the panel, the slot TF Card is enlarged](img/first-logs-card.png)

The slot is on the back of the panel, beside the print TF Card. In the finished case
it is covered. If you are still building the RCbench, push the card into the slot while
the panel lies open. If the case is closed already:

1. Unplug everything from the servo port and the programming port, then the USB-C
   charger.
2. Undo the 4 screws at the back that hold the panel.
3. Lift the panel only as far as the cables stay loose.
4. Push the card all the way into the slot.
5. Put the panel back in:
   [Put everything into the case](BuildBench.md#8-put-everything-into-the-case),
   points 6 and 7.

## Set up

There is nothing to set and nothing to save. Both are on from the factory:

- **Auto logs:** the recording begins when you hold ARM (switch on) on SERVO or
  MOTOR & ESC, or switch the output on on SUPPLY. It ends when you switch off.
  Folder BENCH.
- **Test logs:** every TEST, LIMIT RUN and RUDDER AUTO writes down its result.
  Folder USER.

If you do not want one of them, tap OPTIONS at the bottom of LOGS, set it to OFF and
tap SAVE.

The start of the name says what ran: SERVO, MOTOR or SUPPL (supply unit). The number
behind it counts up.

## Example: How much current does my servo draw at most?

You let a servo lift something, for example a
[full water bottle](FirstSweep.md#example-lift-a-bottle-of-water), and read the
highest current afterwards. How the servo gets to the servo port (J2) is shown in
[Connect and test a servo](FirstServo.md).

1. **Measure:** let the servo run back and forth a few times on SWEEP. Tap
   DISARM (switch off). The measurement is saved with that.
2. Tap SWEEP at the top left, then SERVO. You are on the start page.
3. ![The way: LOGS on the start page, then the measurement and OPEN](img/first-logs-open.png)

   **Open it:** tap LOGS. Your measurement is at the very top. Tap it, then OPEN.
   The curve appears.
4. ![The curve: 1 points at the box current, 2 at the highest point of the pink curve, 3 at the value there, 4 at BACK](img/first-logs-peak.png)

   **Read the curve:** time runs from left to right. Each color is one reading:
   pulse, angle, current, voltage. The box above has the same color. The angle comes
   from an extra device. Without the device it is missing.
5. **Read the highest current:** the box current shows the smallest and the largest
   value in small print. `0.1..1.1` means: 1.1A at most. If the box is called
   `ch1 current` on yours, it is the current as well.
6. **Find the point:** tap the highest point of the pink curve. The large number in
   the box is then the value exactly there. `<` and `>` take you along in small
   steps.
7. **Close it:** tap BACK. The file stays on the card.

In the picture the current is high while lifting and low while letting down. Every
curve fills the whole height, even when its value hardly changes: the yellow voltage
drops by 0.05V only. The RCbench writes about 20 values a second. An even shorter peak can be missing.

**Practise in the browser:** in the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en)
LOGS holds only one measurement of a motor, `MOTOR001`. Opening, reading and the two
lines work the same there. Your own measurements, Wi-Fi and the screenshot need the
real RCbench.

## Extensions

### Compare two points

![The lines A and B in the curve: 1 line A, 2 CURSOR, 3 line B, 4 the time B-A](img/first-logs-cursors.png)

With two lines, A and B, you measure what lies between them. The panel calls them
CURSOR. Example: how long does the servo take for once there and back?

1. Tap a peak of the curve.
2. Tap CURSOR. Line B appears.
3. Drag B to the next peak with your finger.
4. At the bottom right, `B-A` is the time in between. The boxes show the values at A,
   at B and the difference.

ANALYSIS shows the smallest, the largest and the mean value of the stretch in
between. Tap CURSOR once more and B is gone.

### Get a file onto the computer

![WI-FI with 5 numbers: network, password, IP address, access code, WI-FI OFF](img/first-logs-wifi.png)

This works without a cable. The RCbench makes its own Wi-Fi for it.

1. Switch servo, motor, supply unit and PROG 5V off: the top then reads SAFE (at rest).
   Tap WI-FI at the bottom of LOGS, then ACCESS POINT. Stay on this page until you are
   done: when you leave it, the Wi-Fi goes off.
2. Connect the computer to the Wi-Fi that stands at Network. The password is below
   it. Meanwhile the computer has no internet over this Wi-Fi.
3. Open the browser and type the IP address at the top: `http://192.168.4.1/`
4. Enter the access code that stands on the panel.
5. ![The page in the browser: 1 your measurement on the left, 2 the results on the right, 3 DOWNLOAD](img/first-logs-download.png)

   **Choose the file:** the newest measurement is marked on the left already. You choose
   another one with a tap on its name. The results of TEST, LIMIT RUN and RUDDER AUTO
   are in the right column.
6. **Download:** tap DOWNLOAD.
7. When you have everything, tap WI-FI OFF on the panel.

The file is a CSV file, a table as text. The
[log viewer](https://subtilitas.github.io/rcbench/logs/) shows it as a curve in the
browser. You need the internet again for that.

You can also put the card into the computer. With the case closed the Wi-Fi is less
work.

### Take a screenshot

![Two pictures: 1 the empty spot in the bar at the top, 2 the button SAVE](img/first-logs-shot.png)

This works on every page with the bar at the top. The card must be in the panel here
too.

1. Hold your finger for 1 second on the empty spot at the top, between the name of
   the page and the round fields. `Screenshot taken.` appears briefly.
2. Let go. The picture appears in small, with a name like SHOT0001. If ARMED
   (switched on) stands at the top, it comes only after you switch off.
3. Tap SAVE. The picture is on the card in the folder `screenshots`.

You get it onto the computer as above. In the left column tap the button with
BENCH/LOGS, then the one with BENCH. You see the whole card then. Tap `screenshots`
twice, your picture once, then DOWNLOAD.

### In short

- **Lay up to 4 measurements over each other:** MORE, then COMPARE. It shows a servo
  before and after greasing.
  [Comparing files](Screens-bench.md#comparing-up-to-4-files)
- **TABLE:** works out the main figures of a servo, for example mean and highest
  current. [The figures](Screens-bench.md#graph--table-the-figures-of-a-run)
- **FILES:** rename, copy and delete files. [FILES](Screens-bench.md#files)
- **Draw a CSV file from elsewhere:** put it on the card and open it on LOGS. The
  panel first shows which columns it found. Choose up to 4 and tap PLOT.
  [LOGS in detail](Screens-bench.md#logs-in-detail)

**Something does not work?**

- The list is empty: [A run is not recorded](Problems.md#a-run-is-not-recorded).
- The panel does not take the card:
  [Card without FAT32 or exFAT](Problems.md#card-is-not-fat32-or-exfat-setup--sd-card--format-card).
- The Wi-Fi does not switch on:
  [The buttons on WI-FI are grey](Problems.md#the-buttons-on-wi-fi-are-grey).
