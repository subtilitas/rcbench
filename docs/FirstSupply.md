# Set a voltage and feed a device

<sub>**English** · [Deutsch](FirstSupply-de.md)</sub>

How much current does my device need? SUPPLY is the built-in supply unit of the
RCbench. You set the voltage there and the highest current that may flow. Then you
switch on and read both. 1V to about 14V and 3A at most are possible.

![The closed RCbench from the front. At the far left the XT60 output for other devices, never for a battery. Beside it the USB-C input for the charger. On the right the servo port (J2) for servos with the same voltage as XT60](img/first-supply-ports.png)

The voltage you set is there in two places: at the **servo port (J2)** and at the
**XT60 socket**. It starts here with the servo port.

## Connect

You need a servo. It must take 5.0V; that is on the servo or in the data sheet.

Plug the USB-C charger into the wall socket, then its USB-C cable into the RCbench. The
start page appears on the panel. On the RCbench only the charger is plugged in. The servo
lies ready.

## Set up

You do this only once. If you have [moved a servo with the
RCbench](FirstServo.md#set-up) already, it is done.

![The way in 4 steps: SUPPLY on the start page, OPTIONS, PD mini to ON, SAVE](img/first-servo-supply.png)

1. Tap SUPPLY on the start page. If the top reads SIMULATED, the supply unit is not
   enabled yet, and the page works with example values only.
2. Tap OPTIONS.
3. Push the list up until PD MINI appears. That is the supply unit's name on the
   panel. Set PD mini to ON.
4. Tap SAVE. Without SAVE the setting is gone after switching off.
5. Tap SUPPLY at the top left once. The top then reads ONLINE: the supply unit
   answers.

**Nothing is saved by itself here.** Voltage and current hold until you switch the
RCbench off. After that they are back at 6.0V and 2.0A.

## Example: feed a servo and read its current

SUPPLY is open on the panel. From the start page you get there with SUPPLY.

![SUPPLY before it is switched on: 1 points at the number at VOLTAGE, 2 at the number at CURRENT LIMIT, 3 at the green button OUTPUT ON](img/first-supply-off.png)

1. **Set the voltage:** tap the number at VOLTAGE, enter 5.0 and tap OK. Never set
   more than your device takes.
2. **Check the highest current:** CURRENT LIMIT reads 2.00A. That suits a servo. If a
   device wants more, the supply unit allows only this current and lowers the voltage
   for it. That protects in a short circuit.
3. ![A servo sits in the servo port (J2), the left one of the two connectors for servos, on place 1 at the far left. The orange signal wire is on top](img/first-servo-plugged.png)

   **Plug it in:** the output is still off, there is no voltage at the servo port. Plug
   the servo into the servo port (J2), the place at the far left. The signal wire
   (orange, yellow or white) goes on top. Only on the older carrier V1 is it
   [the other way round](Carrier.md#connectors-j1-and-j2).
4. **Switch on:** hold the green button OUTPUT ON at the bottom for 2 seconds. It
   turns red and reads OUTPUT OFF then.
5. ![SUPPLY, switched on: 1 points at 5.0V ON in the top bar, 2 at the voltage, 3 at the current, 4 at OUTPUT OFF, 5 at STOP](img/first-supply-on.png)

   **Read:** the top reads 5.0V ON in red: the voltage is there. On the right, VOLT
   is the measured voltage, almost exactly 5V. CURR is what the servo needs.
6. **Switch off:** tap OUTPUT OFF. There is no voltage any more, and you can unplug
   the servo.

The servo does not move here: SUPPLY gives it a voltage only, no signal. That is why
the top still reads SAFE (at rest, no signal). It needs little current this way, 0.12A in
the picture. How much is normal differs from servo to servo. To move it, use
[SERVO](FirstServo.md#example-move-a-servo). The same set voltage holds
there.

**You leave the page?** Then the RCbench switches the output off. **STOP** switches
everything off at once. After that hold STOP for 2 seconds to go on.

**Try it in the browser:** in the
[RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en) the
supply unit is enabled already and an example servo is plugged in. Begin there with
step 1 of the example and leave out step 3.

## Extensions

### Another device at the XT60 socket

For example: how much current do the LED lights of your model need?

You need a cable with an XT60 plug. Plus and minus must match your device. **Never plug a
battery into the XT60 socket.** It is an output only.

1. Unplug everything from the servo port (J2). It gets the same voltage, and 12V is
   too much for a servo.
2. Tap SUPPLY on the start page.
3. At VOLTAGE set what it says on the lights, for example 12.0V, and at CURRENT LIMIT
   1.0A.
4. Plug the cable in and hold OUTPUT ON for 2 seconds. The LEDs light up, and CURR
   shows what they need.
5. Tap OUTPUT OFF and unplug the cable. Set VOLTAGE back to 5.0V and CURRENT LIMIT to
   2.0A, because both hold for your next servo too.

If MODE reads **CC**, the device wants more current than you allow. At **CV** it gets
your voltage.

### A limit against typing errors

With the output off, tap OPTIONS. Set Voltage max to 6.00V, for example, and tap SAVE.
SUPPLY and SERVO take no more than that then. The other rows:
[Supply settings](Screens-bench.md#supply-settings).

### Plot and table

PLOT shows voltage, current and power of the last 30 seconds. TABLE shows set and
measured values side by side. With an SD memory card in, the RCbench records every
run: [The log](Screens-bench.md#the-log).

### Feed the RCbench from a battery

Without a wall socket, for example at the airfield, a 4S LiPo battery feeds the
RCbench. For that you make a cable of its own with a fuse for the USB-C input. How is
shown in [A 4S LiPo as the input](Carrier.md#a-4s-lipo-as-the-input).

## Something does not work?

- The top reads NOT ANSWERING or SIMULATED:
  [The supply unit does not answer](Problems.md#not-answering-or-simulated-switch-on-in-pd-mini-on-supply)
- The output stays off after the hold:
  [OUTPUT ON has no effect](Problems.md#the-output-stays-off-after-the-2s-hold-on-on)
- The output goes off on its own:
  [The supply unit has switched off](Problems.md#the-alert-band-says-that-the-pd-mini-or-the-supply-switched-its-output-off)

Every detail of the page: [Supply](Screens-bench.md#supply).
