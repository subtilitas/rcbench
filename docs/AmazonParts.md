# Parts on Amazon.de

<sub>**English** · [Deutsch](AmazonParts-de.md)</sub>

> **Advertising.** The links to Amazon.de on this page are affiliate links,
> marked *ad*. As an Amazon Associate I earn from qualifying purchases: the
> project's author, Julian Wingert, receives a commission from Amazon when you
> buy through one of them. The price for you is the same.

Here are the parts for the bench, with links. For each part you see what it does
and what to look for when you buy it. You can buy everything elsewhere too.

**What do you need?**

1. [The parts for the bench](#what-you-need-for-the-bench)
2. [Screws: the shopping list](#screws-the-shopping-list)
3. [Extras, only if you like](#extras-only-if-you-like): wireless knob, angle node,
   power node, balance node, servo node

Before you order, compare the name in the listing with the name in the table: a
seller can change a listing. The pictures are computer renders, the delivered part
can look a little different. Listings as of 30 December 2026.

## What you need for the bench

This list is for the bench with the carrier, the base board that holds everything.
How to build it, step by step with pictures: [Build the RCbench](BuildBench.md).
All details: [Build the carrier](BuildCarrier.md).

| Part | What does it do? | What to look for | Order |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/panel_7b.png" alt="Render: 1 × panel" width="160"><br>**1 × panel** | The 7-inch touch screen. You control everything here and see the readings. | Waveshare ESP32-P4-WIFI6-Touch-LCD-7B. The chip revision must be 3.2. For the alternative, the seller Bolin (that is Waveshare) ships it. Ask any other seller first. You do not need a camera. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FSXGK4TG?tag=rcbench-21)<br>Alternative when sold out: [Amazon.de (ad)](https://www.amazon.de/dp/B0FVGBQR81?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/rp2350_can.png" alt="Render: 1 × RP2350-CAN" width="160"><br>**1 × RP2350-CAN** | The small board that controls and measures servos and motor controllers. | Waveshare RP2350-CAN, with a screw terminal for 3 wires. A Raspberry Pi Pico does not fit, not even with a CAN add-on board. | [Amazon.de (ad)](https://www.amazon.de/dp/B0F4JH65HY?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina3221_module.png" alt="Render: 1 × INA3221" width="160"><br>**1 × INA3221** | Measures the voltage and current of the servos. | DAOKAI INA3221 with 3 channels. The measuring resistors carry the print R100. The board has a row of 8 holes, from VS to TC. | [Amazon.de (ad)](https://www.amazon.de/dp/B0B5D3PVFR?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_pd_trigger.png" alt="Render: 1 × USB-C board" width="160"><br>**1 × USB-C board** | Takes 15V from the USB-C charger. | ARCELI, 3 pieces in the pack. Board of 31mm x 20mm, with a small block of 3 switches and two large holes, GND and VCC. The listing must name 15V. | [Amazon.de (ad)](https://www.amazon.de/dp/B0CH37FZ9N?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/dcdc_buck_mini.png" alt="Render: 2 × voltage converter" width="160"><br>**2 × voltage converter** | Make 5V from the 15V, for the panel and for J1. | Yneagin Mini560, 6 pieces in the pack. Choose the **5V** version: there are others with 3.3V, 9V and 12V. Board of 30mm x 18mm, with a pad named EN. | [Amazon.de (ad)](https://www.amazon.de/dp/B0HQ5S4YC2?tag=rcbench-21) |
| **1 × USB-C charger, 65W** | Supplies the whole bench. | Anker. The print must name 15V and 3A. If it has several sockets, plug in the bench alone. You also need a cable with USB-C at both ends. | [Amazon.de (ad)](https://www.amazon.de/dp/B094QKV6S8?tag=rcbench-21) |
| **1 × USB-C extension** | The USB-C socket in the wall of the case. The USB-C charger plugs in here. | HuaLiSiJi, for panel mounting, with an angled plug. USB 3.1 or 3.2: with a simpler cable some chargers do not deliver 15V. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FSQ8WNML?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_plug_breakout.png" alt="Render: 1 × USB-C plug with solder pads" width="160"><br>**1 × USB-C plug with solder pads** | Connects the adjustable supply (PD mini) to the carrier. | A plug, not a socket, with the pads V, G, D+ and D-. Before you plug it in, check with a multimeter which pad is V and that V and G are not joined. | [Amazon.de (ad)](https://www.amazon.de/dp/B0GRGNBBYY?tag=rcbench-21) |
| **1 × STOP button** | The emergency stop: pressed, it switches all outputs off. | Leloco, for a hole of 16mm, latching. It must be **normally closed (NC)**. A button with a normally open contact (NO) alone does not work as an emergency stop. | [Amazon.de (ad)](https://www.amazon.de/dp/B0F4CTNY2Q?tag=rcbench-21) |
| **1 × XT60 socket** | The output of the adjustable supply. Do not plug a battery in here. | RUNCCI-YUN XT60E-F, for panel mounting, with a rubber cap and 2 holes for M3 screws. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D46GSRCM?tag=rcbench-21) |
| **1 × JST PH connector kit** | The small sockets on the carrier and the plugs for them. | QWORK. Contact spacing 2.0mm (PH), not 2.5mm (XH). You need 2 sockets with 2 contacts and 3 with 4 contacts, upright. The plugs need a crimp tool. | [Amazon.de (ad)](https://www.amazon.de/dp/B0DRYBHTQ8?tag=rcbench-21) |
| **Stranded wire in 2 thicknesses** | The wires inside the case. | QWORK, silicone insulated. **1 to 1.5mm²** for the adjustable supply and the XT60 socket, **0.3 to 0.4mm²** for the small plugs. | [Amazon.de (ad)](https://www.amazon.de/dp/B0BTBBV5FK?tag=rcbench-21) |
| **1 × microSD card (optional)** | Stores measurements, servo settings and screenshots. The bench also runs without it. | Intenso, Class 10. A new card works as it comes from the pack. | [Amazon.de (ad)](https://www.amazon.de/dp/B007UK0E2W?tag=rcbench-21) |

**These parts are not on Amazon.de:**

- **The carrier**, the base board: [how to order it](../hardware/carrier/README.md#order-the-board).
- **The adjustable supply (PD mini)**: WeAct Studio PD Power Mini V1 Buck, on
  AliExpress. Its 4 screws are in the pack.
- **The case** comes from a 3D printer: [the print files](../hardware/mechanical/README.md).

Without the carrier, with your own wiring, you need only the panel and the RP2350-CAN
from the table ([First run on hardware](FirstRun.md)). For any other setup the
[bench configurator](https://subtilitas.github.io/rcbench/) puts the parts together.

## Screws: the shopping list

For a DIY store, for example Hornbach or Bauhaus. Each number has at least 2 spare
parts.

| Buy | Part | How many you need |
| --- | --- | --- |
| **12** | countersunk screw M3 × 6mm (DIN 965 or DIN 7991) | 10: carrier 6, XT60 socket 2, USB-C socket 2 |
| **6** | countersunk screw M2.5 × 16mm (DIN 965 or DIN 7991) | 4: panel |
| **8** | plastic washer M3, 7mm outside, 0.5mm thick | 6: under the carrier |
| **10** | threaded insert M3 for melting in, 4mm long | 8: carrier 6, XT60 socket 2 |

Take the screws in exactly these lengths. A longer one can hit the panel or the floor
of the case. The case adapted by dschmibee needs no inserts and no washers
([Screws for the case](BuildCarrier.md#screws-for-the-case)).

**What the store does not have:**

| Part | What does it do? | What to look for | Order |
| --- | --- | --- | --- |
| **Countersunk screws M2, M2.5 and M3** | 900 pieces from FandWay. The 4 screws M2.5 × 16mm for the panel come from this box. | The M3 screws start at 8mm, the case is made for 6mm. At the XT60 socket 8mm fits. At the USB-C socket the screw stands out 1mm inside. On the carrier they fit only with a plastic washer, turned in by hand. | [Amazon.de (ad)](https://www.amazon.de/dp/B08CXDXYJY?tag=rcbench-21) |
| **Plastic washers M3** | They lie under the carrier and keep metal off a 5V track. | Jeboler, 7.0mm × 0.5mm. Plastic, not metal, and not thicker. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D4952M2T?tag=rcbench-21) |
| **Threaded inserts M3** | Brass threads. You melt them into the case with a soldering iron. | ruthex, the short type RX-M3Sx4.0, 4.0mm long. The common type RX-M3x5.7 is too long. | [Amazon.de (ad)](https://www.amazon.de/dp/B09ZHSGHXD?tag=rcbench-21) |

## Extras, only if you like

The bench runs without these parts. The nodes and the knob connect to the panel over
Bluetooth.

### Wireless knob

| Part | What does it do? | What to look for | Order |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/m5dial.png" alt="Render: Wireless knob" width="160"><br>**Wireless knob** | A knob without a cable for the panel. Its round display shows what you are adjusting ([The M5Stack Dial](Dial.md)). | M5Stack Dial, version 1.1 | [Amazon.de (ad)](https://www.amazon.de/dp/B0FDK21R1P?tag=rcbench-21) |

### Measure angles: the angle node

It shows how far a control surface travels. You need **one** of the two nodes and the
battery for it, or the angle sensor AS5600 for measuring by cable.

| Part | What does it do? | What to look for | Order |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_185.png" alt="Render: Round node 1.85" width="160"><br>**Round node 1.85** | Measures the travel of a control surface. With an INA228 board it measures the voltage and current of a motor instead ([The round node](Nodes-round.md)). | Waveshare ESP32-S3-**Touch**-LCD-1.85 | [Amazon.de (ad)](https://www.amazon.de/dp/B0DK9FZ72X?tag=rcbench-21) |
| **Battery for the round node** | Sits in the printed case of the node. | RmtcBal, type 102540, 3.7V, 1100mAh, with a 1.25mm plug. [Check the polarity](#check-the-polarity-of-the-battery) before you plug it in. | [Amazon.de (ad)](https://www.amazon.de/dp/B0G48HHJ5K?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_169.png" alt="Render: 1.69 node" width="160"><br>**1.69 node** | Does the same as the round node, with a rectangular screen ([The 1.69 node](Nodes-ws169.md)). | Waveshare ESP32-S3-**Touch**-LCD-1.69 | [Amazon.de (ad)](https://www.amazon.de/dp/B0D3GDH7VD?tag=rcbench-21) |
| **Battery for the 1.69 node** | Sits in the printed case of the node. | Sunkoo, type 702030, 3.7V, 380mAh, with a 1.25mm plug. **The node has no protection against reversed polarity.** [Check the polarity](#check-the-polarity-of-the-battery) before you plug it in. | [Amazon.de (ad)](https://www.amazon.de/dp/B0GJSCC92V?tag=rcbench-21) |
| **Angle sensor AS5600** | Measures the angle of a servo horn or control surface at the bench, by cable. | AYWHP. It needs a small round magnet. The magnet must be magnetised diametrically: north and south lie side by side, not one above the other. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FH1Y3GLG?tag=rcbench-21) |

### Measure current and vibration: power node and balance node

- **Power node:** sits between the battery and the motor controller. You need the
  INA228 board and with it the round node, the 1.69 node or the ESP32-C6-Zero.
- **Balance node:** measures how strongly a motor vibrates. You need the GY-291 and
  the ESP32-C6-Zero.

| Part | What does it do? | What to look for | Order |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina228_xt90.png" alt="Render: INA228 board with XT90" width="160"><br>**INA228 board with XT90** | Measures the voltage and current between battery and motor controller ([The sensor nodes](Nodes.md)). | Sold by Momfin, print BIFRC V1.1. The measuring resistor carries the print 0m50: set NODE SHUNT to 500µΩ, or the current reads 2.5 times too high. **With this board the RCbench shows the voltage too low, about a third of the real one.** Power and energy are too low by the same factor, the current is right. Measure the voltage with a multimeter, and do not rely on the display to tell an empty battery. The board takes 3.3V, not 5V. | [Amazon.de (ad)](https://www.amazon.de/dp/B0GXKDHCHP?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="Render: ESP32-C6-Zero" width="160"><br>**ESP32-C6-Zero** | The wireless board for a home-made power node or balance node without a screen. | Waveshare, 2 pieces in the pack, with at least 4MB of flash memory. | [Amazon.de (ad)](https://www.amazon.de/dp/B0F12PRH9G?tag=rcbench-21) |
| **XT60 plug for panel mounting** | The battery input of a home-made power node. | RUNCCI-YUN XT60E-M. The output to the motor controller takes the XT60E-F socket from above. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D46DTBJG?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/gy291_adxl345.png" alt="Render: GY-291 with ADXL345" width="160"><br>**GY-291 with ADXL345** | The vibration sensor of the balance node ([The balance node](Nodes-adxl345.md)). | 2 pieces in the pack. The header must have the pins CS and SDO. | [Amazon.de (ad)](https://www.amazon.de/dp/B07XL8JS9V?tag=rcbench-21) |

The MATEK I2C-INA-BM also fits in place of the INA228 board with XT90. No listing for
it was found on Amazon.de.

### Many servos at once: the servo node

| Part | What does it do? | What to look for | Order |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/core2350b.png" alt="Render: Core2350B" width="160"><br>**Core2350B** | The control board of the servo node. It has 9 servo ports ([The servo node](Nodes.md#the-servo-node)). | Waveshare. You also need the display board in the next row. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FHHD3VRX?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/es3c28p.png" alt="Render: ES3C28P" width="160"><br>**ES3C28P** | The screen of the servo node. On its own the board is the display node ([The display node](Nodes.md#the-display-node)). | 2.8 inches, with ESP32-S3, 16MB of flash memory and **capacitive** touch. The software does not run with an ESP32-WROOM-32 or resistive touch. | [Hosyond at Amazon.de (ad)](https://www.amazon.de/dp/B0GL1HHQF4?tag=rcbench-21), [Ulegqin at Amazon.de (ad)](https://www.amazon.de/dp/B0HJZ3S26Q?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/matek_mbec12s.png" alt="Render: Matek mBEC12S" width="160"><br>**Matek mBEC12S** | Makes 5V for the display node from the battery. | Input 6V to 60V, with no protection against reversed polarity. Matek warns of counterfeits: measure the 5V before you connect a board. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D459FGTY?tag=rcbench-21) |

## Check the polarity of the battery

Plus and minus are not on the same side with every seller. Check each battery before
you plug it in for the first time:

1. Hold the plug in front of the socket BAT of the node. The nub of the plug points
   up, towards the slot of the socket.
2. The red wire must be on the side where the board has a **+**.
3. If it is on the other side, do not plug the battery in. Swap the two wires first.

The seller's picture of the Sunkoo battery shows the wires the other way round. The
batteries in use had the right polarity all the same. The round node has protection
against reversed polarity only from the print 2.0 on its back.

### Swap the wires of a battery

The contacts of the 1.25mm plug can be taken out and put back in the other place.
The battery is always live: its two contacts must never touch each other or the same
piece of metal.

1. Lift the small plastic tab over the first contact with a needle and pull the
   wire out to the back.
2. Wrap this contact in insulating tape at once.
3. Take the second contact out the same way and push it into the empty place of
   the first until it clicks.
4. Remove the tape and push the first contact into the other place.
5. Hold the plug in front of the socket again: red is on the side of the + print.
   With a multimeter, check about 3.7V between the contacts, plus on red.

Waveshare, M5Stack, WeAct Studio, DAOKAI, LCDWIKI, Hosyond, MATEK, ARCELI,
AYWHP, Momfin, Yneagin, Anker, HuaLiSiJi, QWORK, RUNCCI-YUN, RmtcBal, Sunkoo, ruthex, FandWay, Leloco, Jeboler, Intenso, AliExpress and Amazon are names of their owners. rcbench is independent: it is not endorsed or sponsored by
them. The commission above is the only connection to Amazon.
