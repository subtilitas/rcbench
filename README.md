# rcbench

<sub>**English** · [Deutsch](README-de.md)</sub>

[![CI (continuous
integration)](https://github.com/subtilitas/rcbench/actions/workflows/ci.yml/badge.svg)](https://github.com/subtilitas/rcbench/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/subtilitas/rcbench/branch/main/graph/badge.svg)](https://codecov.io/gh/subtilitas/rcbench)

## What rcbench is

rcbench is a motor, ESC (electronic speed controller) and servo test bench
with two processors. The panel is a Waveshare ESP32-P4 7B touch panel. It
handles the user interface on a 1024x600 MIPI DSI (Mobile Industry Processor
Interface, Display Serial Interface) display, settings, the SD (Secure
Digital) card and Wi-Fi through its ESP32-C6. The RP2350 IOmcu
(input/output microcontroller) handles measurements, outputs and every
protocol with timing requirements. CAN (Controller Area Network) at 1Mbit/s
connects the two.

Releases up to 0.22.1 run on the ESP32-S3 panel. See which updates each
panel offers in [Screens: The release line](docs/Screens-setup.md#the-release-line).

**Status.** The panel and the IOmcu run together over CAN at 1Mbit/s on a
bench with a PD mini supply, servos and one ESC, and a beta tester runs
release builds. Output timing (bit widths, frame periods, reply delays) has
not been measured with an instrument. [STATUS.md](STATUS.md) says
what works, what is limited and under which condition.

## Start here

| You want to | Go to |
| --- | --- |
| see the parts, the nodes and the web pages at a glance | [What belongs to the bench](https://subtilitas.github.io/rcbench/help/parts.html) |
| build a bench | [Build](#build) |
| use the bench | [Use](#use) |
| work on the code | [Develop](#develop) |

New to electronics? [The words of RCbench](docs/Glossary.md) explains the
words you meet first.

If something does not work: [Problems and solutions](docs/Problems.md) lists
what the panel shows, the cause and the steps to take.

The [wiki](https://github.com/subtilitas/rcbench/wiki) holds the pages of
[`docs/`](docs) in English and German and lists all of them in its sidebar.
Edit the files, not the wiki.

### Build

The recommended way is the rbmod carrier, a circuit board that you solder the
modules onto: it has fewer wires, so fewer mistakes
([Build the carrier](docs/BuildCarrier.md)). Wiring the boards by hand is the
option for tinkerers; the bench configurator draws that way.

| Step | Page |
| --- | --- |
| Choose the functions and get the parts for wiring by hand | [Bench configurator](https://subtilitas.github.io/rcbench/): web page with a parts list, a shopping list with manufacturer pages and web search links, a wiring diagram and a pin-to-pin table for the functions or parts you select |
| Try the panel without any hardware | [Try RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/): web page that runs the panel's own screens on an example bench |
| Order boards that have a listing on Amazon.de | [Parts on Amazon.de](docs/AmazonParts.md) (affiliate links, advertising) |
| Write the firmware to the boards | [Web flasher](https://subtilitas.github.io/rcbench/flash/): web page for Chrome or Edge on a desktop computer; writes a release or a local file to the panel and the Bluetooth devices over Web Serial and to the IOmcu over WebUSB, with a read-back check |
| Go from the parts to the menu without an instrument | [Quick start](docs/FirstRun.md#quick-start): flashes both boards with the web flasher; release files with `sha256sum` where no Chrome or Edge is at hand |
| Build the bench for the first time, in 8 steps with pictures | [Build the RCbench](docs/BuildBench.md) |
| Build the bench with the carrier (recommended) | [Build the carrier](docs/BuildCarrier.md); pins and limits: [The rbmod carrier](docs/Carrier.md) |
| Connect the two boards and check the bus | [Bringing up the link](docs/Bringup.md) |
| Measure the bench at its first power-up | [First run on hardware](docs/FirstRun.md) |
| Print the case | [Mechanical models](hardware/mechanical/README.md), or a variant from the [models from users](https://subtilitas.github.io/rcbench/contributions/) |
| Build a wireless node | [Nodes](#nodes), [The sensor nodes](docs/Nodes.md) |
| Design the inlay of a transport box | [Inlay creator](https://subtilitas.github.io/rcbench/inlay/): web page with a plan to arrange the elements, checks for outside, overlap and thin walls, and STEP and STL export; the design is in the link |

### Use

| Task | Page |
| --- | --- |
| Plug in and move the first servo, step by step with pictures | [Connect and test a servo](docs/FirstServo.md) |
| Check a servo for a broken tooth and a worn potentiometer, step by step with pictures | [Let a servo run on its own](docs/FirstSweep.md) |
| Have a used servo measured, step by step with pictures | [Check a servo automatically](docs/FirstServoTest.md) |
| Find the servo travel for the transmitter, step by step with pictures | [Find where a servo hits a stop](docs/FirstLimitRun.md) |
| Measure the throw of a control surface in degrees and millimeters, step by step with pictures | [Measure how far a control surface moves](docs/FirstRudder.md) |
| See whether the servo uses its travel and which lever to change, step by step with pictures | [Does my linkage fit?](docs/FirstLinkage.md) |
| Feed a device from the built-in supply unit and read its current | [Set a voltage and feed a device](docs/FirstSupply.md) |
| Change the language and the brightness, and find the right tile of SETUP | [Set up the RCbench](docs/FirstSetup.md) |
| Run a motor, step by step with pictures | [Connect and test a motor](docs/FirstMotor.md) |
| Balance a propeller, step by step with pictures | [Balance a propeller](docs/FirstBalance.md) |
| Read the current sensor of a model, step by step with pictures | [Measure with a sensor from a model](docs/FirstBusSensor.md) |
| Plug in a receiver and see its channels, step by step with pictures | [Connect and check a receiver](docs/FirstReceiver.md) |
| Look at a saved measurement and get it onto the computer, step by step with pictures | [Look at saved measurements](docs/FirstLogs.md) |
| Learn what a screen shows and does | [Panel help](https://subtilitas.github.io/rcbench/help/): web page with every screen of the panel |
| Know what stops the outputs | [Safety](docs/Safety.md), [STOP: stop and reset](docs/Stop.md) |
| Test servos | [Servo procedures](docs/Servo.md) |
| Program servos | [KST and Chaservo](docs/ServoProgrammer.md), [Hitec](docs/HitecProgrammer.md) |
| Program ESCs | [Signal wire](docs/EscWire.md), [YGE](docs/YgeProgramming.md), [throttle stick](docs/StickProgramming.md), [BLHeli_32](docs/BLHeli32.md) |
| Balance a propeller or a fan | [Balancing](docs/Balance.md) |
| Connect a receiver | [Receiver buses](docs/Receivers.md) |
| Look at a run file in the browser | [Log viewer](https://subtilitas.github.io/rcbench/logs/): web page that plots a run file of the bench or any other CSV file, compares up to 4 files of one kind and saves the graph as a PNG file; the files stay in the browser |
| Look up every detail of a screen | [Screens](docs/Screens.md) |

### Develop

| Topic | Page |
| --- | --- |
| Requirements and how each is met | [What this is for](docs/Manifest.md) |
| Rules and checks for a change | [CONTRIBUTING.md](CONTRIBUTING.md) |
| Toolchains, commands, source tree, CI | [Building](docs/Building.md) |
| What works, what is limited, what is open | [STATUS.md](STATUS.md) |
| The CAN protocol between the boards | [The link](docs/Link.md) |
| Functions of the C code | [C API reference](https://subtilitas.github.io/rcbench/api/): web page, generated by Doxygen from the comments in the source |
| Texts and languages of the panel | [Interface language](docs/Language.md) |
| Output drivers and protocols | [DShot and the output drivers](docs/DShot.md), [OpenYGE](docs/OpenYGE.md) |
| Rendering budget | [Performance](docs/Performance.md) |
| Boards, parts and models | [hardware/](hardware/README.md) |

## Folders

| Folder | Holds |
| --- | --- |
| `configurator/` | the bench configurator web page: parts list and wiring |
| `contributions/` | the web page of models from users; `models.json` lists them |
| `docs/` | the pages of the wiki, English and German |
| `firmware/` | the firmware projects: the panel (`panel/`, ESP32-P4), the IOmcu (`iomcu/`, RP2350), the Dial (`dial/`), the nodes (`node/`, `nodecore/`, `devota/`), the C6 radio (`c6/`) and the converter firmware (`rpbb/`) |
| `flasher/` | the web flasher |
| `hardware/` | the IO board's design record, the KiCad library and the mechanical models |
| `help/` | the panel help web pages, English and German |
| `inlay/` | the inlay creator web page |
| `privacy/` | the privacy policy page |
| `protocols/` | one module per external interface: a pure C core and its RP2350 pin driver |
| `shared/` | the pure C modules of the panel, the IOmcu, the nodes and the host suite: no ESP-IDF, no pico-sdk |
| `test/` | the host suite (`host/`), the pytest cases of the tools (`tools/`) and the browser test of the Wi-Fi page (`web/`) |
| `testbench/` | the measuring station: wiring, host scripts, decoders |
| `third_party/` | licence texts and the QR code generator |
| `tools/` | the checks, generators and measurements; `./rc help` lists the build, test and check commands |
| `viewer/` | the log viewer web page |
| `web/` | `shared/` holds what the configurator, the web flasher, the log viewer and the inlay creator share: color tokens, header, language switch, size check |

[Building](docs/Building.md#the-tree) lists the modules below `shared/` and
`protocols/`.

## Safety

This bench drives motors and servos. Keep clear of the propeller plane whenever
the bench is ARMED.

To switch to ARMED, hold ARM for two seconds. The command is sent when the
hold completes. DISARM and STOP act on a single press, as soon as the
finger touches the screen; they do not wait for release.

Three mechanisms stop the outputs. The outputs are disabled if
the heartbeat is lost, the IOmcu link watchdog expires or the IOmcu
receives a STOP command. The heartbeat line runs from the panel's IO28
(`PANEL_HEARTBEAT_PIN`, on the 12-pin header P3 of the 7-inch ESP32-P4
board) to the IOmcu's GPIO 3.
Neither board has the heartbeat's retriggerable monostable. Firmware at
both ends gates the outputs; there is no hardware backup for this function.
[Safety](https://github.com/subtilitas/rcbench/wiki/Safety) specifies all
three.

Nothing here has been through a safety certification. The MIT (Massachusetts
Institute of Technology) licence's "without warranty of any kind" applies.

## Features

| Screen | Function | State |
| --- | --- | --- |
| MOTOR & ESC | voltage, current, consumption, RPM (revolutions per minute) and temperatures plotted live | screen built; speed, voltage, current and ESC temperature from an ESC's bidirectional DShot telemetry; simulated values while no IOmcu answers |
| SERVO | commanded and measured position; installed-limit search; two-servo synchronisation; servo types with their frame rates, a warning for those that can destroy a servo; a sweep through a square, sine or triangle run by the IOmcu; the supply's live power; an automatic test stepping the supply's voltage, with a CSV (comma-separated values) file and a text report; programmers for [KST and Chaservo servos](docs/ServoProgrammer.md) and [Hitec servos](docs/HitecProgrammer.md) with backup, limit checks and a 2s hold on every write | screen built and commanding over the link; drives the pins bound as surfaces, timing unmeasured; the limit search, the synchronisation and the programmer are host-tested against a modelled servo |
| SERVO > PLANE | keeps which of up to 16 servos sits where in a plane, runs the servos one after the other as a batch of RUDDER AUTO, LIMIT RUN or AUTOMATIC TEST, and shows left against right ([Planes](docs/Planes.md)) | built and host-tested |
| SERVO > SERVO NODE | the 9 channels, the rail and the 9 port switches of the wireless servo node, with pass-through, graph, log and a test of up to 9 servos in one run ([SERVO NODE](docs/Servo.md#servo-node-the-servo-nodes-channels)); `NODE S1` to `NODE S9` are also targets of the other SERVO screens and of MOTOR & ESC ([The servo node in the bench's screens](docs/RemoteServo.md)) | built and host-tested |
| SUPPLY | the PD mini, a USB-PD (USB Power Delivery) supply: voltage and current limit set, output switched, V, A and W plotted and logged | screen built; the IOmcu drives the PD mini on a PIO (programmable input/output) UART (universal asynchronous receiver-transmitter) when PD mini is ON in the OPTIONS of SUPPLY, and the panel runs a model otherwise |
| RECEIVER | up to sixteen receiver channels with history, the digital channels, LIVE / FRAME LOST / FAILSAFE / NO SIGNAL; servo PWM outputs that follow the receiver (PASS-THROUGH) | S.BUS, SUMD, CRSF, EX Bus and PPM received on a programming port and decoded; S.BUS, SUMD and PPM read from receivers on a bench ([Receiver buses](docs/Receivers.md)) |
| MOTOR & ESC > PROGRAM | [ESC programming profiles](docs/EscProfiles.md) for throttle-stick menus: 74 families, 462 models; [the ESC signal wire](docs/EscWire.md): AM32, Bluejay, BLHeli_S and ESCape32, written from a behavioural specification, without access to the firmware sources; [YGE ESCs](docs/YgeProgramming.md) over the telemetry wire. SimonK is not supported | task built. Profiles built in and read from `/BENCH/ESC/CONF/` on the card. [Stick programming](docs/StickProgramming.md) runs 26 of them from ESC STICK on an ESC powered by the PD mini, prompting for a Kontronik ESC's jumper or button when required; one ESC, a Flycolor FlyDragon Lite 40A, has run through its menu on a bench. The parameter tables are data: no protocol on a wire, no row on a PROGRAM list |
| BALANCE | blade count, correction mass and angle, sensor placement guides | screen built; the readings come from the wireless [balance node](docs/Nodes.md#the-balance-node), and the screen shows fixed values marked SIMULATED while no node is linked |
| LOGS | browse, import and plot CSV from the card; runs are recorded to `BENCH/LOGS` while ARMED or while the supply's output is on, tests to `USER/LOGS` (the default folders), each switchable and set under SETUP > SD CARD | built |
| FILES | the SD (Secure Digital) card in two panes: copy, move, rename and delete files, make folders and empty text files, file information; writes only while the bench is SAFE and no log file is open, and refuses the bench's own folders and the files the logger writes | screen built and host-tested; opens from Logs and from Setup |
| WI-FI | the panel's radio, on only while the screen is open and for update checks: its own access point (WPA2 (Wi-Fi Protected Access 2), 2.4GHz channel 6, 1 client) or a saved home network (WPA2 or WPA3 personal); a browser page downloads every file of the card or the whole card as one ZIP file and uploads a panel firmware image, installed by a 2s hold on the panel | built and host-tested; a 16MiB download ran at 688-757kB/s on one home network; range not measured |
| UPDATES | leads through six steps in order, panel, IOmcu, C6 radio, Dial, power node and balance node, with one 2s hold on the current step's card; asks GitHub for the newest panel release (STABLE or TESTING), reminds once per start, downloads it over HTTPS and installs it; sends the IOmcu image the panel carries, and the C6's and the devices' images of the release it runs, downloaded on demand into PSRAM and checked against the release's SHA256SUMS, or read from the SD card's `BENCH/UPDATES` | built and host-tested; the duration of a check and a download on a real network is not measured |
| OUTPUTS | the protocols bound to the IOmcu's pins and the pins each drives, behind the OUTPUTS tile, on the IOmcu board drawn to scale, which shows where the lead of a pin goes | built and host-tested |
| SETUP | settings in the dark and the light theme, stored in NVS (non-volatile storage) | built |
| SETUP > PANEL | Time zone (10 zones, BERLIN by default) sets the time zone for saving and displaying file timestamps. The clock starts unset at each power-on. Each time the panel joins the home network, SNTP (Simple Network Time Protocol) sets it once from `pool.ntp.org`, within 30000ms. Screen rotation turns the picture and the touch by 180° | built and host-tested; the board has no RTC (real-time clock) chip; a turned frame on SERVO LIVE sweeping took 3.8 to 4.8ms (TURN) at 30.2fps against 39 to 45fps unturned, 180° at rest is not measured |
| SETUP > LAYOUT | on the rbmod carrier, the connectors in the bottom wall with the GPIO and the protocol of each position; its one control is the choice of the carrier's version, V1 or V2 ([Layout](docs/Screens-setup.md#layout), [V1 or V2](docs/Carrier.md#v1-or-v2)) | built and host-tested |
| SETUP > WIRELESS, IMU | the WitMotion BWT901CL Bluetooth IMU (inertial measurement unit) as an angle source of the servo runs ([The Bluetooth IMU](docs/IMU.md)) | built and host-tested |
| Servo labels | a Bluetooth label printer, bound under SETUP > WIRELESS and described by a [printer file](docs/Printers.md), prints a servo's label; a GM861S [QR scanner](docs/Screens-setup.md#sensors-the-qr-scanner) on header P3 reads it | built and host-tested |
| Logic analyser | an IOmcu image of its own, installed from SETUP > IOMCU, records up to 4 signal lines and saves the capture to the card ([The bench logic analyser](docs/LogicAnalyser.md)) | built and host-tested |
| Screenshot, settings backup | a hold of 1000ms on the empty part of the band takes the display, and SAVE writes it as a PNG file to the card ([Screenshot](docs/Screens.md#screenshot)); SETUP > SD CARD saves and loads the settings ([The settings backup](docs/Screens-setup.md#sd-card-the-settings-backup)) | built and host-tested |

## Display change: ESP32-P4 panel from 0.23.0

From 0.23.0 the panel is the 7-inch ESP32-P4 display board from Waveshare
(ESP32-P4-WIFI6-Touch-LCD-7B, 1024 x 600 pixels, MIPI DSI, ESP32-C6 for
Wi-Fi). Up to 0.22 it is the 7-inch ESP32-S3 display board from Waveshare
(ESP32-S3-Touch-LCD-7, 800 x 480 pixels).

- 0.22 is the last release line for the ESP32-S3 panel; its newest
  release is 0.22.1. An ESP32-S3 panel is offered 0.22.x patch releases
  only.
- 0.23.0 is the first release for the ESP32-P4 panel, a testing release.
  Its user interface is laid out for 1024 x 600; it is not the 800 x 480
  layout scaled up.
- The ESP32-P4 board needs chip revision 3.2 (ESP-IDF v6.1).
- Both panels use the same IOmcu, IO board and CAN link.
- On the ESP32-P4 board the heartbeat is IO28 and the rotary knob is IO30
  (SDA) and IO31 (SCL), all on the 12-pin header P3.

## Building

The host suite needs a C compiler, CMake and Python 3:

```bash
cmake -S test/host -B test/host/build -DCMAKE_BUILD_TYPE=Debug
cmake --build test/host/build
ctest --test-dir test/host/build --output-on-failure
```

The panel firmware needs ESP-IDF (Espressif Internet-of-Things Development
Framework) v6.1; the IOmcu firmware needs pico-sdk 2.0 or newer.
[Building](https://github.com/subtilitas/rcbench/wiki/Building) has the
toolchains, the commands and the CI gates.

## Nodes

A node is a separate board that talks to the panel over Bluetooth LE (Low
Energy, BLE) and runs on its own supply. The table lists every node the
documentation describes. [The node core](docs/Nodes-core.md) holds the code
the nodes share, [The display node's screen and the nodes' own settings](docs/Nodes-setup.md)
the settings every node keeps.

| Node | Board | Role | Page |
| --- | --- | --- | --- |
| <img src="hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="ESP32-C6-Zero board" width="96"><br>power node | [Waveshare ESP32-C6-Zero](https://www.waveshare.com/wiki/ESP32-C6-Zero) with a [MATEK I2C-INA-BM](https://www.mateksys.com/?portfolio=i2c-ina-bm) (INA228 board) | Measures the voltage, current and power of an ESC's power path and sends the readings to the panel. | [The sensor nodes](docs/Nodes.md) |
| <img src="hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="ESP32-C6-Zero board" width="96"><br>balance node | [Waveshare ESP32-C6-Zero](https://www.waveshare.com/wiki/ESP32-C6-Zero) with an ADXL335 or ADXL337 accelerometer and a TCRT5000 index sensor | Measures the vibration of a rotor and one index pulse per revolution and sends a balance report every 250ms. | [The balance node](docs/Nodes.md#the-balance-node), [Balancing](docs/Balance.md) |
| <img src="hardware/mechanical/renders/pcb/gy291_adxl345.png" alt="GY-291 ADXL345 breakout" width="96"><br>ADXL345 balance node | [Waveshare ESP32-C6-Zero](https://www.waveshare.com/wiki/ESP32-C6-Zero) with a GY-291 ADXL345 breakout | Measures the vibration without an index sensor: the amplitude at 1x, no phase. | [The ADXL345 balance node](docs/Nodes-adxl345.md) |
| <img src="hardware/mechanical/renders/pcb/es3c28p.png" alt="ES3C28P board" width="96"><br>display node | [LCDWIKI ES3C28P](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display) with a MATEK I2C-INA-BM | Is the power node with a 2.8" touch screen that shows voltage, current and power with their highest and lowest values. | [The display node](docs/Nodes.md#the-display-node), [The display node's screen and the nodes' own settings](docs/Nodes-setup.md) |
| <img src="hardware/mechanical/renders/pcb/esp32_s3_lcd_185.png" alt="ESP32-S3-Touch-LCD-1.85 board" width="96"><br>round node | [Waveshare ESP32-S3-Touch-LCD-1.85](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85), 360 × 360 pixel round display | Runs the power role (default) or the angle role, chosen in its own SETUP. | [The round node's screens](docs/Nodes-round.md) |
| <img src="hardware/mechanical/renders/pcb/esp32_s3_lcd_169.png" alt="ESP32-S3-Touch-LCD-1.69 board" width="96"><br>1.69 node | [Waveshare ESP32-S3-Touch-LCD-1.69](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69), 280 × 240 pixel display with rounded corners | Runs the angle role (default) or the power role, chosen in its own SETUP. The cell of the printed case, type 702030 (380mAh), stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards. | [The 1.69 node](docs/Nodes-ws169.md) |
| angle node | the round node or the 1.69 node in the angle role | Clamped flat to a control surface, sends the surface's angles about 2 axes in 0.01° steps every 20ms. | [The angle node on the panel](docs/Nodes-angle.md) |
| <img src="hardware/mechanical/renders/pcb/es3c28p.png" alt="ES3C28P board" width="96"><br>servo node(9x) | [LCDWIKI ES3C28P](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display) beside a project board with an RP2354B as its IOmcu | Adds 9 servo ports, S1 to S9, to the bench, with a servo rail switched from the panel. | [The servo node in the bench's screens](docs/RemoteServo.md), [The servo node's screen](docs/Nodes-servo.md) |
| <img src="hardware/mechanical/renders/pcb/core2350b.png" alt="Core2350B board" width="96"><br>servo node (Core2350B) | [LCDWIKI ES3C28P](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display) beside a [Waveshare Core2350B](https://www.waveshare.com/wiki/Core2350B0) as its IOmcu | Adds the same 9 servo ports, S1 to S9, to the bench. | [The servo node in the bench's screens](docs/RemoteServo.md), [The servo node's screen](docs/Nodes-servo.md) |
| <img src="hardware/mechanical/renders/parts/m5dial.png" alt="M5Stack Dial" width="96"><br>M5Stack Dial | [M5Stack Dial v1.1](https://docs.m5stack.com/en/core/M5Dial), 240 × 240 pixel round display; the Dial firmware also builds for the Guition JC3636K518C | Is a wireless knob for the panel; its display shows what the knob acts on. | [The M5Stack Dial](docs/Dial.md) |

## Contributing

[CONTRIBUTING.md](CONTRIBUTING.md) lists the rules and CI checks. Protocols
must be implemented from specifications, not from other implementations;
this is a licensing requirement. Test coverage must meet both the overall
minimum and the minimum for each file.

<!-- coverage:start -->
Host-suite line coverage of `shared/`, `protocols/` and the files of the node and rpbb firmware with a host test: **98%**. CI fails below 94% in total or below 85% in any file, and when this figure is more than 1 percentage point from the measurement. The table per file is in the summary of each CI run and in its `coverage` artifact.
<!-- coverage:end -->

Security and safety reports: [SECURITY.md](SECURITY.md).

## Licences and attributions

rcbench is MIT licensed: [LICENSE](LICENSE).

The hardware is licensed differently. Everything in `hardware/` and the
carrier board's pages ([Carrier](docs/Carrier.md),
[Build the carrier](docs/BuildCarrier.md)) are under CC BY-NC-SA 4.0
(Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International):
the board and pin documents, the part lists and sourcing, the component
research, the STEP and STL models, the KiCad symbols, footprints and 3D
shapes and the renders. They may be used,
changed and shared for non-commercial purposes, with credit and under the
same licence. Commercial use needs a separate licence from the copyright
holder. The terms are in [hardware/LICENSE](hardware/LICENSE). M5Stack's Dial mesh, the
two Dial STEP files fitted to it and the letter outlines printed on the
board models keep the MIT licence.

- **DejaVu Sans Mono.** The eight font tables under `shared/gfx/` are glyph
  bitmaps rendered from DejaVu Sans Mono by `tools/gen_font.py`, under the
  Bitstream Vera Fonts Copyright ([NOTICE](NOTICE)). No font file is
  redistributed.
- **Protocols** are implemented from published specifications; the
  programming protocol of KST and Chaservo servos, which has none, from wire
  captures of hardware the project owns. Permissive
  reference code (PX4's receiver decoders under BSD (Berkeley Software
  Distribution); MIT reference code for SRXL2, JETI EX Bus, DShot and DroneCAN)
  was read for confirmation only.
- **Design references:** ArduPilot's IOMCU (the two-processor split and the
  watchdog ratio); YGE's OpenYGE material, from which the
  [specification](https://github.com/subtilitas/rcbench/wiki/OpenYGE) is
  written; the published protocols and configurators of BLHeli, AM32, ESCape32,
  VESC and Hitec.
- **Third-party code in the tree: none.** `test/host/greatest.h` is a test
  harness written for this project; it is not the `greatest` library.

## Legal notice and disclaimer

### Trademark notice

KST, CHASERVO and Hitec and their logos are trademarks or registered
trademarks of their respective manufacturers. The names are used in this
project in a purely descriptive way, to document compatibility with the
respective servos. This project is not affiliated with the named
manufacturers and is neither supported nor sponsored by them.

Every other name of a maker, product, protocol or firmware in this
repository is a name or trademark of its owner. Each appears only to
describe compatibility, to identify a part, to credit the source of a font
or to name a design or protocol reference. This covers:

- the servo makers and brands Futaba, Feetech and Dynamixel;
- the ESC (electronic speed controller) makers YGE, Kontronik, Hobbywing,
  Hacker, Jeti, Castle Creations, Graupner, Multiplex and Spektrum;
- the protocol and firmware names OpenYGE, S.BUS, S.BUS2, JETI EX Bus, SRXL2,
  DShot, KISS, BLHeli_S, BLHeli_32, AM32, ESCape32 and VESC;
- the board, module and component makers Waveshare, Raspberry Pi, Espressif,
  WeAct, Osoyoo, Matek, DAOKAI, GERUI, LCDWIKI, Hosyond, WitMotion and Texas
  Instruments;
- the distributors Digi-Key, LCSC and JLCPCB;
- every other maker, product, protocol and firmware name in this repository.
  The section "Trademarks" of [NOTICE](NOTICE) has the list.

This project is not connected with any of the owners and is neither supported
nor sponsored by any of them.

### Disclaimer

rcbench is open-source software and hardware for self-build. Use, replication
and the programming of servos are at one's own risk. To the extent permitted
by law, the author accepts no liability for:

- damage to servos, for example from a wrong voltage, timing errors or
  corrupted settings data in the servo,
- damage to computers, microcontrollers or other connected hardware,
- injury or damage that results from operating the hardware.

The licence terms are in [LICENSE](LICENSE); for the hardware in
[hardware/LICENSE](hardware/LICENSE).
