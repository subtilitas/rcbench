**English** | [Deutsch](BuildBench-de.md)

# Build the RCbench

From the parcel with the parts to the finished RCbench in 8 steps. Each step
begins with a picture. The guide is for the carrier V2. All details to look up
are on the page [Build the carrier](BuildCarrier.md).

**Tip:** you can try the RCbench before you build it,
[in the browser](https://subtilitas.github.io/rcbench/panel-sim/) and without any parts.

1. [Which parts do I need?](#1-which-parts-do-i-need)
2. [Prepare before you solder](#2-prepare-before-you-solder)
3. [Solder the carrier](#3-solder-the-carrier)
4. [Continuity check with the multimeter](#4-continuity-check-with-the-multimeter-before-any-voltage)
5. [Load the software](#5-load-the-software)
6. [Measure the voltage, on the table](#6-measure-the-voltage-on-the-table)
7. [Connect the cables and do a trial run](#7-connect-the-cables-and-do-a-trial-run)
8. [Put everything into the case](#8-put-everything-into-the-case)

## 1. Which parts do I need?

![Table of all parts with picture, count, purpose and source, below it small parts and tools](img/build-parts.png)

The offers that are checked and fit are on the page
[Parts on Amazon.de](AmazonParts.md), with direct links. Advertising: the
project's author receives a commission, the price for you is the same.

Details: [Parts](BuildCarrier.md#parts), [Tools](BuildCarrier.md#tools)

## 2. Prepare before you solder

![The RP2350-CAN with the small switch behind the green terminal, enlarged beside it: an arrow points towards ON](img/build-switch-can.png)

![The USB-C board with the DIP switch, enlarged beside it: sliders 1 and 2 are at the numbers, slider 3 is at ON](img/build-switch-15v.png)

1. **INA3221:** join the two points "A0" and "GND" with a drop of solder.
2. **RP2350-CAN:** pull the protective film off the small switch behind the
   green terminal, if there is one. Then push the slider to ON as far as it
   goes.
3. **USB-C board:** pull the protective film off the DIP switch, if there is
   one. Then set 15V: 1 off, 2 off, 3 on.
4. **Check the USB-C board:** put the USB-C charger into the wall socket, then
   its USB-C cable into the USB-C board. There must be 15V between GND and VCC.
   Unplug the USB-C cable again.
5. **Panel:** set the small switch with the print ON OFF to ON, then cut it off
   with sharp side cutters. It stays switched on for good and is not in the way
   in the case.

Details: [Order of the work](BuildCarrier.md#order-of-the-work)

## 3. Solder the carrier

![The finished carrier, every board and every connector with a label](img/build-carrier.png)

The tiny parts are already on it when you order the carrier assembled. You only
solder the boards and connectors, best in this order:

1. Solder in the RP2350-CAN, then the white connectors beside it. The other way
   round the soldering iron does not reach the pins.
2. Solder in the two voltage converters, on both of them the pad EN too.
3. Solder in the INA3221 and the USB-C board.
4. Solder in the ports J1 and J2, pins pointing outwards.

Details:
[Which way round the modules go](BuildCarrier.md#which-way-round-the-modules-go),
[Order of the work](BuildCarrier.md#order-of-the-work),
[Wires](BuildCarrier.md#wires)

## 4. Continuity check with the multimeter, before any voltage

![The carrier from above with 5 places to measure: at 3 it must not keep beeping, at 2 it must beep, and beside them the connector J7 enlarged](img/build-continuity.png)

Nothing is plugged into the carrier: no USB-C charger, no USB cable to the PC,
no panel. Set the multimeter to continuity, the position with the beeper.

**Here it must not keep beeping:**

1. USB-C board: +15V and GND
2. Connector J7: pin 1 and pin 3
3. Connector J4: +3.3V and GND

A short beep at the start is normal: a capacitor charges. Hold the probes on for
a few seconds. Only if it goes on beeping is it a short circuit.

**Here it must beep:**

4. Connector J7: pins 1 and 2, then pins 3 and 4
5. PD mini pad (VCC) and the hole PDMINI of the INA3221

Details: [Before the first power](BuildCarrier.md#before-the-first-power)

## 5. Load the software

You install nothing on the PC and program nothing. The USB-C charger is not
plugged in. The voltage comes from the PC here.

1. On the PC, open the
   [flash page of the RCbench](https://subtilitas.github.io/rcbench/flash/) in
   Chrome or Edge.
2. ![The rear side of the panel, a USB-C cable goes from one of its two sockets to the PC](img/build-usb-panel.png)

   Connect the panel to the PC with a USB cable. Both sockets work.
3. Click "Install or update the panel", then CONNECT.
4. The browser opens a small window. Click the board there and confirm.
5. Click WRITE and wait until "Done" shows. Leave the cable plugged in until
   then.
6. ![The carrier with the USB-C cable in the RP2350-CAN and not in the purple USB-C board, beside it enlarged: 1 plug in the cable, 2 hold BOOT, 3 press RESET, 4 let go of BOOT](img/build-usb-can.png)

   Plug the USB cable from the PC fully into the RP2350-CAN. Then hold BOOT,
   press RESET briefly and let go of BOOT.
7. Click "Install the IOmcu", then "IOmcu on the rbmod carrier". Then again
   CONNECT, click the board, WRITE.
8. When "Done" shows, unplug both USB cables.

Details: [The first image](BuildCarrier.md#the-first-image),
[First run: Quick start](FirstRun.md#quick-start)

## 6. Measure the voltage, on the table

![The carrier from above with 5 places to measure: 15V at the USB-C board, 5V at J7, 3.3V at J4, 0V at J2 and J1](img/build-voltage.png)

Check with the multimeter that the boards get the correct supply voltage. Lay
the carrier on something that does not conduct, for example wood or cardboard.
Nothing made of metal may lie under the board. The panel, the servos and the PD
mini are not connected yet, only the USB-C charger: first into the wall socket,
then the USB-C cable into the USB-C board.

**Here there must be voltage:**

1. USB-C board, +15V: **15V**
2. Connector J7, pin 1: **5V**
3. Connector J4, pin 1: **3.3V**

**Here there must be no voltage:**

4. Servo port (J2), middle row: **0V**
5. Programming port (J1), middle row: **0V**

If everything is right: unplug the USB-C cable.

Details: [First power](BuildCarrier.md#first-power)

## 7. Connect the cables and do a trial run

![Cable plan: 6 connections between panel, carrier, PD mini, STOP button, XT60 socket and USB-C socket, pin by pin](img/build-cables.png)

The USB-C charger is not plugged in. Connect everything as the cable plan shows,
still without the case and again on something that does not conduct. You solder
the wires of the PD mini to J6 and J8.

1. **Panel:** data wires and supply voltage. Connect wire by wire: a ready-made
   4-wire cable does not fit J7 one to one. Before the plug goes into the panel,
   plug in the USB-C charger for a moment: at the plug there must be +5V between
   5V and GND. Then unplug it again.
2. **Safety wire:** from the panel through the STOP button to the carrier. The
   STOP button (emergency stop) is normally closed: pressed, it opens the wire.
   Take the two outer tabs, C and NC.
3. **PD mini, input:** 15V from the carrier and two data wires. Which pad of the
   USB-C plug is V is not known: read the print or measure.
4. **PD mini, output:** back to the carrier, for J2
5. **XT60 socket:** on the same output of the PD mini. It is an output only,
   never plug in a battery.
6. **USB-C socket:** ready-made extension to the USB-C board

**Check, without voltage:** about 60Ω between the wires L and H. At 120Ω the
switch of the RP2350-CAN is not at ON. There is nothing to set on the panel for
this: its resistor is soldered in.

**Trial run:** plug the USB-C cable of the USB-C charger into the USB-C socket
of the extension. The panel starts and shows the menu. Measure the 15V at the
USB-C board once more, which checks the extension too.

**Tip:** you can practise with the panel
[in the browser](https://subtilitas.github.io/rcbench/panel-sim/): nothing can break there.

**After that:** unplug the USB-C cable again. Only then put everything into the
case.

Details: [To the panel](BuildCarrier.md#to-the-panel),
[To the PD mini](BuildCarrier.md#to-the-pd-mini),
[Errors and remedies](BuildCarrier.md#errors-and-remedies)

## 8. Put everything into the case

![All parts of the RCbench apart from each other: panel, boards, carrier, PD mini, STOP button, case, XT60 socket and the place of the USB-C socket, each with a label](img/gehaeuse-teile.png)

1. Melt the 8 threaded inserts into the case with the soldering iron.
2. Put the STOP button, the XT60 socket and the USB-C socket in from outside
   and fasten them.
3. Lay the PD mini in with its back facing up and fasten it from outside with
   the 4 screws that come with it.
4. Put an insulating washer under the carrier at each of the 6 places, then
   fasten it with 6 screws M3x6. Do not take longer ones.
5. Plug in all cables again, as in the cable plan. Put a microSD card into the
   slot TF Card on the back of the panel ([picture](FirstLogs.md#connect)): the
   finished case covers it. The card keeps your measurements.
6. ![The panel tilted over the case: 1 cut off the switch ON OFF, 2 the long side with the ribbon cables goes into the recess at the wall with the STOP button, 3 lower the other side and press it in](img/build-panel-in.png)

   Put in the panel. Its small switch ON OFF was cut off in
   [step 2](#2-prepare-before-you-solder). Hold the panel tilted, about 30
   degrees. First put the long side with the ribbon cables into the recess in the
   rim, at the wall with the STOP button. The two long white connectors are on
   this side too. Then lower the other side and press it in.
7. Fasten the panel from the back with 4 screws M2.5x16.

Details: [Screws for the case](BuildCarrier.md#screws-for-the-case),
[Put in the panel](BuildCarrier.md#put-in-the-panel)

## What comes next?

The RCbench is built. Go on with [the first start](FirstRun.md): switch it on and
choose the language. Then comes [your first servo](FirstServo.md). If something
does not work: [Problems and solutions](Problems.md).

If you want to measure everything, [The first start](FirstRun.md#details) has each check.

## On the go with the RCbench

Without a wall socket you supply the RCbench from a power bank. It must deliver
15V over USB-C (USB-C PD), for full output 15V at 3A. Both are in its print. Plug
it into the USB-C socket of the RCbench, as you do with the USB-C charger.

With a suitable cable a LiPo battery of 4 cells works too:
[A 4S LiPo as the input](Carrier.md#a-4s-lipo-as-the-input).

## Licence

This page and its pictures are licensed CC BY-NC-SA 4.0 (Creative Commons
Attribution-NonCommercial-ShareAlike 4.0 International), copyright 2026 Julian
Wingert, like everything in `hardware/`. Terms:
[hardware/LICENSE](../hardware/LICENSE).
