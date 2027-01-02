# RCbench

<sub>**English** · [Deutsch](Home-de.md)</sub>

![RCbench from the front: XT60 socket, USB-C socket for the USB-C charger, servo port (J2) with a servo plugged in, programming port (J1) and on top the panel you tap on](img/start-bench.png)

RCbench is a test bench for the electronics in your RC model. With it you move and
test servos, change their settings, run motors and see on the panel how much
voltage and current they get.

**Try it without any parts:**
[the panel in your browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=en).
Nothing can break there.

## Step by step

Start at the top. Every page begins with a picture.

1. [Build the RCbench](BuildBench.md): in 8 steps from the box of parts to the
   finished device.
2. [The first start](FirstRun.md): switch it on and choose the language.
3. [Connect and test a servo](FirstServo.md): plug it in, move it, look at the current.
4. [Let a servo run on its own](FirstSweep.md): is it all right? You see a broken tooth
   and a worn potentiometer.
5. [Check a servo automatically](FirstServoTest.md): the RCbench measures the servo and
   says whether it passed.
6. [Find where a servo hits a stop](FirstLimitRun.md): how far an installed servo may
   move.
7. [Measure how far a control surface moves](FirstRudder.md): only with the angle node,
   an add-on.
8. [Does my linkage fit?](FirstLinkage.md) Only with the angle node, an add-on.
9. [Set a voltage and feed a device](FirstSupply.md): use the built-in supply unit.
10. [Look at saved measurements](FirstLogs.md): read a curve and get it onto the
    computer.
11. [Connect and check a receiver](FirstReceiver.md): move a stick and see its channel.
12. [Set up the RCbench](FirstSetup.md): language, brightness and what is where.
13. [Connect and test a motor](FirstMotor.md): run a motor with its speed controller.
14. [Balance a propeller](FirstBalance.md): only with the balance node, an add-on.
15. [Measure with a sensor from a model](FirstBusSensor.md): only with a telemetry
    sensor.

- **Something does not work?** [Problems and solutions](Problems.md) begins with
  the five problems of a first start.
- **A word is new?** [The words of RCbench](Glossary.md) explains each in one
  sentence.
- **Everything off at once?** Press [STOP](Stop.md).

**What is where on the panel?** The plan of the start page:

![The plan of the start page with its 7 tiles MOTOR & ESC, SERVO, SUPPLY, LOGS, RECEIVER, BALANCE and SETUP. Beside each stands what it is for and which pages are in it. Once before: SETUP, OUTPUTS, which says for MOTOR & ESC and SERVO what is in J2](img/menu-plan-start.png)

## Extras

Add-on devices. You need none of them at the start.

