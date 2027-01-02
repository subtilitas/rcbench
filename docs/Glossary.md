# The words of RCbench

<sub>**English** · [Deutsch](Glossary-de.md)</sub>

![RCbench from the front: XT60 socket, USB-C socket for the USB-C charger, servo port (J2) with a servo plugged in, programming port (J1) and on top the panel you tap on](img/start-bench.png)

RCbench is a test bench for the electronics in RC models. Here is every word you
meet at the start, explained in one sentence. You need no knowledge of
electronics for it. Pictures for many of the words are [further
down](#details).

## The device and its connectors

| Word | What it is |
| --- | --- |
| **Panel** | The 7-inch screen you tap on. |
| **Servo port (J2)** | The left one of the two connectors for servos: here you move and test a servo, and you set the voltage. |
| **Programming port (J1)** | The right one of the two connectors for servos: here you change the settings in the servo, always at 5V. |
| **Place** | One of the 4 positions for a plug on each port, counted from the left: J2-1 is the first place of the servo port. |
| **USB-C socket** | The charger goes in here and supplies RCbench with 15V. |
| **XT60 socket** | An output with the same voltage as the servo port; never plug a battery in here. |
| **STOP button** | The red button on the case that switches off all outputs at once, even when the panel does not react. |

## Switching on and off

| Word | What it means |
| --- | --- |
| **SAFE** (at rest) | No servo and no motor gets a signal. |
| **ARM** (switch on) | The button you hold for 2 seconds so that servo or motor can move. |
| **ARMED** (switched on) | Servo or motor get their signal and can move at any time. |
| **DISARM** (switch off) | The button that returns to SAFE at a tap. |
| **SIGNAL AUS** (German panel only) | No servo and no motor gets a signal, but something else may be on, for example the supply. |
| **STOP** | The red button at the top right that switches everything off at once; after that you hold it for 2 seconds to go on. |

The German panel shows other words for the same states and buttons:

| English panel | German panel |
| --- | --- |
| **ARM** | SERVO EIN or MOTOR EIN |
| **DISARM** | SERVO AUS or MOTOR AUS |
| **ARMED** | SERVO EIN, MOTOR EIN or SIGNAL EIN |
| **SAFE** | SICHER when everything is off, else SIGNAL AUS |

## Current, voltage, signal

| Word | What it is |
| --- | --- |
| **Voltage**, in volts (V) | The pressure that drives the current; it has to suit your servo. |
| **Current**, in amperes (A) | What really flows; the harder the servo works, the more. |
| **Power**, in watts (W) | Voltage times current. |
| **Pulse** (signal) | The short sign on the orange, yellow or white wire that tells the servo where to go. |
| **µs** (microsecond) | A millionth of a second; the length of a pulse is given in it, 1500µs is the center for most servos. |
| **HV servo** | A servo for a higher voltage, for example 7.4V or 8.4V. |

## The tiles of the start page

| Tile | What you do there |
| --- | --- |
| **SERVO** | Move, test and set servos. |
| **MOTOR & ESC** | Run a motor with its speed controller, and set the controller. |
| **SUPPLY** | Set the built-in supply unit and switch it on. |
| **RECEIVER** | See what a receiver puts out. |
| **BALANCE** | Balance a propeller, with an add-on device. |
| **LOGS** | Look at recorded measurements on the SD memory card. |
| **SETUP** | Set up RCbench: language, connectors, Wi-Fi. |

## On the SERVO page

| Word | What it is |
| --- | --- |
| **LIVE** | Move the servo by hand from the panel. |
| **SWEEP** | The servo runs back and forth on its own. |
| **TEST** | The servo is tested on its own at several voltages. |
| **LIMIT RUN** | RCbench finds where an installed servo hits a stop. |
| **RUDDER** | Shows how far a control surface moves, with an add-on device. |
| **RUDDER AUTO** | Sets the travel you want in the servo, with an add-on device. |
| **PLANE** | Set all servos of a model one after the other. |
| **KST**, **HITEC** | Read and change the settings in a servo of these makers; KST is for Chaservo too. |
| **PORT** | Shows which connector is at work; tap it to choose another one. |
| **SET V** | The voltage the servo gets. |
| **SET A** | The highest current the servo gets. |
| **READY** | The list that shows what is still missing before you switch on. |
| **ZERO** | The position from which the angle is measured. |
| **SPEED** | How fast the servo moves. |
| **CENTER** | Moves the servo to its center. |
| **CONNECT** | Sets up the connection to the servo on KST and HITEC: hold it for 2 seconds. |

## More words on the panel

| Word | What it means |
| --- | --- |
| **OPTIONS** | Opens the settings of the page you are on. |
| **SAVE** | Keeps your change after RCbench is switched off. |
| **OUTPUTS** | The page in SETUP where you tell RCbench what is plugged into which place. |
| **SERVO PWM** | The usual signal for servos; you choose it on OUTPUTS for your servo. |
| **PD MINI** | The built-in supply unit that makes the voltage for the servo port. |
| **PROG 5V** | The fixed 5V at the programming port. |
| **SIMULATED** | The panel works with example values here, because a part is missing or switched off. |
| **NO IOMCU** | The panel does not reach the second computer in the case. |
| **Node** | A small add-on device that is connected to the panel without a cable. |

## What you choose for PROTOCOL

On SETUP > OUTPUTS you tell the RCbench what is plugged in at a place. For a
normal servo it is always SERVO PWM. The others come later:

| Entry | What for |
| --- | --- |
| **SERVO PWM** | A normal servo. At rest it stands at its center. |
| **MOTOR PWM** | An ESC (motor controller) with the usual signal. At rest the throttle is at 0. |
| **DSHOT300**, **DSHOT600** | An ESC that reads the digital signal DShot. The number is the speed of the signal. |
| **DSHOT300 BIDIR**, **DSHOT600 BIDIR** | Like DSHOT, and the ESC reports its motor speed back. |
| **PPM** | 8 channels one after another on a single wire, for a device that reads PPM. |
| **S.BUS**, **S.BUS FAST** | Up to 8 servos with S.BUS at a single place. |
| **OFF** | Look only: which device is assigned to which place. |

SERVO PWM and MOTOR PWM send the same short pulse, 50 times a second. Its length means
one thing to a servo and another to an ESC:

| Length of the pulse | Servo | ESC |
| --- | --- | --- |
| 1000µs | goes to one end | throttle 0 |
| 1500µs | goes to its center | half throttle |
| 2000µs | goes to the other end | full throttle |

When it is switched on, SERVO PWM sends 1500µs and MOTOR PWM 1000µs. **Never choose
SERVO PWM for an ESC:** it gets half throttle at the switch-on.

What goes together:

- Each of the 4 places of J2 gets its own entry, for example a servo on J2-1 and an
  ESC on J2-2.
- J2-3 and J2-4 are a pair: SERVO PWM on one and MOTOR PWM on the other does not
  work. The panel tells you then.
- PPM and S.BUS take all 8 channels of the RCbench. The other places of J2 have no
  signal of their own then.

## Details

From here on, the parts and the technical words with pictures. The words that the
texts of the project use, English and German side by side, are in [Interface
language](Language.md#glossary).

## The parts

The picture shows the open case of RCbench with every board labelled.

![The open case of RCbench: the panel folded over, the carrier with its boards, the PD mini, the STOP button, the XT60 socket and the place of the USB-C socket, each with a label](img/gehaeuse-offen.png)

### Panel

The panel is the 7-inch touch screen you work RCbench with. A small
computer sits in it.

![The menu on the panel, with the first page of its help open](img/help-overview.png)

### IOmcu

The IOmcu (input/output microcontroller) is the second small computer, the
hands of RCbench. It makes the signals for servos and motors, reads the
sensors and switches the outputs off when the panel fails. It is a board
with the name RP2350-CAN.

![The RP2350-CAN board from above](../configurator/public/pictures/08-rp2350-can-b-thumb.webp)

### Carrier

The carrier is a circuit board that you solder the modules onto. It replaces
most of the single wires and is the recommended way to build RCbench:
[Build the carrier](BuildCarrier.md).

![The carrier with its modules from above](../hardware/carrier/images/board-top.png)

### ESC

The ESC (electronic speed controller) sits between battery and motor. It
sets how fast the motor turns.

### Servo horn

The servo horn is the small lever on top of the servo. The lever on the
control surface is another part.

### PD mini

The PD mini is a small supply unit that RCbench sets by itself: 1 to 20V
and up to 3A. A USB-C charger with PD supplies it. PD (Power Delivery) is the
way a device asks a charger for a higher voltage. The output stays 0.7V below
the input voltage. On RCbench wired by hand, the 20V need a
charger that offers 20V. On the carrier, 15V feed the PD mini: there it is 1
to about 14V.

![The PD mini with its display and its green screw terminal](../configurator/public/pictures/02-pd-mini-thumb.webp)

### Node

A node is a small device with its own battery that measures away from
RCbench and sends its values to the panel by radio. An angle node, for
example, clamps to a control surface.

![The 1.69 node in its case with a clip](../hardware/mechanical/renders/casing/lcd169_case_assembled.png)

## Measuring

### INA228

The add-on board INA228 measures voltage and current, like a multimeter
without a display. On RCbench it measures what the ESC draws. It has its
name from the chip on it. For a motor the power node is the better way: it
carries an INA228 too, sends the values by radio and keeps the high current
of the motor, 100A for example, away from RCbench.

![A board with an INA228 and two yellow XT90 plugs](../configurator/public/pictures/15-current-sensor-top-thumb.webp)

### INA3221

The add-on board INA3221 measures voltage and current too, on 3 channels at
once. On RCbench it measures the servos. RCbench with the carrier has it
already.

![The INA3221 board with its 3 channels](../configurator/public/pictures/16-ina3221-front-thumb.webp)

### Shunt

A shunt is a very small resistor in the power line. The more current flows,
the more voltage drops across it, and the add-on board works out the current
from that.

### AS5600

The add-on board AS5600 is a sensor for angles. It reads a magnet that turns
with the servo and so tells how far the servo has turned.

![The AS5600 board beside a pin header](../configurator/public/pictures/10-as5600-b-thumb.webp)

### LIMIT RUN

The LIMIT RUN finds how far a built-in servo can move. It moves slowly
outwards and sees from the current where the servo is blocked.

## Working RCbench safely

### SAFE

SAFE is the resting state of RCbench: no servo and no motor gets a signal.
The panel shows the word at the top.

![The panel at SAFE, with the explanation of the word](img/band-safe.png)

### ARM and ARMED

ARM (switch on) is the button that switches servo or motor on, by a hold of 2s.
After that RCbench is ARMED (switched on): servo or motor can move. DISARM
(switch off) returns to SAFE.

![The panel at ARMED, with the red key DISARM](img/band-armed.png)

### STOP

STOP is the red key at the top right of the panel. A press switches off all
outputs of RCbench at once. A battery plugged into the ESC stays
connected.

![The panel after a press on STOP](img/band-stop.png)

### Emergency stop

The emergency stop is a real button beside the screen. It works like STOP
and does not need the screen.

![The red emergency stop button](../configurator/public/pictures/11-estop-front-thumb.webp)

### Heartbeat

The heartbeat is a steady signal from the panel to the IOmcu over its own
wire. When it stays away, the IOmcu switches its outputs off.

## Signals and connections

### PWM

PWM (pulse width modulation) is the usual signal for servos. The length of a
short pulse tells the servo where to go: 1500µs is the center for most
servos.

### DShot

DShot is a digital signal for ESCs. It sends the throttle as a number, not
as the length of a pulse.

### PPM

PPM (pulse position modulation) sends several channels one after the other
over a single wire. RCbench sends 8.

### I2C

I2C (Inter-Integrated Circuit) is the way the sensors talk to the IOmcu: 2
data wires, SDA and SCL, and with them plus and minus.

### CAN

CAN (Controller Area Network) is the connection between panel and IOmcu. It
has 3 wires: CAN H, CAN L and GND (ground).

### GPIO

A GPIO (general-purpose input/output) is a contact of the IOmcu's chip that
the firmware can use as an input or an output. The number behind it, as in
GPIO 3, says which one.

### Pad and port

A pad is a metal contact on a board that you solder a wire to. A port is a
connector for a servo or an ESC.

## The software

### Firmware

Firmware is the software inside a device. Panel and IOmcu each have their
own.

### Flash, to flash

Flash is the memory that keeps its content without power. To flash a board
is to write the firmware into it. The first time that takes a USB cable and
the [web flasher](https://subtilitas.github.io/rcbench/flash/), a page in
the browser. After that the panel updates over Wi-Fi and passes the IOmcu
its part.

### Release

A release is a finished version of the firmware with a number, such as
0.24.0.
