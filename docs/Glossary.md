# The words of RCbench

<sub>**English** · [Deutsch](Glossary-de.md)</sub>

RCbench is a test bench for the electronics in model aircraft. This page
explains the words you meet first when you build and use RCbench. You need
no knowledge of electronics for it. The words that the texts
of the project use, English and German side by side, are in [Interface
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
and up to 3A. It takes its power from a USB-C charger that speaks PD (Power
Delivery), the way a device asks a charger for a higher voltage. Its output
stays 0.7V below the input voltage. On RCbench wired by hand, the 20V need a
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

ARM is the key that switches RCbench on, by a hold of 2s. After that
RCbench is ARMED: servo or motor can move.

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