| You want to | Page |
| --- | --- |
| know which nodes there are, build them and connect them | [The sensor nodes](Nodes.md) |
| measure how far a control surface moves | [The angle node on the panel](Nodes-angle.md) |
| balance a propeller or a ducted fan | [Balancing](Balance.md) |
| build a balance node that needs no index sensor | [The ADXL345 balance node](Nodes-adxl345.md) |
| connect 9 more servos without a cable to RCbench | [The servo node in the bench's screens](RemoteServo.md), [The servo node's screen](Nodes-servo.md) |
| turn values with a wireless knob | [The M5Stack Dial](Dial.md) |
| measure an angle with a ready-made Bluetooth sensor, an IMU (inertial measurement unit) | [The Bluetooth IMU](IMU.md) |
| print labels for your servos | [Label printer files](Printers.md) |
| operate the round node | [The round node's screens](Nodes-round.md) |
| build and operate the 1.69 node | [The 1.69 node](Nodes-ws169.md) |
| set up a node at its own screen | [The nodes' own settings](Nodes-setup.md) |
| know what the light on a node with the ESP32-C6-Zero means | [The C6-Zero node's status LED](Nodes-led.md) |

## Look it up

From here on, all pages with the technical details.

rcbench is a motor, ESC (electronic speed controller) and servo test bench
with two processors. The Waveshare ESP32-P4 7B panel handles the user
interface on a 1024x600 MIPI DSI (Mobile Industry Processor Interface,
Display Serial Interface) display, settings, the SD (Secure Digital) card
and Wi-Fi through its ESP32-C6. The RP2350 IOmcu (input/output
microcontroller) handles measurements, outputs and every protocol with
timing requirements. CAN (Controller Area Network) at 1Mbit/s connects the
two.

### Build

There are two ways to build the bench. The recommended one is the rbmod
carrier, a circuit board that you solder the modules onto: it has fewer
wires, so fewer mistakes ([Build the carrier](BuildCarrier.md)). Wiring the
boards by hand is the option for tinkerers; the bench configurator draws that
way.

| Task | Page |
| --- | --- |
| See the parts, the nodes and the web pages at a glance | [What belongs to the bench](https://subtilitas.github.io/rcbench/help/parts.html) (web page) |
| Try the panel without any hardware | [Try RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/) (web page: the panel's own screens on an example bench) |
| Choose the functions and wire the boards by hand | [Bench configurator](https://subtilitas.github.io/rcbench/) (web page: parts list, shopping list with manufacturer pages and web search links, wiring diagram and pin-to-pin table for the selected setup) |
| Order boards that have a listing on Amazon.de | [Parts on Amazon.de](AmazonParts.md) (affiliate links, advertising) |
| Write the firmware of a release to the boards in the browser | [Web flasher](https://subtilitas.github.io/rcbench/flash/) (web page, Chrome or Edge on a desktop computer) |
| Go from the parts to the menu without an instrument | [Quick start](FirstRun.md#quick-start) |
| Flash both boards and measure the bench at its first power-up | [The bring-up protocol](FirstRun.md#the-bring-up-protocol) |
| Build the bench for the first time, in 8 steps with pictures | [Build the RCbench](BuildBench.md) |
| Solder the rbmod carrier, measure it and power it for the first time | [Build the carrier](BuildCarrier.md) |
| Look up the carrier board's pins, connectors, power and rev 1 rework | [The rbmod carrier](Carrier.md) |
| Wire the two boards and verify the bus | [Bringing up the link](Bringup.md) |
| Print a case or a part that a user designed | [Models from users](https://subtilitas.github.io/rcbench/contributions/) (web page: pictures, changes, STEP and STL files) |
| Design the inlay of a transport box | [The inlay creator](Inlay.md) |
| Find the cause of what the panel shows or of what you see on the bench | [Problems and solutions](Problems.md) |

### Use

| Task | Page |
| --- | --- |
| Plug in and move the first servo, step by step with pictures | [Connect and test a servo](FirstServo.md) |
| Check a servo for a broken tooth and a worn potentiometer, step by step with pictures | [Let a servo run on its own](FirstSweep.md) |
| Have a used servo measured, step by step with pictures | [Check a servo automatically](FirstServoTest.md) |
| Find the servo travel for the transmitter, step by step with pictures | [Find where a servo hits a stop](FirstLimitRun.md) |
| Measure the throw of a control surface in degrees and millimeters, step by step with pictures | [Measure how far a control surface moves](FirstRudder.md) |
| See whether the servo uses its travel and which lever to change, step by step with pictures | [Does my linkage fit?](FirstLinkage.md) |
| Feed a device from the built-in supply unit and read its current | [Set a voltage and feed a device](FirstSupply.md) |
| Change the language and the brightness, and find the right tile of SETUP | [Set up the RCbench](FirstSetup.md) |
| Run a motor, step by step with pictures | [Connect and test a motor](FirstMotor.md) |
| Balance a propeller, step by step with pictures | [Balance a propeller](FirstBalance.md) |
| Read the current sensor of a model, step by step with pictures | [Measure with a sensor from a model](FirstBusSensor.md) |
| Plug in a receiver and see its channels, step by step with pictures | [Connect and check a receiver](FirstReceiver.md) |
| Look at a saved measurement and get it onto the computer, step by step with pictures | [Look at saved measurements](FirstLogs.md) |
| Learn what a screen shows and does | [Panel help](https://subtilitas.github.io/rcbench/help/) (web page: every screen of the panel with pictures) |
| Find the cause of what the panel shows or of what you see on the bench | [Problems and solutions](Problems.md) |
| Know the stop mechanisms and the external circuit they require | [Safety](Safety.md) |
| Use STOP and clear the latched stop | [STOP: stop and reset](Stop.md) |
| Look up every detail of a screen | [Screens](Screens.md) (what every screen shares, and where each screen stands), [Screens: working on the bench](Screens-bench.md), [Screens: SETUP](Screens-setup.md) |
| Test a servo, measure its installed limit, or synchronise two servos | [Servo procedures](Servo.md) |
| Set every servo of a plane, one after the other, and see left against right | [Planes](Planes.md) |
| Read, back up and change the settings of a KST or Chaservo servo | [Servo programmer for KST and Chaservo servos](ServoProgrammer.md) |
| Read, back up and change the settings of a Hitec servo | [Servo programmer for Hitec servos](HitecProgrammer.md) |
| Move a Hitec servo while its settings are open | [MOVE SERVO on the Hitec programmer](HitecMove.md) |
| Read and write the settings of AM32, Bluejay, BLHeli_S and ESCape32 | [ESC signal wire](EscWire.md) |
| Read and write a YGE ESC's parameter table over its telemetry wire | [YGE ESC programming](YgeProgramming.md) |
| Program an ESC through its throttle-stick menu | [Stick programming](StickProgramming.md) |
| See what is and is not supported on ESCs with BLHeli_32 firmware | [Parameters of ESCs with BLHeli_32 firmware](BLHeli32.md) |
| Connect a receiver and inspect its output | [Receiver buses](Receivers.md) |
| Wire and set up the QR (quick response) scanner for servo labels | [QR scanner wiring](Building.md#qr-scanner-wiring), [SENSORS: the QR scanner](Screens-setup.md#sensors-the-qr-scanner) |
| Save a picture of the display, or back up the settings | [Screenshot](Screens.md#screenshot), [The settings backup](Screens-setup.md#sd-card-the-settings-backup) |
| Look at a run file in the browser | [Log viewer](https://subtilitas.github.io/rcbench/logs/) (web page; the files stay in the browser) |

### Develop

| Topic | Page |
| --- | --- |
| Requirements and how each is met | [What this is for](Manifest.md) |
| Rules and checks for a change | [CONTRIBUTING.md](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md) |
| Toolchains, commands, source tree, CI (continuous integration), releases | [Building](Building.md) |
| The programming interface of the C code | [C API reference](https://subtilitas.github.io/rcbench/api/) (web page) |
| The interface language and its texts | [Interface language](Language.md) |
| Rendering budget in cache-line fills | [Performance](Performance.md) |
| Wi-Fi and Bluetooth through the ESP32-C6, its image, update and recovery | [The ESP32-C6 radio](C6.md) |
| The code the nodes and the Dial share, and how to add a board | [The node core](Nodes-core.md) |
| DShot frames, telemetry and the output drivers | [DShot and the output drivers](DShot.md) |
| The profiles for ESC programming | [ESC programming profiles](EscProfiles.md) |
| ESC telemetry and parameter protocol specification | [The OpenYGE protocol](OpenYGE.md) |
| CAN wiring, failure behaviour, the page protocol | [The link](Link.md) |
| The wire protocol of the programming port for KST and Chaservo servos | [The programming port for KST and Chaservo servos](LinkKST.md) |
| The wire protocol of the programming port for Hitec servos | [The programming port for Hitec servos](LinkHitec.md) |
| The pages that read and write an ESC's settings over its signal wire | [The ESC settings pages](LinkEsc.md) |
| The pages that read and write the settings of a YGE ESC | [Programming for YGE ESCs](LinkYge.md) |
| The pages that carry a receiver's bus | [Receiver bus on a programming port](LinkRx.md) |
| The pages that read a telemetry sensor | [Telemetry sensor on a programming port](LinkTelemetry.md) |
| The INA3221 current monitors' map and sample windows | [The INA3221 map and windows](LinkSensors.md) |
| The IOmcu's command console on its USB serial port, a bench tool | [The bench console](BenchConsole.md) |
| The IOmcu's logic analyser image and its captures | [The bench logic analyser](LogicAnalyser.md) |
| What a release signs, what the panel verifies, and the current limitations of its links | [Release signatures](ReleaseSignatures.md) |
| The licences of the project and of the parts it uses | [Licences](Licenses.md) |

What works, what is limited and what is open is in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).

Maker, product, protocol and firmware names belong to their owners and are
used only to describe compatibility:
[Legal notice and disclaimer](https://github.com/subtilitas/rcbench/blob/main/README.md#legal-notice-and-disclaimer).

Every page has a German version; the switch is at the top of each page.

<sub>These pages are generated from `docs/` in the repository and overwritten
on every push to `main`. Edit the files, not the wiki.</sub>
