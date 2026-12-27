---
screen: none
title: Problems and solutions
order: 90
---

# Problems and solutions

Each entry starts with what the panel shows or what you see on the bench, then gives the cause and the steps to take. The sections follow the order in which a builder meets them. Texts in `code` are the panel's own. To find your problem, search the page for the text on the screen.

The IOmcu (input/output microcontroller) is the RP2350-CAN module. The rbmod carrier is the board that holds this module ([The rbmod carrier](https://github.com/subtilitas/rcbench/wiki/Carrier)).

If your problem is not here, open an [issue](https://github.com/subtilitas/rcbench/issues). Name the board, the firmware versions of the panel and the IOmcu, the steps and the exact text on the screen. SETUP > PANEL > About rcbench shows the versions.

## Building and power

### The display does not fit into the bench case

**What you see:** the glass meets the edge of the case window before the board sits flat.

**Why:** the case is drawn without play. The glass sits about 0.5mm off center to the board's screw holes.

**What to do:** do not press on a corner of the glass.

1. Cut off the switch on the display board with a side cutter.
2. Put the side with the ribbon cables into the recess in the rim.
3. Press the display in past the switch's place, then press in the rest.

**More:** [The bench enclosure's display](https://github.com/subtilitas/rcbench/blob/main/hardware/mechanical/README.md#the-bench-enclosures-display)

### The soldering iron does not reach the pins of the module on the carrier

**What you see:** the JST PH connectors stand beside a pin row of the RP2350-CAN module and are in the way of the iron.

**Why:** the connectors were soldered before the module.

**What to do:**

1. Solder the RP2350-CAN module first.
2. Solder the JST PH connectors after it.

### A parts list names a capacitor of 25V 1500µF, and the carrier has no place for it

**What you see:** a filter capacitor is left over after the build.

**Why:** some older parts lists name it. The rbmod carrier does not use it. A capacitor of this size on the supply input stops USB-C PD (Power Delivery) from agreeing on 15V.

**What to do:** leave it out. Remove it if it is fitted on the input.

### The large holes of the INA3221 board and of the USB-C trigger need a wire

**What you see:** two groups of holes on the rbmod carrier are too large for a pin header.

**Why:** the bench's supply current and the current of the servos flow through them.

**What to do:** use stranded wire of 1mm² to 1.5mm².

### The bench case has an XT60 socket beside the USB-C input

**What you see:** two power connectors on the bottom wall of the case.

**Why:** only USB-C is an input. The XT60 socket carries the output of the PD mini, the bench's programmable supply.

**What to do:**

1. Supply the bench through USB-C.
2. Use the XT60 socket to power an ESC (electronic speed controller) while its settings are programmed, or as a small bench supply.
3. Do not connect a battery or a supply to the XT60 socket.

### Two GND wires lead from the panel to the IOmcu

**What you see:** the CAN cable and the heartbeat cable each hold a GND wire.

**Why:** each cable carries its own return beside its signals. Both wires are the same net.

**What to do:** fit both. One of them is enough for the function.

### A meter shows a connection between pins of the carrier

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

**What you see:** channels 1 and 2 read a direct connection, channel 3 does not.

**Why:** this is as designed. Channels 1 and 2 measure the servo rails, which the PD mini feeds. Channel 3 measures the 5V of the programming ports, which has its own converter, M7.

**What to do:** measure VIN3+ against the output of M7. This is a direct connection. The leads of a meter read 0.1Ω to 0.2Ω by themselves.

**More:** [The current monitor](https://github.com/subtilitas/rcbench/wiki/Carrier#the-current-monitor)

### `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`

**What you see:** this line in the alert band, or a servo on J1 that does not answer CONNECT.

**Why:** the rbmod carrier gets 5V in place of 15V. The converter of the programming ports then has too little input for its 5V.

**What to do:**

1. Disconnect the bench from its supply.
2. Set the DIP switch of the USB-C trigger to 15V.
3. Use a USB-C PD charger of at least 45W that offers 15V at 3A.

**Limit:** the line needs a PD mini that is switched on in the settings and answers. Without one there is no warning from the input.

**More:** [The input supply](https://github.com/subtilitas/rcbench/wiki/Carrier#the-input-supply)

### `NOT ANSWERING` or `SIMULATED: SWITCH ON IN PD MINI` on SUPPLY

**What you see:** SUPPLY's header shows one of these texts, or `PD MINI NO PINS`. RECEIVER shows `PD MINI NOT ANSWERING` or `NO PD MINI SET UP`.

**Why:** the PD mini is OFF in the settings (the default), its pins are not set, its two signal wires are swapped, or the baud rates differ.

**What to do:**

1. Open SUPPLY > OPTIONS and scroll to PD MINI.
2. Set PD mini to ON.
3. Set PD mini TX to the IOmcu pin that is wired to the module's DM, and PD mini RX to the pin at its DP. On the rbmod carrier both are fixed: TX GPIO 7, RX GPIO 6.
4. Set PD mini baud to AUTO.
5. Tap SAVE.

**Check:** SUPPLY's header reads `ONLINE` and the baud rate. The output is OFF after every start; this is the normal state.

**More:** [The PD mini's rows](https://github.com/subtilitas/rcbench/wiki/Screens#the-pd-minis-rows)

### The output voltage of the PD mini does not go higher

**What you see:** with a 5V input the set point ends at 4.3V.

**Why:** the PD mini only steps the voltage down. Its output stays at least 0.7V under its input.

**What to do:** feed the PD mini from a USB-C PD source with a higher voltage.

**More:** [Supply](https://github.com/subtilitas/rcbench/wiki/Screens#supply)

## First start

### Which file belongs to my board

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

**What you see:** `This browser has neither Web Serial nor WebUSB.` or one of the two lines that name only one of them.

**Why:** the web flasher writes through these two interfaces. It works in Chrome or Edge on a desktop computer.

**What to do:** open the page in Chrome or Edge, or flash without a browser:

1. IOmcu: hold BOOTSEL while you connect its USB socket. The module shows the drive `RP2350`.
2. Copy the install file for your board onto the drive.
3. Panel: write `rcbench-panel-merged.bin` with `esptool.py`. The command is in [First run](https://github.com/subtilitas/rcbench/wiki/FirstRun#from-the-release-assets).

### The drive `RP2350` disappears after the copy

**What you see:** the drive closes as soon as the file is copied. Some computers report a removed drive.

**Why:** this is the normal end of the load. The module restarts into its new image.

**What to do:** nothing more. To check, open the IOmcu's USB port in a serial terminal: it prints `rcbench-iomcu: running from slot A` every 3s.

**More:** [The IOmcu's partition table](https://github.com/subtilitas/rcbench/wiki/FirstRun#the-iomcus-partition-table)

### On the rbmod carrier the pins can be edited, or PD mini TX and RX read -1

**What you see:** SETUP has no tile LAYOUT, and OUTPUTS shows a board in place of the cells J2-1 to J2-4. The panel asks `IS THE MODULE ON THE RBMOD CARRIER?`. It can also show `IOmcu has the generic image on the rbmod carrier. Install rcbench-iomcu-rbmod on UPDATES.`

**Why:** the IOmcu runs `rcbench-iomcu`, the image for a module wired by hand. With the carrier's image the pins are fixed.

**What to do:** answer YES, without opening the case:

1. If the question is not on the screen, open SETUP > IOMCU and tap ASK AGAIN under RBMOD CARRIER. It takes a tap while the bench is SAFE and idle.
2. YES opens UPDATES. Hold the control of step 2 IOMCU for 2s. If step 1 PANEL is open, SKIP THIS STEP leads to step 2.
3. After the restart SETUP has the tile LAYOUT.

**Limit:** without RBMOD CARRIER on SETUP > IOMCU the panel cannot ask: no IOmcu answers, or it takes no update over CAN. Load `rcbench-iomcu-rbmod-install.uf2` over USB.

**More:** [The generic image on the carrier](https://github.com/subtilitas/rcbench/wiki/Carrier#the-generic-image-on-the-carrier)

### The panel's settings are gone after flashing over USB

**What you see:** the panel starts with its default settings, and the nodes are not bound.

**Why:** `rcbench-panel-merged.bin` written at 0x0 also covers the part of the flash that holds the settings.

**What to do:**

1. If the card holds a backup, open SETUP > SD CARD > Load settings.
2. Next time use the web flasher. It keeps the settings unless "Keep settings" is cleared under Advanced. With `esptool.py` use `@flash_args`.
3. Before you flash, tap SETUP > SD CARD > Save settings. An update over Wi-Fi keeps the settings.

**More:** [The settings backup](https://github.com/subtilitas/rcbench/wiki/Screens#sd-card-the-settings-backup)

### The IOmcu is found at one start and not at the next

**What you see:** `NO IOMCU` at some starts, with the same wiring.

**Why:** the supply can be too weak. On a computer's USB port or a thin cable the voltage drops while the panel starts.

**What to do:**

1. On a bench wired by hand, use a charger of at least 3A at 5V and a short cable for the panel.
2. On the rbmod carrier, set the USB-C trigger to 15V and use a USB-C PD charger of at least 45W that offers 15V at 3A.
3. If the start still differs, follow [`NO IOMCU` before the menu](#no-iomcu-before-the-menu).

### `INA3221 does not answer at 0x40, but one does at 0x41. Set that address on SENSORS.`

**What you see:** this line in the alert band, sometimes only at some starts.

**Why:** the four A0 solder bridges of the DAOKAI module are open as shipped. Its address then changes between 0x40 and 0x41.

**What to do:** close the A0 bridge to GND on the module. The address is then 0x40.

**More:** [Current monitors](https://github.com/subtilitas/rcbench/wiki/FirstRun#8-current-monitors-ina228-ina3221)

### A tile of the menu reads `SIMULATED`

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

**What you see:** `No test frames returned.`, `Test frames returned with changed data.`, `Some test frames were lost.` or `Test frames lost without a bus error. Test again.`

**Why:** at every start the panel sends test frames over the CAN bus. They did not come back, or came back changed.

**What to do:**

1. Follow the list on the screen from the top.
2. Restart the panel. The test runs again.
3. To look at the menu meanwhile, hold HOLD 2s TO ACKNOWLEDGE. The bench runs in simulation and drives no output.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `No test frames returned.`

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

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `Test frames returned with changed data.` WHAT THIS MEANS reads `Frames arrive with changed data. Check the wiring and bit timing.`

**Why:** frames cross the bus and arrive wrong. A missing terminator reflects them, and the sample point or the bit timing of the two ends can differ.

**What to do:** check in the order of the list on the screen.

1. With the bench off, expect about 60Ω between CANH and CANL.
2. A reading of 120Ω means one terminator is missing.
3. Keep the branch to each board under 30cm.
4. Twist CANH and CANL together. Keep them away from motor wires.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Some test frames were lost.`

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `Some test frames were lost.` WHAT THIS MEANS reads `Some frames are lost, and the bus reports errors.`

**Why:** the bus is marginal. Frames lost with bus errors were corrupted on the wire: by the termination, the timing or the length.

**What to do:** check in the order of the list on the screen.

1. With the bench off, check for about 60Ω between CANH and CANL.
2. Keep the total bus below 5m and each branch below 30cm.
3. Twist CANH and CANL together. Keep them away from motor wires.
4. Check that every connector is fully seated.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Test frames lost without a bus error. Test again.`

**What you see:** the red bar `CAN BUS FAULT` before the menu. The heading is `Test frames lost without a bus error. Test again.` WHAT THIS MEANS reads `Frames arrived intact, then were discarded unread. Not a wiring fault.`

**Why:** the frames arrived intact on the wire, and the panel did not read them in time: a receive buffer overran. The wiring is not the cause.

**What to do:** report it with the numbers.

1. Restart the panel. The test runs again at every start-up.
2. If it returns, take a photo of the numbers on the right of the screen and report the fault.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `Panel disconnected from the bus.` or `Panel is reconnecting.`

**What you see:** the bus-fault screen opens when a link that worked has been lost for 4s. The bar reads `LINK LOST`, the heading `Panel disconnected from the bus.` or `Panel is reconnecting.` WHAT THIS MEANS reads `Too many frames were not confirmed. The controller stopped sending.` or `The controller is waiting for the bus to be quiet before reconnecting. Wait 3s.` The screen stays closed while the bench is ARMED; the alert band reports the lost link then.

**Why:** too many frames were not confirmed, so the panel's CAN controller stopped sending. It waits for the bus to be quiet before it reconnects. A missing confirmation has several causes, among them an IOmcu that lost its power and a cable that came off.

**What to do:** wait. The panel reconnects by itself.

1. Wait 3s. The panel tries to reconnect once a second.
2. If the connection returns on its own, this is not a defect.
3. If the problem remains, take a photo of this screen and report it. Check the IOmcu's power and the CAN wires as under [`NO IOMCU` before the menu](#no-iomcu-before-the-menu).

**More:** [Bus off](https://github.com/subtilitas/rcbench/wiki/Link#bus-off)

### `The link stopped responding.`

**What you see:** the bus-fault screen with the bar `LINK LOST` and the heading `The link stopped responding.` WHAT THIS MEANS reads `The controller is connected to the bus, but no device confirms its frames.` The right column reads `running`.

**Why:** the panel's CAN controller is on the bus, and no device confirms its frames. The IOmcu is off or the wires do not reach it.

**What to do:** check in the order of the list on the screen.

1. Check the IOmcu's power LED. Is it still powered?
2. Check that every connector is fully seated.
3. If both are OK, take a photo of this screen.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `The panel's CAN controller has stopped.` or `Cannot read the controller's state.`

**What you see:** the bus-fault screen with the bar `LINK LOST` and one of these headings. WHAT THIS MEANS reads `The controller stopped and was not restarted. This is a fault in the panel.` or `The driver is not running. No data can be sent.`

**Why:** the controller stopped and was not restarted, or its driver is not running, so no data can be sent. This is a fault in the panel's firmware, not in the connected bench hardware.

**What to do:** report it.

1. Take a photo of this screen and report the fault.

**More:** [The bus-fault screen](https://github.com/subtilitas/rcbench/wiki/Bringup#the-bus-fault-screen)

### `ARM refused: IOmcu gets no heartbeat.`

**What you see:** the line ends with `Check wire IO28 to GPIO 3 or stop button (FAULT 10).` With the setting for a stop button it reads `ARM refused: HWSTOP. Release the stop button or check its wire, IO28 to GPIO 3.`

**Why:** the IOmcu sees no edges on the heartbeat wire. The wire is open, or a stop button in it is pressed.

**What to do:**

1. Release the stop button.
2. Check the wire from IO28 on the panel's header P3 to GPIO 3 of the IOmcu. On the rbmod carrier GPIO 3 is on J3.
3. Hold ARM again.

**More:** [The heartbeat wire](https://github.com/subtilitas/rcbench/wiki/FirstRun#3-the-heartbeat-wire)

### `The supply stays off: the IOmcu is still stopped from before. Press STOP, then hold it 2s.`

**What you see:** the band shows `FAULT 01`, and the supply does not switch on. For the 5V of the programming ports the line begins `PROG 5V stays off: the IOmcu is still stopped from before.`

**Why:** the link was silent for 200ms, for example while the panel restarted. The IOmcu holds its failsafe until it is cleared. The 2s hold of the ON clears it, but only with the bench SAFE, FAULT 01 as the only fault and no programming port held.

**What to do:**

1. Press STOP. The bench stays SAFE, and no output switches on.
2. Hold STOP for 2s. The reset clears the failsafe.
3. Hold the ON again for 2s. A restart is not needed.

**More:** [Failure behaviour](https://github.com/subtilitas/rcbench/wiki/Link#failure-behaviour)

### `The supply stays off: no heartbeat (FAULT 10). Check stop button and heartbeat wire.`

**What you see:** the band shows `FAULT 10`, and the supply does not switch on. For the 5V of the programming ports the line reads `PROG 5V stays off: the IOmcu gets no heartbeat. Check stop button and heartbeat wire.`

**Why:** the IOmcu sees no edges on the heartbeat wire. The wire is open, or a stop button in it is pressed. STOP on the panel does not clear this.

**What to do:**

1. Release the stop button.
2. Check the wire from IO28 on the panel's header P3 to GPIO 3 of the IOmcu.
3. Hold the ON again for 2s.

**More:** [The heartbeat wire](https://github.com/subtilitas/rcbench/wiki/FirstRun#3-the-heartbeat-wire)

### `Panel and IOmcu have firmware that does not fit, ARMED is blocked. Update on UPDATES.`

**What you see:** this line in the alert band. The splash marks the IOmcu step failed beside the version the IOmcu reported.

**Why:** the IOmcu reports another major version of the link protocol than the panel. The panel treats it as absent: the link stays down, no write reaches the IOmcu and its outputs stay off.

**What to do:** bring both boards to one release.

1. Open UPDATES.
2. Update the IOmcu or the panel, so that both run firmware of one release. If no update starts over CAN, load the install file over USB ([Which file belongs to my board](#which-file-belongs-to-my-board)).

**More:** [Protocol](https://github.com/subtilitas/rcbench/wiki/Link#protocol)

### `THE IOMCU HUNG AND RESTARTED ITSELF. HOLD ARM TO GO ON; REPORT IT IF IT RETURNS`

**What you see:** this line in the alert band, with `FAULT 80` in the band.

**Why:** the IOmcu's watchdog restarted it after its main loop stood still for 500ms. Its outputs are off. The bench is SAFE and the supply's output is off. The IOmcu's console prints `reset LOOP_WATCHDOG`.

**What to do:** hold ARM to go on.

1. Hold ARM for 2s. The fault goes with the next ARM, with ARM + START's FAILSAFE CLEAR or with STOP's reset.
2. If it returns, report it with the version of the IOmcu.

**More:** [IOmcu loop watchdog](https://github.com/subtilitas/rcbench/wiki/Safety#iomcu-loop-watchdog)

## STOP and safety stops

### `STOP is latched: hold STOP 2s to reset it.`

**What you see:** ARM, OUTPUT ON, PROG 5V ON or the start of a test is refused with this line. STOP stays red in a light frame and the arm chip reads STOP in place of SAFE or ARMED.

**Why:** a STOP latches: it stays when the finger lifts, when the screen changes and when the link comes back. An ARM does not clear it.

**What to do:** reset the STOP.

1. Hold STOP for 2s on one unbroken contact. The fill fades from red to the colour of the frame.
2. Hold ARM, OUTPUT ON or PROG 5V ON for 2s again. The bench stays SAFE after the reset.

**Limit:** the IOmcu must report all outputs off within 2s, and no second touch may break the hold ([STOP not reset](#stop-not-reset-after-the-hold)).

**More:** [STOP as an emergency stop](https://github.com/subtilitas/rcbench/wiki/Stop)

### STOP not reset after the hold

**What you see:** the band reads `STOP not reset: the IOmcu did not report all outputs off in 2s. Hold STOP 2s again.` or `STOP not reset: a second touch or a touch dropout broke the hold. Hold STOP 2s again.`

**Why:** the first line: the IOmcu did not read all outputs off within 2000ms, so the latch stands and the heartbeat stays withheld. The second line: a second contact, a lost touch or a touch controller that did not answer for 100ms broke the hold.

**What to do:** hold STOP again.

1. Hold STOP for 2s on one contact. Keep every other finger off the screen.
2. If the first line returns, check that the supply output and the PROG 5V are off and the link is up.

**More:** [STOP as an emergency stop](https://github.com/subtilitas/rcbench/wiki/Stop)

### `The screen stood still for 1s, so all is off. Hold ARM to go on; report it if it returns.`

**What you see:** this line in the alert band after the screen drew again.

**Why:** the render loop did not move for 1000ms while the bench was ARMED, while the supply output was on, or while a run on a servo node was under way. The bench stopped itself as STOP does: the heartbeat dropped and the outputs switched off.

**What to do:** hold ARM to go on.

1. Hold ARM for 2s. A loop that recovers arms nothing and switches nothing on.
2. If it returns, report it.

**More:** [Render-loop watchdog](https://github.com/subtilitas/rcbench/wiki/Safety#render-loop-watchdog)

### `The touchscreen does not answer, ARMED is blocked. Switch the panel off and on.`

**What you see:** this line in the alert band after the start screen. It has no x.

**Why:** the touch controller did not answer at the start. The alert stays until a restart because no touch is there to tap with. The bench starts SAFE and cannot switch to ARMED.

**What to do:** restart the panel.

1. Switch the panel off and on.

**More:** [The alert band](https://github.com/subtilitas/rcbench/wiki/Screens#the-alert-band)

### The panel restarted after a fault, or after its supply voltage dropped

**What you see:** after the start screen the alert band reads `The panel restarted after a fault of its firmware. Report it (PANIC).` or `The panel restarted: its supply voltage dropped (BROWNOUT). Check cable and supply.`

**Why:** the panel's last reset was a fault of its firmware (PANIC, INT\_WATCHDOG, TASK\_WATCHDOG, WATCHDOG or CPU\_LOCKUP) or a drop of its supply voltage (BROWNOUT or POWER\_GLITCH). The bench starts SAFE as at every start.

**What to do:** act by the word in the brackets.

1. After a fault of the firmware: report it with the word in the brackets.
2. After a drop of the supply voltage: check the cable and the supply. Use a short cable and a charger as under [The IOmcu is found at one start and not at the next](#the-iomcu-is-found-at-one-start-and-not-at-the-next).

**More:** [A start in the fault log](https://github.com/subtilitas/rcbench/wiki/Screens#a-start-in-the-fault-log)

### `Cannot switch to ARMED: the IOmcu update is running. Wait for its end.`

**What you see:** ARM, the supply's OUTPUT ON, PROG 5V ON or the start of a programmer is refused with a line of this kind. The IOmcu's update reads `Cannot switch to ARMED: the IOmcu update is running. Wait for its end.`, the C6 radio's `Cannot switch to ARMED: the C6 radio update is running. Wait for its end.`, and a wireless device's `Cannot switch to ARMED: a wireless device is being updated. Wait for its end.` The other three read `Supply stays off: the Dial update is running. Wait for its end.`, `PROG 5V stays off: the IOmcu update is running. Wait for its end.` and `Programmer not started: the node update is running. Wait for its end.`

**Why:** an update runs: the one of the IOmcu, of the C6 radio, or of the Dial, the power node or the balance node. Wi-Fi does not start meanwhile. OFF, DISARM, STOP and a programmer's LEAVE are never refused.

**What to do:** wait for the end of the update.

1. Wait until the update ends. The panel shows its progress on UPDATES.
2. Hold ARM, the ON or the programmer's start again.

**Limit:** how long an update takes is not measured.

**More:** [The update over SDIO](https://github.com/subtilitas/rcbench/wiki/C6#the-update-over-sdio)

### `Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.`

**What you see:** this line when ARM is held, or `PROG 5V stays off: a programmer holds a port. Tap LEAVE there first.` when PROG 5V ON is held. The arm chip reads `SAFE PROG 2` in amber, with the number of the port.

**Why:** a servo programmer session holds a programming port and its 5V. ARM is off on the other SERVO screens and on MOTOR & ESC while it does. Leaving SERVO keeps the held port.

**What to do:** leave the programmer.

1. Open the programmer on SERVO.
2. Tap LEAVE.
3. Hold ARM or PROG 5V ON again.

**More:** [The programming port](https://github.com/subtilitas/rcbench/wiki/Carrier#the-programming-port)

## Updates

### `IOmcu cannot update over CAN. Install firmware once via USB.`

**What you see:** this line in the alert band after a start.

**Why:** the IOmcu's flash has no partition table. This is the case with 0.18.0 and older, and with an image loaded without its install file.

**What to do:**

1. Load the install file for your board once over USB ([Which file belongs to my board](#which-file-belongs-to-my-board)).
2. Later updates come from the panel over CAN, on UPDATES.

**More:** [The IOmcu over CAN](https://github.com/subtilitas/rcbench/wiki/FirstRun#the-iomcu-over-can)

### `GitHub sent an answer the panel cannot use: try again later.` on a panel of 0.23.18 or older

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

**More:** [Updates](https://github.com/subtilitas/rcbench/wiki/Screens#updates)

## Servo and receiver

### A servo on J2 of the rbmod carrier does not move

**What you see:** the servo on J2 stands still while SERVO is ARMED.

**Why:** PORT is on a programming port of J1, the position on J2 is not bound as SERVO PWM, or J2 has no supply. An image of 0.24.0 or older calls J2 `OUTPUTS` in the list PORT.

**What to do:**

1. Open SETUP > OUTPUTS, choose SERVO PWM and tap the cell of the position, J2-1 to J2-4.
2. Open SERVO, tap PORT and choose `J2 SERVO OUTPUTS`.
3. J2 gets its power from the PD mini. Set it up ([`NOT ANSWERING`](#not-answering-or-simulated-switch-on-in-pd-mini-on-supply)).
4. Hold ARM for 2s.

**More:** [Carrier: On the panel](https://github.com/subtilitas/rcbench/wiki/Carrier#on-the-panel)

### The servo test drives the wrong connector

**What you see:** the servo stands still, and another one moves.

**Why:** the servo tester drives either the servo outputs or one programming port, never both. It keeps the choice over a restart.

**What to do:**

1. Read the PORT button on SERVO. It names what is driven, for example `J2-1,2 SERVO PWM` on the rbmod carrier or `GPIO 2 SERVO PWM` on a module.
2. Move the servo's plug to that connector, or tap PORT and choose the right one.

**More:** [The programming port](https://github.com/subtilitas/rcbench/wiki/Carrier#the-programming-port)

### J1-1 is not at the first position of J1

**What you see:** the servo is on position 1 of J1, PORT reads `J1-1 PROG PORT`, and another position moves.

**Why:** the carrier is a V1 and the panel counts it as a V2 ([V1 or V2](https://github.com/subtilitas/rcbench/wiki/Carrier#v1-or-v2)), or the numbers are those of an older release. They changed with `v0.24.1-rc1`; on a V2:

| J1 position | GPIO | From `v0.24.1-rc1` | 0.24.0 and older |
|---|---|---|---|
| 1 | 0 | J1-1 | PROG PORT 4 |
| 2 | 13 | J1-2 | PROG PORT 1 |
| 3 | 14 | J1-3 | PROG PORT 2 |
| 4 | 15 | J1-4 | PROG PORT 3 |

**What to do:** open SETUP > LAYOUT. It draws J1 and J2 with the names of the running firmware. Seen from the front, position 1 is on the right.

**More:** [Connectors J1 and J2](https://github.com/subtilitas/rcbench/wiki/Carrier#connectors-j1-and-j2)

### Which way round a servo plug goes on J1 and J2

**What you see:** three pins one above the other, without a guide for the plug.

**Why:** the connectors are plain pin headers.

**What to do:** on the rbmod V2 plug the servo with its signal wire up. Signal is on top, + in the middle, GND at the bottom. On the V1 plug it with its signal wire down: GND is on top, signal at the bottom.

**More:** [Connectors J1 and J2](https://github.com/subtilitas/rcbench/wiki/Carrier#connectors-j1-and-j2)

### A servo on J1 has power and does not move

**What you see:** PROG 5V reads ON, the chosen PROG PORT is the servo's position, and the servo gets no pulse.

**Why:** the carrier is a V1 and the panel counts it as a V2. The two wire J1's positions to the GPIOs in another order.

**What to do:** at SAFE with every supply off, open SETUP > LAYOUT and tap V1 at CARRIER. Then choose the PROG PORT of the servo's position again.

**More:** [V1 or V2](https://github.com/subtilitas/rcbench/wiki/Carrier#v1-or-v2)

### A servo on J1 has no power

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

**What you see:** this line while a servo moves. The number after CH is the channel.

**Why:** the module's 0.1Ω shunt reads up to 1.638A. A larger servo draws more for a few ms at the start of a move. The reading is a lower bound. The bench stays on.

**What to do:** to read higher currents on the servo rails:

1. Switch off the supply and solder a second 0.1Ω shunt on top of the one of CH1 and of CH2.
2. On SETUP > SENSORS set 0x40 CH1 shunt and 0x40 CH2 shunt to 50.0mΩ. The range is then 3.28A.
3. To hide the line only, set Range warnings to OFF on SETUP > SENSORS > SENSOR BUS.

**More:** [Full scale of the rail channels](https://github.com/subtilitas/rcbench/wiki/Carrier#full-scale-of-the-rail-channels)

### RECEIVER shows `NO SIGNAL`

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

**More:** [SENSORS: the output encoder](https://github.com/subtilitas/rcbench/wiki/Screens#sensors-the-output-encoder)

## Motor and ESC

### The ESC beeps while the bench is SAFE

**What you see:** the ESC repeats its tones until ARM.

**Why:** the bench sends no signal before ARM, and the ESC reports a missing signal. This is not a fault.

**What to do:**

1. Hold ARM for 2s. The bench then sends the signal.
2. To make the ESC quieter, change the beep volume of AM32, or the beep and beacon strength of BLHeli\_S and Bluejay, on MOTOR & ESC > PROGRAM.

**More:** [A stopped pin is driven low](https://github.com/subtilitas/rcbench/wiki/DShot#a-stopped-pin-is-driven-low)

### The ESC beeps after ARM and the motor does not start

**What you see:** the bench is ARMED with MOTOR PWM, and the ESC does not accept zero throttle.

**Why:** the ESC is calibrated to a transmitter whose shortest pulse is under the bench's 1000us.

**What to do:**

1. Open MOTOR & ESC > OPTIONS.
2. Set Idle pulse to the transmitter's shortest pulse or lower.
3. Set Full pulse to its longest pulse or higher. Example: a transmitter with 985us to 2012us needs 980us and 2020us.
4. Tap SAVE, then hold ARM again.

**More:** [Help: Motor settings](https://subtilitas.github.io/rcbench/help/motor-settings.html)

### The ESC runs and shows no telemetry

**What you see:** no RPM (revolutions per minute) on MOTOR & ESC while the motor turns.

**Why:** the pin is bound to DSHOT300 or DSHOT600. These protocols have no way back.

**What to do:**

1. Switch the bench to SAFE and open SETUP > OUTPUTS.
2. Bind the pin to DSHOT300 BIDIR or DSHOT600 BIDIR.
3. RPM comes from every ESC that answers. Voltage, current and temperature come only from firmware with extended telemetry.

**More:** [Bidirectional DShot](https://github.com/subtilitas/rcbench/wiki/DShot#bidirectional-dshot)

### The RPM is wrong by a fixed factor

**What you see:** the RPM differs from a tachometer by the same factor at every speed.

**Why:** Motor poles does not match the motor. The default is 14.

**What to do:** count the magnets of the bell and set Motor poles on MOTOR & ESC > OPTIONS.

**More:** [Pole count](https://github.com/subtilitas/rcbench/wiki/DShot#pole-count)

### An ESC with BLHeli\_32 cannot be programmed

**What you see:** PROGRAM has no entry for BLHeli\_32.

**Why:** the information needed to read its settings is not published.

**What to do:** use the maker's tool for the settings. Identification, DShot commands and telemetry work on the bench.

**More:** [ESCs with BLHeli\_32 firmware](https://github.com/subtilitas/rcbench/wiki/BLHeli32)

## Nodes and Bluetooth

### Which node do I need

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

**What you see:** this line in the alert band when ARM is held on MOTOR & ESC or ESC STICK.

**Why:** INA228 source is NODE, and no reading of the power node came in the last 100ms.

**What to do:**

1. Switch the node on and wait until SETUP > WIRELESS shows its link.
2. If no node is bound, tap Scan for node, then the node, then BIND.
3. To run without the node, set INA228 source to WIRED.

**More:** [The power node on WIRELESS](https://github.com/subtilitas/rcbench/wiki/Screens#wireless-the-power-node)

### `SERVO NODE: ITS RAIL MAY STILL BE ON. PULL THE NODE'S SUPPLY.`

**What you see:** the line ends with `BENCH OUTPUTS OFF`. It can name ports in place of the rail, for example `S3` or `S1-S3`. Every ARM is refused with `NO ARM: THE SERVO NODE HAS NOT TAKEN AN OFF.`

**Why:** the panel sent an OFF, and the servo node did not take it within 1000ms. The panel switched every output of the bench off and repeats the OFF.

**What to do:**

1. Keep away from the servos at the node. Pull the node's supply.
2. The band can then read `SERVO NODE LOST, OUTPUT ON: ALL OFF. MOVE IT CLOSER. PRESS STOP, THEN HOLD IT 2s, THEN ARM`. This is the lost link.
3. Reset the STOP: hold it for 2s.
4. Connect the node's supply again and wait until SETUP > WIRELESS shows its link.

**More:** [An OFF the node does not take](https://github.com/subtilitas/rcbench/wiki/Nodes-servo#an-off-the-node-does-not-take)

### `NO FIRMWARE` for the power node on UPDATES

**What you see:** a tap reads `This release has no firmware for this device: check for a newer one.`

**Why:** the node is a Waveshare ESP32-C6-Touch-LCD-1.47. This board is discontinued, and releases carry no image for it.

**What to do:** keep the node with the firmware it has. For a new node use the round node.

**More:** [The discontinued C6-1.47 node](https://github.com/subtilitas/rcbench/wiki/Nodes#the-discontinued-c6-147-node)

### A small cell on the 1.69 node gets hot on USB

**What you see:** the cell warms up or swells while USB-C is connected.

**Why:** the charger of the Waveshare ESP32-S3-Touch-LCD-1.69 may give more current than the cell takes. Three boards charge with an estimated 350mA at most, the schematic sets 2A. No firmware changes it.

**What to do:**

1. Unplug USB-C, then take the cell off the board. Do not use the cell again.
2. Connect USB-C only without a cell, or with a cell of 2000mAh or more that is rated for 2A.
3. Charge a smaller cell on a separate charger, until the board's charge current is measured and the cell's maker allows it.

**More:** [The 1.69 node's charger](https://github.com/subtilitas/rcbench/wiki/Nodes-ws169#the-charger)

### The 1.69 node goes dark when the PWR key is let go

**What you see:** on its cell the screen lights while PWR is held and goes dark on release.

**Why:** boards before V2 wire the power hold to another pin (IO35, not IO41). The image does not hold the power there.

**What to do:** read the version printed on the board. Use a board V2.0 or newer.

**More:** [The 1.69 node](https://github.com/subtilitas/rcbench/wiki/Nodes-ws169#pins)

## SD card, files and Wi-Fi

### `Card is not FAT32 or exFAT. Format it on a computer.`

**What you see:** this line on LOGS, or `not FAT32/exFAT` at the start.

**Why:** the card is formatted with NTFS or another file system, or it has a GPT partition table.

**What to do:**

1. Copy the files you need from the card. Formatting erases it.
2. Format the card on a computer with FAT32 or exFAT and an MBR partition table. The panel formats no card.
3. Put the card in and tap RESCAN.

**More:** [The SD card's format](https://github.com/subtilitas/rcbench/wiki/Screens#the-sd-cards-format)

### A run is not recorded

**What you see:** the band names the card when a run starts, with one of the five messages in the table.

**Why:** no run file was created. The run itself goes on.

**What to do:** find the message in the table and do what its last column says.

| Message | What happened | What to do |
|---|---|---|
| `No card: this run is not recorded. Insert one, then arm again.` | nothing is mounted, so the run was never opened | Insert a card, then hold ARM again. |
| `The card is not FAT32 or exFAT: run not recorded. Format it on a computer.` | the card holds no FAT volume, so nothing is mounted | Format the card on a computer. |
| `The card does not read: this run is not recorded. Insert it again.` | the card would not list or look up a name, or it does not mount | Insert the card again. |
| `The card takes no file: run not recorded. Check its lock slider, or delete files in FILES.` | no run number could be created | Check the lock slider, or delete files in FILES. |
| `The card is too slow: run not recorded. Use another card.` | every row was dropped, so there is no file for this run | Use another card. |

**More:** [The card's messages in a run](https://github.com/subtilitas/rcbench/wiki/Screens#the-cards-messages-in-a-run)

### A recording has gaps or ends early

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

**More:** [The card's messages in a run](https://github.com/subtilitas/rcbench/wiki/Screens#the-cards-messages-in-a-run)

### The browser page does not show the latest logs

**What you see:** the right pane shows `USER/LOGS`, without the run you look for.

**Why:** `USER/LOGS` holds the reports of the automatic test, LIMIT RUN and RUDDER AUTO. The logs of ARMED and supply runs are in `BENCH/LOGS`.

**What to do:**

1. In the left pane open `BENCH`, then `LOGS`. The first tap selects a folder, the second opens it.
2. To keep all logs in one folder, set Auto log folder on SETUP > SD CARD to `USER/LOGS`.

**More:** [Which logs are written, and where](https://github.com/subtilitas/rcbench/wiki/Screens#sd-card-which-logs-are-written-and-where)

### Files carry a date of 1980

**What you see:** a computer shows 1980 for files the bench wrote. INFO on FILES reads `not known`.

**Why:** the panel has no clock that runs without power. The time is unset after each power-on.

**What to do:** open WI-FI and join your home network. The panel then takes the time from the internet. Files written before that keep their date.

**More:** [Time zone and the clock](https://github.com/subtilitas/rcbench/wiki/Screens#panel-time-zone-and-the-clock)

### The buttons on WI-FI are grey

**What you see:** the card on the right reads `Wi-Fi requires SAFE, the supply output off,` and `and no open recording session.`

**Why:** the radio starts only in this state.

**What to do:**

1. Tap DISARM.
2. Switch the supply's output off.
3. If the card reads `Wi-Fi stays off, the IOmcu or C6 radio update is running: wait for its end.`, wait for the end of the update.
4. Start Wi-Fi again.

**More:** [Wi-Fi](https://github.com/subtilitas/rcbench/wiki/Screens#wi-fi)
