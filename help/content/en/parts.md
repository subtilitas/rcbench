---
screen: none
title: What belongs to the bench
order: 1
---

# What belongs to the bench

rcbench is a test bench for motors, ESCs (electronic speed controllers) and servos. It needs two boards; every other part adds a function. The [configurator](https://subtilitas.github.io/rcbench/) turns the functions you choose into a parts list and a wiring diagram.

## What every bench has

| Part | What it does |
|---|---|
| Panel | the 7-inch touch display Waveshare ESP32-P4-WIFI6-Touch-LCD-7B: the screens, the settings, the SD (Secure Digital) card and Wi-Fi |
| IOmcu (input/output microcontroller) | the Waveshare RP2350-CAN: drives the servos and ESCs, measures, and switches the outputs off when the panel's heartbeat stops |
| Four wires between them | CAN H, CAN L and GND of the CAN (Controller Area Network) bus, and the heartbeat line |

## What you can add

| Part | What it adds |
|---|---|
| Stop button | a button beside the panel's STOP, in the heartbeat line: a press or a broken cable stops the outputs ([The band](band.md)) |
| PD mini | the programmable supply for servos, ESCs and receivers ([Supply](supply.md)) |
| rbmod carrier | a board for the IOmcu with fixed plugs in place of free wiring ([Layout](layout.md)) |
| INA228, INA3221 | voltage and current of the ESC and of the servo supplies ([Sensors](setup-sensors.md)) |
| Rotary knob | the throttle and the servo position by hand |
| M5Stack Dial | the same without a wire ([Wireless](setup-wireless.md#the-dial)) |
| IMU (inertial measurement unit) | the angle of a rudder or a control surface ([Wireless](setup-wireless.md)) |
| Label printer | servo labels ([Servo settings](servo-settings.md)) |

## The wireless nodes

A node is a board of its own with its own supply. It talks to the panel over Bluetooth LE (Low Energy) and is bound on [Wireless](setup-wireless.md).

| Node | What it does |
|---|---|
| Power node | measures voltage, current and power in the ESC's supply lead |
| Display node | a power node with a touch screen |
| Balance node | measures the vibration of a rotor ([Balance](balance.md)) |
| Angle node | measures the angle of a control surface; the round node and the 1.69 node take this role or that of a power node |
| Servo node | adds 9 servo ports with a rail of their own ([Servo node](servo_node.md)) |

## The web pages

They run in the browser. Files you open in the log viewer stay on your computer.

| Page | What you do there |
|---|---|
| [Configurator](https://subtilitas.github.io/rcbench/) | choose the functions; get the parts list, the wiring diagram and the pin table |
| [Try RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/) | use the panel without any hardware, on an example bench |
| [Web flasher](https://subtilitas.github.io/rcbench/flash/) | write the firmware to the panel, the IOmcu, the Dial and the nodes; needs Chrome or Edge on a desktop computer |
| [Log viewer](https://subtilitas.github.io/rcbench/logs/) | plot, measure and compare the files the bench wrote ([Logs](logs.md)) |
| [Inlay creator](https://subtilitas.github.io/rcbench/inlay/) | design the inlay of a transport box |
| [Models from users](https://subtilitas.github.io/rcbench/contributions/) | download cases and parts to print |

## Where to start

- Build a bench: write the firmware with the [web flasher](https://subtilitas.github.io/rcbench/flash/). The [quick start](https://github.com/subtilitas/rcbench/wiki/FirstRun#quick-start) goes from the parts to the menu without an instrument, also with release files and `sha256sum` in place of the browser.
- Use a bench: the [menu](overview.md) leads to every screen, and [the band](band.md) explains SAFE, ARMED and STOP.
- Order boards: the [configurator](https://subtilitas.github.io/rcbench/) lists every part of your setup with a manufacturer page or a web search.
