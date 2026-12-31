**English** | [Deutsch](BuildCarrier-de.md)

# Build the carrier

First time? [Build the RCbench](BuildBench.md) shows the way in 8 steps with
pictures. This page is the reference with every value.

The rbmod carrier is the printed circuit board (PCB) under the bench's
IOmcu (input/output microcontroller). It joins the Waveshare RP2350-CAN
module, a USB-C PD (Power Delivery) trigger, two buck converters and an
INA3221 current monitor, and brings out 4 programming ports (J1) and 4
servo outputs (J2). This page covers rev 2 (V2), from the bare board to the
first link with the panel. The pins, supplies and limits are in
[The rbmod carrier](Carrier.md). The schematic, board and production files
are in [hardware/carrier](../hardware/carrier/README.md), with the steps to
order the board. A rev 1 (V1) board also needs the
[rev 1 rework](Carrier.md#rev-1-rework) and CARRIER set to V1 on SETUP > LAYOUT
([V1 or V2](Carrier.md#v1-or-v2)).

![The assembled carrier from the top](../hardware/carrier/images/board-top.png)

## Parts

### Modules

| Reference | Module | Quantity | Mounted on |
| --- | --- | --- | --- |
| M1 | Waveshare RP2350-CAN, 21mm x 51mm | 1 | soldered on 2 pin headers of 20 pins, 2.54mm |
| M5 | INA3221 board of DAOKAI, 3 channels, 38.0mm x 31.8mm, shunts of 0.1Ω (R100) | 1 | 1 pin header of 8 pins, 2.54mm, and stranded wire in the large holes |
| M6 | USB-C PD trigger, 31mm x 20mm, DIP switch with 3 positions | 1 | flat on the carrier, stranded wire in 2 holes |
| M7, M8 | buck converter Mini560 with 5V output, 30mm x 18mm, input 6V to 20V, enable pad EN | 2 | 4 pin headers of 2 pins each, 2.54mm, and a wire in EN |

The [Parts on Amazon.de](AmazonParts.md#what-you-need-for-the-bench) page
lists M6, M7, M8, the USB-C extension and the XT60 socket of the case and the
JST PH connectors with what to check before you order.

The programmable supply is not on the board: the PD mini, a WeAct PD Power
Mini V1 Buck, is connected to J6 and J8 by leads soldered into their holes. Its
USB-C input takes a USB-C plug breakout: a USB-C plug on a small board with 4
solder pads, 1 piece ([Parts on Amazon.de](AmazonParts.md#what-you-need-for-the-bench)).
Which of its pads is V is not known for every board: read the print or measure
it, and check that V and G are not joined.

The bench case also needs a USB-C extension, from the socket in its wall to the
USB-C input of M6. Take one that is compatible with USB 3.1 or 3.2. With another
extension USB-C PD supplies did not work on a bench: it did not forward all
signals. PD agrees on the voltage over the cable's CC (Configuration Channel)
line.

### Connectors

| Reference | Part | Quantity |
| --- | --- | --- |
| J1, J2 | angled pin header, 3 rows of 4 pins, 2.54mm | 2 |
| J3, J9 | JST PH, 2 pins, 2.0mm, upright, B2B-PH-K | 2 |
| J4, J5, J7 | JST PH, 4 pins, 2.0mm, upright, B4B-PH-K | 3 |

### Surface-mounted parts

All 17 are on the top side. The [parts list and the placement
file](../hardware/carrier/README.md#order-the-board) let the board house
fit them.

| Reference | Value | Package | Quantity | LCSC number |
| --- | --- | --- | --- | --- |
| C1, C3 | 100nF 25V | 0603 | 2 | C1590 |
| C2 | 47µF 25V | 1210 | 1 | C90142 |
| D1 | zener diode onsemi 1SMB5913BT3G: 3.3V ±5% (3.13V to 3.47V) at 113.6mA, 3W at a lead temperature of 75°C, 550mW at 25°C ambient; the schematic names it `D_Zener 3V` | SMB | 1 | C53169 |
| D2 | zener diode onsemi 1SMB5919BT3G: 5.6V ±5% (5.32V to 5.88V) at 66.9mA | SMB | 1 | C70260 |
| R1 to R8 | 120Ω | 1206 | 8 | C17909 |
| R9 | 4.7kΩ | 1206 | 1 | C137262 |
| R10 | 2.2kΩ | 0402 | 1 | C82680 |
| R11 | 10kΩ | 0402 | 1 | C25744 |
| R12 | 100kΩ | 0402 | 1 | C25741 |

### Not fitted

| Part | Reason |
| --- | --- |
| Filter capacitor 25V 1500µF of older parts lists | It has no place on the board. On the supply input it stops USB-C PD from working. The capacitor of the input is C2, 47µF. |
| J6, J8 | The board has no connectors at these two places. The leads of the PD mini are soldered into their holes. |

## Tools

- a soldering iron and solder
- side cutters
- a multimeter with resistance and DC voltage ranges
- a USB-C PD charger of at least 45W that offers 15V at 3A
- a computer with a USB port, for the first image of the IOmcu

## Which way round the modules go

Hold the carrier with J7, J3, J4, J5 and J9 at the upper edge. The two
pictures show the same position, from the top and turned over to the left
or right. A square pad is pin 1. On J1 and J2 the square pad (pin 1) is
position 4: seen from the front of the closed case the positions count 1 to 4
from left to right. The pictures name each row by its position and GPIO,
`J1-4  GPIO 0`.

![Pads and nets from the top, J1 and J2 by position and GPIO](../hardware/carrier/images/pads-top.png)

![Pads and nets from the bottom, left and right are swapped, J1 and J2 by position and GPIO](../hardware/carrier/images/pads-bottom.png)

| Module | From the top | From the bottom |
| --- | --- | --- |
| M1 | USB-C at the left edge, the CAN screw terminal to the right; pad 1 lower left, pad 40 upper left | USB-C at the right; pad 1 lower right, pad 40 upper right |
| M7, M8 | the output pads towards M1, the input pads towards M6; + on the left, EN on the right | + on the right, EN on the left |
| M6 | USB-C at the left edge, in the cut-out; GND above, + below | USB-C at the right; GND above, + below |
| M5 | the 8-pin row on the left with VS at the top, the 6 channel holes on the right with CH3 at the top | the 8-pin row on the right, the channel holes on the left |

Every module lies with its parts upwards. The pads of M1 are counted from
the top: on the solder side the numbers run mirrored.

## Order of the work

| Step | Work | Reason for the place in the order |
| --- | --- | --- |
| 1 | Surface-mounted parts, if the board house has not fitted them. The cathode mark of D1 and D2 points to the edge with J6 and J8. | R10 lies between J3 and J4, and C1 to C3, R11 and R12 lie between M6 and M5. |
| 2 | On M5, close the solder bridge A0 to GND. | The address is then 0x40, the one the image reads. As shipped all four A0 bridges are open, and the address changes between 0x40 and 0x41. |
| 3 | On M6, remove the protective film over the DIP switch, if there is one. Set the DIP switch to 15V: S1 off, S2 off, S3 on. Connect the charger and measure 15V between VCC and GND of the module. Disconnect the charger. | The voltage and the polarity are known before M7 and M8 are connected to them. |
| 4 | M1 with its 2 pin headers | The JST PH connectors stand beside the row of pads 21 to 40 and are in the way of the iron. |
| 5 | J3, J4, J5, J7, J9 | after M1, for the same reason |
| 6 | M7 and M8 with their pin headers, and EN of M7 | any order from here on |
| 7 | M5: the 8-pin header, then the channel holes | |
| 8 | M6 | |
| 9 | J1 and J2, the pins pointing out over the edge | |
| 10 | The leads of the PD mini, soldered into the holes of J6 and J8 | |

EN of M7 must be connected: GPIO (general-purpose input/output) 21 switches
the 5V of the programming ports there. EN of M8 has no net on the carrier;
the converter reads an open EN as on. The hole VPU of M5 has no net either.

A second R100 on top of the shunts of CH1 and CH2 doubles the range of the
servo rails to 3.28A
([Full scale of the rail channels](Carrier.md#full-scale-of-the-rail-channels)).

## Wires

| Connection | Wire |
| --- | --- |
| the channel holes of M5 to the carrier | stranded, 1mm² to 1.5mm² |
| + and GND of M6 to the carrier | stranded, 1mm² to 1.5mm² |
| J7 to the 5V of the panel | 22AWG silicone wire (0.33mm²) is enough; pins 1 and 2 are both +5V, so a second wire is possible and not needed |

If the thin 5V lead supplied with the panel is a concern: cut it at the
plug, solder silicone wire to the stub and secure the joint with hot glue.

### To the PD mini

| Pad | Signal | On the PD mini |
| --- | --- | --- |
| J6 pin 1 | +15V | V of its USB-C input |
| J6 pin 2 | TX, GPIO 7 | DM (D-) of its USB-C input |
| J6 pin 3 | RX, GPIO 6 | DP (D+) of its USB-C input |
| J6 pin 4 | GND | GND of its USB-C input |
| J8 pin 1 | VCC_PDMINI | + of the output |
| J8 pin 2 | GND | - of the output |

The XT60 socket of the bench case is an output too: it carries the output of
the PD mini, for an ESC (electronic speed controller) that is being
programmed or as a small bench supply. It is an output only: do not plug in a
battery and do not feed a supply into it. A 4S LiPo goes to the USB-C input
([A 4S LiPo as the input](Carrier.md#a-4s-lipo-as-the-input)).

### To the panel

| Carrier | Panel | Purpose |
| --- | --- | --- |
| CAN terminal of M1, CANH | H11, pin H | CAN (Controller Area Network) |
| CAN terminal of M1, CANL | H11, pin L | CAN |
| J7 pin 1, +5V | H11, pin 5V | supply of the panel |
| J7 pin 3, GND | H11, pin GND | return of the supply and of CAN |
| J3 pin 1, HEARTBEAT | P3, IO28 | without it the IOmcu refuses ARMED |
| J3 pin 2, GND | P3, GND | return of the heartbeat |

![Cable plan: 6 connections between panel, carrier, PD mini, STOP button, XT60 socket and USB-C socket, pin by pin](img/build-cables.png)

The terminal of M1 carries CANH, GND, CANL, counted from the side of pad 20.
Both GND wires are one net. One is enough for the function; the second gives
each cable its own return.

The bus needs 120Ω at both ends, about 60Ω between CANH and CANL together:

| End | 120Ω |
| --- | --- |
| M1 | the small switch behind the CAN terminal: slide it to ON. The print ON names the position; how the slider looks there is not known |
| Panel | the resistor H5 beside the print CAN, soldered at the factory. There is nothing to set. A bridge at that place would short CANH to CANL |

Connect H11 to J7 pin by pin. H11 carries 5V, GND, H and L from its pin 1, J7
carries +5V, +5V, GND and GND. A ready-made cable with 4 wires that joins pin 1
to pin 1 puts +5V on the GND of the panel. Before the plug goes into H11,
connect the charger and measure +5V between its contacts 5V and GND. Then
disconnect the charger.

The STOP button (emergency stop) goes into the wire from J3 pin 1 to IO28. Its
normally closed contact, the outer tabs C and NC, carries the wire. The middle
tab NO stays free. The names of the tabs come from the seller's drawing: C to NC
reads near 0Ω with the button released and open with it pressed.

J3 and J9 take the same plug with 2 contacts. The heartbeat cable goes into J3.
In J9 it joins IO28 of the panel to GND, because both pins of J9 are one net.

## Before the first power

Disconnect everything: no USB, no charger, no panel. Set the meter to
resistance. The leads of a meter read 0.1Ω to 0.2Ω by themselves, so a
reading that low is a direct connection.

| Between | Expected | Another reading means |
| --- | --- | --- |
| + and GND of M6 | no direct connection | solder bridge on the +15V net, or a module the wrong way round |
| J7 pin 1 and pin 3 | no direct connection | solder bridge on the +5V net |
| J7 pin 1 and pin 2 | direct: both +5V | pin not soldered |
| J7 pin 3 and pin 4 | direct: both GND | pin not soldered |
| J4 pin 1 (+3.3V) and pin 4 (GND) | about 1.9kΩ, about 500Ω with the leads reversed | direct connection: solder bridge on the +3.3V net |
| J9 pin 1 and pin 2 | direct: one net, the input of the phase tap | pin not soldered |
| J8 pin 1 and VIN1+, VIN2+ of M5 | direct | the wire in the hole is not soldered |
| J8 pin 1 and VIN3+ of M5 | about 225kΩ: channel 3 has another source | direct connection: solder bridge |
| OUT+ of M7 and VIN3+ of M5 | direct | OUT+ or VIN3+ is not soldered |
| the pad EN on M7 and GND | 2.2kΩ (R10) or less | higher: EN is not connected to the carrier, and the 5V of the programming ports is then always on |

These readings find a module M1 that is turned, or counted from the wrong
side. Measure from the connector to the pad on the module.

| From | To pad of M1 | Expected |
| --- | --- | --- |
| J1 signal, positions 1, 2, 3, 4 | 20, 19, 17, 1 | 120Ω each |
| J2 signal, positions 1, 2, 3, 4 | 2, 4, 6, 7 | 120Ω each |
| J3 pin 1 | 5 | direct |
| J5 pin 2, pin 3 | 22, 21 | direct |
| J9 pin 1 | 29 | 4.7kΩ |

### Screws for the case

The table is for the bench case
[`rcbench_case_body`](../hardware/mechanical/README.md#cases-and-printed-parts-modelscasing).
An insert is a brass thread that you melt into the plastic with the soldering
iron.

The first picture shows the open case with every board labelled. The second
shows all parts of the bench apart from each other.

![The open bench case: the panel folded over, the carrier with the USB-C board, two voltage converters, the RP2350-CAN and the INA3221, the PD mini, the STOP button, the XT60 socket and the place of the USB-C socket, each with a label](img/gehaeuse-offen.png)

![All parts of the bench apart from each other: panel, boards, carrier, PD mini, STOP button, case, XT60 socket and the place of the USB-C socket, each with a label](img/gehaeuse-teile.png)

| Part | Screw | Length | Count | Insert |
| --- | --- | --- | --- | --- |
| Carrier, on its 6 posts | M3, countersunk or pan head | 6mm | 6 | 6 × M3, 4.0mm long, in holes of 4.0mm × 5.0mm; an insulating M3 washer, 7.0mm × 0.5mm, on each post under the carrier |
| XT60 socket, from outside | M3, countersunk | 6mm or 8mm | 2 | 2 × M3, 4.0mm long, in holes of 4.0mm × 5.0mm |
| Panel, from the back | M2.5, countersunk | 16mm | 4 | none: the thread is in the panel |
| PD mini, from the back | the 4 screws the PD mini comes with; as a spare M2, countersunk, head at most 3.6mm | spare: 4mm, at most 5mm | 4 | none: the thread is in the PD mini |
| USB-C socket | M3, countersunk | 6mm | 2 | none: the thread is in the socket |

The socket is the end of the USB-C extension. Before you close it in, plug the
charger into the socket and measure 15V at M6, as under
[First power](#first-power).

Two kinds of screw are enough: 10 countersunk M3 × 6mm and 4 countersunk
M2.5 × 16mm ([shopping list with spare parts](AmazonParts.md#screws-the-shopping-list)).

Longer screws do not fit. A pan head M3 × 8mm screw in the carrier hits the floor
of the case under it. A countersunk one ends about 0.5mm above the floor by
calculation, with the washer: turn it in by hand and stop if it blocks before it
clamps. An M2.5 × 20mm screw hits the panel.

The insulating washers keep metal off a track. On the underside of the
carrier the 5V track of the programming ports (VCC_PROGPORT) starts 2.0mm from
the center of the hole between J1 and J2, 75mm from the left and 23mm from the
upper edge. The metal insert below would reach under it. All 6 posts get a
washer, so the carrier lies flat.

Look at that hole before you screw the carrier in. With the screw fitted,
measure from the screw to the + pins of J1 and to GND: both must be open.

The [case adapted by dschmibee](https://subtilitas.github.io/rcbench/contributions/#rcbench-case-dschmibee)
takes the same screws, without inserts and without washers: its 8 holes for the
carrier and the XT60 socket are 2.5mm wide, and you cut the M3 threads into
the plastic. Use an M3 tap. An M3 screw with 3 sharp-edged grooves ground along
it cuts them too. In PLA (polylactic acid) cut very slowly, and cool with
isopropanol or spirit where needed.

### Put in the panel

![The panel tilted over the case: 1 cut off the switch ON OFF, 2 the long side with the ribbon cables goes into the recess at the wall with the STOP button, 3 lower the other side and press it in](img/build-panel-in.png)

1. Set the small switch ON OFF on the rear side of the panel to ON and cut it
   off with side cutters. Otherwise it hits the wall of the case by about 1.3mm.
2. Hold the panel tilted, about 30 degrees. First put the long side with the
   ribbon cables and the two 12-pin headers into the recess in the rim. The
   recess is at the wall with the STOP button, opposite the XT60 socket.
3. Lower the other side and press it in.
4. Fasten the panel from the back with the 4 screws M2.5 × 16mm.

## The first image

Load the image before the carrier gets its 15V. VBUS of the module's USB
socket and the +5V net with J7 are one net, so disconnect M6 and the panel
first.

1. Unpack `rcbench-iomcu-rbmod-vX.Y.Z.zip` from the
   [release](https://github.com/subtilitas/rcbench/releases).
2. Connect the USB socket of M1 to the computer and plug the cable in fully.
   Hold BOOT (BOOTSEL), press and release RESET, release BOOT. The module shows
   the drive `RP2350`.
3. Copy `rcbench-iomcu-rbmod-install.uf2` onto the drive. The drive
   disappears: the module starts its image.
4. The USB console prints `rcbench-iomcu: running from slot A` every 3s.
5. Disconnect the USB cable.

`rcbench-iomcu` without `rbmod` is the image for a module wired by hand. Its
pins are not those of the carrier. The panel's image and the browser flasher
are in [First run](FirstRun.md#from-the-release-assets).

## First power

Use a USB-C PD charger of at least 45W that offers 15V at 3A, on the USB-C
socket of M6. Leave the panel, the servos and the PD mini disconnected. Measure
against GND:

| Point | Expected | Another reading means |
| --- | --- | --- |
| + of M6 | 15V | 5V: the DIP switch is not at 15V, or the source does not offer 15V |
| J7 pin 1 | 5V | 0V: M8 has no input or is not soldered. Not near 5V: M8 is not a 5V converter; do not connect the panel |
| J4 pin 1, J5 pin 1 | 3.3V | 0V: M1 has no 5V, or its pad 36 is not soldered |
| J1, the + pins | 0V | 5V: EN of M7 is open |
| J2, the + pins | 0V | a voltage: solder bridge; without the PD mini the servo rails have no source |
| pad 31 of M1 (GPIO 26) | 1.36V | 0.45V: the input is at 5V |

Then disconnect the charger, connect the panel and the PD mini, measure
about 60Ω between CANH and CANL, and connect the charger again. 120Ω means
that one termination is missing.

## What the screen must show

1. The splash shows `LINK  OK  CAN 1Mbit/s` and leads to the menu.
2. SETUP has the tile LAYOUT, `CONNECTORS AND PINS`. It is there only with
   the carrier's image.
3. SETUP > SENSORS shows `0x40 fitted` ON without buttons to change it.
4. SUPPLY > OPTIONS > PD MINI shows TX at GPIO 7 and RX at GPIO 6. Set PD
   mini to ON and PD mini baud to AUTO, then SAVE. SUPPLY's header reads
   `ONLINE`. The output is OFF after a start.

![LAYOUT](img/layout-rbmod.png)

A servo plug goes into J1 and J2 with the signal wire up, + in the middle and
GND at the bottom. The positions count 1 to 4 from left to right.

## Errors and remedies

| Symptom | Cause | Remedy |
| --- | --- | --- |
| `NO IOMCU` on the panel | no supply, no image, or the CAN wires do not reach M1 | Read the USB console of M1. No lines: load the image again. `requests served` at 0: check CANH, CANL and GND. `CAN did not answer on SPI`: the CAN controller on the module does not answer ([Bringing up the link](Bringup.md#iomcu)) |
| `ARM refused: IOmcu gets no heartbeat` | the wire from J3 pin 1 to IO28 is open, or a stop button in it | Check the wire and the button |
| No LAYOUT tile, pins can be edited, PD mini TX and RX read -1 | the image for a module wired by hand runs | Answer YES to `IS THE MODULE ON THE RBMOD CARRIER?`, or load `rcbench-iomcu-rbmod-install.uf2` ([The generic image on the carrier](Carrier.md#the-generic-image-on-the-carrier)) |
| `INPUT 5.1V: NEEDS 15V`, or a servo on J1 does not answer CONNECT | the carrier gets 5V | DIP switch of M6 to 15V, a source that offers 15V ([The input supply](Carrier.md#the-input-supply)). Plug the source directly into M6: if the 15V come then, take an extension compatible with USB 3.1 or 3.2 |
| The PD mini stays offline | PD mini is OFF by default, or TX and RX are swapped | Switch it ON, baud AUTO, SAVE; check J6 pins 2 and 3 |
| `INA3221 does not answer at 0x40, but one does at 0x41. Set that address on SENSORS.` | solder bridge A0 of M5 is open | Close A0 to GND |
| About 225kΩ between VCC PD and VIN3+ | as designed: channel 3 measures the output of M7 | none; measure VIN3+ against OUT+ of M7 |
| About 1.9kΩ between +3.3V and GND | as designed | none |
| 5V on J1 while PROG 5V is OFF | EN of M7 is open | Solder EN; measure 2.2kΩ or less to GND |
| Signals of J1 or J2 at the wrong pad | M1 turned, or its pads counted from the solder side | Compare with the pictures above; pad 1 is the square one |
| No 15V from a source that offers it | the 1500µF capacitor is fitted on the input | Remove it |
| J1-n is not at position n of J1 from the left | an image of `v0.24.2-rc2` or older counts from the right, one of 0.24.0 or older numbers the ports otherwise ([Connectors J1 and J2](Carrier.md#connectors-j1-and-j2)); or CARRIER on SETUP > LAYOUT names the other version, V1 or V2 | Update; choose the board's version on SETUP > LAYOUT |

## Licence

This page and the pictures of the board are licensed CC BY-NC-SA 4.0
(Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International),
copyright 2026 Julian Wingert, like everything in `hardware/`. Terms:
[hardware/LICENSE](../hardware/LICENSE).
