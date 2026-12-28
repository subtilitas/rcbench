# Discontinued mechanical models

Models of the Waveshare ESP32-C6-Touch-LCD-1.47 and of the parts built around
it. The board is discontinued because of its battery circuit. No firmware
image is built for it. The angle node of the current set is the Waveshare
ESP32-S3-Touch-LCD-1.85 ([the angle node](../../../docs/Nodes-angle.md)).

The generators still write these files, so parts they share with other models
stay the same. They are in none of the parts tables
of the [mechanical models](../README.md), in none of its renders, in the inlay
creator, the configurator or the release assets. The folder structure follows
`models/` and `renders/`: `models/<folder>/<stem>.step` and the render
`renders/<folder>/<stem>.png`; the cases have further views beside it.

## Board (`models/pcb/`)

| Files | Content | Box, mm | File size (STEP, then STL) |
| --- | --- | --- | --- |
| `esp32_c6_lcd_147.step` | Waveshare ESP32-C6-Touch-LCD-1.47: 1.47" display in a black frame, ESP32-C6FH8, microSD slot, USB Type-C, BOOT and RESET, 4 brass M2 standoffs, 2 rows of 11 pin holes, the print of the back; measured from Waveshare's STEP file; 1065 solids, 12.8MB | 24.6 x 44.7 x 10.6 | 12.8MB |

## Cases and printed parts (`models/casing/`)

| Files | Content | Box, mm | File size (STEP, then STL) |
| --- | --- | --- | --- |
| `c6lcd147_cal_plate.step`, `c6lcd147_cal_plate.stl` | calibration plate of the angle node in the case `c6lcd147_case` with its clip: 6 recesses, one for each step of CALIBRATE, each engraved with its number and the step's name, floors parallel to the underside, a finger notch at each end; 309cm3 as a solid; prints underside down in PETG, no support | 153.6 x 145.3 x 20.0 | 7.2MB, 989kB |
| `c6lcd147_case.step`, `c6lcd147_case.stl` | case of the Waveshare ESP32-C6-Touch-LCD-1.47 with the cell 601040, one piece: rim flush with the frame, 4 columns for M2 screws into the board's standoffs, cell space 10.6 x 42.0 x 6.5mm between them with rails, 2 flexures for BOOT and RST with the letters B, R, USB-C window 12.8 x 7.0, slots and bores for 2 L-shaped light pipes, boss for an M3 insert, 2 pyramid holes, the inertial sensor's axes engraved on the bottom; 7.2cm3; prints bottom down | 30.1 x 50.0 x 18.3 | 1.1MB, 661kB |
| `c6lcd147_clip.step`, `c6lcd147_clip.stl` | clip for the case on control surfaces 2 to 6mm thick: upper plate with 2 pyramids 4 x 4 x 1.6mm and an ear with an M3 countersink, loop 8.4mm inside, tongue with lead-in; strip 2.4mm, 13mm wide; 3.3cm3; prints on its side | 19.9 x 50.0 x 14.8 | 101kB, 47kB |
| `c6lcd147_light_pipe.step`, `c6lcd147_light_pipe.stl` | light pipe for the LED CHG or PWR of the case `c6lcd147_case`: L-shaped rod 1.0 x 1.0mm with a 45 degree face at the bend; print 2 in clear PETG, lying on a side face | 4.8 x 1.0 x 5.7 | 27kB, 1kB |

## Parts (`models/parts/`)

| Files | Content | Box, mm | File size (STEP, then STL) |
| --- | --- | --- | --- |
| `lipo_601040_200mah.step` | lithium polymer cell 200mAh: RmtcBal cell 601040, print - YK 601040 / + 3.7V 200mAh: pouch, head under yellow tape, print, 2 wires, plug; from the type number and the seller's photo, not measured; 25 solids | 74.4 x 40.6 x 6.0 | 404kB |

The cell 601040 belongs to the case `c6lcd147_case`. No current case or node
uses it.

## Licence

The models and renders are under CC BY-NC-SA 4.0
([LICENSE](../LICENSE)).
