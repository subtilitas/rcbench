# Parts on Amazon.de

<sub>**English** · [Deutsch](AmazonParts-de.md)</sub>

> **Advertising.** The links to Amazon.de on this page are affiliate links,
> marked *ad*. As an Amazon Associate I earn from qualifying purchases: the
> project's author, Julian Wingert, receives a commission from Amazon when you
> buy through one of them. The price for you is the same.

This page lists the boards of rcbench that have a listing on Amazon.de, what
each one does and what to check before you order. It is not the complete parts
list: the [bench configurator](https://subtilitas.github.io/rcbench/) lists
every part of the setup you select, with manufacturer pages. No part has to
come from Amazon.

The listings were found on 26 and 30 December 2026. A seller can change a listing.
Compare the model name in the listing with the name in the table before you
order. Prices and availability are on Amazon.de. The pictures are renders of
the [mechanical models](../hardware/mechanical/README.md) of rcbench, not
product photos: the delivered part can look different.

## The bench

Every bench needs the panel and the IOmcu. The INA3221 board belongs to the
rbmod carrier and is optional on a bench without it. The AS5600 and the card are optional.

| Board | What it does | Check before you order | Link |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/panel_7b.png" alt="Render of the Waveshare ESP32-P4-WIFI6-Touch-LCD-7B" width="160"><br>Waveshare ESP32-P4-WIFI6-Touch-LCD-7B | The panel: 7-inch touch display with 1024 × 600 pixels, user interface, settings, SD card and Wi-Fi | The board needs ESP32-P4 chip revision 3.2. Ask the seller for the revision: older stock can carry an earlier one. The camera is not needed. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FSXGK4TG?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/rp2350_can.png" alt="Render of the Waveshare RP2350-CAN" width="160"><br>Waveshare RP2350-CAN | The IOmcu (input/output microcontroller): servo and ESC (electronic speed controller) outputs, measurements, protocols, and the CAN (Controller Area Network) link to the panel | The board has the CAN controller XL2515 and a 3-pole screw terminal. A Pico with a CAN add-on board does not replace it. | [Amazon.de (ad)](https://www.amazon.de/dp/B0F4JH65HY?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina3221_module.png" alt="Render of the DAOKAI INA3221" width="160"><br>DAOKAI INA3221, 3 channels | Measures the voltage and current of the servo and programming port supplies | Shunts of 0.1Ω, marked R100, and a row of 8 holes from VS to TC. The bench rejects a chip that reports the die ID 0x1408 instead of 0x3220. | [Amazon.de (ad)](https://www.amazon.de/dp/B0B5D3PVFR?tag=rcbench-21) |
| AYWHP AS5600 magnetic angle sensor | Measures the angle of a servo horn or a control surface on the bench, 12 bit, 0.09° per step | In use on a bench. The magnet must be magnetised diametrically, north and south side by side: an axially magnetised one gives no angle. Check whether the magnet is in the pack. The board has the pads VCC, GND, SDA, SCL, DIR, GPO and OUT. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FH1Y3GLG?tag=rcbench-21) |
| Intenso microSD card, Class 10, with SD adapter | Holds the logs, the servo backups and the screenshots of the panel. The panel runs without it. | FAT32 or exFAT, as cards come from the shop. Cards of 32GB and less come with FAT32. | [Amazon.de (ad)](https://www.amazon.de/dp/B007UK0E2W?tag=rcbench-21) |

Wiring and first start: [First run on hardware](FirstRun.md). Carrier board
for the RP2350-CAN: [Build the carrier](BuildCarrier.md).

## Parts of the rbmod carrier

These nine parts belong to the rbmod carrier only. A bench wired by hand does
not use them. The carrier takes 15V from a USB-C charger and makes 5V from it
([Build the carrier](BuildCarrier.md)).

| Module | What it does | Check before you order | Link |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_pd_trigger.png" alt="Render of the USB-C PD trigger" width="160"><br>ARCELI PD/QC/AFC decoy trigger module, 3 pieces | M6: the USB-C PD (Power Delivery) trigger. It takes 15V from the USB-C charger. The guide sets it to 15V: S1 off, S2 off, S3 on. | A DIP switch with 3 positions (S1 to S3), a board of 31mm x 20mm, and large holes GND and VCC. The listing names the voltages 5V, 9V, 12V, 15V and 20V. | [Amazon.de (ad)](https://www.amazon.de/dp/B0CH37FZ9N?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/dcdc_buck_mini.png" alt="Render of the Mini560 buck converter" width="160"><br>Yneagin Mini560 buck converter, 6 pieces | M7 and M8, 2 needed: makes 5V from the 15V. One feeds the panel, one the programming ports. | The 5V version: other versions have 3.3V, 9V or 12V. Input 7V to 20V, board of 30mm x 18mm, and the pad EN. | [Amazon.de (ad)](https://www.amazon.de/dp/B0HQ5S4YC2?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_plug_breakout.png" alt="Render of the USB-C plug on a breakout board" width="160"><br>USB-C plug on a breakout board with solder pads | Connects the PD mini to the carrier: it plugs into the USB-C input of the PD mini, and 4 wires go to J6 ([Build the carrier](BuildCarrier.md)). | In use on a bench. A plug, not a socket, with pads for V, G, D+ and D-. The carrier puts 15V on V: before you plug it in, check with a multimeter which pad is V and that V and G are not joined. | [Amazon.de (ad)](https://www.amazon.de/dp/B0GRGNBBYY?tag=rcbench-21) |
| Anker USB-C charger, 65W | The power supply of the whole bench: it feeds M6 with 15V. | In use on a bench. The output print must name 15V at 3A; at least 45W. On a charger with several ports use the bench alone: with a second device the power is shared. It needs a USB-C cable with USB-C at both ends. | [Amazon.de (ad)](https://www.amazon.de/dp/B094QKV6S8?tag=rcbench-21) |
| HuaLiSiJi USB-C extension for panel mounting, angled plug 90° | Brings the USB-C input of M6 to the wall of the case. | USB 3.1 or 3.2: with a cable that does not pass on all signals, some supplies do not switch to 15V. Two M3x6 screws hold the socket. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FSQ8WNML?tag=rcbench-21) |
| QWORK JST PH connector kit with crimp contacts | Sockets J3, J4, J5, J7 and J9 of the carrier and the plugs of their cables. | Pitch 2.0mm (PH), not 2.5mm (XH). The carrier takes 2 sockets with 2 pins and 3 with 4 pins, all upright. Check whether the kit has wire: the plugs need wire and a crimp tool. | [Amazon.de (ad)](https://www.amazon.de/dp/B0DRYBHTQ8?tag=rcbench-21) |
| QWORK silicone wire, stranded | The leads inside the bench case. In use on a bench. | Two thicknesses: 1 to 1.5mm² for the leads of the PD mini and the XT60 socket, and 0.3 to 0.4mm² for the cables with JST PH plugs. Choose the thickness in the listing. | [Amazon.de (ad)](https://www.amazon.de/dp/B0BTBBV5FK?tag=rcbench-21) |
| Leloco emergency stop button, 16mm, latching | The STOP button in the wall of the case. Pressed, it opens the safety line at J3: the bench goes to SAFE and switches its outputs off. | For a hole of 16mm, latching, with an NC contact (normally closed). A button with an NO contact (normally open) alone does not work as a stop. Before you fit it, find the two tabs with a multimeter: near 0Ω released, open when pressed. After fitting it, test it with SETUP > PANEL, HARDWARE STOP on: pressed, the bench shows HWSTOP. | [Amazon.de (ad)](https://www.amazon.de/dp/B0F4CTNY2Q?tag=rcbench-21) |
| RUNCCI-YUN XT60 socket for panel mounting, with rubber cap | The output socket in the wall of the case. It carries the output of the PD mini. Do not connect a battery to it. | XT60E-F: the socket with the female contacts, and a flange with 2 holes for M3 screws. Two countersunk M3x8 screws hold it. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D46GSRCM?tag=rcbench-21) |

## Screws of the bench case

The shopping list for a DIY store, for example Hornbach or Bauhaus. Each number
has at least 2 spare parts.

| Buy | Part | Used for |
| --- | --- | --- |
| 12 | countersunk screw M3 × 6mm (DIN 965 or DIN 7991) | carrier 6, XT60 socket 2, USB-C socket 2 |
| 6 | countersunk screw M2.5 × 16mm (DIN 965 or DIN 7991) | panel 4 |
| 8 | plastic washer M3, 7mm outside, 0.5mm thick | under the carrier 6 |
| 10 | threaded insert M3 for melting in, 4mm long | carrier 6, XT60 socket 2 |

The PD mini is held by the 4 screws it comes with. Take the screws in exactly
these lengths: a longer one hits the panel or the floor of the case. The case
adapted by dschmibee needs no inserts and no washers
([Screws for the case](BuildCarrier.md#screws-for-the-case)).

What the store does not have is in these packs:

| Pack | What it is for | Check before you order | Link |
| --- | --- | --- | --- |
| FandWay countersunk screws M2, M2.5 and M3, 900 pieces with nuts and washers | The screws of the bench case: 4 × M2.5 × 16mm for the panel, M3 × 8mm for the XT60 socket, the USB-C socket and the carrier ([Build the carrier](BuildCarrier.md)) | The shortest M3 screw in the box is 8mm. The case is made for M3 × 6mm: at the USB-C socket the 8mm screw stands out 1mm inside, on the carrier it fits only with a countersunk head and the insulating washers. The metal washers of the box do not replace those. | [Amazon.de (ad)](https://www.amazon.de/dp/B08CXDXYJY?tag=rcbench-21) |
| Jeboler plastic washers | Insulating washers M3 under the carrier, one on each of its 6 posts | M3, 7.0mm × 0.5mm. Plastic, not metal: they keep the metal of the inserts off a 5V track. A thicker one leaves the screw less thread. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D4952M2T?tag=rcbench-21) |
| ruthex M3 threaded inserts | The threads in the printed case: 6 for the carrier, 2 for the XT60 socket. A soldering iron melts them in. The clip of an angle node takes the same insert. | The short type RX-M3Sx4.0, 4.0mm long. The holes are 5.0mm deep, so the common type RX-M3x5.7 is too long. | [Amazon.de (ad)](https://www.amazon.de/dp/B09ZHSGHXD?tag=rcbench-21) |

## Wireless knob and nodes

These boards are optional. Each one connects to the panel over Bluetooth LE
(Low Energy), except the Core2350B, the ADXL345, the buck converter, the INA228 module and
the XT60 plug, which are wired to a node.

| Board | What it does | Check before you order | Link |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/m5dial.png" alt="Render of the M5Stack Dial v1.1" width="160"><br>M5Stack Dial v1.1 | A wireless knob for the panel; its round display shows what the knob acts on ([The M5Stack Dial](Dial.md)) | Version 1.1 | [Amazon.de (ad)](https://www.amazon.de/dp/B0FDK21R1P?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_185.png" alt="Render of the Waveshare ESP32-S3-Touch-LCD-1.85" width="160"><br>Waveshare ESP32-S3-Touch-LCD-1.85 | The round node: measures power, or the angle of a control surface ([The round node's screens](Nodes-round.md)) | The version with touch. The power role also needs an INA228 board. | [Amazon.de (ad)](https://www.amazon.de/dp/B0DK9FZ72X?tag=rcbench-21) |
| RmtcBal LiPo cell, type 102540, 3.7V, 1100mAh, 1.25mm plug | The cell of the round node in its printed case | 25mm x 41.2mm x 9.8mm with a 2-pin 1.25mm plug. **Check the polarity before you plug it in:** hold the plug in front of the socket BAT with its nub up, towards the slot of the socket. The red wire must be on the side of the + print, next to the PWR button. The seller's drawing shows it that way. If it is on the other side, [swap the two wires](#swap-the-wires-of-a-cell). A board without 2.0 or 2.1 on its back has no protection against reversed polarity. | [Amazon.de (ad)](https://www.amazon.de/dp/B0G48HHJ5K?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_169.png" alt="Render of the Waveshare ESP32-S3-Touch-LCD-1.69" width="160"><br>Waveshare ESP32-S3-Touch-LCD-1.69 | The 1.69 node: measures the angle of a control surface, or power ([The 1.69 node](Nodes-ws169.md)) | The version with touch. It charges the cell of the printed case, type 702030 (380mAh), over USB-C. The power role also needs an INA228 board. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D3GDH7VD?tag=rcbench-21) |
| Sunkoo LiPo cell, type 702030, 3.7V, 380mAh, 1.25mm plug | The cell of the 1.69 node in its printed case | **Check the polarity before you plug it in: this board has no protection against reversed polarity.** The cells in use had the right polarity; the seller's picture shows the wires the other way round. Hold the plug in front of the socket BAT with its nub up, towards the slot of the socket: the red wire must be on the side of the + print. If it is on the side of the - print, [swap the two wires](#swap-the-wires-of-a-cell). | [Amazon.de (ad)](https://www.amazon.de/dp/B0GJSCC92V?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/es3c28p.png" alt="Render of the LCDWIKI ES3C28P" width="160"><br>LCDWIKI ES3C28P | The display node, and the screen of the servo node ([The display node](Nodes.md#the-display-node)) | 2.8 inches, ESP32-S3 with 16MB flash and capacitive touch. The image does not run on a board with an ESP32-WROOM-32 or a resistive touch screen. | [Hosyond at Amazon.de (ad)](https://www.amazon.de/dp/B0GL1HHQF4?tag=rcbench-21), [Ulegqin at Amazon.de (ad)](https://www.amazon.de/dp/B0HJZ3S26Q?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/matek_mbec12s.png" alt="Render of the Matek mBEC12S" width="160"><br>Matek mBEC12S buck converter | Makes 5V for the display node from the pack ([The display node](Nodes.md#the-display-node)) | Input 6V to 60V. The output is 5V as delivered; solder pads change it to 9V or 12V. The input has no protection against reversed polarity. Matek warns of counterfeits: measure 5V before you connect a board. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D459FGTY?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="Render of the Waveshare ESP32-C6-Zero" width="160"><br>Waveshare ESP32-C6-Zero, 2 pieces | The controller of the power node and of the balance node ([The sensor nodes](Nodes.md)) | At least 4MB flash | [Amazon.de (ad)](https://www.amazon.de/dp/B0F12PRH9G?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/gy291_adxl345.png" alt="Render of the GY-291" width="160"><br>GY-291 breakout with ADXL345, 2 pieces | The vibration sensor of the ADXL345 balance node ([The ADXL345 balance node](Nodes-adxl345.md)) | CS and SDO must be on the header: the node reads the sensor over SPI (Serial Peripheral Interface). | [Amazon.de (ad)](https://www.amazon.de/dp/B07XL8JS9V?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/core2350b.png" alt="Render of the Waveshare Core2350B" width="160"><br>Waveshare Core2350B | The IOmcu of the servo node, with 9 servo ports ([The servo node](Nodes.md#the-servo-node)) | The servo node also needs the ES3C28P display board above. | [Amazon.de (ad)](https://www.amazon.de/dp/B0FHHD3VRX?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina228_xt90.png" alt="Render of the INA228 module with XT90 connectors" width="160"><br>INA228 module with 2 XT90 connectors, sold by Momfin | The current and voltage sensor of a power node: it sits between the pack and the ESC ([The sensor nodes](Nodes.md)) | The print BIFRC V1.1 on the board and 0m50 on the shunt: that is 0.5mΩ, so set NODE SHUNT to 500µΩ. With the default of 200µΩ the current reads 2.5 times too high. The supply is 3.3V on V, not 5V. | [Amazon.de (ad)](https://www.amazon.de/dp/B0GXKDHCHP?tag=rcbench-21) |
| RUNCCI-YUN XT60 plug for panel mounting | The input of a power node built from an INA228 breakout board: the pack plugs in here. | XT60E-M: the plug with the male contacts, for the pack side. The output to the ESC takes the XT60E-F socket listed under the carrier. | [Amazon.de (ad)](https://www.amazon.de/dp/B0D46DTBJG?tag=rcbench-21) |

### Swap the wires of a cell

The contacts of the 1.25mm plug can be taken out and put back in the other place.
The cell is always live: its two contacts must never touch each other or the same
piece of metal.

1. Lift the small plastic tab over the first contact with a needle and pull the
   wire out to the back.
2. Wrap this contact in insulating tape at once.
3. Take the second contact out the same way and push it into the empty place of
   the first until it clicks.
4. Remove the tape and push the first contact into the other place.
5. Hold the plug in front of the socket again: red is on the side of the + print.
   With a multimeter, check about 3.7V between the contacts, plus on red.

## Parts without a link

No listing on Amazon.de was found for these parts. The
[bench configurator](https://subtilitas.github.io/rcbench/) has manufacturer
pages or web search links for them.

- WeAct Studio PD Power Mini V1 Buck, the programmable supply. The board is
  available on AliExpress.
- MATEK I2C-INA-BM

Waveshare, M5Stack, WeAct Studio, DAOKAI, LCDWIKI, Hosyond, MATEK, ARCELI,
AYWHP, Momfin, Yneagin, Anker, HuaLiSiJi, QWORK, RUNCCI-YUN, RmtcBal, Sunkoo, ruthex, FandWay, Leloco, Jeboler, Intenso, AliExpress and Amazon are names of their owners. rcbench is independent: it is not endorsed or sponsored by
them. The commission above is the only connection to Amazon.
