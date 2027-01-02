# The sensor nodes

<sub>**English** · [Deutsch](Nodes-de.md)</sub>

Nodes are small add-on devices for the RCbench. They send their values to the
panel over Bluetooth, with no cable. Every node is an extra: the RCbench works
without them. Get one once you want to measure or drive exactly that.

## Which node helps me with what?

| Node | What it is good for | Without the node | More |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/casing/lcd169_case_assembled.png" alt="Computer picture: the angle node with its clip" width="160"><br>**Angle node** | You clip it onto a control surface. It measures how far the surface turns. | Servos run and can be set; the angle of the surface is missing. | [The angle node](Nodes-angle.md) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/casing/display_node_xt60_case.png" alt="Computer picture: the power node with its screen and yellow battery plug" width="160"><br>**Power node** | You plug it between the battery and the motor controller. It measures voltage, current and power of the motor. | The motor runs; these three values are missing unless your motor controller sends them itself. | [The power node](#the-power-node) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/balance_node_extra_2m.png" alt="Computer picture: the balance node, on the left the sensor on its cable, on the right the box" width="160"><br>**Balance node** | It measures how much motor and propeller vibrate. The panel tells you where the balance weight goes. | BALANCE shows example values only. | [Balancing](Balance.md) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/es3c28p.png" alt="Computer picture: the screen of the servo node, without the board that holds the plugs" width="160"><br>**Servo node(9x)** | It has 9 more places for servos, S1 to S9. Handy for a whole model. | You plug the servos into J1 or J2, 4 places each. | [The servo node](RemoteServo.md) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/wit_imu.png" alt="Computer picture: the motion sensor" width="160"><br>**Motion sensor (IMU)** | A ready-made sensor that measures the angle of a control surface, as the angle node does. | As with the angle node. You need only one of the two. | [The Bluetooth IMU](IMU.md) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/m5dial.png" alt="Computer picture: the Dial, a round knob" width="160"><br>**Dial** | A knob with no cable. It sets throttle or servo more finely than a finger. | You set everything on the panel. | [The Dial](Dial.md) |

For the servo node the picture shows the screen alone, without the board that
holds the plugs.

## Connect a node to the panel

![SEARCH: two nodes found, on the right SCAN AGAIN and UNBIND](img/setup-wireless-search.png)

You do this once for each node. After that the panel finds it again by itself.

1. Switch on the RCbench and the node. Wake a small node without a screen with its
   RESET key. The top of the panel shows SAFE (at rest,
   no signal).
2. In the menu tap SETUP, then WIRELESS.
3. On the left tap the name of the node, for example POWER NODE.
4. Set the top row to ON with `>`. Wait until the left list stops showing
   BLUETOOTH STARTING.
5. Tap Scan for node. The row is Scan for sensor for the motion sensor and Scan
   for Dial for the Dial. The scan takes 10s.
6. Tap the device found, then BIND.
7. Tap SEARCH at the top left, then SAVE. If it shows SAVED already, you are
   done.

If the scan finds nothing: bring the node closer, switch it off and on, and tap
SCAN AGAIN. The servo node needs a second step after this, the pairing:
[The servo node](RemoteServo.md#connect-it-once).

## The power node

![The power node's screen: voltage, current and power, beside them the highest and the lowest value](img/node-values.png)

The power node shows how much your motor draws from the battery: voltage in volts,
current in amperes and power in watts. You see, for example, whether another
propeller overloads the motor controller.

**What you need:** the power node, a motor fixed in place with its motor
controller and battery. The node goes into the lead between the battery and the
motor controller. The version with a screen gets its supply voltage from the same
battery.

**The first measurement:**

1. Take the propeller off. The battery is not plugged in yet.
2. Plug the motor controller into the node's output, then the battery into its input.
   The node's screen comes on.
3. Connect the node: SETUP > WIRELESS > POWER NODE, the steps
   [above](#connect-a-node-to-the-panel).
4. In the same list set INA228 source to NODE with `>`. The panel then takes the
   node's values. Tap SAVE. If your measuring board has XT90 plugs, tap Board
   further down in the list and choose XT90. The node keeps this choice.
5. Open MOTOR & ESC in the menu. Voltage, current and power are on the right.
6. Hold ARM (switch on) for 2s and open the throttle slowly. Current and power
   rise.
7. Tap DISARM (switch off).

How to connect the motor controller itself is under
[Motor & ESC](Screens-bench.md#motor--esc).

**To work without the node again,** set INA228 source back to WIRED. Otherwise the
motor cannot be switched on, because the panel waits for the values.

### Extras

- **Another measuring board:** The node holds a measuring board, and Board says which.
  The factory setting fits the board from MATEK. With XT90 plugs choose XT90.
  If the voltage reads a quarter of the real one and the current has a minus sign, the
  choice is wrong, or the node's software is older than the choice. For any
  other board set its shunt at Node shunt:
  [The power node's parts](#the-power-nodes-parts).
- **Another version:** The power node also comes small and without a screen, and as
  the [round node](Nodes-round.md). Both have a small battery of their own.
- **More on the screen:** You set curves, light and name on the node:
  [The nodes' own settings](Nodes-setup.md).
- **Blue blinking:** A small node without a screen waits for the panel:
  [The status LED](Nodes-led.md).

## Details

A sensor node is an ESP32-C6 board on its own LiPo cell that sends finished
readings over Bluetooth LE (Low Energy, BLE). It has no wire to the bench.
The power node reads an INA228 board in the ESC's (electronic speed
controller's) power path: the MATEK I2C-INA-BM, or another at 0x40 to
0x4F ([The INA228](#the-ina228)). The balance node reads an
accelerometer axis and an index sensor and sends a balance report every
250ms. The display node is the power node on a 2.8" ESP32-S3 touch display
board, powered from the pack, which also shows its readings on its own
screen ([The display node](#the-display-node)). The round node and the
1.69 node are the node image on two Waveshare touch-display boards: each
runs the power role or the angle role ([The round node](#the-round-node)).
The angle node sends a control surface's angles ([The angle node on the panel](Nodes-angle.md)).

The power node is a measurement, not a protection. No limit or trip of the
bench reads it, as none reads the wired INA228. With INA228 SOURCE NODE a
run ends on the node's dropouts as on any measurement sensor's
([The panel](#the-panel)).

Waveshare, MATEK, GERUI, Texas Instruments, Analog Devices and Vishay are
names of their owners, and
Bluetooth is a trademark of its owner. rcbench is independent: it is not
affiliated with, endorsed by or sponsored by them. The names say which
parts the node is built from.
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer) holds
the project's notice.

| Part | Where |
| --- | --- |
| the packets, the UUIDs (universally unique identifiers), the control writes, the advertising, the 20ms windows | `protocols/rcnode`, no pin driver |
| start-up, the once-a-second step, sleep and wake | `firmware/node/main/common/node_main.c` |
| the battery and sleep decisions, under the host suite | `firmware/node/main/common/node_policy.c` |
| the C6-Zero's status LED: the rules under the host suite, the WS2812 on the RMT | `shared/ncore/ncore_led.c`, `firmware/node/main/board/node_led.c` |
| the GATT (generic attribute profile) server and the advertising on NimBLE | `firmware/node/main/common/node_ble.c` on the node core's peripheral, `firmware/nodecore/ble/nc_ble.c` |
| the power role: the INA228, the windows, the accumulators | `firmware/node/main/sensor/node_pwr.c` |
| the power role's search of the INA228's address and its shunt setting, under the host suite | `firmware/node/main/sensor/node_pwr_sens.c` |
| the INA228 driver, the IOmcu's own | `shared/sense/ina228.c`, `shared/sense/sense_bus.c` |
| the balance role: the ADC stream, the index, the report, the battery | `firmware/node/main/sensor/node_bal.c` |
| the ADC frames, the scale, the index and the demodulator, under the host suite | `shared/vibe` |
| the power node's battery reading | `firmware/node/main/common/node_bat.c` |
| each board's pins, INFO board byte and update kind | `firmware/nodecore/include/nc_board_*.h`, mapped to the node's names by `firmware/node/main/board/node_board.h` |
| the display node's screen: values, highest and lowest, touch, formats, drawing, under the host suite | `firmware/node/main/screen/node_view.c` |
| the display node's graph model: windows, columns, axes, PEAK, run clock, Wh and Ah, under the host suite | `firmware/node/main/screen/node_graph.c` |
| the display node's 8 TMP1075 temperature sensors and their codec, under the host suite | `firmware/node/main/sensor/node_temp.c`, `shared/sense/tmp1075.c` |
| the display node's splash and SETUP, the I2C SCAN, under the host suite | `firmware/node/main/screen/node_setup.c`, `firmware/node/main/screen/node_setup_view.c`, `firmware/node/main/common/node_scan.c` |
| the words on the nodes' own screens, under the host suite | `shared/text/include/node_text.def`, `firmware/node/main/screen/node_text.c` |
| the node's own settings (NAME, INA228 ADDRESS, SHUNT) and RCNODE_T_CONFIG, the rules under the host suite | `firmware/node/main/common/node_store.c`, `firmware/node/main/common/node_set.c` |
| the panel's side of the node's own settings, under the host suite | `shared/node_link/node_cfg_link.c` |
| the display node's display and touch | `firmware/nodecore/lcd/nc_lcd.c` and `ili9341.c` (through `firmware/node/main/board/node_lcd.c`), `firmware/nodecore/touch/nc_touch.c`, `firmware/node/main/screen/node_disp.c` |
| the values its screens show | `firmware/node/main/screen/node_vals.c` |
| the code the nodes and the Dial share: boards, display, touch, cell and latch, store, BLE base, role rules | [The node core](Nodes-core.md): `firmware/nodecore`, `shared/ncore` |
| the round node's and the 1.69 node's faces, SETUP and angle role | [The round node's screens](Nodes-round.md), [The 1.69 node](Nodes-ws169.md) |
| the console | `firmware/node/main/common/node_console.c` |
| the servo role: the UART link to the Core2350B, the pump, the console's `srv`, the frames to the panel | `firmware/node/main/servo/node_srv_link.c`, `firmware/node/main/servo_ble/node_srv_stream.c`, `firmware/node/main/servo/node_srv.c` |
| the servo node's safety decisions and its poll, under the host suite | `firmware/node/main/servo/node_srv_policy.c`, `firmware/node/main/servo/node_srv_poll.c` |
| the servo node's heartbeat and RUN pins | `firmware/node/main/servo/node_srv_hb.c` |
| the panel's central for the power node: scan, bind, INFO's check, the RUN marker, the SHUNT write, under the host suite | `shared/ui/wireless/pnode_ctl.c` |
| the panel's readings, totals, peaks and dropout rule, under the host suite | `shared/ui/wireless/pnode_meter.c` |
| SETUP > WIRELESS' POWER NODE entry | `shared/ui/wireless/wireless_pnode.c` |
| the panel's `blec` task client and the control task's glue | `firmware/panel/main/panel_pnode.c` |

## The power node's parts

| Part | Use |
| --- | --- |
| Waveshare ESP32-C6-Zero | ESP32-C6FH4 with 4MB flash in the package, USB-C (USB Serial/JTAG), LDO (low-dropout regulator) from the 5V pin to 3.3V: ME6217C33M5G on Waveshare's schematic, ME6217C33M6G on the seller's listing; the part on the delivered boards is not confirmed, WS2812 RGB LED on GPIO8, BOOT key on GPIO9, RESET key |
| GERUI CD42 charge and boost module | charges the cell from VIN (4.5V to 5V) and boosts it to 5V on OUT |
| a 1S LiPo cell | on the module's BAT |
| an INA228 board | the MATEK I2C-INA-BM: INA228, 200µΩ shunt, address 0x45, XT60 in and out; the module with XT90 plugs, print BIFRC V1.1, shunt print 0m50: choose [BOARD XT90](#the-ina228); the highest pack voltage it takes is not known; supply 3.3V on V, not 5V; or another INA228 board: address 0x40 to 0x4F, its shunt set as NODE SHUNT, 50 to 10,000µΩ |
| 2 × 200kΩ, 1 × 100nF | the battery divider |
| 2 × 2.2kΩ | I2C (Inter-Integrated Circuit) pull-ups to 3.3V |

The board's USB VBUS reaches its 5V pin through a B5819WS Schottky diode
(the board's schematic). With the module's OUT on the 5V pin, nothing feeds
back into a USB cable.

## Wiring

| From | To | Note |
| --- | --- | --- |
| cell + | CD42 BAT+ | |
| cell − | CD42 BAT− | |
| CD42 OUT 5V | ESP32-C6-Zero 5V | the board's LDO makes 3.3V |
| CD42 OUT GND | ESP32-C6-Zero GND | |
| CD42 BAT+ | 200kΩ to GPIO3 | the top of the divider |
| GPIO3 | 200kΩ to GND, 100nF to GND | the bottom of the divider; GPIO3 is ADC1 channel 3 |
| ESP32-C6-Zero GPIO19 | MATEK SDA | 2.2kΩ from SDA to 3V3 |
| ESP32-C6-Zero GPIO18 | MATEK SCL | 2.2kΩ from SCL to 3V3 |
| ESP32-C6-Zero 5V | MATEK 5V | the INA228's supply |
| ESP32-C6-Zero GND | MATEK G | the node's only ground |

The lead to the MATEK is 10cm or shorter. The bus runs at 400kHz. The
firmware switches the pads' own pull-ups off; the bus runs on the 2.2kΩ
pull-ups and the module's own.

The divider draws 10.5µA from the cell at 4.2V, also while the node is
asleep or off.

**Before the first connect.** The rail the MATEK's I2C pull-ups go to is not
known. Power the MATEK alone from 5V, leave SDA and SCL open, and measure
each against G: both must read 3.3V or less. A higher reading needs a level
shifter; the ESP32-C6's pins take 3.3V.

### The ground rule

The node's GND is the MATEK's G, and G is the pack's negative. The cell's
negative is the node's GND too. The node has no other wire: the measured
path is separate from the bench.

- No USB cable on the node while a pack is on the XT60. The cable's ground
  is then the pack's negative, and a laptop or the panel on the same USB tree
  closes a loop through the ESC's return.
- Charge the node with the XT60 unplugged, or from a power bank with nothing
  else on it.
- The node's case insulates the board from the shunt side of the module.

## The CD42 module

The GERUI "5V 2A Laderegler" carries a chip marked CD42 and a 4-LED charge
indicator (25%, 50%, 75%, 100%).

| Terminal | Use |
| --- | --- |
| VIN | 4.5V to 5V from a source of 2A to 3A, to charge |
| BAT | the 3.7V cell |
| OUT | 5V, boosted from the cell |
| KEY | a button |

Not known, and measured on the first module:

- the light-load auto-shutdown threshold: the load current under which the
  module switches OUT off;
- the module's quiescent current at the cell;
- whether KEY or a load starts the boost.

**What the sleep policy assumes.** The module keeps OUT at 5V while the node
sleeps. The sleep load on OUT is the ESP32-C6 in deep sleep (7µA, the chip's
figure), the board's LDO and WS2812 at idle (not measured), the MATEK's own
regulator if it has one (not known) and the INA228 shut down (5µA). If the
module switches OUT off under this load, the node goes dark at its first
sleep: the 10s timer never runs, the RESET key does nothing, and only what
starts the module's boost again (KEY, or a charger on VIN, not known which)
brings the node back.

**How to measure it.**

1. A meter in series in OUT: the current with the node awake, advertising,
   and connected.
2. On the console, `sleep`. A meter on OUT for 2min: OUT stays at 5V, or it
   drops.
3. The LA2016 (logic analyser) on SCL: a bus voltage read every 10s shows the
   node waking on its timer.
4. The threshold: OUT loaded with resistors, the node off OUT. The lowest
   current that holds OUT on for 5min.
5. The quiescent current: a meter in the cell's lead, OUT without a load.

If OUT switches off in sleep, the choices are a bleed resistor on OUT that
holds the load above the threshold (it costs the cell that current), or a
slide switch in the cell's lead and no sleep. The choice waits for the
figures.

## Sleep and wake

| Condition | What the node does |
| --- | --- |
| no link, no pack on the XT60 and no `stay on` for 120s | deep sleep with a 10s timer; the balance node without a timer |
| SLEEP written to CONTROL, or `sleep` on the console | the same, at once |
| a timer wake | the INA228 converts the bus voltage once (540µs), the node reads it and shuts the part down; 5.0V or more starts the node in full, less sleeps again |
| a cell between 1.0V and 3.3V, 3 readings in a row, counted across timer wakes | off: deep sleep without a timer |
| OFF written to CONTROL, or `off` on the console | off, at once |
| the RESET key, a power cycle, a flash | a full start |

The count of low readings is kept in RTC (real-time clock) memory through
deep sleep, so one low reading at a timer wake switches nothing off; a
good reading clears the count. A divider reading under 1.0V is no cell,
the board on USB alone, and switches nothing off. Under 3.5V STATUS
reports the battery low. A failed battery read (the ADC or its
calibration fails) sets STATUS flag 0x0040 with a cell voltage of 0, prints
`bat error` on the console, and neither counts towards the switch-off nor
clears the count. Before a
sleep the node ends the link, waits 200ms, and writes the INA228's
ADC_CONFIG to shutdown.

The BOOT key is GPIO9, which cannot wake the ESP32-C6 from deep sleep (only
GPIO0 to GPIO7 can). The RESET key is the wake button. The balance node has
no sensor that tells it to wake: asleep, it sleeps until the RESET key.

The balance node has no pack. It is idle with no link and no `stay on`; a
turning rotor or an index pulse does not hold it awake, because without a
link nobody takes its reports. After 120s idle it stops the ADC stream,
switches the TCRT5000 module's supply (GPIO20) off and sleeps until the
RESET key.

A timer wake loads the image without checking it again
(`CONFIG_BOOTLOADER_SKIP_VALIDATE_IN_DEEP_SLEEP`). The time a timer wake
takes and the node's mean current asleep are not measured. The plan's
estimate is 100µA: 30ms awake at 30mA every 10s, plus the current asleep.

## The INA228

The node writes the bench's own set-up (`INA228_ADC_BENCH`): bus and shunt
voltage 540µs each, temperature 50µs, averaging 1, a result every 1130µs.
The ADCRANGE follows NODE RANGE and the shunt ([The INA228
range](Nodes-setup.md#the-ina228-range)). The driver is the IOmcu's.

**The address.** The INA228 sits at one of 0x40 to 0x4F: the MATEK at
0x45, most other boards at 0x40. At the start, and each time the part is
to be probed again, the node reads MANUFACTURER_ID (3Eh) and DEVICE_ID
(3Fh) from 0x40 upwards, one address each 1130µs tick, and takes the first
that answers 5449h with die 228h; another part is never written to, the
FT6336G (0x38) and ES8311 (0x18) never asked. The search's NACKs (not
acknowledged) do not count in `errors`. Without a find STATUS names
`absent` or `wrong id`, and the search starts again 1000ms on, as after a
part found reset. INFO names the address found, 0 for none. INA228 ADDRESS
(AUTO by default, or a fixed 0x40 to 0x4F, NVS namespace `node`, key
`i228`) restricts the search to one address with the same check; the
display node's SETUP and the panel's POWER NODE entry set it
([Nodes-setup](Nodes-setup.md#the-settings-over-the-link)).

**The shunt.** NODE SHUNT on the panel, 50 to 10,000µΩ, 200µΩ by default,
goes to the node as SHUNT. The node keeps it in NVS (non-volatile storage,
namespace `pwr`, key `shunt_uohm`), names it in INFO at once and sets the
part up with it at the next tick. The display node's SETUP sets it too; the
last change wins ([The shunt in step](Nodes-setup.md#the-shunt-in-step)). SHUNT_CAL is 4096 for every shunt. A change clears
CHARGE and ENERGY and counts in `epoch`.

**The board.** A board can put a voltage divider before the INA228 and carry
its shunt in the other direction. The node corrects both. VOLTAGE FACTOR is the
pack's voltage over the one at the INA228, 1.000 to 10.000 in steps of 0.001;
it multiplies the voltage, the power and the energy. CURRENT DIRECTION turns
the sign of the current and the charge. BOARD writes three values with one
pick and shows the board whose three values stand; it is not stored:

| BOARD | Shunt | VOLTAGE FACTOR | CURRENT DIRECTION |
| --- | --- | --- | --- |
| MATEK | 200µΩ | 1.000 | NORMAL |
| XT90 (print BIFRC V1.1) | 500µΩ | 4.030 | REVERSED |
| OWN VALUES | as set | as set | as set |

The XT90 values are measured on one board: 7.41V against 1.84V at the INA228 is
4.027, 10.91V against 2.71V is 4.026, without an offset, and a load reads
negative before the correction. Where a load shows a minus sign on another
board, change CURRENT DIRECTION. The highest pack voltage the XT90 board takes is not
known.

With the values of MATEK on an XT90 board the voltage reads a quarter of the
real one, the current is 2.5 times too large and has a minus sign. The node then takes a
pack under 20.15V for none, and a node on its own cell sleeps with the pack on.

The window packets, the run extremes, the accumulators, the node's screen, its
cell count, its pack check (5.0V) and the timer wake's check all use the
corrected values, so the panel, its log and the Dial do too. The node keeps
factor and direction in NVS (namespace `node`, key `front`), 1.000 and NORMAL
where none was stored. The panel's POWER NODE entry and the node's SETUP set them
([Nodes-setup](Nodes-setup.md#the-board-values-over-the-link)). A change sets
the part up again, clears CHARGE and ENERGY and counts in `epoch`.

**The range.** NODE RANGE, AUTO by default, picks ADCRANGE 1 (±40.96mV)
or 0 (±163.84mV): AUTO takes 0 where 1 cannot reach 500A, from 82µΩ up;
FINE and COARSE fix it. The rules, the full scales and how older nodes
and panels read it are in [Nodes-setup](Nodes-setup.md#the-ina228-range).

| Every | Read | Into |
| --- | --- | --- |
| 1130µs | CURRENT and VBUS | the 20ms window |
| 20ms | | a window packet: mean and highest current, mean and lowest voltage, the sample count, clip flags |
| 40ms | ADC_CONFIG, against the value written | a part found reset is set up again 1000ms on and counted |
| 500ms | DIAG_ALRT, then CHARGE and ENERGY (raw, 40 bits; the reads clear their overflow flags), DIETEMP | an accumulator packet, and the run extremes since the last RUN write |

A window holds 17 or 18 samples. A current sample at either end of the
20-bit range is a clip: counted and flagged, never a value. The node never
clears the accumulators. The part clears them at its own reset and at
every set-up, and the accumulator packet's epoch counts the set-ups. After
CHARGE and ENERGY the node reads ADC_CONFIG back once more. When it does
not match, the part reset before or between the reads: both values are
dropped, their flags in the packet are clear, and the part is set up again.
The panel treats a fall in ENERGY under the same epoch as a restart too
(`rcnode_acc_restarted()`). The packets are in
[protocols/rcnode](../protocols/rcnode/README.md).

**What a set-up again loses.** Every set-up writes RSTACC, so CHARGE and
ENERGY counted since the last accumulator packet the panel took are gone:

| Cause | Lost charge and energy |
| --- | --- |
| the part reset itself | from the last good accumulator packet to the set-up: up to 500ms to the next read, 40ms to the read-back that catches the reset, and 1000ms to the set-up, 1.54s at most |
| 3 failed reads in a row with no reset (the bus, not the part) | from the last good accumulator packet to the set-up: up to 500ms, the time the reads fail, and 1000ms |
| the part does not answer the set-up | the set-up is tried again every 1000ms, and each try adds 1000ms |

The window packets carry current and voltage through such a gap; the
panel can count the gap from them.

## The balance node

The balance node samples one accelerometer axis and an index sensor in one
ADC (analogue-to-digital converter) stream, demodulates the vibration
against the index on the node (shared/vibe), and sends a balance report
every 250ms. Its sensors and its cell are its own: it touches no pack, and
the ground rule of the power node does not apply to it. Where the sensors
go on a rig or an aircraft is in [Balancing](Balance.md).

### Parts

| Part | Use |
| --- | --- |
| Waveshare ESP32-C6-Zero | as the power node |
| GERUI CD42 module, a 1S LiPo cell, 2 × 200kΩ and 1 × 100nF | as the power node: power and the battery divider |
| ADXL335 or ADXL337 breakout (Analog Devices), 3 axes, ±3g | the vibration; one axis is used |
| 2 × 4.7nF ceramic capacitors, 0603 or the breakout's size | replace the X and Y filter capacitors |
| TCRT5000 module with an LM393 comparator (TCRT5000 by Vishay) | the index: one pulse per revolution from a line on the motor bell |

### Wiring

| From | To | Note |
| --- | --- | --- |
| cell, CD42, divider to GPIO3 | as the power node | the battery: GPIO3 is ADC1 channel 3 |
| ESP32-C6-Zero USB VBUS, the USB side of the B5819WS | CD42 VIN | a USB-C cable on the board charges the cell (no XT60 on this node); the B5819WS keeps CD42 OUT off the cable; CD42 OUT stays on the 5V pin; the charge current is not measured |
| ESP32-C6-Zero 3V3 | ADXL VCC | the accelerometer's supply, the board's LDO |
| ESP32-C6-Zero GND | ADXL GND | |
| ESP32-C6-Zero GPIO0 | ADXL X or Y | ADC1 channel 0: the axis in the mount's plane, across the shaft |
| ADXL Z | not connected | |
| ESP32-C6-Zero GPIO20 | TCRT5000 module VCC | 3.3V while the node runs, off before a sleep |
| ESP32-C6-Zero GND | TCRT5000 module GND | |
| ESP32-C6-Zero GPIO1 | TCRT5000 module D0 | ADC1 channel 1: the comparator's output |
| TCRT5000 module A0 | not connected | |

The sensor leads are twisted with their ground and 30cm or shorter.

**Pins.** GPIO0 and GPIO1 are ADC1 channels 0 and 1 and no strapping pins:
the ESP32-C6's strapping pins are GPIO4, GPIO5, GPIO8, GPIO9 and GPIO15
(its datasheet v1.6, table 3-1). GPIO0 and GPIO1 are also the pins of an
external 32kHz crystal. The ESP32-C6-Zero carries none (its schematic shows
the 40MHz crystal only), and the firmware runs the slow clock on the
internal RC oscillator (`CONFIG_RTC_CLK_SRC_INT_RC`). GPIO20 is on the
board's header, neither an ADC channel nor a strapping pin. The node
holds it low through deep sleep (`gpio_hold_en()`) and releases the hold at
start.

**The module's supply from GPIO20.** The TCRT5000's infrared LED is the
node's largest sensor load. A pin at drive strength 3 sources up to 40mA at
2.64V or more (datasheet v1.6, table 5-4). The node drives GPIO20 high at
start and low before a sleep, so the LED is dark while the node sleeps. The
module's current depends on its LED resistor and is not measured. The
module must not run from 5V: D0 then reaches 5V, and the ESP32-C6's pins
take 3.3V.

**The accelerometer on 3V3.** The ADXL's output is ratiometric: its
sensitivity and its zero-g level follow its supply. The board's 3V3 is the
cleanest supply on the node. A breakout with its own regulator (the GY-61
carries one) puts the ADXL on that regulator's output, which is not
measured. The ADXL draws 350µA, also while the node sleeps.

### The accelerometer's filter capacitors

The ADXL335 and ADXL337 set each axis's bandwidth with one capacitor from
the output pin to GND, against an internal 32kΩ ±15%: bandwidth =
1 / (2π × 32kΩ × C). Common breakouts fit 0.1µF on each axis: 50Hz. At
10,000rpm the 1x is 167Hz, and 50Hz passes 29% of it.

Change the X and Y capacitors to 4.7nF: 1,058Hz, 920Hz to 1,245Hz over the
resistor's tolerance. 4.7nF is the smallest value the datasheet
recommends; the X and Y axes reach 1,600Hz. The Z capacitor can stay.

The breakout documentation found names no positions for the capacitors.
On Analog Devices' EVAL-ADXL335Z, C2, C3 and C4 sit at XOUT, YOUT and
ZOUT. On another breakout, find each one with a meter: the capacitor with
one end on the X (or Y) pin of the header and the other on GND.

At 4.7nF the filter delays the signal by about 150µs and passes 98.8% of
167Hz, 9° late. Both are constant at one rpm, so they cancel in the
two-run and four-run methods. The node does not compensate them: the
magnitude it reports at 167Hz is 1.2% low, its phase 9° late.

### The TCRT5000 module

The module's comparator compares the phototransistor with the threshold its
potentiometer sets. Its D0 LED lights at one level of D0. Set the
potentiometer with the rotor turned by hand: D0 changes as the line passes
the sensor, and only there.

The node reads D0 in its ADC stream with thresholds of 1100mV and 2200mV.
It takes as the mark the level D0 spends less time at, weighed over each
250ms, so a dark line on a bright bell and a bright line on a dark bell
both work. The index edge is the start of the line: the edge that passes
the sensor first.

The TCRT5000's datasheet gives 2.5mm as its distance of the highest output.
The line's contrast on a motor bell and the module's edge are not measured.

### Placement

- The line on the motor bell goes in line with blade 1, as
  [Balancing](Balance.md) says.
- The TCRT5000 module faces the bell's outer surface, 2mm to 3mm from it.
- The ADXL goes on a rigid part close to the bearing, the axis on GPIO0 in
  the plane of the mount and across the shaft.
- The breakout is mounted with its ground isolated from the rig's metal
  (nylon screws or an insulating pad), so the node's ground has no path to
  the bench.

### What the node measures

| Stage | Figure |
| --- | --- |
| ADC | ADC1 in continuous mode, a pattern of 3 channels: GPIO0, GPIO1, GPIO3, 12dB attenuation, 12 bits |
| Rate | 30,000 conversions a second asked; ESP-IDF v6.1 sets 30,120, 10,040Hz a channel. The driver takes 611 to 83,333 a second, 27,777Hz a channel for 3; the ESP32-C6's datasheet names 100,000 |
| Index | in the stream, a third of a sample after the vibration channel. A sample is 100µs, 6° of a revolution at 10,000rpm; a report sums its revolutions, and ±1 sample of jitter reads 1.25° in a report at 10,000rpm in shared/vibe's test |
| Scale | the chip's calibration curve of channel 0 at counts 1000 and 3000; nominally 0 to 3300mV over 4096 counts, 805µV a count, 2.44mg a count at 330mV/g |
| Sensitivity | 330mV/g: the datasheets' 300mV/g at 3.0V (270 to 330mV/g), scaled to 3.3V |
| Sensor in range | the DC of the axis between 1000mV and 2300mV sets `RCNODE_BF_DC_OK`: 1650mV ± 165mV of zero-g tolerance and ± 330mV of gravity on a tilted axis, with 150mV to spare |
| Report | every 2,510 samples, 250ms: rpm, period spread, the 1x magnitude and phase, the 2x and blade-pass magnitudes, rms, quality, revolutions, flags (`RCNODE_T_BAL_REPORT`, [protocols/rcnode](../protocols/rcnode/README.md)) |

The battery is the third channel of the stream: a one-shot read of ADC1
fails while continuous mode holds the unit. STATUS takes the mean of a
second's battery samples. While the stream does not run (it did not start,
or it could not start again), the node reads the battery one-shot, 16
samples averaged, as the power node does.

A report's `t_node` is the time its window's last vibration sample was
converted. The node dates it from the newest frame the driver finished,
so a backlog of frames in the driver's pool does not make it late.

The phase counts in degrees from the index edge, in the order points pass
the index sensor: against the direction of rotation, as the BALANCE screen
counts. The edge is the start of the line, half the line's width before
its middle: 5.7° for a 3mm line on a 30mm bell. The correction of the
two-run method is free of this offset, because the trial run measures it
too.

**Control.** BLADES sets the blade count for the blade-pass (2 until the
first write). RPM with a value of 1 to 60000 switches to the no-index mode:
the node demodulates at that rpm, the phase reads 0 and the report carries
`RCNODE_BF_NO_INDEX`. RPM 0 returns to the index. RUN is taken and changes
nothing on the balance node.

**STATUS.** The sensor state is `RCNODE_SENSOR_UNPROBED` (1) before the
first report, `RCNODE_SENSOR_ONLINE` (5) while the last report's DC was in
range, `RCNODE_SENSOR_ABSENT` (2) before it ever was,
`RCNODE_SENSOR_OFFLINE` (6) after it was, and `RCNODE_SENSOR_REFUSED` (4)
when the ADC stream did not start. `errors` counts two events, and
`resets` the restarts they cause; each loses the open report:

- a conversion out of the pattern's order: the demodulator starts again
  there;
- a full driver pool. The node fell more than 8 frames (80ms) behind, and
  the driver dropped the frames it held. Lost frames are whole rounds of
  the pattern, so the order does not show them. The node counts the
  driver's overflows, drops a read that one came before or during, stops
  the stream, empties the pool and starts the stream and the demodulator
  again. The samples up to the restart are lost, about 80ms or more.

**Calibration.** Nothing on the node is calibrated against a known
vibration. The ADC's error after calibration is ±40mV at 12dB (datasheet
v1.6, table 5-6), its effective bits at 10kHz are not measured, and the
ADXL's sensitivity is ±10% and follows its supply. The absolute g value
carries these; the two-run and four-run corrections use ratios and do not.
A shaker or a known imbalance on a test rig measures the scale.

### The ADXL345 node

A balance node with an ADXL345 on SPI (serial peripheral interface) and no
index runs the same image: at start it reads the ADXL345's DEVID and, on
0xE5, takes the digital path. Its parts, wiring and figures are on
[The ADXL345 balance node](Nodes-adxl345.md).

## The display node

The display node is the power node on the LCDWIKI ES3C28P, a 2.8" ESP32-S3
display board that Hosyond sells. It reads the INA228 as the power node
does and shows voltage, current and power, each with its highest and
lowest, on its own screen. The screen runs with and without the panel.
With the panel linked, the node serves it as the power node on the
ESP32-C6 does: the same service, the same packets at the same rates, the
same INA228 set-up in INFO. INFO's board byte reads 2.

The build follows LCDWIKI's documents for the ES3C28P: the specification
(`ES3C28P_ES2N28P_Specification_V1.0.pdf`, section 4.2), the user manual,
the schematic and the display set-up `ILI9341V_Init.txt`, all at
`https://www.lcdwiki.com/res/ES3C28P/`. The seller's listing could not be
read. A board with an ESP32-WROOM-32 or a resistive touch screen is
another design: this image does not run on it.

| Part | Use |
| --- | --- |
| LCDWIKI ES3C28P | ESP32-S3R8: 8MB octal PSRAM in the package, 16MB QSPI flash; 2.8" IPS 240 × 320, ILI9341V over 4-wire SPI; FT6336G capacitive touch at I2C address 0x38; ES8311 audio codec at 0x18, not used; USB-C (the chip's USB Serial/JTAG); 1.25mm sockets for I2C, UART, 4 GPIO, a 3.7V cell and a speaker; BOOT key on IO0; RESET key |
| an INA228 board | the MATEK I2C-INA-BM: INA228, 200µΩ shunt, address 0x45, XT60 in and out; the module with XT90 plugs, print BIFRC V1.1, shunt print 0m50: choose [BOARD XT90](#the-ina228); the highest pack voltage it takes is not known; supply 3.3V on V, not 5V; or another INA228 board: address 0x40 to 0x4F, its shunt set as NODE SHUNT, 50 to 10,000µΩ |
| a 5V buck converter | fed from the pack at its connector, before the shunt; its current is not measured |

### Pins

| Signal | ES3C28P pin | Source |
| --- | --- | --- |
| LCD CS, low active | IO10 | specification 4.2 |
| LCD DC, high data | IO46 | specification 4.2 |
| LCD SCLK | IO12 | specification 4.2 |
| LCD MOSI | IO11 | specification 4.2 |
| LCD MISO, not read | IO13 | specification 4.2 |
| LCD reset | CHIP_PU, shared with the chip's reset | specification 4.2; the firmware resets the panel by command 0x01 |
| backlight, high on, 5kHz PWM (pulse-width modulation) | IO45 | specification 4.2, user manual "LCD backlight control circuit" |
| touch SDA = I2C socket SDA | IO16 | specification 4.2 |
| touch SCL = I2C socket SCL | IO15 | specification 4.2 |
| touch reset, low active | IO18 | specification 4.2 |
| touch interrupt, low on a touch; not used | IO17 | specification 4.2 |
| BOOT key, the update's confirming key | IO0 | specification 4.2 |
| battery, through a divider of 2 | IO9 | specification 4.2, user manual "Battery level detection circuit" |

Touch, the I2C socket and the audio codec share one I2C bus (specification
4.2). The board pulls SDA and SCL to 3.3V with 4.7kΩ (R29, R30, schematic).
The I2C socket's pin order comes from the schematic's text and is
unconfirmed on a delivered board: pin 1 VCC3V3, pin 2 GND, pin 3 IIC_SCL,
pin 4 IIC_SDA.

### Wiring

| From | To | Note |
| --- | --- | --- |
| buck 5V | ES3C28P USB-C VBUS | through a USB-C pigtail; the board's LDO (low-dropout regulator) makes 3.3V |
| buck GND | ES3C28P USB-C GND | the pack's negative |
| buck 5V | MATEK 5V | the INA228's supply |
| ES3C28P I2C socket pin 2 (GND) | MATEK G | |
| ES3C28P I2C socket pin 4 (IIC_SDA, IO16) | MATEK SDA | no pull-up of its own: the board's 4.7kΩ |
| ES3C28P I2C socket pin 3 (IIC_SCL, IO15) | MATEK SCL | |

**Before the first connect.** Measure 3.3V between pins 1 and 2 of the I2C
socket: that confirms the pin order above. Check the MATEK's pull-up rail
as for the power node ([Wiring](#wiring)): SDA and SCL read 3.3V or less
against G with the MATEK alone on 5V.

[The ground rule](#the-ground-rule) holds: the node's GND is the pack's
negative, so no USB cable to a computer while a pack is on the XT60. The
UART socket also carries 5V (through Q5, schematic); its pin order is
unconfirmed, so the 5V goes into the USB-C socket. A cell on the battery
socket is not needed; the node does not watch it, and STATUS reports what
IO9 reads.

### The screen and the node's SETUP

![The boot splash](img/node-splash.png)

The screen shows a boot splash for 10s after power-on, with a SETUP button
offered until a panel links, then the meter: voltage, current and power,
each with its highest and lowest. The node's own SETUP sets its NAME, its
INA228 ADDRESS (AUTO or fixed) and its SHUNT, and runs an I2C SCAN that
writes no register. The screens, the LED strip on IO44 with its 0.80A cap,
the touch, the language and how the shunt stays in step with the panel's
NODE SHUNT are on
[The display node's screen and the nodes' own settings](Nodes-setup.md).

### Power and sleep

The display node never sleeps and does not switch itself off on its cell:
its 5V comes from the pack. It refuses SLEEP from CONTROL and the console
(`SLEEP refused: the display node stays on`); OFF switches it off until
RESET or a power cycle. The panel sends neither.

### Update and flashing

The display node's first image goes over USB, with the pack off the XT60:

```sh
esptool.py --chip esp32s3 write_flash 0x0 rcbench-node-display-merged-<version>.bin
```

It takes updates over Bluetooth LE from the panel: kind 4
(`BLEOTA_KIND_NODE_POWER_S3`), the ESP32-S3's chip ID in the image head,
BOOT (IO0) held 1s to confirm. It refuses an image of the C6 power node,
and the C6 power node refuses its image, at BEGIN and again at the head.
Its update image is `rcbench-node-display-<version>.bin`; the panel sends
it from POWER NODE's row, which reads DISPLAY NODE FIRMWARE for it
([Update over Bluetooth LE](#update-over-bluetooth-le)).

### rpn: board figures

rpn (kicad-rbmod `projects/rcbench/rpn2`) is the power meter around the
display node: an INA228 on 4 × 500µΩ in parallel, 8 TMP1075s, an ISO1640
before the display, an isolated 5V 1A supply (RS6-0505S) into P2 pin 1.
The tables hold the figures and their board checks; no rpn is measured
yet.

| Figure | Value | Source |
| --- | --- | --- |
| NODE SHUNT | 125µΩ | 4 × 500µΩ in parallel |
| full scale, NODE RANGE AUTO (ADCRANGE 0) | 163.84mV / 125µΩ = 1,310.72A; FINE (ADCRANGE 1) clips at 327.68A | INA228 Table 7-9, [The INA228 range](Nodes-setup.md#the-ina228-range) |
| CURRENT, CHARGE, ENERGY steps at AUTO | 2.5mA (312.5nV / 125µΩ), 2.5mC, 128mJ; at FINE 625µA, 625µC, 32mJ | `ina228.h`, INA228 Equations 6 and 7 |
| display image | 817,568 bytes, 52.0% of the 1,572,864B update slot | release 0.24.1-rc8 |
| graph screen's RAM | 9,225 bytes in internal RAM: the graph model and `disp`'s copy, the screen's model, its memory, the tiles | the image's symbol sizes |
| graph box on the wire | 190 × 152 × 2 = 57,760 bytes, 23.1ms at 20MHz SPI, every 100ms | `firmware/nodecore/lcd/nc_lcd.c`; the flush sends whole 16-row bands, so a frame sends more |
| TMP1075 | a read of 45 bits, 113µs at 400kHz, every 62.15ms; conversion every 27.5ms, 5.5ms active | `node_temp.h`, TI SBOS854F 6.5, Table 7-8 |

| Check | Steps | Result |
| --- | --- | --- |
| B1 strip current | `strip white` for 10s, an ammeter in the 5V line | not measured |
| B2 strip data line | DIN at J403 on the Kingst LA2016: bit times, reset length, high level against 3.5V | not measured |
| B3 frame time | `esp_timer` around the graph screen's draw and flush during a run; a tap and a hold during a run | not measured |
| B4 stack and heap | the `disp` task's stack high-water mark with the graph screen; free internal heap after start | not measured |
| B5 TMP1075 places | each of 0x48 to 0x4F against its place on the board (decision D9); the INA228 found with the TMP1075s on the bus; reads through the ISO1640 | not measured; the tile order follows the mock-up |
| B6 supply | IO44 at power-on and reset; the isolated 5V with display, backlight and Bluetooth LE on, the display's own draw against 200mA (decision D11) | not measured |

## The servo node

The servo node's display board is an ES3C28P beside a second IOmcu: a
Waveshare Core2350B that runs the IOmcu firmware as board 3
(`IOMCU_BOARD=rsn`), or the RP2354B of the servo node(9x), board 4
(`IOMCU_BOARD=rsn9`). This section names the Core2350B; the RP2354B takes its
place on board 4. The servo role polls it over a UART
(universal asynchronous receiver-transmitter) and carries the panel's
liveness to it on a heartbeat wire. It advertises as `rcbench-srv-XXXX`
with role byte 3. The board is always on: no sleep, no timer wake.

### Pins of the servo node

| Signal | ES3C28P pin | Core2350B |
| --- | --- | --- |
| UART TX, 1,000,000 baud 8N1 | IO43 (TXD0, P2 pin 3, through R39 100Ω) | GPIO1, UART0 RX |
| UART RX | IO44 (RXD0, P2 pin 4, through R38 100Ω) | GPIO0, UART0 TX |
| HEARTBEAT | IO21 (P3 pin 4) | GPIO3 and the master switch's monostable |
| RUN | IO14 (P3 pin 3) | RUN, through an N-channel MOSFET: IO14 high pulls RUN low |

On the RP2354B of the servo node(9x) the UART is GPIO3 (RX) and GPIO2 (TX),
HEARTBEAT is GPIO37.

The pin orders come from the ES3C28P schematic; on a delivered board they
are not known. IO21 and IO14 are driven low from the role's start. The
servo role runs its own screen
([The servo node's screen](#the-servo-nodes-screen)), not the power node's.

### The link to the Core2350B

UART0 carries each link frame COBS-framed (consistent overhead byte
stuffing) with a CRC-16 (cyclic redundancy check), as
[The UART transport](Link.md#the-uart-transport) describes. One request is
in flight; it is repeated after 50ms and given up after 1000ms, as on the
panel's CAN link. The ES3C28P's ESP32-S3 ROM prints its boot messages at 115,200 baud
on the same TX pin; the Core2350B's framing drops them as bad frames.
Both receivers start as after a 0x00: on a line idle at the start the
first frame is taken, and noise ends as one refused frame at its 0x00.

| Exchange | Every |
| --- | --- |
| IDENTITY: board 3 or 4, protocol 4.41 or later | after each link-up; another board or an older protocol is refused |
| write CONTROL: ARM and THROTTLE | 50ms |
| read STATUS, 10 registers | 500ms; 50ms while a fault bit is set or an ARM waits |
| read POWER, 6 registers | 100ms |
| read SUPPLY, 18 registers | 100ms |
| read SENSE_WIN_A and SENSE_WIN_B, 32 registers each | 50ms |
| read PASS, 31 registers | 50ms, board 3, board 4 from 4.46 |
| read CHANNELS and CHANNELS_HI, 8 registers each | 50ms, board 4 before 4.46 |
| read BENCH, 13 registers | 50ms while an output is bound as a throttle |
| read PASS_STAT, 29 registers | 500ms, board 3, board 4 from 4.46 |
| read OUTPUTS, OUTPUTS_HI, CHAN_CFG and CHAN_CFG_HI, 32 registers each | 1000ms |
| read PROG, 28 registers | 1000ms |
| write POWER: RAIL or PORT_WANT, and on board 3 SUPPLY OUTPUT, from the screen | an ON after a 2s hold, sent once; an OFF on the press, before every read and repeated until answered; POWER and SUPPLY read again after each |

### The servo node's screen

The ES3C28P's screen ([The servo node's screen](Nodes-servo.md)) shows
the IOmcu's outputs and switches the rail and the ports through POWER: an
ON after a 2s hold under the conditions an ARM needs, an OFF on the press.

### First pairing

The panel and the node bond once. The steps are the same on the servo
node(9x). On the node: restart it, tap `MENU` within the splash's 10s, tap
`BOND >`, hold `PAIR` for 2s. On the panel within the 30s of the window: hold
`Pair node` for 2s on SETUP > WIRELESS > SERVO NODE, then compare the number
on both screens ([Bonding](Nodes-servo.md#bonding)).

### Safety on the servo node

The all-off writes are ARM 0 and THROTTLE 0 on CONTROL, RAIL 0 and
PORT_WANT 0 on POWER, and OUTPUT 0 on SUPPLY. They are owed from the start
and after each row below that names them. An exchange in flight is given
up for them, so they follow within one exchange's wire time. CLEAR and the
arming frame are given up as well, before they are sent or while they wait,
once a SAFE, a STOP or a loss is taken, and so is a CONTROL write whose ARM
differs from the one in force. CONTROL is owed at once while the node wants
ARM 0 or THROTTLE 0 and the Core2350B may hold a non-zero one, the last
value it acknowledged or a higher one sent since. A read waiting for its
answer is given up then, so ARM 0 after a SAFE and THROTTLE 0 after the
150ms go out at the next pump.

| Event | Servo node does |
| --- | --- |
| no KEEPALIVE since the start (STANDALONE) | no heartbeat edge; ARM 0; every ARM refused |
| a KEEPALIVE without the STOP flag on an accepted link, the Core2350B answering as board 3 or 4 | an edge on IO21 every 20ms |
| no KEEPALIVE for 300ms | PANEL LOST: edges stop, the all-off writes; latched until an ARM is taken |
| a Bluetooth LE disconnect | the same at once |
| STOP, or a KEEPALIVE with the STOP flag | the same at once, latched as STOP |
| no THROTTLE for 150ms while ARMED | THROTTLE 0 written; ARMED stays until the 300ms |
| no answer from the Core2350B for 1000ms | IOMCU LOST: SAFE, edges stop, the all-off writes owed for its return, IDENTITY read again |
| no answer for 3000ms | IO14 high for 10ms, once each silence: the Core2350B restarts with its arm latch set |
| the Core2350B refuses CONTROL's ARM while ARMED | SAFE, the all-off writes |

An ARM, after the 2s hold on the node's ARM card or from a bonded
central while APP MODE is on
([The ARM card](Nodes-servo.md#the-arm-card)), is taken with a link, a KEEPALIVE in the last 300ms
without the STOP flag, the Core2350B answering as board 3 or 4, and the all-off
writes answered. The switch to ARMED follows the panel's
([The first switch to ARMED after a stop](Safety.md#the-first-switch-to-armed-after-a-stop)):
the edges resume, the node waits 100ms, then reads STATUS every 50ms until
the heartbeat fault reads clear, and writes CLEAR (0x5AFE) and then ARM.
A line not trusted 300ms after the ARM gives the switch up: SAFE.

Its link to the panel: [The panel's link](Nodes-servo.md#the-panels-link),
[The panel and the servo node](Nodes-servo.md#the-panel-and-the-servo-node).

## The Bluetooth LE service

The node advertises as `rcbench-pwr-XXXX` or `rcbench-bal-XXXX`, the last two bytes of its address
in hex, every 100ms while no link stands. The advertising carries the node
service's UUID and the manufacturer data with the role; the scan response
carries the name. One central at a
time, no pairing, no bonding. The node asks for an ATT (attribute protocol)
MTU (maximum transmission unit) of 247 and for no connection parameters of
its own.

| Characteristic | Properties | Content |
| --- | --- | --- |
| STREAM | NOTIFY | power: windows every 20ms, accumulators and run extremes every 500ms; balance: a report every 250ms; angle: a frame every 20ms; servo: its state every 100ms, and the rail packet beside it after SRV_PWREP; every role: the STATUS packet every 1000ms |
| STATUS | READ, NOTIFY | battery, flags, firmware version with its rc, counters, every 1000ms |
| CONTROL | WRITE, WRITE WITHOUT RESPONSE | RUN with a tag of 1 to 255, OFF, CONFIG, NAME and ROLE on the power, balance and angle node; SLEEP on the power and balance node; LANG (0 English, 1 German), SHUNT (50 to 10,000µΩ), I228 and RANGE on the power node; BLADES (1 to 12) and RPM on the balance node; ZERO, LENGTH, AXIS, ARC, OWNLEN and CAL on the angle node; LANG and the 21 SRV_ writes on the servo node ([The link to the panel](Nodes-servo.md#the-panels-link)) |
| INFO | READ | protocol, role, board, address; the INA228's address found (0 none), ADCRANGE and shunt (0 on the balance node) |

A write the role does not take, or of another length, is refused with ATT
error 0x13 or 0x0D.

STREAM packets wait in a queue of 32 for the sender. A full queue, a stack
without a buffer, or a packet longer than the link's MTU less 3 bytes
drops the packet and counts it in STATUS's `dropped`. The stack would cut
a longer notification without an error; the power node's packets are 20
bytes, which fit the smallest MTU of 23, and the balance report is 24
bytes, which needs 27.

## The round node

The round node is the node image on the Waveshare
ESP32-S3-Touch-LCD-1.85 (360 × 360 round display, one LiPo cell behind a
power latch): INFO's board byte reads 3 (`RCNODE_BOARD_WS185`), the update
kind 6 (`BLEOTA_KIND_NODE_WS185`). The 1.69 node is the same image on the
Waveshare ESP32-S3-Touch-LCD-1.69 (280 × 240 display with rounded corners):
board byte 5 (`RCNODE_BOARD_WS169`), update kind 8
(`BLEOTA_KIND_NODE_WS169`). Both run the power role or the angle role,
chosen in the node's own SETUP or with the console's `role pwr` and
`role ang`. Neither carries the balance role or the servo role.

| Node | Chip | Release files | Page |
| --- | --- | --- | --- |
| round node (ESP32-S3-Touch-LCD-1.85) | ESP32-S3, 16MB flash | `rcbench-node-ws185-merged-<version>.bin` for USB, `rcbench-node-ws185-<version>.bin` for the update over Bluetooth LE | [The round node's screens](Nodes-round.md) |
| 1.69 node (ESP32-S3-Touch-LCD-1.69) | ESP32-S3, 16MB flash | `rcbench-node-ws169-merged-<version>.bin` for USB, `rcbench-node-ws169-<version>.bin` for the update over Bluetooth LE | [The 1.69 node](Nodes-ws169.md) |

Each file has a `.sig` file. POWER NODE's row of UPDATES picks the
application image by the board INFO names ([Update over Bluetooth
LE](#update-over-bluetooth-le)). SETUP > WIRELESS > ANGLE NODE has no update
control.

1.69 node: the cell of the printed case, type 702030 (380mAh), stays in the
node and charges over the USB-C socket, with 350mA at most, estimated from
three boards
([The charger](Nodes-ws169.md#the-charger)).

### The discontinued C6-1.47 node

The Waveshare ESP32-C6-Touch-LCD-1.47 is discontinued as a node because of
its battery circuit. The round node replaces it in both roles. No release
image is built for it, and the web flasher lists none. Board byte 4
(`RCNODE_BOARD_C6147`) and update kind 7 (`BLEOTA_KIND_NODE_C6147`) stay
reserved for it.

A C6-1.47 node in use, on the firmware it has:

| Part | Behavior |
| --- | --- |
| the power role and the angle role | bound and read; NODE ROLE switches between the two |
| UPDATES, POWER NODE's row | `NO FIRMWARE`; a tap reads `This release has no firmware for this device: check for a newer one.` |
| an update file of another board | refused by the panel before the first byte and by the node |
| the web flasher's board check | `another device: C6-1.47 node (discontinued)` |

Its last images are the files `rcbench-node-c6147-merged-<version>.bin` of
older releases.

The board's STEP models, case, clip and renders are in
[hardware/mechanical/discontinued](../hardware/mechanical/discontinued/README.md).

## The node core

The nodes and the Dial run on one core: `firmware/nodecore` holds the board
headers, the display drivers, the touch glue, the cell read, the settings
store, the console's base and the BLE peripheral, and `shared/ncore` the
power, store and role rules under the host suite. Six boards use it. The
image offers one or more roles and starts in the stored one, else in its
default; `role` on the console and the panel's NODE ROLE row change it.
[The node core](Nodes-core.md) lists the boards, the subsystems, the
role table and the tests.

## The panel

The panel connects to one power node as the third client of its Bluetooth
LE hub, beside the IMU and the Dial (owner 2 of `protocols/bleuart`'s hub).
SETUP > WIRELESS > POWER NODE holds its rows
([Screens](Screens-setup.md#wireless-the-power-node)). The first Power node ON
starts Bluetooth LE until the panel restarts. The balance node is the
fourth client, owner 3
([Balancing](Balance.md#measuring-with-the-balance-node)).

- **Search and bind.** Scan for node opens SEARCH
  ([Screens](Screens-setup.md#wireless-search)) and scans 10s for the devices
  whose advertising names the node service and the power role in its
  manufacturer data (`rcnode_adv_match()`, the name only where no
  manufacturer data came). A balance node is not listed, named or not.
  Bound node opens SEARCH on the last scan's list without a scan. SEARCH
  shows the seconds the scan has left, then up to 8 nodes with their
  RSSI, the bound one lit, or why it lists none. A tap on a node asks
  `BIND POWER NODE?`; BIND binds it by its address, kept in SETUP
  (`pnode_ble`, `pnode_name`), and its first connect takes the hub's next
  turn after an attempt under way. SEARCH stays open and lights the node
  once it is bound. A bound node is connected again after each
  drop without a scan, 1000ms after the drop and on the hub's backoff
  after a failed connect. While another client's connect holds the hub,
  the node's connect waits in the hub's queue and goes after at most one
  attempt of each other client, 5000ms each. A scan while ARMED is
  refused, and a scan that
  runs is stopped at the switch to ARMED.
- **Refusals.** A tap on Scan for node or SCAN AGAIN while a scan runs
  reads `A SCAN IS RUNNING: IT ENDS WITHIN 10s` and asks for none. BIND
  while a scan runs, or after the list changed under the question, binds
  nothing and reads the texts below. The frame
  passes a command to the `blec` task, and the controller can still refuse
  it there; the view counts each refusal and the band names it. A bind
  refused because a scan started first reads
  `A SCAN IS RUNNING: PICK THE NODE WHEN IT ENDS`, one refused because the
  list changed `NODE NOT BOUND, THE LIST CHANGED: PICK IT AGAIN`, and the
  console logs `node: bind of n refused` (`bal:` for the balance node). A
  scan refused while an arm waits reads the ARMED text, one refused while
  another runs `A SCAN IS RUNNING: IT ENDS WITHIN 10s`, and the console
  logs `scan refused`.
- **The bind kept.** The frame writes a bind's address and then its name
  to SETUP in the frame after the controller bound it, and each write posts
  SETUP's values to the controller. A post read before that write, as an
  INA228 SOURCE change in the frame between, carries the address before
  the bind; it carries the count of binds SETUP had kept, and the
  controller keeps the bound node for a count behind its own and takes the
  other values. The balance node does the same.
- **Unbind.** UNBIND on SEARCH, a 2s hold
  ([Screens](Screens-setup.md#wireless-search)), sends UNBIND to the `blec`
  task. The controller (`pnode_ctl_unbind()`, `bal_ctl_unbind()`) ends
  the link with a disconnect, or cancels the connect under way, clears the
  bound address and name and counts the change as a bind, so the frame
  writes the empty address and name to SETUP and asks for a save. No
  connect follows. The link's end is no LOST. UPDATES reads no board for
  the node until the next INFO of a bound node. The console logs `node: unbound <address>`
  (`bal:` for the balance node), and `unbind refused: no node bound` when
  nothing was bound. ARMED does not refuse it: a run that counts on the
  power node gets no reading after it and ends as an error once the
  dropout passes 300ms, as on a lost link. The balance node's readings go
  stale.
- **The link.** The panel subscribes to STREAM and reads INFO once after
  each subscribe. A node whose INFO names another protocol than 1, another
  role than power, or an INA228 set-up that `ina228_calibrate()` does not
  give for that shunt at that range's full scale sends nothing the panel
  takes. The central subscribes to one characteristic, so the node sends
  its STATUS packet on STREAM as well; the battery row reads it.
- **The shunt.** After INFO on each link and at each change of NODE SHUNT,
  the panel writes SHUNT when INFO names another shunt, after a RUN write
  owed and never while ARMED, then reads INFO again once SAFE; a timeout
  reads INFO and writes again. ATT error 0x13 (a node built before SHUNT)
  gives `POWER NODE TAKES NO SHUNT: UPDATE ITS FIRMWARE`. A node that
  takes CONFIG holds the write until its CONFIG came, and the last change
  of the two ends wins ([The shunt in step](Nodes-setup.md#the-shunt-in-step)).
- **The node's own settings.** After INFO the panel writes CONFIG; NODE
  NAME and INA228 ADDRESS write NAME and I228 while SAFE
  ([Nodes-setup](Nodes-setup.md#the-settings-over-the-link)).
- **The RUN marker.** At each switch to ARMED the panel writes RUN with the
  run's tag, 1 to 255, to CONTROL. A link that is down then gets the write
  when it comes back within the run. A link that comes back within the run
  to a node whose first RUN packet carries another tag, a node that started
  again, gets the write again.

INA228 SOURCE (WIRED, NODE, SERVO NODE; WIRED by default) says whose INA228
feeds MOTOR & ESC; SERVO NODE is the servo node's ([Screens](Screens-setup.md#sensors-the-current-monitors)). It changes only while SAFE: while ARMED its row has no keys, a
press on it shows `Set on a SAFE bench only` on the band, and
`settings_set()` and RESET leave it (`settings_safe_only()`), as NODE
SHUNT. With NODE,
after each read of the IOmcu's BENCH page:

| Figure | From the node |
| --- | --- |
| voltage, current, power | the mean of the windows with the INA228 online that came since the last read, every 50ms; the last window's when none came; none once the last is older than 300ms |
| a clipped current | a window whose every current sample sat at an end reads that end, the full scale at INFO's ADCRANGE and shunt (819.2A for the MATEK at ADCRANGE 0), marked clipped; a window with some clipped samples reads the mean of the rest, marked clipped |
| lowest voltage, highest current, highest power | since the switch to ARMED: the windows' extremes and the node's RUN extremes under the run's tag, which hold the windows the radio lost |
| charge, energy | differences of the 40-bit accumulators with CHARGE_OK and ENERGY_OK, from the last packet before the switch to ARMED, up to 500ms before it; an epoch change or a fall in ENERGY adds the new counts from 0 (`rcnode_acc_restarted()`); the steps become µC and mJ with `ina228_charge_uc()` and `ina228_energy_mj()` |
| the ESC's telemetry | BENCH's own voltage and current, which are the ESC's while the IOmcu's INA228 is not the source, move to the ESC's figures |

A run without an accumulator packet in the 500ms before the switch to
ARMED has no node totals: the panel counts charge and energy from the
readings. Totals older than 1500ms lose their mark, and the panel counts
from the readings while they are absent.

**The switch to ARMED.** With NODE, an ARM of MOTOR & ESC or ESC STICK,
whose runs read BENCH, is refused while POWER NODE is OFF or no reading
came in the last 100ms. The band reads `No ARM: no power node readings. Connect the node, or set INA228 source to WIRED.`When the
node cannot read its shunt, its voltage factor or its INA228's address ([A shunt or address that
cannot be read](Nodes-setup.md#a-shunt-or-address-that-cannot-be-read)), it
reads `No ARM: the power node cannot read a setting. Set its board and INA228 address in WIRELESS.` The refusal
sits with the panel's other arm refusals (`cmd_judge()`), so every
path that arms the throttle meets it. SERVO's and OUTPUTS' arms read no
INA228 and are not refused for the node.

**Dropouts.** A run counts on the node when it reads BENCH, MOTOR & ESC or
ESC STICK, with NODE. A SERVO or OUTPUTS run counts none. In such a run, no
reading for more than 100ms opens a dropout dated from the last reading,
not before the run's start, and the next reading closes it. The rule is
the one of every measurement sensor (`servo_gap.h`): a dropout of up to
300ms rides, once in 10s; a longer one, or a second one that starts within
10s of the first's start, is an error: SAFE and every output off, with
`POWER NODE LOST WHILE ARMED: SAFE, ALL OUTPUTS OFF. MOVE IT CLOSER, HOLD ARM AGAIN`
in the band. While WIRED the node's link ends nothing.

The dropout times are the `blec` task's processing times: a window counts
when the task takes its notification, every 5ms, not when the node closed
it. The delay from the node's window to the task is not measured.

The panel's console prints the link's changes and, once a second while
linked, a line tagged `node`:

```
I (52120) node: 50 windows in 1000ms, 2214 readings, 55 packets, lost 0 bad 0 unread 0, restarts 0, cell 3920mV, runs 1, 0 events dropped
```

The bench log names the source: `source` reads `node` on a row whose INA228
figures are the node's, and `ina voltage` and `ina current` hold them
([Screens](Screens-bench.md#table-and-what-the-esc-says)).

The menu's MOTOR & ESC tile counts the node as its pack sensor while POWER
NODE is ON, INA228 SOURCE is NODE and a node is bound, connected or not:
it carries no SIMULATED mark then, with the IOmcu's INA228 OFF too
([Screens](Screens.md#menu-marks)).

## Update over Bluetooth LE

A node takes a new application image over BLE from a central, through the
update service of `protocols/bleota`
([README](https://github.com/subtilitas/rcbench/blob/main/protocols/bleota/README.md)).
The panel image does not carry the nodes' images: a row's hold downloads
its role's file of the release the panel runs, `rcbench-node-pwr-<version>.bin`,
`rcbench-node-bal-<version>.bin` or, for the display node, the round node and the
1.69 node, `rcbench-node-display-<version>.bin`,
`rcbench-node-ws185-<version>.bin` or `rcbench-node-ws169-<version>.bin`,
or reads it from the SD card's `BENCH/UPDATES`, checks it ([Screens: Device images](Screens-setup.md#device-images))
and sends it from UPDATES' wireless devices' page: POWER NODE FIRMWARE and BALANCE NODE
FIRMWARE ([Screens: The sensor nodes](Screens-setup.md#the-sensor-nodes)). The
row's 2s hold ends the node's own link (`pnode_ctl_hold()`,
`bal_ctl_hold()`); that end and the link's return count as no loss, so the
band shows no `POWER NODE LOST: SWITCH IT ON, OR MOVE IT CLOSER`. After the update the node's client
connects again from SETUP's values, and the row reads the node's version
from its first STATUS packet on the new link. A balance node that
installed is a restart for the balance runs: INFO's clock finds it and
the runs clear ([Balancing](Balance.md#measuring-with-the-balance-node));
an update without an install keeps them.

The power node's row picks its image by the board the node's INFO names
(`devimg_pnode_image()`, field `board` of INFO, `RCNODE_BOARD_*`):

| INFO `board` | Image | Kind | Chip in the head | Row heading |
| --- | --- | --- | --- | --- |
| 1, ESP32-C6-Zero | `rcbench-node-pwr-<version>.bin` | 2 | ESP32-C6, 0x000D | POWER NODE FIRMWARE |
| 2, ES3C28P | `rcbench-node-display-<version>.bin` | 4 | ESP32-S3, 0x0009 | DISPLAY NODE FIRMWARE |
| 3, 1.85 round node | `rcbench-node-ws185-<version>.bin` | 6 | ESP32-S3, 0x0009 | 1.85 NODE FIRMWARE |
| 5, 1.69 node | `rcbench-node-ws169-<version>.bin` | 8 | ESP32-S3, 0x0009 | 1.69 NODE FIRMWARE |
| none read yet | `rcbench-node-pwr-<version>.bin` | 2 | ESP32-C6, 0x000D | POWER NODE FIRMWARE |
| any other, the discontinued C6-1.47 node (4) among them | none: `NO FIRMWARE`, a tap reads `This release has no firmware for this device: check for a newer one.` | | | POWER NODE FIRMWARE |

The panel keeps the board of the bound address over a link's end, the
update's own hold on the link and a reconnect whose INFO is still unread,
and over a bind of the address already bound: none of them changes the
choice or drops an update owed to the image. A new INFO sets the board;
another address (a bind of another node, an unbind, SETUP's address)
clears it until that node's INFO. Before the first byte goes out, `devimg_fits()` holds the
image to the board INFO named on the link that reported the node's
version: the board takes that image, and the head names the board's chip
and kind. A mismatch ends the update before the node's link is touched,
with `<name> update stopped: image for another board.` on the band. The
node checks the kind again at BEGIN and the head again before it writes.

1. The central connects and sends BEGIN: the kind (power node or balance
   node), the size, the version and the image's SHA-256.
2. The node checks the kind against its role, the size against its slot of
   1,572,864 bytes (0x180000) and the version. A power node refuses a
   balance image and the reverse. Nothing is erased yet.
3. The node waits 30s for its BOOT key (GPIO9; IO0 on the display node)
   held 1s; the C6-Zero's LED blinks white ([status LED](Nodes-led.md)).
   The central tells the user to press BOOT. No hold in 30s refuses. A key
   already down when the window opens counts only after it is released.
4. Held: the node takes the image's first 296 bytes and checks that they
   name its chip (ESP32-C6, or ESP32-S3 on the display node) and its own
   role (`DEVOTA_ROLE`, after
   ESP-IDF's application descriptor). An image of the other role or
   another device is refused before anything is written. The node then
   erases and writes the slot it does not run from.
5. END: the node compares the SHA-256 of every byte it wrote with BEGIN's,
   lets ESP-IDF check the image, sets the boot slot and restarts 500ms
   later.

A refusal, a lost link, 10s without a write or a SHA-256 that differs ends
the transfer: the node closes the slot and keeps running its image. A new
transfer starts from byte 0. The exception is the install after END: the
boot slot may already be set when the link drops or an ABORT comes. The
node then finishes the install and restarts into the new image if it
passed ESP-IDF's check.

While a transfer or an install runs, the node does not sleep, refuses
SLEEP and OFF from CONTROL and the console, and switches itself off only
for a cell under 3.0V (`NODE_UPD_OFF_MV`), 3 readings in a row, in place of
3.3V. A cell that empty ends the update with the node; the image it ran
stays.

The new image starts on trial (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`) and
marks itself valid at its first connection, which it takes only with its
BLE stack running.

| Start of an image on trial | Result |
| --- | --- |
| a connection | kept |
| a timer wake from deep sleep | the same image, still on trial: the wake loads the image the start before it chose and does not read the trial state (`CONFIG_BOOTLOADER_SKIP_VALIDATE_IN_DEEP_SLEEP`) |
| the RESET key, a power cycle, a panic, before a connection | the image before it |

So a power node that sleeps before its first connection stays on trial
across its 10s wakes, and a full start then goes back to the old image.
The balance node sleeps without a timer and wakes only on RESET, a full
start.

The trial and the rollback are the bootloader's: a node flashed over USB
with an image older than this update firmware has a bootloader without
them. It takes updates over the air, but with no trial and no rollback,
until it is flashed once over USB with a release that carries the
update.

Security: no pairing, no encryption and no signature. Integrity rests on
the SHA-256 in BEGIN. Any central in range can send BEGIN; the held BOOT
key is what accepts it ([Release signatures](ReleaseSignatures.md)).

The device side runs on the task `ota`, priority 3, every 10ms, with a
stack of 8,192 bytes from the heap at start, the size of ESP-IDF's OTA
examples; its depth is not measured. Its static RAM is 3,623 bytes:
the window's ring of 2,048 bytes, a write buffer of 1,024 bytes and the
state. The power node's and the balance node's
images are 728,096 bytes each, 46.3% of a slot (release 0.24.1-rc8).

## Building and flashing

The build chooses the image (`main/Kconfig.projbuild`): its update kind and the role it starts in without a stored one (`main/common/node_role.c`, `main/common/node_roles.c`, the node core's `shared/ncore/ncore_role.c`). `rcbench-node-pwr` (kind 2, default power) and `rcbench-node-bal` (kind 3, default balance) on the C6-Zero offer both roles, `rcbench-node-display` (kind 4) power only, `rcbench-node-ws185` (kind 6, default power) and `rcbench-node-ws169` (kind 8, default angle) power and angle, the servo node (kind 0, USB only) servo only: it drives the Core2350B's RUN and heartbeat pins, which only its board is wired for. Every image carries the role record (`DEVOTA_ROLE`, magic 0x52626372, kind, protocol 1) at byte 288 of the application image, the servo node's with kind 0; readers such as the web flasher and the Android app tell the servo node's image from the display node's (kind 4) by it. A servo node image of v0.24.0-rc5 or earlier has no record and reads as a display node image.
The role is kept in NVS (namespace "node", key "role"); the console's `role pwr` or `role bal` or the panel's CONTROL write ROLE (0x0C, [protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md)) from NODE ROLE in SETUP > WIRELESS ([The role](Nodes-setup.md#the-role)) sets it, and the node restarts in it 200ms later.
A role the image does not offer is refused, and so is a change while the running role holds the node busy (a pack on the power node's XT60) or a firmware update runs. Without a stored role the default starts. [The node core](Nodes-core.md#roles) holds the table of images and the rules.
A C6 node keeps taking the image of its update kind whatever role it runs; CONFIG names the kind (bits 4-7), and the panel's UPDATES sends the image of that kind from either node row (`devimg_node_image()` in `shared/devupd/devimg.c`).

```sh
. ~/esp/esp-idf-v6.1/export.sh
cd firmware/node
idf.py -B build-pwr -D SDKCONFIG=build-pwr/sdkconfig build
idf.py -B build-pwr merge-bin -o rcbench-node-pwr-merged.bin
```

The balance node:

```sh
idf.py -B build-bal -D SDKCONFIG=build-bal/sdkconfig \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.balance" build
idf.py -B build-bal merge-bin -o rcbench-node-bal-merged.bin
```

A release carries, for each build (`pwr`, `bal`, `display`),
`rcbench-node-<build>-<version>.bin`, the application the panel sends
over Bluetooth LE, and `rcbench-node-<build>-merged-<version>.bin`, which
goes to 0x0 over USB; each with its `.sig` and a line in `SHA256SUMS`. The
CI (continuous integration) job "Node image" builds all three.

To flash, take the pack off the XT60 first (the ground rule), then connect
the node's USB-C:

```sh
python -m esptool --chip esp32c6 -p /dev/ttyACM0 -b 460800 \
  write-flash 0x0 rcbench-node-pwr-merged-<version>.bin
```

The balance node takes `rcbench-node-bal-merged-<version>.bin` the same
way.

The display node (ESP32-S3, [The display node](#the-display-node)):

```sh
idf.py -B build-display -D SDKCONFIG=build-display/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p" build
idf.py -B build-display merge-bin -o rcbench-node-display-merged.bin
esptool.py --chip esp32s3 write_flash 0x0 \
  build-display/rcbench-node-display-merged.bin
```

A release carries `rcbench-node-display-merged-<version>.bin` for USB and
`rcbench-node-display-<version>.bin` for the update over Bluetooth LE.

The servo node ([The servo node](#the-servo-node)) on the same board:

```sh
idf.py -B build-srv -D SDKCONFIG=build-srv/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p;sdkconfig.servo" build
idf.py -B build-srv merge-bin -o rcbench-node-srv-merged.bin
esptool.py --chip esp32s3 write_flash 0x0 \
  build-srv/rcbench-node-srv-merged.bin
```

The CI job "Node image" builds it as `rcbench-node-srv-merged-<version>.bin`;
it takes no update over Bluetooth LE. A release carries the merged image
and its `.sig` file, and the [web flasher](../flasher/README.md) lists it as
the servo node.

The round node (ESP32-S3-Touch-LCD-1.85, [The round node](#the-round-node)):

```sh
idf.py -B build-ws185 -D SDKCONFIG=build-ws185/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws185" build
idf.py -B build-ws185 merge-bin -o rcbench-node-ws185-merged.bin
esptool.py --chip esp32s3 write_flash 0x0 \
  build-ws185/rcbench-node-ws185-merged.bin
```

The 1.69 node builds the same way with `-B build-ws169` and
`sdkconfig.defaults;sdkconfig.ws169`
([The 1.69 node](Nodes-ws169.md#building-and-flashing)). A release carries
each node's merged image for USB and its application image for the
update over Bluetooth LE, each with its `.sig` file; the
[web flasher](../flasher/README.md) lists the merged images. The CI job
"Node image" checks each application image against its role
(`tools/c6_image.py device node-ws185` and `node-ws169`).

A node asleep does not answer on USB. Press RESET to start it, or hold BOOT
and press RESET for the ROM's download mode.

## The console

USB Serial/JTAG on the board's USB-C. A line every second:

```text
I (5123) node: pwr 50 win/s, n 18, 22.18V 14.300A, part online at 0x45, 200uOhm ADCRANGE 0, factor 1.000 normal, epoch 1; link up -58dBm, sub 1, bat 3.92V, errors 0, resets 0, dropped 0
```

| Field | Meaning |
| --- | --- |
| `win/s` | windows closed in the last second, 50 when every window has a sample |
| `n` | samples in the last window |
| the volts and amperes | the last window's means |
| `part` | `online`, or `not answering`; `at` and the address of the last find; the shunt in force |
| `factor` | the voltage factor and the current direction in force, `normal` or `reversed` |
| `epoch` | set-ups of the INA228 since the start |
| `link` | `none`, `up` and the RSSI (received signal strength indication) |
| `sub` | 1 when STREAM is subscribed |
| `bat` | the cell; under 1.00V without a cell; `error` when the read failed |
| `errors`, `resets`, `dropped` | STATUS's counters |

The balance node's line:

```text
I (5123) node: bal 4 rep/s, adc 10040/s, 8420rpm 0.3%, 1x 412mg 265.00deg q91%, 2x 38mg, blade 120mg (3), rms 530mg, revs 35, dc 1652mV, flags 0x01c7, mark high; link up -58dBm, sub 1, bat 3.92V, errors 0, resets 0, dropped 0
```

| Field | Meaning |
| --- | --- |
| `rep/s` | reports in the last second, 4 |
| `adc` | rounds of the pattern in the last second: the rate a channel gets |
| the rpm and the percentage | the last report's rpm and period spread |
| `1x`, `q` | the 1x magnitude and phase, the quality |
| `2x`, `blade`, `rms` | the 2x and blade-pass magnitudes (the blade count in brackets), the rms |
| `revs` | revolutions in the last report |
| `dc` | the axis's DC: 1650mV with the ADXL at rest on 3.3V |
| `flags` | the report's flags, `VIBE_F_*` (shared/vibe) |
| `mark` | `high` or `low`: the level of D0 the node takes as the line |
| `nominal scale` | shown when the chip has no ADC calibration and the nominal curve stands in |

At start the node prints the rate, the counts of 1g and the DC window:
`bal: ADC 10040Hz a channel, 1g = 409 counts, DC 1241 to 2855, calibrated`.

| Command | Does |
| --- | --- |
| `status` | the name, the firmware, the role and the last status in full |
| `stay on`, `stay off` | holds the node awake, or lets it sleep again; until a restart |
| `sleep` | deep sleep at the next second, with the 10s check on the power node |
| `off` | off, at the next second |
| `role`, `role pwr`, `role bal` | the role the node runs and the ones its image offers; with a word, keeps that role and restarts in it (Building and flashing) |

The start prints `rcbench node <version>, role pwr, <n> timer wakes before
this start`.

The servo node's line:

```text
I (5123) node: srv iomcu up, panel LINKED, SAFE, beat on, faults 0x0000, answered 1520, unanswered 0, refused 0; link up -58dBm, sub 0, bat 0.00V, errors 0, resets 0, dropped 0
```

| Field | Meaning |
| --- | --- |
| `iomcu` | `up` with IDENTITY taken, `none` before it, `LOST` after 1000ms without an answer |
| `panel` | `STANDALONE`, `LINKED`, `PANEL LOST` or `STOP` |
| `SAFE` | or `ARM WAIT`, `ARM WRITE`, `ARMED` |
| `beat` | whether IO21 edges |
| `faults` | STATUS register 1 as last read |
| `answered`, `unanswered`, `refused` | exchanges answered, exchanges given up at 1000ms, frames the UART framing or the decode dropped |

| Command | Does |
| --- | --- |
| `srv` | the line above, the IDENTITY, the POWER and SUPPLY pages as last read, the counts |
| `srv ka on`, `srv ka off` | a KEEPALIVE every 50ms from the console and a link, as from a connected panel: the heartbeat edges without a panel; off acts as a Bluetooth LE disconnect. It arms nothing and switches nothing on |
| `srv stop` | STOP, as the panel's |

## Current limitations

- A panel built before CONFIG overwrites a shunt changed on the display
  node's SETUP at its next link
  ([Nodes-setup](Nodes-setup.md#current-limitations)).

- The servo node takes no firmware update over Bluetooth LE and does not
  update the Core2350B: the tunnel closes the update pages to writes. It
  takes a throttle as SRV_THR from any central whose link took a hold on
  the node's ARM or ACCEPT card, while the node is ARMED with the throttle
  among its roles ([A central's throttle](Nodes-servo.md#a-centrals-throttle)).

- The panel connects to the power node and to the balance node (SETUP >
  WIRELESS, [Balancing](Balance.md#measuring-with-the-balance-node)).
- A node built before 0.24.1-rc8 names no release candidate: on
  one it reads as the final release of its number. A panel on that final
  release offers it `HOLD 2s TO REINSTALL` and counts it as up to date; the
  hold installs the final release all the same ([Screens](Screens-setup.md#the-sensor-nodes)).
- BLE OTA carries MAJOR.MINOR.PATCH alone: an update from one release
  candidate to another of the same number is sent as a reinstall.
- The panel shows no signal strength of a linked node. STATUS carries
  none; the found list shows the scan's dBm.
- The node's readings reach MOTOR & ESC only while the IOmcu link is up:
  with the link down, the panel's model runs.
- The latency from a node's window to the panel's read is not measured.
- The pins, the wake, the currents and the CD42's behaviour are not
  measured.
- The CD42's light-load auto-shutdown threshold is not known (above).
- The balance node's rate, scale, noise and index timing are not measured:
  the figures above are the datasheets' and ESP-IDF's. The station can
  check the index with a pulse from the Pi on GPIO1 and the LA2016; a
  signal on the vibration input needs a generator the station does not
  have.
- The balance node does not compensate the ADXL's filter: at 167Hz its
  magnitude reads 1.2% low and its phase 9° late (above).
- A lost conversion loses the open balance report; a full driver pool loses
  it and at least 80ms of samples (`errors`, `resets` in STATUS).
- The balance node holds its ADXL on 3V3 while it sleeps: 350µA.
- The C6-Zero's WS2812 idle current, awake and asleep, is not measured ([status LED](Nodes-led.md)).
- The update's rate over Bluetooth LE and a rollback are not measured.
- A node checks an image's kind, chip and segments, not its origin: a
  central in range can offer any image of the node's role, older ones
  included, and a 1s hold of BOOT installs it.
- Windows without a sample between two windows are not sent: a stalled
  sampler shows as a jump in `t_node` with no jump in `seq`.
- Releases before the one that publishes
  `rcbench-node-display-<version>.bin` have no line for it in `SHA256SUMS`:
  a panel running such a release cannot download the display node's image,
  and the hold ends with `No checksum entry for this firmware.`
- A display node not connected since the panel started, or since its
  bind, shows POWER NODE FIRMWARE and the C6 node's file name until its
  first INFO; the hold stays grey until then.
- The display node's ILI9341V set-up is the vendor's, not measured; the
  SPI clock of 20MHz, the touch's orientation,
  the I2C socket's pin order and the internal RAM left for Bluetooth LE at
  run time are not measured. A board without PSRAM runs without a display.
- The display node's touch read shares the bus with the INA228: a read of
  5 bytes at 400kHz, about 170µs, can delay one sample by as long. Its
  effect on the window's sample count is not measured.
