---
screen: none
title: Problems and solutions
order: 90
---

# Problems and solutions

Each entry starts with what you see, then gives the cause and the steps to take. Your first start does not work? Look under [The first five](#the-first-five). After them the sections follow the order in which a builder meets them. Texts in `code` are the panel's own. An error on the panel ends with its number here, for example `Problem 12`: search the page for it. An error without a number is found by its text.

The IOmcu (input/output microcontroller) is the RP2350-CAN module. The rbmod carrier is the board that holds this module ([The rbmod carrier](https://github.com/subtilitas/rcbench/wiki/Carrier)).

If your problem is not here, open an [issue](https://github.com/subtilitas/rcbench/issues). Name the board, the firmware versions of the panel and the IOmcu, the steps and the exact text on the screen. SETUP > PANEL > About rcbench shows the versions.

## The first five

### Nothing moves at the servo port (J2)

Problem 106

**What you see:** the servo is plugged into the servo port, the left one of the two connectors. You hold ARM (switch on), and it stands still.

**Why:** the servo port has no voltage, its place is not assigned, or another connector is chosen on the panel.

**What to do:**

1. Check the plug: far left in the servo port, the signal wire (orange, yellow or white) on top. Only on the older carrier V1 it is at the bottom.
2. Enable the supply unit: tap SUPPLY on the start page, then OPTIONS. Set PD mini to ON and tap SAVE.
3. Assign the place: tap SETUP on the start page, then OUTPUTS. Choose SERVO PWM and tap J2-1.
4. Tap SERVO on the start page, then LIVE. PORT at the top right has to read J2-1. If it does not, tap it and choose `J2 SERVO OUTPUTS`.
5. Hold ARM for 2s. The top then reads ARMED (switched on) in red. Drag the drawn servo horn.

**More:** with pictures: [Connect and test a servo](https://github.com/subtilitas/rcbench/wiki/FirstServo#set-up). In detail: [A servo on J2](#a-servo-on-j2-of-the-rbmod-carrier-does-not-move)

### Nothing moves at the programming port (J1)

Problem 107

**What you see:** the servo is plugged into the programming port, the right one of the two connectors, and stands still.

**Why:** the programming port is there to change the settings in the servo, and it has no voltage until you connect.

**What to do:**

1. To move the servo, plug it into the servo port (J2) on the left of it: [Connect and test a servo](https://github.com/subtilitas/rcbench/wiki/FirstServo).
2. To change its settings, tap SERVO on the start page, then KST or HITEC. PORT has to name the place of your servo, J1-1 is the far left one.
3. Hold CONNECT for 2s. The panel then reads the servo.

**More:** [A servo on J1 has no power](#a-servo-on-j1-has-no-power), [A servo on J1 has power and does not move](#a-servo-on-j1-has-power-and-does-not-move)

### The panel stays dark

Problem 108

**What you see:** the charger is plugged in, and the panel shows nothing.

**Why:** the panel gets no voltage, or its software is missing.

**What to do:**

1. Plug the USB-C charger into the wall socket and its cable fully into RCbench. Try another wall socket and another USB-C cable.
2. Unplug the USB-C cable and open the case. Check the cable from the connector J7 of the carrier to the panel.
3. Pull this cable off the panel and plug the USB-C charger in again. Between 5V and GND of the plug there have to be 5V. Then unplug the charger and put the cable back.
4. Check the small switch ON OFF on the rear side of the panel. It has to stand at ON, also when it is to be cut off.
5. If the 5V are there, install the software on the panel again: [Load the software](https://github.com/subtilitas/rcbench/wiki/BuildBench#5-load-the-software).

**More:** [The first start](https://github.com/subtilitas/rcbench/wiki/FirstRun) shows what appears when all is well. [First power](https://github.com/subtilitas/rcbench/wiki/BuildCarrier#first-power) has the values to measure.

### `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`

Problem 9

**What you see:** this line in red at the bottom of the panel, or a servo at the programming port (J1) that does not answer CONNECT.

**Why:** RCbench gets 5V in place of 15V, because the charger, its cable or the extension in the case does not pass the 15V on.

**What to do:**

1. Unplug the USB-C cable from RCbench.
2. Use a USB-C PD (Power Delivery) charger of at least 45W. Its print has to name 15V and 3A.
3. Open the case. On the USB-C board the DIP switch has to stand at 15V: 1 off, 2 off, 3 on.
4. Plug the charger directly into the USB-C board, without the extension of the case. If the 15V come then, replace the extension by one that is compatible with USB 3.1 or 3.2.

**Limit:** the line needs a PD mini that is switched on in the settings and answers. Without one there is no warning from the input.

**More:** the USB-C board is M6, the USB-C trigger of the rbmod carrier. PD agrees on the voltage over the CC (Configuration Channel) line of the cable; an extension in a case did not forward all signals. With 5V at the input the converter of the programming port has too little for its own 5V: [The input supply](https://github.com/subtilitas/rcbench/wiki/Carrier#the-input-supply)

### The display does not fit into the bench case

Problem 1

**What you see:** the glass of the panel meets the edge of the case before the panel sits flat.

**Why:** the case is drawn without play, so the panel goes in tilted only, and the small switch ON OFF on its rear side hits the wall.

**What to do:** do not press on a corner of the glass. [The picture](https://github.com/subtilitas/rcbench/blob/main/docs/img/build-panel-in.png) shows the way.

1. Set the small switch ON OFF to ON and cut it off with a side cutter.
2. Hold the panel tilted, about 30 degrees. Put the long side with the ribbon cables into the recess in the rim first, at the wall with the STOP button.
3. Lower the other side and press it in.

**More:** [Put in the panel](https://github.com/subtilitas/rcbench/wiki/BuildCarrier#put-in-the-panel). The glass sits about 0.5mm off center to the screw holes of its board: [The bench enclosure's display](https://github.com/subtilitas/rcbench/blob/main/hardware/mechanical/README.md#the-bench-enclosures-display)

## Building and power

### The soldering iron does not reach the pins of the module on the carrier

Problem 2

**What you see:** the JST PH connectors stand beside a pin row of the RP2350-CAN module and are in the way of the iron.

**Why:** the connectors were soldered before the module.

**What to do:**

1. Solder the RP2350-CAN module first.
2. Solder the JST PH connectors after it.

### A parts list names a capacitor of 25V 1500µF, and the carrier has no place for it

Problem 3

**What you see:** a filter capacitor is left over after the build.

**Why:** some older parts lists name it. The rbmod carrier does not use it. A capacitor of this size on the supply input stops USB-C PD (Power Delivery) from agreeing on 15V.

**What to do:** leave it out. Remove it if it is fitted on the input.

### The large holes of the INA3221 board and of the USB-C trigger need a wire

Problem 4

**What you see:** two groups of holes on the rbmod carrier are too large for a pin header.

**Why:** the bench's supply current and the current of the servos flow through them.

**What to do:** use stranded wire of 1mm² to 1.5mm².

### The bench case has an XT60 socket beside the USB-C input

Problem 5

**What you see:** two power connectors on the bottom wall of the case.

**Why:** only USB-C is an input. The XT60 socket carries the output of the PD mini, the bench's programmable supply.

**What to do:**

1. Supply the bench through USB-C.
2. Use the XT60 socket to power an ESC (electronic speed controller) while its settings are programmed, or as a small bench supply.
3. Do not connect a battery or a supply to the XT60 socket.

### Two GND wires lead from the panel to the IOmcu

Problem 6

**What you see:** the CAN cable and the heartbeat cable each hold a GND wire.

**Why:** each cable carries its own return beside its signals. Both wires are the same net.

**What to do:** fit both. One of them is enough for the function.

### A meter shows a connection between pins of the carrier

Problem 7

**What you see:** the meter beeps or reads a low resistance on a carrier without power.

**Why:** these readings are normal on the rbmod carrier:

| Between | Reading |
|---|---|
| J7 pin 1 and pin 2 | connected: both +5V |
| J7 pin 3 and pin 4 | connected: both GND |
| J9 pin 1 and pin 2 | connected: both the input of the phase tap |
| J4 pin 1 (+3.3V) and pin 4 (GND) | about 1.9kΩ, about 500Ω with the leads reversed |

**What to do:** compare your reading with the table. A direct connection between J4 pin 1 and pin 4, or between J7 pin 1 and pin 3, is a short: look for a solder bridge before you connect power.

### A meter shows about 225kΩ between VCC\_PDMINI and VIN3+ of the INA3221

Problem 8

**What you see:** channels 1 and 2 read a direct connection, channel 3 does not.

**Why:** this is as designed. Channels 1 and 2 measure the servo rails, which the PD mini feeds. Channel 3 measures the 5V of the programming ports, which has its own converter, M7.

**What to do:** measure VIN3+ against the output of M7. This is a direct connection. The leads of a meter read 0.1Ω to 0.2Ω by themselves.

**More:** [The current monitor](https://github.com/subtilitas/rcbench/wiki/Carrier#the-current-monitor)

### The alert band names the 4S pack that feeds the bench

Problem 105

**What you see:** a line in the alert band names the pack or the input voltage, and a red chip PACK LOW or NOT 4S stands on the band.

**Why:** SETUP > PANEL > 4S LiPo watch is ON, and the PD mini reads the bench's USB-C input at 12.0V or less, over 17.0V, or not at all. 12.0V is 3.00V a cell. The watch switches nothing off, and the bench goes on drawing from the pack.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `Pack at 11.9V, 2.97V a cell: too low. Unplug the pack.` | The pack has had 3.00V a cell or less for 3s. End what runs, unplug the pack and charge it. |
| `Input 9.9V: no 4S pack, or one discharged too far. Unplug the pack.` | The input is under 2.50V a cell. Unplug the pack and count its cells. A 4S pack at this voltage is discharged too far. |
| `Input 20.0V: too high for a 4S pack. Unplug it, a full one has 16.8V.` | The input is over 17.0V. A pack of 5 cells or a charger set to 20V reads so. Unplug it. |
| `4S pack not watched: no reading from the PD mini. Check the PD mini on SUPPLY.` | No reading for 10s. Switch the PD mini on in SUPPLY's OPTIONS and check its wires. With the 15V charger, switch the watch OFF. |

**Limit:** the watch reads the voltage of the whole pack, not of single cells, and does not disconnect it.

**More:** [A 4S LiPo as the input](https://github.com/subtilitas/rcbench/wiki/Carrier#a-4s-lipo-as-the-input)

### `NOT ANSWERING` or `SIMULATED: SWITCH ON IN PD MINI` on SUPPLY

Problem 10

**What you see:** SUPPLY's header shows one of these texts, or `PD MINI NO PINS`. RECEIVER shows `PD MINI NOT ANSWERING` or `NO PD MINI SET UP`.

**Why:** the PD mini is OFF in the settings (the default), its pins are not set, its two signal wires are swapped, or the baud rates differ.

**What to do:**

1. Open SUPPLY > OPTIONS and scroll to PD MINI.
2. Set PD mini to ON.
3. Set PD mini TX to the IOmcu pin that is wired to the module's DM, and PD mini RX to the pin at its DP. On the rbmod carrier both are fixed: TX GPIO 7, RX GPIO 6.
4. Set PD mini baud to AUTO.
5. Tap SAVE.

**Check:** SUPPLY's header reads `ONLINE` and the baud rate. The output is OFF after every start; this is the normal state.

**More:** [The PD mini's rows](https://github.com/subtilitas/rcbench/wiki/Screens-bench#the-pd-minis-rows)

### The output voltage of the PD mini does not go higher

Problem 11

**What you see:** with a 5V input the set point ends at 4.3V.

**Why:** the PD mini only steps the voltage down. Its output stays at least 0.7V under its input.

**What to do:** feed the PD mini from a USB-C PD source with a higher voltage.

**More:** [Supply](https://github.com/subtilitas/rcbench/wiki/Screens-bench#supply)

## First start

### Which file belongs to my board

Problem 12

**What you see:** a release holds several files for the IOmcu.

**Why:** the pins of the boards differ, so each board has its own image.

**What to do:** take the file for your board. It is for the first load over USB.

| Board | File | In the archive |
|---|---|---|
| RP2350-CAN module wired by hand | `rcbench-iomcu-install.uf2` | `rcbench-iomcu-vX.Y.Z.zip` |
| the same module on the rbmod carrier | `rcbench-iomcu-rbmod-install.uf2` | `rcbench-iomcu-rbmod-vX.Y.Z.zip` |
| Servo node(9x) | `rcbench-iomcu-rsn9-install.uf2` | `rcbench-iomcu-rsn9-vX.Y.Z.zip` |
| panel | `rcbench-panel-merged.bin` | `rcbench-panel-p4-vX.Y.Z.zip` |

**More:** [First run: From the release assets](https://github.com/subtilitas/rcbench/wiki/FirstRun#from-the-release-assets)

### The web flasher says that the browser has no Web Serial or no WebUSB

Problem 13

**What you see:** `This browser cannot put software on a board.`, and under Technical details `This browser has neither Web Serial nor WebUSB.` Or a task is greyed and names one of the two.

**Why:** the web flasher writes through these two interfaces. It works in Chrome or Edge on a desktop computer.

**What to do:** open the page in Chrome or Edge, or flash without a browser:

1. IOmcu: plug its USB cable in fully. Hold BOOT, press and release RESET, release BOOT. The module shows the drive `RP2350`.
2. Copy the install file for your board onto the drive.
3. Panel: write `rcbench-panel-merged.bin` with `esptool.py`. The command is in [First run](https://github.com/subtilitas/rcbench/wiki/FirstRun#from-the-release-assets).

### The drive `RP2350` disappears after the copy

Problem 14

**What you see:** the drive closes as soon as the file is copied. Some computers report a removed drive.

**Why:** this is the normal end of the load. The module restarts into its new image.

**What to do:** nothing more. To check, open the IOmcu's USB port in a serial terminal: it prints `rcbench-iomcu: running from slot A` every 3s.

**More:** [The IOmcu's partition table](https://github.com/subtilitas/rcbench/wiki/FirstRun#the-iomcus-partition-table)

### On the rbmod carrier the pins can be edited, or PD mini TX and RX read -1

Problem 15

**What you see:** SETUP has no tile LAYOUT, and OUTPUTS shows a board in place of the cells J2-1 to J2-4. The panel asks `IS THE MODULE ON THE RBMOD CARRIER?`. It can also show `IOmcu has the generic image on the rbmod carrier. Install rcbench-iomcu-rbmod on UPDATES.`

**Why:** the IOmcu runs `rcbench-iomcu`, the image for a module wired by hand. With the carrier's image the pins are fixed.

**What to do:** answer YES, without opening the case:

1. If the question is not on the screen, open SETUP > IOMCU and tap ASK AGAIN under RBMOD CARRIER. It takes a tap while the bench is SAFE and idle.
2. YES opens UPDATES. Hold the control of step 2 IOMCU for 2s. If step 1 PANEL is open, SKIP THIS STEP leads to step 2.
3. After the restart SETUP has the tile LAYOUT.

**Limit:** without RBMOD CARRIER on SETUP > IOMCU the panel cannot ask: no IOmcu answers, or it takes no update over CAN. Load `rcbench-iomcu-rbmod-install.uf2` over USB.

**More:** [The generic image on the carrier](https://github.com/subtilitas/rcbench/wiki/Carrier#the-generic-image-on-the-carrier)

### The panel's settings are gone after flashing over USB

Problem 16

**What you see:** the panel starts with its default settings, and the nodes are not bound.

**Why:** `rcbench-panel-merged.bin` written at 0x0 also covers the part of the flash that holds the settings.

**What to do:**

1. If the card holds a backup, open SETUP > SD CARD > Load settings.
2. Next time use the web flasher. It keeps the settings unless "Keep settings" is cleared under Advanced. With `esptool.py` use `@flash_args`.
3. Before you flash, tap SETUP > SD CARD > Save settings. An update over Wi-Fi keeps the settings.

**More:** [The settings backup](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sd-card-the-settings-backup)

### The IOmcu is found at one start and not at the next

Problem 17

**What you see:** `NO IOMCU` at some starts, with the same wiring.

**Why:** the supply can be too weak. On a computer's USB port or a thin cable the voltage drops while the panel starts.

**What to do:**

1. On a bench wired by hand, use a charger of at least 3A at 5V and a short cable for the panel.
2. On the rbmod carrier, set the USB-C trigger to 15V and use a USB-C PD charger of at least 45W that offers 15V at 3A.
3. If the start still differs, follow [`NO IOMCU` before the menu](#no-iomcu-before-the-menu).

### `INA3221 does not answer at 0x40, but one does at 0x41. Set that address on SENSORS.`

Problem 18

**What you see:** this line in the alert band, sometimes only at some starts.

**Why:** the four A0 solder bridges of the DAOKAI module are open as shipped. Its address then changes between 0x40 and 0x41.

**What to do:** close the A0 bridge to GND on the module. The address is then 0x40.

**More:** [Current monitors](https://github.com/subtilitas/rcbench/wiki/FirstRun#8-current-monitors-ina228-ina3221)

### A tile of the menu reads `SIMULATED`

Problem 19

**What you see:** the mark stands on the tile although parts are connected.

**Why:** the source of that screen's values is not set up. For MOTOR & ESC this is the current sensor, not the ESC. With no IOmcu on the link, MOTOR & ESC, SERVO and RECEIVER are marked too.

**What to do:** set up the source:

| Tile | Source |
|---|---|
| MOTOR & ESC | INA228 ON under SETUP > SENSORS, or under SETUP > WIRELESS a bound power node with Power node ON and INA228 source NODE |
| SUPPLY | PD mini ON on SUPPLY > OPTIONS, under PD MINI |
| BALANCE | Balance node ON and a node bound under SETUP > WIRELESS |
| RECEIVER | a release newer than `v0.24.1-rc6` on panel and IOmcu, with the RP2350-CAN module |

**More:** [The SIMULATED mark](https://subtilitas.github.io/rcbench/help/overview.html)

## Link to the IOmcu

### `NO IOMCU` before the menu

Problem 20

**What you see:** an amber bar with `NO IOMCU` and `No IOmcu answered.` TAP TO CONTINUE leads to the menu in simulation.

**Why:** no IOmcu answers on the CAN (Controller Area Network) bus. It has no power, holds no rcbench image, or the wires do not reach it.

**What to do:**

1. With both boards off, measure between CAN H and CAN L. About 60Ω is right. 120Ω means that one termination is missing.
2. Check CAN H to CAN H, CAN L to CAN L and GND to GND. Pin 1 of the panel's header H11 is 5V, not a signal.
3. Open the IOmcu's USB port in a serial terminal. It prints a report every 3s. On the rbmod carrier the module's USB socket and the carrier's +5V are one net: disconnect the carrier's own supply first.
4. Read the report:

| The IOmcu's console | Meaning |
|---|---|
| no lines, or no serial port | no image runs: load the install file again ([Which file belongs to my board](#which-file-belongs-to-my-board)) |
| `CAN did not answer on SPI` | the CAN controller on the module does not answer: not a fault of the bus wires |
| `rcbench-iomcu: CAN up`, `requests served` stands at 0 | nothing arrives: check the three wires |
| `rcbench-iomcu: CAN up`, `requests served` climbs | requests arrive and the answers do not get back |

**More:** [Bringing up the link](https://github.com/subtilitas/rcbench/wiki/Bringup#iomcu)

### A red screen with test frames before the menu

Problem 21

**What you see:** `No test frames returned.`, `Test frames returned with changed data.`, `Some test frames were lost.` or `Test frames lost without a bus error. Test again.`

**Why:** at every start the panel sends test frames over the CAN bus. They did not come back, or came back changed.

**What to do:**

1. Follow the list on the screen from the top.
2. Restart the panel. The test runs again.
3. To look at the menu meanwhile, hold HOLD 2s TO ACKNOWLEDGE. The bench runs in simulation and drives no output.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `No test frames returned.`

Problem 22

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `No test frames returned.` WHAT THIS MEANS reads `No response on the bus. The two boards cannot communicate.`

**Why:** no frame of the start-up test crossed the bus. The IOmcu has no power or runs another release, CANH and CANL are crossed, or a terminator is missing.

**What to do:** check in the order of the list on the screen.

1. Read the IOmcu's USB console: it prints CAN up.
2. Connect CANH to CANH and CANL to CANL. Do not cross them.
3. Both boards must use firmware from the same release.
4. With the bench off, measure about 60Ω between CANH and CANL. A reading of 120Ω means one terminator is missing.
5. Restart the panel. The test runs again at every start-up.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Test frames returned with changed data.`

Problem 23

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `Test frames returned with changed data.` WHAT THIS MEANS reads `Frames arrive with changed data. Check the wiring and bit timing.`

**Why:** frames cross the bus and arrive wrong. A missing terminator reflects them, and the sample point or the bit timing of the two ends can differ.

**What to do:** check in the order of the list on the screen.

1. With the bench off, expect about 60Ω between CANH and CANL.
2. A reading of 120Ω means one terminator is missing.
3. Keep the branch to each board under 30cm.
4. Twist CANH and CANL together. Keep them away from motor wires.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Some test frames were lost.`

Problem 24

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `Some test frames were lost.` WHAT THIS MEANS reads `Some frames are lost, and the bus reports errors.`

**Why:** the bus is marginal. Frames lost with bus errors were corrupted on the wire: by the termination, the timing or the length.

**What to do:** check in the order of the list on the screen.

1. With the bench off, check for about 60Ω between CANH and CANL.
2. Keep the total bus below 5m and each branch below 30cm.
3. Twist CANH and CANL together. Keep them away from motor wires.
4. Check that every connector is fully seated.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Test frames lost without a bus error. Test again.`

Problem 25

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `Test frames lost without a bus error. Test again.` WHAT THIS MEANS reads `Frames arrived intact, then were discarded unread. Not a wiring fault.`

**Why:** the frames arrived intact on the wire, and the panel did not read them in time: a receive buffer overran. The wiring is not the cause.

**What to do:** report it with the numbers.

1. Restart the panel. The test runs again at every start-up.
2. If it returns, take a photo of the numbers on the right of the screen and report the fault.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Panel disconnected from the bus.` or `Panel is reconnecting.`

Problem 26

**What you see:** the bus-fault screen opens when a link that worked has been lost for 4s. The bar reads `LINK LOST`, the heading `Panel disconnected from the bus.` or `Panel is reconnecting.` WHAT THIS MEANS reads `Too many frames were not confirmed. The controller stopped sending.` or `The controller is waiting for the bus to be quiet before reconnecting. Wait 3s.` The screen stays closed while the bench is ARMED; the alert band reports the lost link then.

**Why:** too many frames were not confirmed, so the panel's CAN controller stopped sending. It waits for the bus to be quiet before it reconnects. A missing confirmation has several causes, among them an IOmcu that lost its power and a cable that came off.

**What to do:** wait. The panel reconnects by itself.

1. Wait 3s. The panel tries to reconnect once a second.
2. If the connection returns on its own, this is not a defect.
3. If the problem remains, take a photo of this screen and report it. Check the IOmcu's power and the CAN wires as under [`NO IOMCU` before the menu](#no-iomcu-before-the-menu).

**More:** [Bus off](https://github.com/subtilitas/rcbench/wiki/Link#bus-off)

### `The link stopped responding.`

Problem 27

**What you see:** the bus-fault screen with the bar `LINK LOST` and the heading `The link stopped responding.` WHAT THIS MEANS reads `The controller is connected to the bus, but no device confirms its frames.` The right column reads `running`.

**Why:** the panel's CAN controller is on the bus, and no device confirms its frames. The IOmcu is off or the wires do not reach it.

**What to do:** check in the order of the list on the screen.

1. Check the IOmcu's power LED. Is it still powered?
2. Check that every connector is fully seated.
3. If both are OK, take a photo of this screen.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `The panel's CAN controller has stopped.` or `Cannot read the controller's state.`

Problem 28

**What you see:** the bus-fault screen with the bar `LINK LOST` and one of these headings. WHAT THIS MEANS reads `The controller stopped and was not restarted. This is a fault in the panel.` or `The driver is not running. No data can be sent.`

**Why:** the controller stopped and was not restarted, or its driver is not running, so no data can be sent. This is a fault in the panel's firmware, not in the connected bench hardware.

**What to do:** report it.

1. Take a photo of this screen and report the fault.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `ARM refused: IOmcu gets no heartbeat.`

Problem 29

**What you see:** the line ends with `Check wire IO28 to GPIO 3 or stop button (FAULT 10).` With the setting for a stop button it reads `ARM refused: HWSTOP. Release the stop button or check its wire, IO28 to GPIO 3.`

**Why:** the IOmcu sees no edges on the heartbeat wire. The wire is open, or a stop button in it is pressed.

**What to do:**

1. Release the stop button.
2. Check the wire from IO28 on the panel's header P3 to GPIO 3 of the IOmcu. On the rbmod carrier GPIO 3 is on J3.
3. Hold ARM again.

**More:** [The heartbeat wire](https://github.com/subtilitas/rcbench/wiki/FirstRun#3-the-heartbeat-wire)

### `The supply stays off: the IOmcu is still stopped from before. Press STOP, then hold it 2s.`

Problem 30

**What you see:** the band shows `FAULT 01`, and the supply does not switch on. For the 5V of the programming ports the line begins `PROG 5V stays off: the IOmcu is still stopped from before.`

**Why:** the link was silent for 200ms, for example while the panel restarted. The IOmcu holds its failsafe until it is cleared. The 2s hold of the ON clears it, but only with the bench SAFE, FAULT 01 as the only fault and no programming port held.

**What to do:**

1. Press STOP. The bench stays SAFE, and no output switches on.
2. Hold STOP for 2s. The reset clears the failsafe.
3. Hold the ON again for 2s. A restart is not needed.

**More:** [Failure behaviour](https://github.com/subtilitas/rcbench/wiki/Link#failure-behaviour)

### `The supply stays off: no heartbeat (FAULT 10). Check stop button and heartbeat wire.`

Problem 31

**What you see:** the band shows `FAULT 10`, and the supply does not switch on. For the 5V of the programming ports the line reads `PROG 5V stays off: the IOmcu gets no heartbeat. Check stop button and heartbeat wire.` With Hardware stop ON the band shows HWSTOP, and the line reads `The supply stays off: HWSTOP. Release the stop button or check its wire.`

**Why:** the IOmcu sees no edges on the heartbeat wire. The wire is open, or a stop button in it is pressed. STOP on the panel does not clear this.

**What to do:**

1. Release the stop button.
2. Check the wire from IO28 on the panel's header P3 to GPIO 3 of the IOmcu.
3. Hold the ON again for 2s.

**More:** [The heartbeat wire](https://github.com/subtilitas/rcbench/wiki/FirstRun#3-the-heartbeat-wire)

### `Panel and IOmcu have firmware that does not fit, ARMED is blocked. Update on UPDATES.`

Problem 32

**What you see:** this line in the alert band. The splash marks the IOmcu step failed beside the version the IOmcu reported.

**Why:** the IOmcu reports another major version of the link protocol than the panel. The panel treats it as absent: the link stays down, no write reaches the IOmcu and its outputs stay off.

**What to do:** bring both boards to one release.

1. Open UPDATES.
2. Update the IOmcu or the panel, so that both run firmware of one release. If no update starts over CAN, load the install file over USB ([Which file belongs to my board](#which-file-belongs-to-my-board)).

**More:** [Protocol](https://github.com/subtilitas/rcbench/wiki/Link#protocol)

### `THE IOMCU HUNG AND RESTARTED ITSELF. HOLD ARM TO GO ON; REPORT IT IF IT RETURNS`

Problem 33

**What you see:** this line in the alert band, with `FAULT 80` in the band.

**Why:** the IOmcu's watchdog restarted it after its main loop stood still for 500ms. Its outputs are off. The bench is SAFE and the supply's output is off. The IOmcu's console prints `reset LOOP_WATCHDOG`.

**What to do:** hold ARM to go on.

1. Hold ARM for 2s. The fault goes with the next ARM, with ARM + START's FAILSAFE CLEAR or with STOP's reset.
2. If it returns, report it with the version of the IOmcu.

**More:** [IOmcu loop watchdog](https://github.com/subtilitas/rcbench/wiki/Safety#iomcu-loop-watchdog)

## STOP and safety stops

### `STOP is latched: hold STOP 2s to reset it.`

Problem 34

**What you see:** ARM, OUTPUT ON, PROG 5V ON or the start of a test is refused with this line. STOP stays red in a light frame and the arm chip reads STOP in place of SAFE or ARMED.

**Why:** a STOP latches: it stays when the finger lifts, when the screen changes and when the link comes back. An ARM does not clear it.

**What to do:** reset the STOP.

1. Hold STOP for 2s on one unbroken contact. The fill fades from red to the colour of the frame.
2. Hold ARM, OUTPUT ON or PROG 5V ON for 2s again. The bench stays SAFE after the reset.

**Limit:** the IOmcu must report all outputs off within 2s, and no second touch may break the hold ([STOP not reset](#stop-not-reset-after-the-hold)).

**More:** [STOP: stop and reset](https://github.com/subtilitas/rcbench/wiki/Stop)

### STOP not reset after the hold

Problem 35

**What you see:** the band reads `STOP not reset: the IOmcu did not report all outputs off in 2s. Hold STOP 2s again.` or `STOP not reset: a second touch or a touch dropout broke the hold. Hold STOP 2s again.`

**Why:** the first line: the IOmcu did not read all outputs off within 2000ms, so the latch stands and the heartbeat stays withheld. The second line: a second contact, a lost touch or a touch controller that did not answer for 100ms broke the hold.

**What to do:** hold STOP again.

1. Hold STOP for 2s on one contact. Keep every other finger off the screen.
2. If the first line returns, check that the supply output and the PROG 5V are off and the link is up.

**More:** [STOP: stop and reset](https://github.com/subtilitas/rcbench/wiki/Stop)

### `The screen stood still for 1s, so all is off. Hold ARM to go on; report it if it returns.`

Problem 36

**What you see:** this line in the alert band after the screen drew again.

**Why:** the render loop did not move for 1000ms while the bench was ARMED, while the supply output was on, or while a run on a servo node was under way. The bench stopped itself as STOP does: the heartbeat dropped and the outputs switched off.

**What to do:** hold ARM to go on.

1. Hold ARM for 2s. A loop that recovers arms nothing and switches nothing on.
2. If it returns, report it.

**More:** [Render-loop watchdog](https://github.com/subtilitas/rcbench/wiki/Safety#render-loop-watchdog)

### `The touchscreen does not answer, ARMED is blocked. Switch the panel off and on.`

Problem 37

**What you see:** this line in the alert band after the start screen. It has no x.

**Why:** the touch controller did not answer at the start. The alert stays until a restart because no touch is there to tap with. The bench starts SAFE and cannot switch to ARMED.

**What to do:** restart the panel.

1. Switch the panel off and on.

**More:** [The alert band](https://github.com/subtilitas/rcbench/wiki/Screens#the-alert-band)

### The panel restarted after a fault, or after its supply voltage dropped

Problem 38

**What you see:** after the start screen the alert band reads `The panel restarted after a fault of its firmware. Report it (PANIC).` or `The panel restarted: its supply voltage dropped (BROWNOUT). Check cable and supply.`

**Why:** the panel's last reset was a fault of its firmware (PANIC, INT\_WATCHDOG, TASK\_WATCHDOG, WATCHDOG or CPU\_LOCKUP) or a drop of its supply voltage (BROWNOUT or POWER\_GLITCH). The bench starts SAFE as at every start.

**What to do:** act by the word in the brackets.

1. After a fault of the firmware: report it with the word in the brackets.
2. After a drop of the supply voltage: check the cable and the supply. Use a short cable and a charger as under [The IOmcu is found at one start and not at the next](#the-iomcu-is-found-at-one-start-and-not-at-the-next).

**More:** [A start in the fault log](https://github.com/subtilitas/rcbench/wiki/Screens#a-start-in-the-fault-log)

### `Cannot switch to ARMED: the IOmcu update is running. Wait for its end.`

Problem 39

**What you see:** ARM, the supply's OUTPUT ON, PROG 5V ON or the start of a programmer is refused with a line of this kind. The IOmcu's update reads `Cannot switch to ARMED: the IOmcu update is running. Wait for its end.`, the C6 radio's `Cannot switch to ARMED: the C6 radio update is running. Wait for its end.`, and a wireless device's `Cannot switch to ARMED: a wireless device is being updated. Wait for its end.` The other three read `Supply stays off: the Dial update is running. Wait for its end.`, `PROG 5V stays off: the IOmcu update is running. Wait for its end.` and `Programmer not started: the node update is running. Wait for its end.`

**Why:** an update runs: the one of the IOmcu, of the C6 radio, or of the Dial, the power node or the balance node. Wi-Fi does not start meanwhile. OFF, DISARM, STOP and a programmer's LEAVE are never refused.

**What to do:** wait for the end of the update.

1. Wait until the update ends. The panel shows its progress on UPDATES.
2. Hold ARM, the ON or the programmer's start again.

**Limit:** how long an update takes is not measured.

**More:** [The update over SDIO](https://github.com/subtilitas/rcbench/wiki/C6#the-update-over-sdio)

### `Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.`

Problem 40

**What you see:** this line when ARM is held, or `PROG 5V stays off: a programmer holds a port. Tap LEAVE there first.` when PROG 5V ON is held. The arm chip reads `SAFE PROG 2` in amber, with the number of the port, on the rbmod carrier `SAFE J1-3`.

**Why:** a servo programmer session holds a programming port and its 5V. ARM is off on the other SERVO screens and on MOTOR & ESC while it does. Leaving SERVO keeps the held port.

**What to do:** leave the programmer.

1. Open the programmer on SERVO.
2. Tap LEAVE.
3. Hold ARM or PROG 5V ON again.

**More:** [The programming port](https://github.com/subtilitas/rcbench/wiki/Carrier#the-programming-port)

## Updates

### `IOmcu cannot update over CAN. Install firmware once via USB.`

Problem 41

**What you see:** this line in the alert band after a start.

**Why:** the IOmcu's flash has no partition table. This is the case with 0.18.0 and older, and with an image loaded without its install file.

**What to do:**

1. Load the install file for your board once over USB ([Which file belongs to my board](#which-file-belongs-to-my-board)).
2. Later updates come from the panel over CAN, on UPDATES.

**More:** [The IOmcu over CAN](https://github.com/subtilitas/rcbench/wiki/FirstRun#the-iomcu-over-can)

### `GitHub sent an answer the panel cannot use: try again later.` on a panel of 0.23.18 or older

Problem 42

**What you see:** the check for updates ends with this line and one of the lines in the table. The panel is set to TESTING.

**Why:** these panels cannot read the list of releases:

| Second line | Cause |
|---|---|
| `The version text has an invalid format.` | a release candidate such as `v0.24.0-rc1` is among the 5 newest releases |
| `The download is too large for the panel.` | panels of 0.21.0 to 0.23.18: the list is over 262,144 bytes |

**What to do:** install one newer release by hand:

1. Download `rcbench-panel-p4-vX.Y.Z.bin` and `rcbench-panel-p4-vX.Y.Z.bin.sig` from the release.
2. Upload both on the panel's Wi-Fi page. Or flash the panel with the [web flasher](https://subtilitas.github.io/rcbench/flash/).
3. From then on the panel finds releases by itself. The setting STABLE is not affected.

**More:** [Updates](https://github.com/subtilitas/rcbench/wiki/Screens-setup#updates)

## Servo and receiver

### A servo on J2 of the rbmod carrier does not move

Problem 43

**What you see:** the servo on J2 stands still while SERVO is ARMED.

**Why:** PORT is on a programming port of J1, the position on J2 is not bound as SERVO PWM, or J2 has no supply. An image of 0.24.0 or older calls J2 `OUTPUTS` in the list PORT.

**What to do:**

1. Open SETUP > OUTPUTS, choose SERVO PWM and tap the cell of the position, J2-1 to J2-4.
2. Open SERVO, tap PORT and choose `J2 SERVO OUTPUTS`.
3. J2 gets its supply voltage from the PD mini. Set it up ([`NOT ANSWERING`](#not-answering-or-simulated-switch-on-in-pd-mini-on-supply)).
4. Hold ARM for 2s.

**More:** [Carrier: On the panel](https://github.com/subtilitas/rcbench/wiki/Carrier#on-the-panel)

### The servo test drives the wrong connector

Problem 44

**What you see:** the servo stands still, and another one moves.

**Why:** the servo tester drives either the servo outputs or one programming port, never both. It keeps the choice over a restart.

**What to do:**

1. Read the PORT button on SERVO. It names what is driven, for example `J2-1,2 SERVO PWM` on the rbmod carrier or `GPIO 2 SERVO PWM` on a module.
2. Move the servo's plug to that connector, or tap PORT and choose the right one.

**More:** [The programming port](https://github.com/subtilitas/rcbench/wiki/Carrier#the-programming-port)

### J1-1 is not at the first position of J1

Problem 45

**What you see:** the servo is on position 1 of J1, PORT reads `J1-1 PROG PORT`, and another position moves.

**Why:** the carrier is a V1 and the panel counts it as a V2 ([V1 or V2](https://github.com/subtilitas/rcbench/wiki/Carrier#v1-or-v2)), or the panel runs an older image. An image of `v0.24.2-rc2` or older counts from the right, one of 0.24.0 or older gives the ports other numbers; on a V2:

| J1 from the left | GPIO | After `v0.24.2-rc2` | `v0.24.1-rc1` to `v0.24.2-rc2` | 0.24.0 and older |
|---|---|---|---|---|
| 1 | 15 | J1-1 | J1-4 | PROG PORT 3 |
| 2 | 14 | J1-2 | J1-3 | PROG PORT 2 |
| 3 | 13 | J1-3 | J1-2 | PROG PORT 1 |
| 4 | 0 | J1-4 | J1-1 | PROG PORT 4 |

**What to do:** open SETUP > LAYOUT. It draws J1 and J2 with the names of the running firmware. Seen from the front, position 1 is on the left.

**More:** [Connectors J1 and J2](https://github.com/subtilitas/rcbench/wiki/Carrier#connectors-j1-and-j2)

### Which way round a servo plug goes on J1 and J2

Problem 46

**What you see:** three pins one above the other, without a guide for the plug.

**Why:** the connectors are plain pin headers.

**What to do:** on the rbmod V2 plug the servo with its signal wire up. Signal is on top, + in the middle, GND at the bottom. On the V1 plug it with its signal wire down: GND is on top, signal at the bottom.

**More:** [Connectors J1 and J2](https://github.com/subtilitas/rcbench/wiki/Carrier#connectors-j1-and-j2)

### A servo on J1 has power and does not move

Problem 47

**What you see:** PROG 5V reads ON, the chosen PROG PORT is the servo's position, and the servo gets no pulse.

**Why:** the carrier is a V1 and the panel counts it as a V2. The two wire J1's positions to the GPIOs in another order.

**What to do:** at SAFE with every supply off, open SETUP > LAYOUT and tap V1 at CARRIER. Then choose the PROG PORT of the servo's position again.

**More:** [V1 or V2](https://github.com/subtilitas/rcbench/wiki/Carrier#v1-or-v2)

### A servo on J1 has no power

Problem 48

**What you see:** 0V between + and GND of J1.

**Why:** the 5V of the programming ports is off until a screen switches it on. Leaving that screen switches it off again.

**What to do:** hold the control for 2s that belongs to your task:

| Task | Control |
|---|---|
| move the servo on LIVE, SWEEP or RUDDER | ARM |
| read or program a servo on KST or HITEC | CONNECT, with the bench SAFE |
| any other use | PROG 5V ON on SUPPLY |

**More:** [The programming port](https://github.com/subtilitas/rcbench/wiki/Carrier#the-programming-port)

### `INA3221 0x40 CH2 shows 1.64A at most, the current is higher. Fit a smaller shunt.`

Problem 49

**What you see:** this line while a servo moves. The number after CH is the channel.

**Why:** the module's 0.1Ω shunt reads up to 1.638A. A larger servo draws more for a few ms at the start of a move. The reading is a lower bound. The bench stays on.

**What to do:** to read higher currents on the servo rails:

1. Switch off the supply and solder a second 0.1Ω shunt on top of the one of CH1 and of CH2.
2. On SETUP > SENSORS set 0x40 CH1 shunt and 0x40 CH2 shunt to 50.0mΩ. The range is then 3.28A.
3. To hide the line only, set Range warnings to OFF on SETUP > SENSORS > SENSOR BUS.

**More:** [Full scale of the rail channels](https://github.com/subtilitas/rcbench/wiki/Carrier#full-scale-of-the-rail-channels)

### RECEIVER shows `NO SIGNAL`

Problem 50

**What you see:** the lanes stay empty with a receiver connected.

**Why:** no frames arrive. The receiver has no power, sits on another port, or sends a bus the screen does not listen to. Releases up to `v0.24.1-rc6` have no receiver input: they show `NO SIGNAL` with every receiver.

**What to do:**

1. Connect the receiver to one position of J1.
2. On RECEIVER choose that port and the bus `AUTO`.
3. Hold PROG 5V ON for 2s.
4. Switch the transmitter on. Some receivers send nothing without it.
5. Read the line under `NO SIGNAL`. It names the reason.

**More:** [Connect a receiver](https://github.com/subtilitas/rcbench/wiki/Receivers#connect-a-receiver)

### The band names the AS5600

Problem 51

**What you see:** the band reads one of the four lines in the table, one at a time.

**Why:** the output encoder AS5600 is enabled on SENSORS. The band names the state of its wires and of its magnet.

| Message | Cause |
|---|---|
| `The AS5600 does not answer at 0x36. Check its wires, or switch it off on SENSORS.` | enabled, and not answering 2.5s after its set-up was taken, or it stopped answering |
| `AS5600 detects no magnet. Check the magnet on the servo horn shaft.` | it answers, an angle has been read, and the magnet-detected bit is clear. MEASURED shows `---` and a run logs and judges no angle |
| `AS5600: magnetic field too weak. Move the magnet closer.` | the magnet-detected bit and the too-weak bit are set. The angle is used |
| `AS5600: magnetic field too strong. Move the magnet farther away.` | the magnet-detected bit and the too-strong bit are set. The angle is used |

**What to do:** do what the line says.

1. For the first line: check the wires of the AS5600, or switch it off on SENSORS.
2. For the other lines: move the magnet on the servo horn shaft closer or farther away until the line goes.

**More:** [SENSORS: the output encoder](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sensors-the-output-encoder)

## Servo programmers

### CONNECT on the Hitec programmer ends with a line, or a read ends

Problem 52

**What you see:** a line on the HITEC page names the IOmcu, the port, STOP or a protocol, or says that the servo did not answer, that an answer was damaged or that a step ended.

**Why:** the IOmcu firmware is 0.21.1 or later, the port names a pin, and the bench is SAFE with no stop latched. The IOmcu refuses CONNECT when one of these does not hold, and it can end a session by itself. The programmer reads the servo register by register: a read that fails on every try, an ABORT or a STOP ends the step, and the values on the panel stay what they were before.

**What to do:** find the line in the table and do what it says. Then CONNECT or tap READ ALL again. Where CONNECT switches a supply on, its key reads HOLD 2s: CONNECT and takes a 2s hold.

| Panel text | Meaning and what to do |
|---|---|
| `This IOmcu cannot program a Hitec servo yet: update it.` | The IOmcu firmware is older than 0.21.1. The second line reads `Update the IOmcu to version 0.21.1 or later.` |
| `The port is in use: end KST, ESC, receiver, output or update, or unplug a BEC's plus wire.` | Another output, a programmer, the receiver or an update holds the port, or a BEC's plus wire is connected. |
| `Stopped: press STOP, then hold it 2s.` | A STOP is latched. Reset it, then tap CONNECT. |
| `The IOmcu is still stopped from before and refused.` | The step was refused because the IOmcu is still stopped from before. With FAULT 10 in the band the line names the stop button and the heartbeat wire. On a servo node's port the second line names ARM on LIVE. |
| `The IOmcu ended the programming, the port is back in tester mode: use CONNECT.` | The port went back to PWM with no command of this panel. |
| `The IOmcu did not answer in time: check the CAN cable, then tap READ ALL.` | A command was not taken within 2000ms, or a request had no outcome within 30,000ms. |
| `The IOmcu has no room for this port's line: switch a protocol off on OUTPUTS.` | No free line was found for the port. |
| `The supply did not execute the POWER request. Check the PD mini.` | POWER ended with SUPPLY, and the PD mini did not do what was asked. |
| `The IOmcu cannot do this step now: LEAVE and CONNECT again (code 7).` | A refusal with no message of its own. The number is the IOmcu's code. |
| `The servo did not answer at 0x32: check the plug, then tap READ ALL.` | Every try of one address failed. Check the plug, then tap READ ALL. |
| `The servo's answer was damaged: the bench reads it again (code 14).` | A try failed. The bench reads again. The number is a code of the failure. |
| `Not read yet. Tap CONNECT, it reads every value.` | The servo was not read yet. CONNECT reads every value. |
| `ABORT ended this step: tap READ ALL to go on.` | ABORT ended the step. |
| `Stopped. The pin is released. Tap CLEAR to go on, or LEAVE.` | The bench was switched to SAFE. The pin is released. CLEAR continues. |
| `Stopped. The pin is released. Press STOP, then hold it 2s.` | A STOP is latched. The pin is released. Reset the STOP. |

**More:** [Hitec programmer: Messages](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer#messages); [Hitec programmer: STOP, SAFE and a lost link](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer#stop-safe-and-a-lost-link)

### The Hitec programmer does not take an edit or a leave

Problem 53

**What you see:** a tap on a value, or a tap on LEAVE or a write, ends with a line about the value or about unwritten edits.

**Why:** an edit changes a draft on the panel, and the keypad takes only the values the setting allows. A value of a neighbor cell can block an edit. Nothing reaches the servo before the 2s hold on WRITE n VALUES.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `This setting does not take that value: choose another one.` | The value is outside the range or the steps of the setting. The keypad shows the range. |
| `This value is shown only: the bench does not write it.` | The row is shown only. |
| `A value next to it does not fit, nothing changed: tap READ ALL, then try again.` | A value next to it does not fit. Nothing changed. Tap READ ALL, then try again. |
| `A value this edit needs was not read. Tap READ ALL.` | A value that the edit needs was not read. Tap READ ALL. |
| `The three positions are out of order: set LEFT END below NEUTRAL below RIGHT END.` | On a D series servo the three positions must stand in the order LEFT END, NEUTRAL, RIGHT END. |
| `DIRECTION mirrors the positions. One would fall outside 1 to 16383.` | DIRECTION mirrors NEUTRAL and both ends. One of them would fall outside 1 to 16383. |
| `Edited values are not written. Write them, or discard them under MORE, first.` | Edits are in the draft. Write them, or discard them under MORE. |
| `The checksum of 0x00-0x1C is wrong: the servo may ignore PWM or draw much current. Use REPAIR CHECKSUM.` | The stored values of a classic servo do not sum to 0 modulo 256. CHECKSUM reads `WRONG`. MORE > REPAIR CHECKSUM writes the balancing value. |

**More:** [Hitec programmer: Editing](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer#editing)

### The Hitec programmer says that a write did not verify or was interrupted

Problem 54

**What you see:** a line on the HITEC page after a write names the register, the stored value or the save. The gate of the write is shut.

**Why:** a write that ends in any way but verified shuts the gate. The record of the write stands on the card until a write or a RESTORE ends verified, or until it is discarded. While it stands, WRITE n VALUES and REPAIR CHECKSUM are refused.

**What to do:** tap READ ALL. The line after the read compares the servo with the record. If it names RESTORE, restore the values from before the write, or discard the record if it belongs to another servo.

| Panel text | Meaning and what to do |
|---|---|
| `Servo settings do not match after the write. Tap READ ALL.` | The read-back found values other than the draft's. The record stands. |
| `Writing was interrupted at register 0x54. Tap READ ALL.` | The servo took the D series registers before this one. Nothing is saved. |
| `Writing was interrupted before the servo saved. Tap READ ALL.` | The servo took the registers and did not save them. |
| `Writing was interrupted after the save, before the restart. Tap READ ALL.` | The servo saved the registers. The restart is owed. |
| `All values were sent, but verification was interrupted. Tap READ ALL.` | The servo took all values. The read-back did not end. |
| `Writing was interrupted at stored value 0x06. Tap READ ALL.` | The servo may hold the new cell without its balance. The second line reads `The servo may ignore PWM or draw much current. READ ALL shows it, REPAIR CHECKSUM corrects it.` |
| `Stored value 0x06 is written, its checksum in 0x1C is not. Tap READ ALL.` | The servo holds the new cell and the old balance, so the checksum is wrong. The same second line follows. |
| `Do not use this servo. RESTORE recovers the values from before the write.` | After the read the servo holds some old and some new values. The first line reads `The servo contains both old and new settings.` |
| `Writing and REPAIR CHECKSUM are blocked. Restore the saved values under RESTORE, or discard the record.` | A record stands. Restore the saved values, or discard the record. |
| `HITEC.TXT on the card does not read, so the panel leaves it aside. Delete it on a computer.` | The check of the record `HITEC.TXT` fails, and the panel does not use it. Delete the file on a computer. |

**More:** [Hitec programmer: The record of a write](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer#the-record-of-a-write)

### The Hitec programmer does not save a file or does not load one

Problem 55

**What you see:** a line on the HITEC page after a save, a load or a RESTORE names the card, the file or the servo.

**Why:** a servo file is a text file in `BENCH/HITEC/CONF` of the panel's SD card, named `HITEC001` to `HITEC999`. The panel checks its checksum line, its series and its layout before it loads it. A file changed by hand cannot be loaded. A RESTORE starts only for the servo the backup came from.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `Not saved: take off the card's write protection. If it stays, check BENCH/HITEC/CONF on a computer.` | The card is write protected, or `BENCH`, `BENCH/HITEC` or `BENCH/HITEC/CONF` on the card is a file and no folder. Take off the write protection. If it stays, check the folders on a computer. |
| `The file is damaged, its end is missing: choose another one.` | The file ends before its check line. The second line reads `A file changed by hand cannot be loaded: choose one the bench saved.` |
| `1 stored value outside the settings differs. It is not loaded.` | A value outside the settings differs between the file and the servo. It is not loaded. |
| `Hold only if this is the servo the backup came from: the bench cannot check it.` | RESTORE: a D series servo has no serial register the bench knows, and a classic servo may hold no serial. The 2s hold confirms the unit. Hold only if it is the servo of the backup. |
| `RESTORE not started, this is not surely the backup's servo: connect that one, read it.` | RESTORE did not start, because this is not surely the servo of the backup. Connect the servo of the backup and read it. The second line reads `Confirm it with the 2s hold on the RESTORE page.` |
| `2 stored values outside the settings differ. They are not loaded.` | Values outside the settings differ between the file and the servo. They are not loaded. The line for one value reads `1 stored value outside the settings differs. It is not loaded.` |
| `Stored values outside the settings not written: 1.` | On the page of LEAVE: loaded cells that belong to no setting are counted and not written. |

**More:** [Hitec programmer: Servo files](https://github.com/subtilitas/rcbench/wiki/HitecProgrammer#servo-files)

### MOVE SERVO or FIND STOP on the Hitec programmer ends with a line

Problem 56

**What you see:** a line on the HITEC page names a blocked horn, a current, the AS5600, the supply or a search that found no stop.

**Why:** MOVE SERVO moves the horn by commands and judges every pass. A bind moves the horn back to the last free position less 75 counts (1.0°) toward NEUTRAL and ends the loop. A bind is no error, and the supply stays on. A hard end shuts the write gate until READ ALL.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `Servo blocked at 6000, moved back to 6167. Press STOP before you touch the horn.` | The position lags more than 150 counts behind a command that stands still or moves outward, on 2 passes in a row. |
| `800mA or more for 0.4s, moved back to 6167. Press STOP before you touch the horn.` | The PD mini's current stays at 80% of the session's current limit or above for 400ms. |
| `The AS5600 angle does not follow, moved back to 6167. Press STOP before you touch the horn.` | The AS5600 angle moves less than half of a commanded change of 3° or more. |
| `The servo supply went off, so MOVE SERVO ended: switch it on, then CONNECT.` | The PD mini's output reads off or gives no reading. |
| `The AS5600 went silent, so MOVE SERVO ended: check its wires on SENSORS.` | An AS5600 reading at the start is gone. |
| `After MOVE SERVO the servo's values are not known. Tap READ ALL before writing.` | A hard end left the servo's values unknown. The write gate stays shut until READ ALL. |
| `No stop found in 40s. The search ended at 3100.` | 40s after the tap, the way to NEUTRAL included, found no bind. The edits are unchanged. |
| `FIND STOP ended. The edits are unchanged.` | A second tap on the key ended the search. The edits are unchanged. |
| `Stop at 8152, too close to NEUTRAL, edits unchanged: check the horn and the linkage.` | The bind lies where the end point would not lie outside NEUTRAL. The edits are unchanged. |

**More:** [Hitec: MOVE SERVO and FIND STOP](https://github.com/subtilitas/rcbench/wiki/HitecMove)

### CONNECT on the servo programmer ends with a line about the port or the supply

Problem 57

**What you see:** the line under CONNECT on the KST page names the port, the voltage, the current or the PD mini, and no session starts.

**Why:** the IOmcu or the panel refuses CONNECT before the session starts. The port has no pin, does not exist or is in use, the bench is ARMED, or the supply cannot give the programming voltage and current that the session sets on the PD mini.

**What to do:** find the line in the table and do what it says. Then CONNECT again. Where CONNECT switches a supply on, its key reads HOLD 2s: CONNECT and takes a 2s hold.

| Panel text | Meaning and what to do |
|---|---|
| `This PROG PORT has no pin: give it one on OUTPUTS.` | The IOmcu has no pin for this port, or a slot of OUTPUTS holds it. Give the port a pin on OUTPUTS. |
| `The IOmcu does not have this port: tap PORT and pick another one.` | The IOmcu has fewer ports than the one asked for. Tap PORT and pick another one. |
| `The port is in use: end the other output, programmer or update, or unplug a BEC's plus wire.` | Another output, a programmer or an update holds the port, or a BEC's plus wire is connected. Do what the line says. |
| `Tap DISARM first. The port cannot be taken over while ARMED.` | The bench is ARMED or asked to arm. The IOmcu refuses the same on its own. Tap DISARM, then CONNECT. |
| `Programming voltage or current exceeds the SUPPLY limits.` | PROGRAMMING VOLTAGE is above the voltage limit of the SUPPLY page, or CURRENT LIMIT is above its current limit. Nothing is sent. The second line reads `Lower the value under MORE, or raise the limit. Nothing was applied.` |
| `The supply cannot give this voltage or current: lower the value under MORE.` | The voltage is above 8.4V, the current limit is outside 50mA to 3000mA, or the voltage of the session is less than 0.7V under the input voltage of the PD mini. The supply stays as it is. Lower the value under MORE. |
| `The supply is below 4.8V, too low to program: set 4.8V or more.` | The programming voltage, or the voltage of an output that is on, is under 4.8V. The supply stays as it is. Set 4.8V or more. |
| `The PD mini does not answer or is off: check its wires and OPTIONS on SUPPLY.` | The PD mini does not answer or is off. Check its wires and OPTIONS on SUPPLY. |
| `The supply did not switch within 3000ms. Check the supply.` | The PD mini did not read as asked within 3000ms. The port is back in PWM, and an output this CONNECT switched on is off again. Check the supply. |
| `No servo connected. CONNECT first.` | A control that needs a session was tapped while no servo is connected. Tap CONNECT. |

**More:** [Servo programmer: The port](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#the-port)

### CONNECT on the servo programmer says that the IOmcu is still stopped

Problem 58

**What you see:** the line under CONNECT, or after a STOP, names STOP or the heartbeat.

**Why:** a stop is latched in an IOmcu, or the IOmcu does not trust its heartbeat. A latched stop stays when the finger lifts and when the link comes back. The IOmcu refuses the session until it is reset.

**What to do:** find the line in the table, reset the stop as it says and tap CONNECT again.

| Panel text | Meaning and what to do |
|---|---|
| `The IOmcu is still stopped from before: press STOP, then hold it 2s.` | The link was silent for 200ms and the failsafe latched (FAULT 01), or the IOmcu restarted with FAULT 01 latched. The reset of STOP clears it. |
| `The servo node's IOmcu is still stopped from before: hold ARM on LIVE, then tap DISARM.` | The port is one of the servo node's, and its IOmcu has the failsafe latched or does not trust its heartbeat. An ARM alone clears it on the node. The FAULT chip of the band shows the bench's IOmcu, not the node's. |
| `The servo node's IOmcu is still stopped: tap LEAVE first, then hold ARM on LIVE, then tap DISARM.` | The same on a node port while the session holds the port: the panel refuses ARM. Tap LEAVE first. |
| `The IOmcu gets no heartbeat (FAULT 10): check the stop button and the heartbeat wire.` | The IOmcu does not trust the heartbeat (FAULT 10 in the band). It clears when the heartbeat line edges again, not by STOP. |
| `The IOmcu is stopped (HWSTOP): release the stop button or check its wire.` | The same with Hardware stop ON on SETUP > PANEL: the band shows HWSTOP. |
| `Stopped: press STOP, then hold it 2s. Then CONNECT, or READ ALL if the port is still held.` | A STOP or a latched stop ended the operation. The port asks for READ ALL before anything else. The controllable servo supply is switched off. |
| `Stopped: press STOP, then hold it 2s.` | The same line when only the reset of STOP is missing. |

**More:** [Servo programmer: The port](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#the-port); [Servo programmer: Stops and losses](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#stops-and-losses)

### The servo programmer reads no servo

Problem 59

**What you see:** CONNECT or READ ALL ends with a line that says no servo answered.

**Why:** the servo did not answer on the port. The cause is the plug, the supply or the port. The IOmcu does not know whether a given board carries the servo's reply back to the pin. A servo on a port that does not ends CONNECT with the first line of the table.

**What to do:** check the plug, the supply and the port, then tap CONNECT or READ ALL again.

| Panel text | Meaning and what to do |
|---|---|
| `No servo responds. Check the plug, supply and port.` | No servo answered on CONNECT. |
| `Could not read the servo. Check the plug, then tap READ ALL.` | A read of the servo failed. |
| `Port driver failed. Tap READ ALL.` | The IOmcu reports a failure of the port driver. Tap READ ALL. |
| `The servo is not connected for programming: use CONNECT.` | The port is not in programming mode. Tap CONNECT. |

**More:** [Servo programmer: Constraints](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#constraints)

### The servo programmer writes nothing, or a write fails

Problem 60

**What you see:** a line after the 2s hold on WRITE n VALUES says that nothing was written, or that a write failed. A line about a register names it and the count of writes done, for example `Register 03. 1 write completed.`

**Why:** the IOmcu plans the order of the registers before it writes, and refuses a set of values it cannot order safely or values that arrived damaged. Nothing then reaches the servo. A write can also fail on the way: the servo did not take a register, or what it holds differs from what was written. The table says what the servo holds in each case.

**What to do:** find the line in the table. Where the servo is in doubt, do not use it before RESTORE or a read has settled it. Where nothing was sent, change fewer values and write again.

| Panel text | Meaning and what to do |
|---|---|
| `Writing failed, the servo keeps its old values: check the plug, then write again.` | The servo holds what it held. Check the plug, then write again. |
| `Writing failed and the old value is back: check the plug, then write again.` | The servo holds what it held. Check the plug, then write again. |
| `Write failed. Earlier writes remain. Tap READ ALL.` | The servo holds the registers written before the one that failed, and the old value in the others. READ ALL comes before the next write. |
| `Write failed and could not be undone.` | The servo is in doubt. Restore it as [An interrupted write](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#an-interrupted-write) describes. |
| `The servo does not hold the values written: read it again, then write again.` | The servo is in doubt. Read it again, then write again. |
| `What the servo holds is not certain after a write, so WRITE is locked.` | WRITE stays locked. The second line reads `Use RESTORE: it takes this session's backup.` With a restore the values return to those of the session's first read. |
| `There is no safe order to write these values: write fewer at a time.` | There is no safe order for these values. Write fewer at a time. |
| `Too many changes at once, nothing written: change fewer values, then write again.` | The IOmcu gives up planning the order without a result. The session goes on and the pending values stay. The second line reads `Split the changes. Write fewer values at a time.` |
| `The IOmcu did not accept the order of the writes, nothing written: tap READ ALL.` | The IOmcu did not accept the order of the writes. Tap READ ALL. |
| `The values arrived damaged, nothing was written: write them again.` | The values arrived damaged. Write them again. |
| `The IOmcu does not allow these values: tap READ ALL, then change fewer of them.` | The IOmcu does not allow these values. Tap READ ALL, then change fewer of them. |
| `The IOmcu did not understand this step: tap READ ALL. If it stays, report it.` | The IOmcu did not understand the step. Tap READ ALL. If it stays, report it. |
| `The panel sent a wrong request: tap READ ALL. If it stays, report it.` | The panel's request was wrong. Tap READ ALL. If it stays, report it. |

**More:** [Servo programmer: Writing](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#writing)

### The servo programmer says that a write was interrupted, or does not start a restore

Problem 61

**What you see:** `Writing was interrupted. The settings may be incomplete.` stays on the SERVO tab. Under it stands `Do not use the servo. Connect it to GPIO 13 and tap READ ALL.` After the 2s hold on RESTORE a line can say that the backup does not belong to the servo, or that the restore was not confirmed.

**Why:** a write counts as interrupted when the link is lost, the IOmcu or the panel restarts, ABORT or a stop ends it, or no result arrives in time. The panel keeps a record made before the write. On a card the record survives a power cycle of the bench. Every control except CONNECT, READ ALL, RESTORE and LEAVE is off until the servo is read. The session's backup belongs to the servo it was read from. A read that differs from the backup in a field that no write of the session changed counts as a different servo. The write gate shuts, the restore list does not hold the session's backup and no restore of it is sent.

**What to do:** connect the servo to the port named in the line and tap READ ALL. The read compares the servo with the record. The line after the read says which case holds.

| Panel text | Meaning and what to do |
|---|---|
| `Is this the servo whose write was interrupted on GPIO 13?` | The servo holds, register for register, the image before the write or the image the write was to leave. The line under it says `It has the old values.` or `It has the new values.` The panel cannot tell the servo of the write from a second servo with the same settings. If it is the servo of the write, discard the record with `Discard the record of the interrupted write.` in the restore list. If it is not, LEAVE keeps the record for the servo of the write. |
| `The servo contains both old and new settings.` | The servo holds both old and new values. Do not use it. RESTORE offers the session's backup while the session lives, as `Settings before the interrupted write.` The second line reads `Do not use this servo. Recover the backup with RESTORE.` |
| `The interrupted write affected a different servo.` | The servo read is not the servo of the record: a register holds neither the value before the write nor the value the write was to leave, or the servo sits on another port. Nothing is restored, edited or written. RESTORE holds only the entry that discards the record. The second line reads `It was connected to GPIO 13. Discard the record under RESTORE.` |
| `This is a different servo. The session backup does not belong to it.` | The servo on the port is another one. LEAVE and CONNECT begin a session whose backup is this servo's. A read of the first servo brings its backup back. The second line reads `LEAVE and CONNECT again to start a new session with its own backup.` |
| `RESTORE was not confirmed: hold its button 2s.` | The hold on RESTORE ended before 2s. Hold the button for 2s. |
| `Read the servo settings first. Tap READ ALL.` | After an uncertain write the session's backup is absent from the restore list until the servo is read. |
| `2 locked values differ. They will not be changed.` | On the restore page: locked values of the servo differ from the backup. A restore leaves them. The line for one value reads `1 locked value differs. It will not be changed.` |

**More:** [Servo programmer: An interrupted write](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#an-interrupted-write); [Servo programmer: Restore](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#restore)

### The servo programmer names the card

Problem 62

**What you see:** a write, a restore, a save or a load ends with a line about the card, or the SERVO tab says that there is no backup file.

**Why:** the write of a session saves the servo's values as a file on the card first. The card must be FAT32 or exFAT (file allocation table; extended FAT). The files stand in `BENCH/KST/CONF`, named `KST001` to `KST999`. When the card cannot take the file, a save, a restore or a load sends nothing to the servo. A 2s hold on WRITE n VALUES with no card goes without a file: RESTORE works in this session only. `This session's backup is kept only in the bench's memory.` `It is lost when the session ends or the bench loses power.`

**What to do:** find the line in the table and do what it says. Then hold WRITE n VALUES again. To get a backup file, insert a card before the write. A card that is not FAT32 or exFAT, or cannot be read, counts as absent.

| Panel text | Meaning and what to do |
|---|---|
| `No card, nothing written to the servo. Insert a card.` | No card is in the slot. Insert a card. |
| `The card is not FAT32 or exFAT, nothing written to the servo. Use another card.` | The card is NTFS (New Technology File System), a GPT (GUID partition table) or not formatted. Use another card, or format it on SETUP > SD CARD. That erases it. |
| `The card does not read, nothing written to the servo. Insert it again.` | The card cannot be read. Insert it again. |
| `The card is full, nothing written to the servo. Delete files on it.` | The card is full, or `KST001` to `KST999` are all taken at the backup before a write. Delete files on the card. |
| `The card did not take the file, nothing written to the servo. Insert it again.` | The card failed the write of the file, or did not answer within 5s. Insert it again. |
| `The card did not take the file, nothing written to the servo. Check the card.` | The record of the write, `KST.TXT`, was not taken by the card within 3s. The write is not sent. Check the card. |
| `Not saved: take off the card's write protection. If it stays, check BENCH/KST/CONF on a computer.` | The card is write protected, or `BENCH`, `BENCH/KST` or `BENCH/KST/CONF` on the card is a file and no folder. Take off the write protection. If it stays, check the folders on a computer. |
| `No card, so no backup file. Insert a card to get one.` | No card is in the slot. Insert a card, then hold WRITE n VALUES. |
| `The card is not FAT32 or exFAT, so no backup file. Use another card.` | The card is not FAT32 or exFAT. Use another card. |
| `The card does not read, so no backup file. Insert it again.` | The card cannot be read. Insert it again. |
| `No card, so no backup file: RESTORE works in this session only. Insert a card for a file.` | The same on the restore page, with no card. |
| `No card: the old settings are kept in the panel only. Insert a card to save them.` | On the page of a restore or a release that saves the file first, with no card: the old settings stay in the panel only. |
| `The card does not read: the old settings are kept in the panel only. Insert it again.` | The same page with a card that cannot be read. |
| `The card does not read: RESTORE works in this session only. Insert it again.` | The same line on the SERVO tab with a card that cannot be read: RESTORE works in this session only. Insert the card again. |

**More:** [Servo programmer: Saving](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#saving); [Servo programmer: The backup before the first write](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#the-backup-before-the-first-write)

### The servo programmer does not load a file

Problem 63

**What you see:** a tap on a file in FILES ends with one of the lines of the table. The draft stays as it was.

**Why:** a servo file is a text file in `BENCH/KST/CONF` with a checksum line, a type line and one line per value. The panel refuses a file it cannot read, a file whose checksum fails and a file with a value outside its range.

**What to do:** find the line in the table and do what it says. A file that holds a bad value can be corrected on a computer. Without its checksum line a file loads as an edited file.

| Panel text | Meaning and what to do |
|---|---|
| `No servo files on the card: save one first.` | The card holds no servo file. Save one first. |
| `The card does not read: insert it again.` | The card does not read, or did not answer within 5s. Insert it again. |
| `This is no servo settings file: choose another one.` | The file is not a servo settings file. Choose another one. |
| `Line 12 of the file does not read: choose another file.` | The line does not read. Choose another file. |
| `The file is damaged or was changed: choose another one.` | The checksum line is present and wrong. The second line reads `Without the checksum line, it is treated as an edited file.` |
| `The file is for V6, TYPE says V8: choose another file, or correct TYPE.` | The file is of another servo type than the one set on TYPE. Choose another file, or correct TYPE. |
| `SELECT SERVO TYPE BEFORE LOADING` | A tap on a file with no type set opens this list first. The choice sets the type and the load follows. CANCEL loads nothing. |
| `A newer bench wrote this file: update the panel to load it.` | A later format version wrote the file. Update the panel to load it. |
| `Not loaded, line 9: MAX. DUTY is out of its range. Correct it, or choose another file.` | A value of the line is outside its hard limit. Correct it in the file, or choose another file. |
| `Not loaded, line 9: a value is out of its range. Correct it, or choose another file.` | The same, with no name for the value. |
| `Not loaded. Correct this value in the file, or choose another file:` | Values of the file break a hard limit together. The line of the limit follows. Correct the value in the file, or choose another file. |
| `KST.TXT on the card does not read, so the panel leaves it aside. Delete it on a computer.` | The check of the record `KST.TXT` fails, and the panel does not use it. Delete the file on a computer. |
| `Type not set. 20k_sel suggests V6. Check the servo's label and set TYPE.` | No servo type is set. The servo does not store its type. The suggestion comes from a drive setting of the servo and is a guess. TYPE shows `V6?` or `V8?`. Check the servo's label and set TYPE. |
| `2 locked values differ. They will not be written.` | Locked values of the file differ from the servo. They are never written. The line for one value reads `1 locked value differs. It will not be written.` |

**More:** [Servo programmer: Loading](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#loading)

### The servo programmer does not take a value, or shows a servo it does not write

Problem 64

**What you see:** a tap on a value, a load or a restore ends with a line that names a field and a limit, or the SERVO tab keeps a line about a servo that the bench reads and does not write.

**Why:** each field has hard limits that the bench keeps. A tap that would break one changes nothing and says which. A restore or a load that would break one is refused the same way, with the limit's line below the refusal. The IOmcu also compares the image of the servo with the layout of the known servo: an image that fails is shown and never written, and a servo in Gyro Servo mode is read and not written, because the limits of that mode are not known.

**What to do:** for a limit, set the value as the line says and tap again. For a restore, change the value with WRITE n VALUES first, then restore. For a servo that is read only, change it with the maker's programmer.

| Panel text | Field |
|---|---|
| `Backup not written. Change this value with WRITE VALUES first:` | The restore would break a limit. The line of the limit follows. Change that value with WRITE n VALUES first. |
| `MAX. DUTY is above its highest value: lower it.` | Field MAX. DUTY. |
| `MAX. DUTY is below its lowest value: raise it.` | Field MAX. DUTY. |
| `The servo holds two different MAX. DUTY values: set MAX. DUTY again.` | Field MAX. DUTY, of which the servo holds two copies. |
| `BOOST is above its highest value: lower it.` | Field BOOST. |
| `The bench does not know this STRETCH value: choose another one.` | Field STRETCH. |
| `SPEED is above its highest value: lower it.` | Field SPEED. |
| `SPEED LIMIT needs a SPEED above the lowest: raise SPEED.` | Fields SPEED LIMIT and SPEED. |
| `The failsafe position is below its lowest value: raise it.` | Failsafe position. |
| `The failsafe position is above its highest value: lower it.` | Failsafe position. |
| `The failsafe position lies outside: set it between PULSE LOWER and PULSE UPPER.` | Failsafe position. |
| `The failsafe delay is below its lowest value: raise it.` | Failsafe delay. |
| `The failsafe delay is above its highest value: lower it.` | Failsafe delay. |
| `PULSE LOWER is below its lowest value: raise it.` | Field PULSE LOWER. |
| `PULSE LOWER is too close to NEUTRAL: lower it.` | Fields PULSE LOWER and NEUTRAL. |
| `PULSE UPPER is above its highest value: lower it.` | Field PULSE UPPER. |
| `PULSE UPPER is too close to NEUTRAL: raise it.` | Fields PULSE UPPER and NEUTRAL. |
| `PULSE LOWER and PULSE UPPER are too close together: move them apart.` | Fields PULSE LOWER and PULSE UPPER. |
| `NEUTRAL is below its lowest value: raise it.` | Field NEUTRAL. |
| `NEUTRAL is above its highest value: lower it.` | Field NEUTRAL. |
| `LEFT ANGLE cannot be 0: set 1 or more.` | Field LEFT ANGLE. |
| `RIGHT ANGLE cannot be 0: set 1 or more.` | Field RIGHT ANGLE. |
| `Read only: the bench does not know this servo type.` | The image fails the check of the layout. |
| `Its values do not look like a known servo's. Change it with the maker's programmer.` | The second line of the note above. |
| `The bench does not know this gyro mode's limits: change it with the maker's programmer.` | The servo is in Gyro Servo mode. |
| `This value is shown only: the bench does not write it.` | A tap on a row of the LOCKED tab, which shows values with KST EXPERT MODE ON. No edit changes them. The note on the tab reads `Display only. Function or data format is not confirmed.` |

**Limit:** the numeric limits of each field are not listed on this page.

**More:** [Servo programmer: A value a hard limit refuses](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#a-value-a-hard-limit-refuses); [Servo programmer: A servo of unknown layout](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#a-servo-of-unknown-layout)

### LEAVE on the servo programmer ends with a line about the supply cycle

Problem 65

**What you see:** a line about the supply cycle, the wait before PWM or the PD mini stands after LEAVE, ABORT or STOP.

**Why:** after a write, a restore or a pairing release, LEAVE cycles a controllable servo supply: the output is off for 1000ms, then on, and the written values act from this power-up. Then the line stays low for the time set in WAIT BEFORE PWM before PWM starts. A stop, ABORT or a supply that switches off cuts this wait.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `LEAVE was interrupted before its wait ended: check the servo before you use it.` | ABORT, STOP or a supply that went off ended the wait. The servo is out of programming mode. Check the servo before you use it. |
| `The supply cycle was stopped and the PD mini is off: switch it on on SUPPLY.` | The supply's output went off during the cycle, and the port is in PWM at once. Switch the PD mini on again on SUPPLY. |
| `The supply cycle was stopped and PROG 5V is off: hold CONNECT 2s to switch it on.` | The same on a port that runs from PROG 5V. Hold CONNECT for 2s to switch it on again. |
| `The supply cycle was stopped and the servo node's rail is off: hold CONNECT 2s.` | The same on a servo node's port. Hold CONNECT for 2s again. |
| `WAIT BEFORE PWM did not act: update the IOmcu to use it.` | The IOmcu firmware is older and has no wait after the cycle: the port is in PWM 1000ms after the supply reads on, whatever WAIT BEFORE PWM holds. Update the IOmcu to use the wait. |
| `Leaving with a PD mini requires IOmcu firmware 0.17.0 or later.` | The IOmcu firmware is older than 0.17.0 and a PD mini answers: the panel sends no LEAVE. The session stays. The second line reads `STOP ends the session and switches the supply off.` |

**More:** [Servo programmer: Leaving](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#leaving)

### The servo programmer says that the IOmcu did not answer or cannot do a step

Problem 66

**What you see:** a line on the KST page names the IOmcu, the CAN cable, an update or a code.

**Why:** the panel and the IOmcu exchange one command and one answer per step. A command that is not taken, an answer that does not come, an IOmcu that is too old for the step and an answer this panel does not know each have a line.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `The IOmcu does not answer: check its power and the CAN cable.` | The IOmcu does not answer at the start of a step. Check its power and the CAN cable. |
| `This IOmcu cannot program a servo yet.` | The IOmcu has no servo programmer page. Update it. The second line reads `Update the IOmcu to version 0.17.0 or later.` |
| `This IOmcu cannot do this step yet: update it.` | The IOmcu does not know this step. Update it. |
| `The IOmcu did not take the command: try again (code 5).` | The IOmcu refused the command. The number is the IOmcu's code. Try again. |
| `The IOmcu cannot do this step now: LEAVE and CONNECT again.` | The IOmcu refused the step with no message of its own. Tap LEAVE, then CONNECT. |
| `Connection lost during the operation. Tap READ ALL.` | The link broke during the operation. Tap READ ALL. |
| `IOmcu restarted. CONNECT, then READ ALL.` | The IOmcu started again: its session and backup are gone, the port is in PWM, and the servo was not led out of programming mode. The second line reads `Switch the servo supply off and on first.` |
| `The programming ended, the supply went off or the IOmcu restarted.` | The port reads PWM after a read, a write or a read asked for, and no command of the programmer put it there. The values and the backup on the panel are gone. The second line reads `Switch the servo supply off and on, then CONNECT.` |
| `This panel does not know the IOmcu's answer: update the panel (code 255).` | The IOmcu reported a result this panel has no line for. Update the panel. |
| `No result from the IOmcu. Tap READ ALL.` | No result of an operation came for 30s, or for 120s from its start. The operation is aborted. Tap READ ALL. |
| `No response from the IOmcu. Tap READ ALL.` | Three exchanges in a row stayed unanswered. Tap READ ALL. |

**More:** [Servo programmer: Stops and losses](https://github.com/subtilitas/rcbench/wiki/ServoProgrammer#stops-and-losses)

### A batch for a plane does not start or says that a result is not saved

Problem 67

**What you see:** a line on the BATCH pages names the servo node, the bench or the card. The batch does not start, or the last result is not on the card.

**Why:** a batch is one run for every servo of the plane. A plane can stand on a servo node, which must be bound, linked and new enough. A run needs a bench that is not ARMED and not busy. Everything goes to the card after each servo.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `NO SERVO OF THIS PLANE TAKES PART: GIVE IT ONE` | START A NEW BATCH finds no servo of the plane that takes part. |
| `THE BENCH IS BUSY: WAIT, OR SWITCH IT TO SAFE` | The run's settings were refused because the bench is ARMED or busy. |
| `THE PLANE'S SERVO NODE IS OFF OR NOT BOUND: LOOK AT WIRELESS` | The plane stands on a servo node, and no node is bound, or it is off. |
| `THE SERVO NODE'S FIRMWARE IS TOO OLD: UPDATE IT` | The node's firmware is older than the batch needs. |
| `THE SERVO NODE IS NOT LINKED: SWITCH IT ON` | The node's link is not fresh. |
| `ANOTHER PANEL OR PHONE HAS THE SERVO NODE: END ITS LINK FIRST` | The node's link is held by another panel or a phone. |
| `SERVO NODE NOT PAIRED. ON IT: RESTART, MENU, BOND, HOLD PAIR. HERE: HOLD Pair node ON WIRELESS` | The node is linked and not paired. |
| `NO SD CARD: THE LAST RESULT IS NOT SAVED. INSERT ONE` | No card is in the slot while the last result stands. |
| `THE LAST RESULT IS NOT SAVED: SAVE IT AGAIN BELOW` | The save of the last result failed. |
| `THE LAST RESULT IS NOT ON THE CARD` | The title of the question when you leave the plane with a result that is not on the card. It reads below: `It stays with the plane in the panel until you save the plane or drop its changes. A restart loses it.` |
| `BATCH 3 DOES NOT READ. START A NEW ONE.` | The file of the batch does not read. |

**More:** [Planes: A plane on a servo node](https://github.com/subtilitas/rcbench/wiki/Planes#a-plane-on-a-servo-node)

## Motor and ESC

### The ESC beeps while the bench is SAFE

Problem 68

**What you see:** the ESC repeats its tones until ARM.

**Why:** the bench sends no signal before ARM, and the ESC reports a missing signal. This is not a fault.

**What to do:**

1. Hold ARM for 2s. The bench then sends the signal.
2. To make the ESC quieter, change the beep volume of AM32, or the beep and beacon strength of BLHeli\_S and Bluejay, on MOTOR & ESC > PROGRAM.

**More:** [A stopped pin is driven low](https://github.com/subtilitas/rcbench/wiki/DShot#a-stopped-pin-is-driven-low)

### The ESC beeps after ARM and the motor does not start

Problem 69

**What you see:** the bench is ARMED with MOTOR PWM, and the ESC does not accept zero throttle.

**Why:** the ESC is calibrated to a transmitter whose shortest pulse is under the bench's 1000us.

**What to do:**

1. Open MOTOR & ESC > OPTIONS.
2. Set Idle pulse to the transmitter's shortest pulse or lower.
3. Set Full pulse to its longest pulse or higher. Example: a transmitter with 985us to 2012us needs 980us and 2020us.
4. Tap SAVE, then hold ARM again.

**More:** [Help: Motor settings](https://subtilitas.github.io/rcbench/help/motor-settings.html)

### The ESC runs and shows no telemetry

Problem 70

**What you see:** no RPM (revolutions per minute) on MOTOR & ESC while the motor turns.

**Why:** the pin is bound to DSHOT300 or DSHOT600. These protocols have no way back.

**What to do:**

1. Switch the bench to SAFE and open SETUP > OUTPUTS.
2. Bind the pin to DSHOT300 BIDIR or DSHOT600 BIDIR.
3. RPM comes from every ESC that answers. Voltage, current and temperature come only from firmware with extended telemetry.

**More:** [Bidirectional DShot](https://github.com/subtilitas/rcbench/wiki/DShot#bidirectional-dshot)

### The RPM is wrong by a fixed factor

Problem 71

**What you see:** the RPM differs from a tachometer by the same factor at every speed.

**Why:** Motor poles does not match the motor. The default is 14.

**What to do:** count the magnets of the bell and set Motor poles on MOTOR & ESC > OPTIONS.

**More:** [Pole count](https://github.com/subtilitas/rcbench/wiki/DShot#pole-count)

### An ESC with BLHeli\_32 cannot be programmed

Problem 72

**What you see:** PROGRAM has no entry for BLHeli\_32.

**Why:** the information needed to read its settings is not published.

**What to do:** use the maker's tool for the settings. Identification, DShot commands and telemetry work on the bench.

**More:** [ESCs with BLHeli\_32 firmware](https://github.com/subtilitas/rcbench/wiki/BLHeli32)

## ESC programming

### CONNECT on the ESC signal wire ends with a line about the target or the IOmcu

Problem 73

**What you see:** a line on the ESC signal wire page names the output, the pin, the voltage, the heartbeat or the IOmcu. No session starts.

**Why:** the IOmcu takes the signal pin of the target for the session and refuses it when the target does not exist, has no pin, or is in use, or when the IOmcu cannot trust its heartbeat. The panel refuses voltage and current limits that the supply cannot give.

**What to do:** find the line in the table and do what it says. Then hold CONNECT for 2s again.

| Panel text | Meaning and what to do |
|---|---|
| `This output does not exist on the IOmcu: choose another TARGET.` | The IOmcu has no output of this TARGET. Choose another TARGET. |
| `This output has no pin: give it one on OUTPUTS.` | The output has no pin. Give it one on OUTPUTS. |
| `A value is out of range, or VOLTAGE is too close to the input's: lower VOLTAGE.` | A value is out of range, or VOLTAGE is too close to the input voltage. Lower VOLTAGE. |
| `No heartbeat at the IOmcu: check the stop button and the heartbeat wire, try again.` | The IOmcu does not trust its heartbeat. Check the stop button and the heartbeat wire, then try again. |
| `The node's IOmcu is stopped: tap BACK or PIN BACK, hold ARM on LIVE, then DISARM.` | The IOmcu of a servo node is still stopped. An ARM alone clears it on the node. |
| `The IOmcu refused the request: tap PIN BACK, then CONNECT.` | The IOmcu refused the request. |
| `The IOmcu does not answer: check its power and the CAN cable.` | The IOmcu does not answer. |
| `This IOmcu cannot program an ESC yet: update it.` | The IOmcu has no page for ESC programming. |
| `The IOmcu has no room for this line: switch a protocol off on OUTPUTS.` | The IOmcu has no room for the line of the pin. |
| `The supply failed, all outputs are off: check it, then PIN BACK and CONNECT.` | The supply failed during the session. All outputs are off. |

**More:** [ESC signal wire: Connect](https://github.com/subtilitas/rcbench/wiki/EscWire#connect)

### The ESC signal wire page reads no ESC, or reads one it does not write

Problem 74

**What you see:** a line on the ESC signal wire page says that no answer came, that the read failed, or that the ESC is not known, or the IDENTITY tab shows `READ ONLY` in place of `WRITABLE`, with a reason, and WRITE is missing.

**Why:** the session holds the signal pin, powers the ESC and waits for ENTRY HOLD (0.5s to 120s, default 3.0s) before it asks. Wiring, power and ENTRY HOLD decide whether the ESC answers. The bench writes only layouts, revisions and settings it knows. It reads every other ESC and names the reason.

**What to do:** find the line or the reason in the table. Where it says update the bench, install a newer release. Otherwise use the maker's tool.

| Panel text | Meaning and what to do |
|---|---|
| `No answer. Check the wiring, the power and ENTRY HOLD.` | The ESC did not answer. Check the wiring and the power. A longer ENTRY HOLD gives the ESC more time to start. |
| `Reading failed, nothing was changed: check the plug, then READ AGAIN.` | The read failed. The draft is unchanged. Check the plug, then tap READ AGAIN. |
| `The ESC was not read: tap READ AGAIN.` | A write or a leave needs a read first. |
| `The bench does not know this ESC: use the maker's tool.` | The firmware or the layout is not known to the bench. The ESC is not written. |
| `SimonK cannot be programmed here: use its own tool.` | SimonK is not programmed over this page. |
| `The session ended with an error: tap PIN BACK, then CONNECT.` | The session ended with an error. |
| `READ ONLY: THE BENCH CANNOT WRITE LAYOUT 7. UPDATE THE BENCH` | The layout of the settings page is newer than the bench knows. |
| `READ ONLY: THE BENCH CANNOT WRITE REVISION 5. UPDATE THE BENCH` | The revision of the settings page is newer than the bench knows. |
| `Read only: the ESC lists settings the bench does not know. Update the bench.` | The ESC lists settings that the bench has no field for. |
| `READ ONLY: THE BENCH DOES NOT KNOW THIS ESC. UPDATE THE BENCH (CODE 12)` | The bench does not know this ESC. The number is the ESC's code. |

**More:** [ESC signal wire: Connect](https://github.com/subtilitas/rcbench/wiki/EscWire#connect); [ESC signal wire: The settings](https://github.com/subtilitas/rcbench/wiki/EscWire#the-settings)

### A write on the ESC signal wire page failed

Problem 75

**What you see:** a line on the page after WRITE says that the write failed, that the ESC went silent, or that the safety check stopped it.

**Why:** the session writes, reads back and reports the result. A write that stops half way leaves the ESC's settings in doubt. Every output is off after `LOST` and `TORN`.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `Writing failed, the ESC keeps its old values: WRITE again.` | The ESC keeps its old values. Write again. |
| `LOST: the ESC went silent while writing, all off. Tap PIN BACK, then CONNECT and read.` | The ESC went silent while the write ran. Tap PIN BACK, then CONNECT and read. |
| `The ESC answered ERROR: READ AGAIN, then try the value again.` | The ESC refused the value. Read again, then try the value again. |
| `The bench's safety check stopped this write, nothing was sent: tap READ AGAIN.` | The bench's safety check stopped the write. Nothing was sent. Tap READ AGAIN. |
| `TORN: settings half written, all outputs off. Tap PIN BACK, CONNECT, then restore.` | The settings are half written. Tap PIN BACK, CONNECT, then restore from the backup. |
| `The ESC holds other values than were read, nothing written: READ AGAIN first.` | The ESC holds other values than were read. Nothing was written. Read first. |

**More:** [ESC signal wire: Write](https://github.com/subtilitas/rcbench/wiki/EscWire#write)

### The ESC signal wire page keeps the pin after a stop or a fault, or ARM is refused for a pin

Problem 76

**What you see:** the page offers CLEAR STOP and PIN BACK, or only PIN BACK, after a stop, a fault or a refused command, or the alert band says no ARM for an ESC pin. A line names the next step.

**Why:** the session holds the signal pin from CONNECT until PIN BACK or BACK. A stop or a fault ends the step and keeps the pin. After a stop or a fault the panel keeps SUPPLY OFF latched until the pin is released, so the supply cannot come on while the session holds the pin. ARM is refused while a pin is held.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `Stopped: press STOP, then hold it 2s.` | A stop ended the step. With the panel's own STOP latched, only PIN BACK shows, and CLEAR STOP needs the reset of STOP first. |
| `Cut by a stop: tap CLEAR STOP or reset a latched STOP, then PIN BACK and CONNECT.` | A stop ended this step. |
| `Nothing sent after a stop: tap CLEAR STOP or reset a latched STOP, then start again.` | A stop came before the command went out. Nothing was sent. |
| `ABORT ended the operation: the pin remains held.` | ABORT ended the operation. ABORT acts on the press. The pin stays held. |
| `The IOmcu did not take the command: tap PIN BACK, then CONNECT.` | The IOmcu did not take the command. |
| `The IOmcu did not answer: check the CAN cable, then try again.` | The IOmcu did not answer. |
| `The output did not take the pin back, so ARM stays refused: tap TRY PIN AGAIN.` | The output did not take the pin back. ARM stays refused until it does. TRY PIN AGAIN asks the output again to take the pin back. |
| `The session holds the pin. First: PIN BACK.` | A second step needs the pin back first. |
| `No ARM: the ESC programmer holds a pin. Open PROGRAM, leave the ESC there (BACK, PIN BACK).` | ARM is refused while the ESC programmer holds a pin. Open PROGRAM and leave the ESC there with BACK or PIN BACK. |
| `ESC wire: GPIO 0 did not take its pin back, no ARM. Tap TRY PIN AGAIN on PROGRAM.` | A throttle slot or a port did not take its pin back after the ESC session. ARM stays refused until it does. Tap TRY PIN AGAIN on PROGRAM. |
| `ESC wire: NODE S3 did not take its pin back, no ARM. Tap TRY PIN AGAIN on PROGRAM.` | The same for a port of a servo node. |
| `YGE ESC: GPIO 0 did not take its pin back, no ARM. Tap TRY PIN AGAIN there.` | The same after a YGE ESC session. Tap TRY PIN AGAIN on the YGE page. |
| `YGE ESC: NODE S3 did not take its pin back, no ARM. Tap TRY PIN AGAIN there.` | The same after a YGE ESC session on a servo node's port. |

**More:** [ESC signal wire: Stops and other writers](https://github.com/subtilitas/rcbench/wiki/EscWire#stops-and-other-writers)

### The ESC signal wire page does not write and names the card

Problem 77

**What you see:** a line on the page names the card, the backup or the write record. FILES, WRITE or a delete ends with it.

**Why:** the first write of a session saves the ESC's values to `BENCH/ESCW/CONF` as `ESCW001-AM32.TXT` to `ESCW999-AM32.TXT`, and each write saves its record `ESCW.TXT`. When the card or the save fails, the page asks for a confirmation and a write goes without a backup only after the red 2s hold on `HOLD 2s: NO BACKUP`. `Without a backup, the bench cannot restore the old values.`

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `The card is busy: WRITE waits for its answer.` | The card has not answered a request yet. WRITE waits for the answer. |
| `The card answered too late, nothing was loaded. Try again.` | The card answered too late. Nothing was loaded. Try again. |
| `The card is full, or ESCW001 to ESCW999 are taken: delete files.` | The card is full, or all 999 names of the backups are taken. Delete files. |
| `The card does not take the file: check its write protection.` | The card does not take the file. Check its write protection. |
| `Writing to the card failed: insert it again.` | Writing to the card failed. Insert it again. |
| `Reading the card failed: insert it again.` | Reading the card failed. Insert it again. |
| `The file is no longer on the card: choose another one.` | The file is missing from the card. Choose another file. |
| `The card did not delete the file: check its write protection.` | The card did not delete the file. Check its write protection. |
| `Nothing written, the card took no write record: check the card, then WRITE again.` | The card did not take the write record. Nothing was written. Check the card, then write again. |
| `Nothing written, no backup holds this tune (`music`): set another, then READ AGAIN.` | A `music` line holds a byte outside 0x20 to 0x7E. No backup file is created and nothing is written. Set another tune, then READ AGAIN. |

**More:** [ESC signal wire: Write](https://github.com/subtilitas/rcbench/wiki/EscWire#write)

### The ESC signal wire page does not load a file or does not restore a backup

Problem 78

**What you see:** a line on the page begins with `Not loaded:` or `Not restored:` and ends with a code. A refused file changes nothing in the draft. A refused restore sends nothing to the ESC.

**Why:** the bench reads a file completely before it loads it. The reason comes from the file codes 1 to 18 and the restore codes 1 to 11 of the page [Refusal codes](https://github.com/subtilitas/rcbench/wiki/EscWire#refusal-codes). A line number counts from 1.

**What to do:** choose another file. A file that holds a value its field does not take can be corrected on a computer.

| Panel text | Meaning and what to do |
|---|---|
| `Not loaded: this line does not belong here. Choose another file (code 8).` | The line is not what the format has at this place (code 8). |
| `Not loaded: the bench does not know this firmware name. Choose another file (code 9).` | The format does not know the firmware name (code 9). |
| `Not loaded: the file does not have the length its firmware needs. Choose another file (code 10).` | The byte count does not fit the firmware (code 10). |
| `Not loaded: the file is damaged or was changed. Choose another file (code 11).` | The checksum does not fit (code 11). |
| `The file holds a value its field does not take: correct it or choose another file.` | A value of the file is not one its field takes. This refusal has its own line and no code. |
| `This backup does not fit the ESC: choose another one (code 10).` | A restore is refused. The codes are 1 to 11 of the restore table. |
| `Not restored: the file does not name its ESC. Choose another one. (code 11)` | The file holds no name to compare (restore code 11). |

**More:** [ESC signal wire: Refusal codes](https://github.com/subtilitas/rcbench/wiki/EscWire#refusal-codes)

### RUN on ESC STICK programming is refused

Problem 79

**What you see:** a line beside RUN on the MOTOR & ESC > PROGRAM > `ESCs via throttle stick` page names the throttle pin, the supply or a profile. The run does not start.

**Why:** a run needs a throttle pin that the panel has read from the IOmcu, a PD mini that is known to be off at the start, and a profile of a kind the engine runs. 26 of the 74 profiles are of that kind.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `The throttle pin is not read yet. Check the link to the IOmcu.` | The panel has not read the binding of the throttle pin from the IOmcu. |
| `Supply is simulated. RUN needs a PD mini.` | The PD mini is OFF on SUPPLY > OPTIONS, so the panel's supply model takes its place and switches nothing. |
| `Check the PD mini's wires or switch it off on SUPPLY: the panel cannot see that it is off.` | RUN needs a reading no older than 1000ms in which the supply reports its output off with a current of 20mA or less for 200ms. No reading, an older one or a supply that does not answer refuses RUN. |
| `Supply OFF is not confirmed. Switch it off. Manual steps appear once OFF is confirmed.` | A run with manual steps waits until the supply's OFF is confirmed. |
| `The bench cannot run this profile (reason): do it by hand.` | The engine does not run this profile. The brackets name the reason. Do the steps by hand. |

**More:** [Stick programming: Before a run](https://github.com/subtilitas/rcbench/wiki/StickProgramming#before-a-run)

### An ESC STICK programming run ends with a reason

Problem 80

**What you see:** the page names how the run ended. After every end the throttle is at MIN, the supply is off and the bench is SAFE. A reason that is a fault lights the red stack light.

**Why:** the run counts the ESC's beeps from the phase tap or from the current of an INA3221 channel, and watches the supply. Each of the reasons in the table ends the run.

**What to do:** find the reason in the table, do what it says and start the run again.

| Panel text | Meaning and what to do |
|---|---|
| `The bench stopped because of touch or the IOmcu. See the alert band for details.` | The bench raised a stop itself: touch silent for 500ms, touch events lost under a STOP press or under the switch to ARMED, or the IOmcu's refusal or failsafe. The band names which. |
| `The supply went off, by itself or by a trip. Check SUPPLY, then start again.` | The output went off: a trip, or an ON that the supply let go. |
| `No supply reading for 1000ms. Check the PD mini's wires, then start again.` | The supply's reading count did not move for 1000ms. |
| `Readings came too slowly for BEEP MIN or GAP MIN. Raise them in OPTIONS.` | Three late INA3221 windows came in a row. |
| `The supply did not come on in 3000ms. Check its input on SUPPLY, then start again.` | The output was not reported on within 3000ms. |
| `The supply did not confirm OFF in 3000ms. Pull its input if it is still on.` | The supply did not report its output off, with the current down, within 3000ms of the run asking for it. The red light is on. |
| `A touch was lost before the bench was ARMED. Start again.` | Touch events were lost while the run's ARM was not yet taken, or the bench was not yet ARMED. |
| `A beep was lost on its way to the panel. Start again.` | The phase tap lost a beep, or a beep did not reach the run. |
| `The phase tap stopped during the run. Check it on SENSORS, then start again.` | The phase tap's capture stopped, or no status read says it runs. |
| `The beeps expected did not come. Check the profile, or raise TIMEOUT in OPTIONS.` | No wanted group of beeps acted within TIMEOUT. |

**More:** [Stick programming: How a run ends](https://github.com/subtilitas/rcbench/wiki/StickProgramming#how-a-run-ends)

### CONNECT on the YGE ESC page ends with a line about the port

Problem 81

**What you see:** a line on the YGE ESCs page names the port, a pin, or the IOmcu. No session starts.

**Why:** the session takes the telemetry pin of a programming port for the ESC. It is refused when the IOmcu does not have the port, the port has no pin, or the bench is in use. The page warns: `Connect the telemetry signal and ground only. Unplug the throttle lead; its center wire (BEC) stays off the bench.` BEC means battery eliminator circuit.

**What to do:** find the line in the table and do what it says. Then hold CONNECT again.

| Panel text | Meaning and what to do |
|---|---|
| `The IOmcu does not have this port: choose another PORT.` | The IOmcu has fewer ports than the one asked for. Choose another PORT. |
| `This port has no pin: give it one on OUTPUTS.` | The port has no pin. Give it one on OUTPUTS. |
| `The IOmcu cannot do this step now: tap PIN BACK, then CONNECT.` | The IOmcu refused the step in its present state. |
| `This IOmcu cannot program a YGE ESC yet: update it.` | The IOmcu has no page for YGE ESCs. |

**More:** [YGE ESC programming: Connect](https://github.com/subtilitas/rcbench/wiki/YgeProgramming#connect)

### The YGE ESC page ends the session with all outputs off

Problem 82

**What you see:** a line on the YGE ESCs page says that the ESC did not answer, did not send its table, or that the connection ended. Every output is off.

**Why:** a stop, an error, a heartbeat that is lost or a link that is silent for 200ms parks the line and switches the PD mini and the 5V of the programming ports off at once, also during a write. The page then offers PIN BACK. The IOmcu reads the table again before a write and refuses it when it differs from the read the draft was made from.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `The ESC did not answer, all outputs are off: check the plug, PIN BACK, then CONNECT.` | The ESC did not answer. Check the plug. Tap PIN BACK, then CONNECT. |
| `The ESC did not send all its settings, all outputs off: tap PIN BACK, then CONNECT.` | The ESC did not send all its settings. Tap PIN BACK, then CONNECT. |
| `The connection ended with an error, all outputs off: tap PIN BACK, then CONNECT.` | The connection ended with an error. Tap PIN BACK, then CONNECT. |
| `The IOmcu's safety check stopped this write, nothing was sent: tap READ AGAIN.` | The IOmcu's safety check stopped the write. Nothing was sent. Tap READ AGAIN. |
| `The settings were not read completely: tap READ AGAIN first.` | The table was not read completely. Tap READ AGAIN first. |
| `Not written: BEC VOLTAGE does not take this value. Change it (index 25, code 3).` | The field does not take the value. Change it. The numbers are the index of the table and the IOmcu's code. BEC VOLTAGE takes 5.5V to 8.4V while BEC UP TO 12V is off. |

**More:** [YGE ESC programming: Stops and other writers](https://github.com/subtilitas/rcbench/wiki/YgeProgramming#stops-and-other-writers)

### The YGE ESC page does not write or load and names the card or the file

Problem 83

**What you see:** a line on the YGE ESCs page names the card, the backup file or a value of a file.

**Why:** the first write of a session saves the backup `BENCH/YGE/CONF/YGE001-<type>.TXT` first, for example `YGE001-5712` for type code 5712. FILES lists `YGE001` to `YGE999`. A file of another ESC type, or one with a value outside the writable set, is refused with the reason, and the draft stays.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `The card answered too late, nothing was loaded. Try again.` | The card answered too late. Nothing was loaded. Try again. |
| `The card is full, or YGE001 to YGE999 are taken: delete files.` | The card is full, or all 999 names are taken. Delete files. |
| `The card did not answer within 10s, nothing written: insert it again.` | The card did not answer within 10s. Nothing was written. Insert it again. |
| `What was read makes no file: tap READ AGAIN.` | What the read returned makes no file. Tap READ AGAIN. |
| `it holds a value this ESC does not take. Choose another file.` | The file holds a value the ESC does not take. The line begins with `File not loaded:`. Choose another file. |

**More:** [YGE ESC programming: Files](https://github.com/subtilitas/rcbench/wiki/YgeProgramming#files)

## Supply and current sensors

### The alert band says that the PD mini or the supply switched its output off

Problem 84

**What you see:** the alert band names the PD mini, the input voltage, a limit or the IOmcu. The output of SUPPLY is off.

**Why:** the PD mini, the IOmcu or the panel switched the output off. The output stays off until you switch it on again with the 2s hold on OUTPUT ON.

**What to do:** find the line in the table, remove the cause, then switch the output on again on SUPPLY.

| Panel text | Meaning and what to do |
|---|---|
| `PD mini off: input 6.18V, it needs 6.0V + 0.5V. Lower the voltage.` | The input voltage of the PD mini fell under the set point plus 0.5V. Two consecutive readings do this. From the sag to the cut-off takes about 1.0s with immediate replies. The band names both values. Lower the voltage, or raise the input. |
| `The PD mini switched itself off. Check the load and its input, then switch it on.` | The PD mini switched itself off. Check the load and its input. |
| `The supply passed your limit of 1.50A, it is off. Check the load.` | The supply passed the trip limit that you set. The unit is A for a current limit and V for a voltage limit. Check the load. |
| `The IOmcu switched the supply off. Look at the band, then switch it on again.` | The IOmcu switched the output off. The band holds the reason. |
| `The supply does not answer, its output is off. Check its wires, then switch it on.` | The supply stopped answering. The panel switches the output off, so that it does not come back by itself when the supply answers again. |
| `No values from the supply, its output is off. Check its wires, then switch it on.` | No reading came for 3000ms from a PD mini that answers. Check its wires. |

**More:** [Screens: Supply](https://github.com/subtilitas/rcbench/wiki/Screens-bench#supply)

### The PD mini does not switch on, does not take a value, or its pins are refused

Problem 85

**What you see:** a line in the alert band or on SUPPLY says that the PD mini does not answer, does not switch, does not take the voltage, or that its pins or its wiring changed.

**Why:** the panel drives the PD mini through the IOmcu over its pins and a serial line. OUTPUT ON is grey and takes no hold while the header reads `NOT ANSWERING`. The IOmcu rejects reserved pins, output pins, pins of the sensor bus or of the phase tap, and the other PD mini pin. It changes the pins only while the module's output reads OFF. The alert clears once a read confirms the requested wiring.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `The PD mini does not answer. Check its pins in OPTIONS and its wires.` | A tap on OUTPUT ON, while the header reads `NOT ANSWERING`. Check the pins under OPTIONS and the wires. |
| `The supply did not switch on. Check the PD mini's input and wires, then try again.` | The supply did not switch on. Check the input and the wires of the PD mini, then try again. |
| `The PD mini did not switch. Pull its input if it stays on, then check its wires.` | The PD mini did not switch. If it stays on, pull its input, then check its wires. |
| `The PD mini did not take the voltage or current. Check its wires, then set it again.` | The PD mini did not take the voltage or the current. Check its wires, then set it again. |
| `This IOmcu cannot reset the PD mini. Update it, or unplug the PD mini shortly.` | The IOmcu firmware is too old to reset the PD mini. Update it, or unplug the PD mini. |
| `This IOmcu cannot drive the PD mini yet. Update it on UPDATES.` | The IOmcu has no page for the PD mini. |
| `PD mini pins rejected. Check them in SUPPLY's OPTIONS.` | The IOmcu refused the pins. For example, RX on GPIO 17 is refused when Sensor SDA is GPIO 16, because SCL is then GPIO 17. Choose other pins. |
| `The IOmcu did not take the PD mini's new pins, it may still be on. Pull its input.` | The module's state was ON or the read failed, so the IOmcu did not take the pins. The module can switch itself on between reads through its button or AUTO OUT. Pull its input. |
| `The PD mini's wiring changed, its output is off. Switch it on again on SUPPLY.` | A change of the wiring reached an output that was on, for example DISCARD after a refused save on the leave warning of SETUP. The output is switched off. |
| `The supply was changed in SETUP, its output is off. Switch it on again on SUPPLY.` | The supply was changed on SETUP. The output is switched off. |

**More:** [Screens: Supply](https://github.com/subtilitas/rcbench/wiki/Screens-bench#supply); [Screens: The PD mini's rows](https://github.com/subtilitas/rcbench/wiki/Screens-bench#the-pd-minis-rows)

### The output stays off after the 2s hold on ON

Problem 86

**What you see:** a line in the alert band says that the output or PROG 5V stays off. The hold on the button ended.

**Why:** an ON that is held for 2s is taken only if nothing came between the start of the hold and the command. A STOP, an OFF, an edit of the PD mini's wiring, a lost touch or a running Bluetooth pairing makes the panel drop the ON. Programming a servo or an ESC that holds a port or the supply also refuses it.

**What to do:** find the line in the table, do what it says and hold the button again.

| Panel text | Meaning and what to do |
|---|---|
| `The output stays off: a STOP or its reset came after the hold. Hold the button again.` | A STOP or the reset of a STOP came after the hold. |
| `The output stays off: an OFF came after the hold. Hold the button again.` | An OFF came after the hold. |
| `PROG 5V stays off: an OFF came after the hold. Hold the button again.` | An OFF came after the hold of PROG 5V ON. |
| `The output stays off: the PD mini's wiring changed after the hold. Hold the button again.` | The wiring of the PD mini changed after the hold. |
| `A touch was lost while switching on, PROG 5V stays off. Hold the button again.` | A touch was lost while switching on. The bench goes SAFE. |
| `The supply stays off: a Bluetooth pairing is running. Finish it first.` | The flash write of a pairing's keys stalls OUTPUT OFF and the trips. Finish the pairing first. |
| `Servo programming holds the supply: tap LEAVE there first.` | The servo programmer holds the supply. Open it on SERVO and tap LEAVE. |
| `ESC programming holds the supply. Open PROGRAM, leave the ESC there (BACK, PIN BACK).` | ESC programming holds the supply. |
| `A programmer holds a PROG port and its 5V. Tap LEAVE there first.` | A programming port holds the PROG 5V. While it does, the tap on the PROG 5V box switches nothing. |

**More:** [Carrier: The PROG 5V box](https://github.com/subtilitas/rcbench/wiki/Carrier#the-prog-5v-box)

### The alert band says that PROG 5V is missing, lost or not confirmed

Problem 87

**What you see:** the alert band names PROG 5V with a voltage of the INA3221 channel. All outputs are off and the bench is SAFE.

**Why:** INA3221 0x40 CH3 measures the 5V of the programming ports on the carrier. After every ON the panel reads 50ms averages of that voltage. A finding is a bench error. The next PROG 5V ON restarts the 5V converter.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `PROG 5V MISSING: 3.1V AFTER 200ms. CHECK THE SUPPLY VOLTAGE` | No reading of 4750mV or more by 200ms after the ON. On an input of 5V the converter cannot make 5V. What it makes there is not measured. |
| `PROG 5V dropped (INA3221 0x40 CH3: 0.12V), all off. Check servo and wiring.` | After the 5V read 4750mV or more once, two consecutive readings fell under 3000mV, both at least 500ms after the ON. A servo that brakes feeds energy back into the 5V, and a zener on the rail absorbs it. Check the servo and the wiring. |
| `PROG 5V ON was not confirmed. Check the CAN cable, then try again.` | The IOmcu did not answer the ON. The OFF follows. Check the CAN cable. |

**More:** [Carrier: PROG 5V missing or lost](https://github.com/subtilitas/rcbench/wiki/Carrier#prog-5v-missing-or-lost)

### The alert band says that the sensor set-up was refused

Problem 88

**What you see:** a line in the alert band ends with `Check SENSORS.` or names the sensor set-up. The monitor in question stays off.

**Why:** the panel sends the IOmcu the pins, the addresses, the shunts and the limits of the current monitors (INA228 and INA3221). The IOmcu refuses a set it cannot use and keeps what it held. A refused set-up is not written again until it changes on SETUP > SENSORS.

**What to do:** find the line in the table, correct the entry on SETUP > SENSORS and check the line has gone.

| Panel text | Meaning and what to do |
|---|---|
| `Sensor SDA or SCL not set. Check SENSORS.` | A monitor is enabled and a pin is at -1. Neither monitor is enabled on the page. |
| `INA228 and INA3221 both use 0x40. Check SENSORS.` | The INA228 is on the address of a fitted INA3221. Neither is read. |
| `Sensor pins GPIO 16/GPIO 17 rejected. Check SENSORS.` | The IOmcu refused the pins: they are bound to an output, held by the PD mini or the phase tap, or reserved. Both monitors stay off. The line shows for 30s or until tapped, once per edit. |
| `INA228 shunt or maximum current rejected. Check SENSORS.` | The voltage of the shunt at the maximum current passes 163.84mV, or the range it gives passes 2000A. The INA228 stays off. |
| `INA228 shunt x maximum is over 163.84mV: on 1000uΩ up to 163.8A. Check SENSORS.` | The same, with the highest current that the shunt allows. |
| `INA3221 settings rejected. Check SENSORS.` | The IOmcu refused the INA3221 set-up. It keeps what it held. |
| `INA3221 0x41 has every channel off. Check SENSORS.` | A fitted part has all three shunts at OFF. No map is written until one is on again. |
| `INA3221 limits rejected. Check SENSORS.` | The IOmcu refused the write of the limits. It keeps the limits it held, and the panel does not write again until a limit changes. |
| `IOmcu is ARMED and keeps the sensor set-up. Switch to SAFE, then edit SENSORS again.` | The IOmcu is ARMED and keeps the set-up it holds. |

**More:** [Screens: SENSORS: the current monitors](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sensors-the-current-monitors)

### The alert band says that a current sensor does not answer

Problem 89

**What you see:** a line in the alert band names an INA228 or an INA3221 and an address, or the sensor bus.

**Why:** a sensor that is enabled and does not answer 2.5s after its set-up was taken, or that stopped answering after it did, has the first line of the table. The IOmcu scans the bus for a device where the part could be. A line that reads low with nothing holding it, such as pins with no part and no pull-up, is not a blocked bus.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `INA228 does not answer at 0x45. Check its wires and SENSORS.` | Check the wires and the address on SENSORS. |
| `INA228 does not answer at 0x45, but one does at 0x44. Set that address on SENSORS.` | The scan found a device at another address. Set that address on SENSORS. |
| `The device at 0x40 (1408h) is no INA3221 and is not used. Check the address on SENSORS.` | Something answers at the part's address with another identity. The device is not used. Check the address on SENSORS. |
| `The sensor bus is blocked, the panel tries to free it. If it stays, check the sensor wires.` | The IOmcu found SDA or SCL held low and clocks the bus free. If the line stays, check the sensor wires. |
| `INA3221 has reset. Check its power.` | The IOmcu found the INA3221 on its power-on set-up and set it up again 1000ms later. The line shows once per reset. The windows of those 1000ms hold no samples. |

**More:** [Screens: SENSORS: the current monitors](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sensors-the-current-monitors)

### The alert band says that a current sensor is over its range or its limit

Problem 90

**What you see:** a line in the alert band names the INA228 or an INA3221 channel with a current.

**Why:** an INA228 read the end of its range in the last 50ms window, or an INA3221 channel passed the limit set for it. Neither line is said with Range warnings OFF, except the limit of a channel.

**What to do:** find the line in the table and do what it says.

| Panel text | Meaning and what to do |
|---|---|
| `More current than the INA228 can show. Raise INA228 max current on SENSORS.` | The INA228 read the end of its range in the last 50ms window or since the switch to ARMED. Raise INA228 max current on SENSORS. |
| `INA3221 0x41 CH2 (PORT 1) went over its limit of 0.80A. Check the load.` | A window of the channel passed its limit since the last read. The target in brackets is what the channel watches. Check the load. |
| `An INA3221 channel went over its limit, which one is not known. Check the loads.` | The count of overs moved, and the reply that says which channel did not arrive. The line is said after the read at the next link-up. |

**More:** [Screens: SENSORS: the current monitors](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sensors-the-current-monitors)

### The alert band says that the INA228's current runs backwards

Problem 109

**What you see:** `The INA228 current runs backwards. Check Current direction on SENSORS or WIRELESS.` in the alert band during a motor run. MOTOR & ESC shows the current as `<-0.5A` with the wired INA228 and with the servo node, and with a minus sign with a power node.

**Why:** the motor is driven and the INA228 has read -0.5A or less for 1s. On some boards the battery stands on the side of the shunt where the chip reads the current the other way round. The XT90 board is one of them.

**What to do:** set the board once. The motor does not have to run for it.

1. Tap DISARM.
2. Wired INA228: open SETUP > SENSORS > INA228. Power node: open SETUP > WIRELESS and tap POWER NODE.
3. Set Board to XT90 for the XT90 board. For any other board change Current direction.
4. Tap SAVE.

**Check:** the next motor run shows the current without a minus sign.

**Limit:** the line comes once per ARM. An ESC that brakes the motor feeds a real current back into the pack; while the throttle falls, the panel says nothing. The INA228 of a servo node has no row Board and no row Current direction.

**More:** [Screens: SENSORS: the current monitors](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sensors-the-current-monitors)

### The alert band says that the IOmcu cannot read a device yet

Problem 91

**What you see:** a line in the alert band says that this IOmcu cannot do something yet, and names UPDATES or a version.

**Why:** the panel and the IOmcu have different firmware versions, and the panel enables a device that the IOmcu's firmware has no page for.

**What to do:** update the IOmcu on UPDATES. Where the line names a version, install that version or a newer one.

| Panel text | Meaning and what to do |
|---|---|
| `This IOmcu cannot read the current sensors yet. Update it on UPDATES.` | A current monitor is enabled and the IOmcu firmware is too old for it. The line is said at the link-up, and when a monitor is enabled while the IOmcu answers. |
| `The servo current comes from the PD mini. Update the IOmcu to 0.16.0 for the INA3221.` | The INA3221 is on with CH1 and the IOmcu firmware is older than 0.16.0. The PD mini is the servo rail's meter then. |
| `This IOmcu cannot read the AS5600 yet. Update it on UPDATES (0.15.0 or later).` | The AS5600 is enabled, and the IOmcu is older than 0.15.0. |
| `This IOmcu cannot read the phase tap yet. Update it on UPDATES.` | The phase tap is enabled, and the IOmcu has no page for it. |

**More:** [The link](https://github.com/subtilitas/rcbench/wiki/Link)

## Nodes and Bluetooth

### Which node do I need

Problem 92

**What you see:** the documentation names several wireless boards.

**Why:** each node has one role. The bench runs without any of them.

**What to do:** choose by the task. The table with the boards is in the [README](https://github.com/subtilitas/rcbench/blob/main/README.md#nodes).

| Task | Node |
|---|---|
| measure the current of an ESC without wires to the bench | power node, display node, round node or 1.69 node |
| balance a propeller or a fan | balance node |
| measure the angle of a control surface | 1.69 node or round node in the angle role |
| test up to 9 servos away from the bench | servo node |
| turn values with a wireless knob | M5Stack Dial |

**More:** [The sensor nodes](https://github.com/subtilitas/rcbench/wiki/Nodes)

### `No ARM: no power node readings. Connect the node, or set INA228 source to WIRED.`

Problem 93

**What you see:** this line in the alert band when ARM is held on MOTOR & ESC or ESC STICK.

**Why:** INA228 source is NODE, and no reading of the power node came in the last 100ms.

**What to do:**

1. Switch the node on and wait until SETUP > WIRELESS shows its link.
2. If no node is bound, tap Scan for node, then the node, then BIND.
3. To run without the node, set INA228 source to WIRED.

**More:** [The power node on WIRELESS](https://github.com/subtilitas/rcbench/wiki/Screens-setup#wireless-the-power-node)

### `No ARM: the power node cannot read a setting. Set its board and INA228 address in WIRELESS.`

Problem 94

**What you see:** this line in the alert band when ARM is held on MOTOR & ESC or ESC STICK, and `NODE SETTING UNREADABLE` on SETUP > WIRELESS.

**Why:** the node's memory did not give back its shunt, its voltage factor or the address of its INA228. The node sends no value then: under a wrong shunt or factor every value is wrong. The panel sends the shunt by itself, the factor and the address need a choice.

**What to do:**

1. Open the POWER NODE entry of SETUP > WIRELESS. If INA228 address reads `NOT READABLE`, tap `>`: it reads `AUTO`, which suits a node with one INA228. With several, step on to the right address. If Board reads `NOT READABLE`, tap it and choose the measuring board in the node.
2. If the line comes back at the next start of the node, its memory keeps no value: replace the node's ESP32 board.
3. To run without the node, set INA228 source to WIRED.

**More:** [A shunt or address that cannot be read](https://github.com/subtilitas/rcbench/wiki/Nodes-setup#a-shunt-or-address-that-cannot-be-read)

### `SERVO NODE: ITS RAIL MAY STILL BE ON. PULL THE NODE'S SUPPLY.`

Problem 95

**What you see:** the line ends with `BENCH OUTPUTS OFF`. It can name ports in place of the rail, for example `S3` or `S1-S3`. Every ARM is refused with `NO ARM: THE SERVO NODE HAS NOT TAKEN AN OFF.`

**Why:** the panel sent an OFF, and the servo node did not take it within 1000ms. The panel switched every output of the bench off and repeats the OFF.

**What to do:**

1. Keep away from the servos at the node. Pull the node's supply.
2. The band can then read `SERVO NODE LOST, OUTPUT ON: ALL OFF. MOVE IT CLOSER. PRESS STOP, THEN HOLD IT 2s, THEN ARM`. This is the lost link.
3. Reset the STOP: hold it for 2s.
4. Connect the node's supply again and wait until SETUP > WIRELESS shows its link.

**More:** [An OFF the node does not take](https://github.com/subtilitas/rcbench/wiki/Nodes-servo#an-off-the-node-does-not-take)

### `PAIRING FAILED. ON THE NODE: RESTART, MENU IN 10s, BOND, HOLD PAIR. THEN HOLD Pair node AGAIN`

Problem 96

**What you see:** this line in the band, and `PAIRING FAILED` in the row Bond on SETUP > WIRELESS > SERVO NODE for 3s.

**Why:** The pairing did not end with a confirmed number within 30s. The usual cause is a closed pairing window on the node. The window opens for 30s after a 2s hold on `PAIR`, and `PAIR` is reached only through `MENU`, which shows for 10s after a power-on or a restart. Other causes: the number was not confirmed on both screens within 30s, `NO` or `Not the same number` was pressed, or the link ended.

**What to do:**

1. Restart the node: switch its supply off and on.
2. Within 10s tap `MENU` on its splash, then `BOND >`.
3. Hold `PAIR` for 2s. The window is open for 30s.
4. Within the 30s, hold `Pair node` for 2s on SETUP > WIRELESS > SERVO NODE. Compare the number on both screens and hold `SAME NUMBER` on the node and `Same number` on the panel for 2s.

**More:** [Bonding](https://github.com/subtilitas/rcbench/wiki/Nodes-servo#bonding)

### `NO FIRMWARE` for the power node on UPDATES

Problem 97

**What you see:** a tap reads `This release has no firmware for this device: check for a newer one.`

**Why:** the node is a Waveshare ESP32-C6-Touch-LCD-1.47. This board is discontinued, and releases carry no image for it.

**What to do:** keep the node with the firmware it has. For a new node use the round node.

**More:** [The discontinued C6-1.47 node](https://github.com/subtilitas/rcbench/wiki/Nodes#the-discontinued-c6-147-node)

### The 1.69 node goes dark when the PWR key is let go

Problem 98

**What you see:** on its cell the screen lights while PWR is held and goes dark on release.

**Why:** boards before V2 wire the power hold to another pin (IO35, not IO41). The image does not hold the power there.

**What to do:** read the version printed on the board. Use a board V2.0 or newer.

**More:** [The 1.69 node](https://github.com/subtilitas/rcbench/wiki/Nodes-ws169#pins)

## SD card, files and Wi-Fi

### `Card is not FAT32 or exFAT: SETUP > SD CARD > Format card.`

Problem 99

**What you see:** this line on LOGS, or `not FAT32/exFAT` at the start.

**Why:** the card is formatted with NTFS or another file system, or it has a GPT partition table.

**What to do:**

1. Copy the files you need from the card. Formatting erases it.
2. Open SETUP > SD CARD and tap Format card, the last row.
3. Hold HOLD 2s TO FORMAT for 2s and wait for `Formatted:`.

**More:** [Format card](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sd-card-format-card)

### A run is not recorded

Problem 100

**What you see:** the band names the card when a run starts, with one of the five messages in the table.

**Why:** no run file was created. The run itself goes on.

**What to do:** find the message in the table and do what its last column says.

| Message | What happened | What to do |
|---|---|---|
| `No card: this run is not recorded. Insert one, then arm again.` | nothing is mounted, so the run was never opened | Insert a card, then hold ARM again. |
| `The card is not FAT32 or exFAT: run not recorded. Format it on SETUP > SD CARD.` | the card holds no FAT volume, so nothing is mounted | Format the card: SETUP > SD CARD > Format card. This erases it. |
| `The card does not read: this run is not recorded. Insert it again.` | the card would not list or look up a name, or it does not mount | Insert the card again. |
| `The card takes no file: run not recorded. Check its lock slider, or delete files in FILES.` | no run number could be created | Check the lock slider, or delete files in FILES. |
| `The card is too slow: run not recorded. Use another card.` | every row was dropped, so there is no file for this run | Use another card. |

**More:** [The card's messages in a run](https://github.com/subtilitas/rcbench/wiki/Screens-bench#the-cards-messages-in-a-run)

### A recording has gaps or ends early

Problem 101

**What you see:** the band reads one of the four messages in the table while a run is recorded or when it ends.

**Why:** a run file exists, and rows are missing or the end is missing. A failed write or close is an error: the bench switches to SAFE and the supply off.

| Message | What happened |
|---|---|
| `The card was too slow: the recording has gaps. Use another card.` | some rows were dropped; the file's time column shows where |
| `The card takes no more data: the recording stopped here. Check the card.` | a write failed in the run; every later row is rejected. A card taken out during the run is found at this failure |
| `The card stopped taking data: the end of this run is missing. Check the card.` | the same failure, said again when the run closes |
| `The card failed at the last write: the end of the log is missing. Check the card.` | the close failed, so the rows since the last commit are not in the file |

**What to do:** check the card, then repeat the run.

1. Check that the card sits fully in its slot and that its lock slider is open.
2. Use another card if the same message returns.
3. Repeat the run.

**More:** [The card's messages in a run](https://github.com/subtilitas/rcbench/wiki/Screens-bench#the-cards-messages-in-a-run)

### The browser page does not show the run you look for

Problem 102

**What you see:** neither column of the page lists the run, or a folder you opened earlier is shown.

**Why:** The left column opens on the Auto log folder (`BENCH/LOGS`), the right one on the User log folder (`USER/LOGS`), each with its newest log selected. The runs of a servo with a label are in neither: they are in the servo's folder in `Servos`. A browser tab keeps the folders opened in it.

**What to do:**

1. Tap RESCAN.
2. For a servo with a label, tap the button with the folder's name until it shows the name of the card. Open `Servos`, then the folder with the servo's label. The first tap selects a folder, the second opens it.
3. To see both log folders again, type the panel's address in a new tab.

**More:** [Which logs are written, and where](https://github.com/subtilitas/rcbench/wiki/Screens-setup#sd-card-which-logs-are-written-and-where)

### Files carry a date of 1980

Problem 103

**What you see:** a computer shows 1980 for files the bench wrote. INFO on FILES reads `not known`.

**Why:** the panel has no clock that runs without power. The time is unset after each power-on.

**What to do:** open WI-FI and join your home network. The panel then takes the time from the internet. Files written before that keep their date.

**More:** [Time zone and the clock](https://github.com/subtilitas/rcbench/wiki/Screens-setup#panel-time-zone-and-the-clock)

### The buttons on WI-FI are grey

Problem 104

**What you see:** the card on the right reads `Wi-Fi requires SAFE, the supply output off,` and `and no open recording session.`

**Why:** the radio starts only in this state.

**What to do:**

1. Tap DISARM.
2. Switch off what the line names: the supply's output, PROG 5V or both.
3. If the card reads `Wi-Fi stays off, the IOmcu or C6 radio update is running: wait for its end.`, wait for the end of the update.
4. Start Wi-Fi again.

**More:** [Wi-Fi](https://github.com/subtilitas/rcbench/wiki/Screens-setup#wi-fi)
