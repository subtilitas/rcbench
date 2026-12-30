---
screen: LAYOUT
title: Layout
order: 63
---

# Layout

LAYOUT shows the connectors and soldered pins of the [rbmod carrier](https://github.com/subtilitas/rcbench/wiki/Carrier). Open it from the LAYOUT tile on [Setup](setup.md), available while the IOmcu reports that board. The tile reads `CONNECTORS AND PINS`, and the home tag returns to SETUP. The diagram drives no outputs; its one control is CARRIER, V1 or V2. The pins are soldered; use [Outputs](outputs.md) to assign each servo output its protocol.

![LAYOUT on the carrier](view:layout-rbmod)

## J1 and J2

The screen shows the bottom wall of the case as you see it from the front, display towards you: J2, then J1, positions 1 to 4 left to right. On a V2 carrier each position has signal on top (the display side), + in the middle and GND at the bottom. On a V1 GND is on top and signal at the bottom. Each name carries its position: J2-1 is J2 position 1, J1-1 is J1 position 1. A card shows the position, its name, the GPIO (general-purpose input/output) and what it carries; a red bracket under the cards names the net on +.

| Position | J1, programming ports | J2, servo outputs |
|---|---|---|
| 1 | J1-1, GPIO 15 (V1: GPIO 14), VCC_PROGPORT | J2-1, GPIO 1, VCC_SERVOPORT_A |
| 2 | J1-2, GPIO 14 (V1: GPIO 13), VCC_PROGPORT | J2-2, GPIO 2, VCC_SERVOPORT_A |
| 3 | J1-3, GPIO 13 (V1: GPIO 0), VCC_PROGPORT | J2-3, GPIO 4, VCC_SERVOPORT_B |
| 4 | J1-4, GPIO 0 (V1: GPIO 15), VCC_PROGPORT | J2-4, GPIO 5, VCC_SERVOPORT_B |

An image of `v0.24.2-rc2` or older counts from the right. After an update from one the band says once `J1 and J2 now count 1 to 4 from the left. No setting changed.` Every choice you made stays on its plug and shows the new number.

Each J1 card reads `PROGRAMMING`: these ports serve the KST and Hitec programmers. Each J2 card shows its output's assigned protocol, `OFF` if none is assigned, or `NOT READ` until the board's assignment has been read. Changes made on OUTPUTS appear here on the next frame.

## Other connectors

J3 HEARTBEAT on GPIO 3, J5 SENSOR I2C on GPIO 16 and 17, J4 I2C 2 on GPIO 18 and 19 (`NOT DRIVEN`), J6 PD MINI on GPIO 7 and 6, J9 TAP on GPIO 22, and PROG 5V EN on GPIO 21, which is on no connector.

## The bottom wall

Under the cards the bottom wall is drawn to scale, 4mm to 23mm behind the glass: the XT60, `USB-C IN`, J2 and J1 with their position numbers and the rows S, + and -. The same view stands beside the pins on OUTPUTS, in the PORT lists of SERVO, KST and HITEC, and on the rows of SUPPLY and SENSORS that name a soldered pin.

## V1 or V2

CARRIER says which version of the board this is: V1 is rev 1, V2 is rev 2. The IOmcu keeps it, and V2 stands until you choose V1. `J1-1 PROG PORT` is J1 position 1 on either, in every place that names a port. Until the IOmcu has told its version, a port of J1 is named by its GPIO instead, `GPIO 15 PROG PORT 4`. If a servo on J1 has power and gets no pulse, check this choice first.

1. Put the bench to SAFE and switch the PD mini and PROG 5V off.
2. Tap V1 or V2. The line beside it reads `WRITING TO THE IOMCU` until the IOmcu has read it back.
3. Choose the port of your servo's position again.

Step 3 is needed because the wires do not move with the choice: a port chosen before keeps its GPIO and shows its new position. From V2 to V1, J1-1, 2, 3, 4 become J1-4, 1, 2, 3. The watches on SENSORS and the port of RECEIVER follow in the same way; the ports of a plane keep their numbers.

While the choice is grey, a tap says why: the bench is not SAFE or a supply is on, the IOmcu is older than protocol 4.61, or it does not answer. A version drawn dimmed has not been read from the IOmcu; the line beside it says why. `NOT CHANGED` names what the IOmcu found in the way. If the port numbers follow a version you did not choose, a notice says so: look here whether it is your board's. A reset of the settings leaves the version.

## Rev 1 boards

With V1 chosen the line reads `V1 NEEDS THREE MANUAL CHANGES. THE HELP PAGE LISTS THEM.` [Carrier: Rev 1 rework](https://github.com/subtilitas/rcbench/wiki/Carrier#rev-1-rework) describes all three: moving J1 position 4, through R1, from GPIO 26 to GPIO 15; adding a pull-down to keep the programming ports' 5V off while GPIO 21 is not driven; and adding a 5.6V zener of 2W or 5W from M7's output to GND to prevent dropouts caused by a braking servo. GPIO 26 is not 5V tolerant, so nothing that puts 5V on its signal goes into position 4 before the first change. The firmware does not rely on the third change. V2 includes all three.

## Related pages

- [Outputs](outputs.md): the protocols on J2-1 to J2-4.
- [Setup](setup.md)
