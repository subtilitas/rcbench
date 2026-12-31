# Mechanical models

STEP (ISO 10303-21) and STL models of the bench's purchased parts, its
boards and its printed cases, for designing enclosures and panels and for
the video. Units are mm. STL files are for printing; each comes with the
STEP file of the same name.

The models are written by generators that are maintained outside this
repository, except those [from users](#models-from-users-modelsusers). The
files here are the released output: edit them only through a new release of
the generators.

![Mechanical models](renders/all.png)

Each model has a render under `renders/<folder>/<stem>.png`; the cases
and the bench have further views beside it. Pictures of boards and combined
views, such as a case with its board, are photorealistic renders of the
models. Single printed or purchased parts, the power node case `rpn_case`,
whose middle board is not designed, and the hardware bench are plain CAD
(computer-aided design) views. "Box" below is the model's
bounding box, x by y by z.

## Boards (`models/pcb/`)

| Files | Content | Box, mm |
| --- | --- | --- |
| `boost_5v_en.step` | boost board: 4 plated corner holes, enable pad, chip (SOIC-8), inductor, 2 diodes (SMA), 3 capacitors, 3 resistors, print, underside's white field; 96 solids, 0.8MB | 13.7 x 21.7 x 4.6 |
| `charger_boost_2s4s.step` | 2S to 4S USB-C boost charger, variant 4S 1A: USB-C socket, inductor, diode, 2 SOP-8 chips, shunt R100, capacitors, 2 LEDs, BAT and GND slotted pads, 2 holes of 3.1mm, print of both sides with the 2S/3S/4S and 1A/2A/4A jumpers; 270 solids, 2.9MB | 17.9 x 38.2 x 5.2 |
| `core2350b.step` | Waveshare Core2350B, blue: 64 plated holes, RP2350B, regulator, inductor, crystal, LED, 6-way flat cable socket, 4 chip parts, 95 vias; flash, PSRAM and 29 chip parts on the underside; print of both sides; 844 solids, 9.7MB | 25.4 x 25.4 x 5.4 |
| `core2350b_usb_adapter.step` | the Core2350B's USB adapter board: USB Type-C socket, 6-way flat cable socket, BOOT and RESET buttons, LED, 5 chip parts, 4 holes of 2.0mm at 14.0mm, the slots of the socket's legs, 22 vias, print BOOT, RESET, PWR and the parts' frames; 187 solids, 1.5MB | 18.0 x 18.0 x 4.3 |
| `dcdc_buck_mini.step` | Mini560 buck converter, blue: 4 corner pads with 2 holes and 2 half holes each, enable hole, inductor 4R7, 6 capacitors 1206, controller, 10 chip parts with their codes, LED, solder bridge, 51 vias, the print with its frames; 363 solids, 5.6MB | 30.0 x 18.0 x 5.5 |
| `es3c28p.step` | LCDWIKI ES3C28P, the display node board: the ES3C28P: board with 4 holes, window and slot of the touch cable; touch panel with its black border, optical glue, display module, 2 strips of tape, both cables' folds round the display's end and the touch cable's run to its socket; on the back the ESP32-S3, flash, codec, amplifier, RGB LED, crystal, microphone, antenna, 3 SOT-23 and 3 SOT-23-5 packages, a diode, 106 chip parts, USB Type-C, microSD, 6-way flat cable socket, 5 wire sockets of 1.25mm pitch, BOOT and RESET, the touch controller and 6 chip parts on its cable; print of both sides with the parts' frames; 1616 solids, 14.9MB | 50.0 x 86.4 x 10.6 |
| `esp32_c6_zero.step` | Waveshare ESP32-C6-Zero: 18 edge pads with holes and half holes, 7 underside pads, USB Type-C socket, chip (QFN, 32 leads) with its print, antenna, 2 buttons, LED, regulator, diode, crystal, 24 chip parts, 91 vias, print of both sides; 578 solids, 6.2MB | 18.0 x 24.7 x 4.9 |
| `esp32_s3_lcd_169.step` | Waveshare ESP32-S3-Touch-LCD-1.69: 1.69" display behind a cover glass with bowed edges, ESP32-S3, inertial sensor QMI8658, sockets BAT and RTC, 3 side buttons, 11 solder pads, 4 corner notches, 67 chip parts, print of the back; measured from Waveshare's STEP file and own photos; 1204 solids, 11.3MB | 41.1 x 33.4 x 10.7 |
| `esp32_s3_lcd_185.step` | Waveshare ESP32-S3-Touch-LCD-1.85: round 1.85" display, ESP32-S3, microSD slot, 5 wire sockets, 3 side buttons, chip parts on both sides, print of the back; measured from Waveshare's STEP file and own photos; 1724 solids, 16.2MB | 55.0 x 55.0 x 9.7 |
| `gy291_adxl345.step` | GY-291 ADXL345 accelerometer breakout, blue, the ADXL345 balance node's vibration sensor: ADXL345 (LGA 3 x 5, 14 terminals), regulator (SOT-23-5), tantalum capacitor, 3 capacitors, 4 resistors, 8 plated holes GND VCC CS INT1 INT2 SDO SDA SCL, 2 holes of 3.0mm, axis mark; size from a seller's listing, parts and print from a picture, header not fitted; 181 solids, 3.0MB | 20.4 x 15.8 x 3.2 |
| `ina219_cjmcu219.step` | INA219 board, print CJMCU: 12 plated holes, shunt R100 (2512), INA219 (SOT-23-8), 5 chip parts (0805), 4 bridge pads with solder, print of both sides; 267 solids, 4.0MB | 24.2 x 21.9 x 2.7 |
| `ina228_node_layout.step` | remote INA228 sensor node layout: INA228 module, buck converter, display board; 2458 solids, 26.8MB | 86.4 x 50.0 x 23.7 |
| `ina228_xt90.step` | INA228 module with 2 XT90 connectors: board with 59 holes, 42 of them slots with tinned rims, and 75 vias, XT90PW-M, XT90PW-F, solder on the bars of both sides and round the tails, shunt with its stamp, INA228, 13 chip parts, 4-pin header, bare pads, print; 582 solids, 7.5MB | 83.4 x 48.6 x 12.6 |
| `ina3221_module.step` | INA3221 board, black: 20 plated holes, INA3221, 3 shunts R100, 5 LEDs, 22 chip parts with the resistors' codes, 4 pairs of bridge pads, 2 empty pads with solder, 13 vias, print of both sides; 478 solids, 5.6MB | 38.0 x 31.8 x 2.5 |
| `lipo_charger_boost_5v.step` | charger board, black: 6 plated holes, chip (SOIC-8, no print), inductor 1R0, 6 capacitors 1206, 1 capacitor 0603, 3 resistors with their codes, 4 LEDs with their per cent figures, side push button with 2 pegs, 10 vias, underside's white field with black names; 223 solids, 2.7MB | 16.6 x 24.0 x 4.6 |
| `matek_mbec12s.step` | Matek mBEC12S, black: 4 edge pads OUT, G, G, IN 2.54 apart, inductor with the print 100, diode SS56, converter chip, 3 capacitors, LED, 13 chip parts, 2 voltage pads, 33 vias, the print of both sides; 260 solids, 3.8MB | 18.0 x 15.0 x 4.6 |
| `panel_7b.step` | Waveshare ESP32-P4-WIFI6-Touch-LCD-7B, the panel board: glass, display, board, 4 standoffs, 2 flat cables and every part on the board, print of the rear; 3691 solids, 27.5MB | 166.0 x 99.2 x 15.1 |
| `pd_buck_weact_pdmini.step` | WeAct PD Power Mini V1 Buck, black: USB-C, 0.96" display with its cable, 4 buttons, inductors 100 and 220, 2 capacitors KNM2 100uF 35V, 2 SMB diodes, output header with the fitted plug MAX XU 15EDGK-3.81 (4 screws, 4 wire openings), 2 x 4 right-angle header, 4 brass standoffs, teal film tab, 113 small parts, markings on the parts (100, 220, KNM2 100 35V, R020, chip codes), board print; 1141 solids, 8.7MB | 70.4 x 40.0 x 11.1 |
| `pd_trigger_pd31.step` | purple USB-C PD3.1 trigger, low-voltage model: USB-C socket, 2 x 2mm chip, chip parts, jumper pads 1 to 3, + and - holes 7.9mm apart, the underside's voltage table (A: 5 to 20V, B: 5 to 48V); 164 solids, 1.5MB | 14.5 x 10.2 x 4.3 |
| `rbmod_v2.step` | rbmod carrier board, version 2, assembled: the same with 3 JST PH headers of 4 pins and 2 of 2 pins, 2 angled pin headers of 3 x 4 pins and the 5 modules, each part by part; 4122 solids, 57.9MB | 85.3 x 89.0 x 19.0 |
| `rbmod_v2_smd.step` | rbmod carrier board, version 2, with its surface-mounted parts: the board with 129 holes, 280 pads, the print, the gaps between the copper areas of its 2 outer layers and 17 surface-mounted parts: 9 resistors 1206 with their codes, 3 resistors 0402, 2 capacitors 0603, 1 capacitor 1210, 2 SMB diodes; 1165 solids, 19.4MB | 80.0 x 89.0 x 4.1 |
| `rp2350_can.step` | Waveshare RP2350-CAN, blue: 40 edge pads with holes and half holes, USB-C socket, 2 buttons, RP2350A, XL2515, SIT65HVD230, flash, buck-boost converter, 2 crystals, slide switch, 3-way screw terminal with 3 wire openings, 52 chip parts, 3 debug pads, 157 vias, the print of both sides with the pad names on the underside; 1216 solids, 12.0MB | 21.0 x 52.2 x 11.9 |
| `usbc_pd_trigger.step` | USB-C PD trigger board, purple: USB-C socket with its 4 legs in slots, 3-way switch with print and sliders, 10-lead chip, regulator 78L05, 2 capacitors 1206, 7 chip parts, LED, 11 vias, the widest tracks, the voltage table on the underside; 353 solids, 5.8MB | 31.1 x 20.0 x 4.9 |
| `usbc_plug_breakout.step` | USB-C plug on a green breakout board: steel shell with the black insulator, black collar with steel bands, 24 tails on 12 pads each side, 4 wire pads (G, D+, D-, one unlabelled), R1 (0603); 79 solids, 0.6MB | 15.3 x 8.4 x 2.8 |

## Cases and printed parts (`models/casing/`)

The screws, inserts and washers of the bench case are in
[Build the carrier: Screws for the case](../../docs/BuildCarrier.md#screws-for-the-case).

| Files | Content | Box, mm |
| --- | --- | --- |
| `balance_node_case.step`, `balance_node_case.stl` | base of the ADXL345 balance node's box, black PETG: ESP32-C6-Zero and CD42 module on 8 posts over the 300mAh cell, USB-C opening, CD42 button hole, lead entry 5.7mm; lies loose on the Extra's battery tray; 4.6cm3 | 49.3 x 49.6 x 8.7 |
| `balance_node_lid.step`, `balance_node_lid.stl` | lid of the node box: USB-C notch, holes over BOOT, RESET and the RGB LED, window over the 4 charge LEDs, "BALANCE NODE" engraved; 3.0cm3 | 49.3 x 49.6 x 2.0 |
| `balance_sensor_case.step`, `balance_sensor_case.stl` | base of the ADXL345 balance node's sensor case: the GY-291 on 4 posts, 2 pegs through its holes, lead entry 5.7mm, 2 screw wings at diagonal corners for 2 screws ST2.2 x 6.5 into the firewall | 50.4 x 18.8 x 7.6 |
| `balance_sensor_lid.step`, `balance_sensor_lid.stl` | lid of the sensor case, lip 0.8mm deep, press fit, X and an arrow engraved | 36.4 x 18.8 x 1.8 |
| `dial_base_bottom.step`, `dial_base_bottom.stl` | hand-held base for the M5Stack Dial, bottom part: floor with the cell's pocket, centring rim with a notch at each boss, 4 screw columns; 15.4cm3 | 77.9 x 77.9 x 15.5 |
| `dial_base_top.step`, `dial_base_top.stl` | hand-held base for the M5Stack Dial, top part: the dial's seat: top plate with the 45.2mm hole, wall, 4 bosses for threaded inserts, USB opening with its guide tube; 14.2cm3 | 71.9 x 71.9 x 19.0 |
| `display_node_box.step`, `display_node_box.stl` | display node case, box | 59.8 x 101.2 x 16.0 |
| `display_node_lid.step`, `display_node_lid.stl` | display node case, lid | 59.8 x 101.2 x 6.0 |
| `display_node_xt60_box.step`, `display_node_xt60_box.stl` | display node case with XT60 seat, box | 59.8 x 105.6 x 22.6 |
| `display_node_xt60_lid.step`, `display_node_xt60_lid.stl` | display node case with XT60 seat, lid | 59.8 x 105.6 x 6.0 |
| `flap_drive.step` | KST X10 flap drive: plate, 3 inserts, 3 washers, 3 screws, 2 blocks, strut, bush and its screw, double arm, pin, rod end, rod, fork, 2 horn plates, horn pin; 23 solids | 124.8 x 60.9 x 17.5 |
| `ina228_node_bezel.step`, `ina228_node_bezel.stl` | INA228 sensor node case, bezel round the display | 92.4 x 61.4 x 8.5 |
| `ina228_node_frame.step`, `ina228_node_frame.stl` | INA228 sensor node case, frame with the I2C pocket | 91.4 x 58.4 x 20.6 |
| `ina228_node_plate.step`, `ina228_node_plate.stl` | INA228 sensor node case, bottom plate | 92.4 x 61.4 x 4.0 |
| `ina228_xt90_case.step` | case of the INA228 XT90 module: printed shell with 4 standoffs, 4 M3 screws; 17 solids | 85.1 x 53.6 x 11.6 |
| `knob_bezel.step`, `knob_bezel.stl` | rotary knob, bezel: the skirt's top, 2.7 high: a lip with an opening of 47 under the window, the window's seat 49.7 across, a spigot inside the skirt with 0.1 play; the finger, a tab under the lip 6 wide from r 18.5, its underside 0.15 over the display's glass; 3.9cm3 | 64.0 x 64.0 x 4.2 |
| `knob_carrier.step`, `knob_carrier.stl` | rotary knob, display carrier: plate 54 across, 2.0 thick, with 3 countersunk holes for M2 into the display's inserts; a spigot 13.6 / 10.0 under it, 4.5 long, with the bayonet's 3 lugs; 4.7cm3 | 54.0 x 54.0 x 6.5 |
| `knob_case.step`, `knob_case.stl` | rotary knob, case: the base's wall from the joint to the case's rim, open at the top; floor with a ring over the bottom part's rim, 4 bosses for threaded inserts, a cable hole of 14 and a wire hole of 5; the shaft, a tube 20 / 14 with a collar 21.6 under the lower bearing, up to 9.0 over the rim, with the bayonet's 3 L-shaped slots in its bore at the top; the wall the AS5600 module is screwed to; 22.1cm3 | 71.9 x 71.9 x 28.0 |
| `knob_clamp.step`, `knob_clamp.stl` | rotary knob, clamp sleeve: sleeve 21.6 / 20, 8.0 long, from the upper bearing to the carrier; 0.4cm3 | 21.6 x 21.6 x 8.0 |
| `knob_rotor.step`, `knob_rotor.stl` | rotary knob, rotor: hub 38 / 27 with a shoulder of 24 between the bearings' outer rings and 22 magnet pockets; a web over the sensor; a skirt 64 / 60 up to the bezel; 25.0cm3 | 64.0 x 64.0 x 37.0 |
| `knob_spacer.step`, `knob_spacer.stl` | rotary knob, spacer sleeve: sleeve 21.6 / 20, 6.0 long, between the bearings' inner rings; 0.3cm3 | 21.6 x 21.6 x 6.0 |
| `lcd169_cal_plate.step`, `lcd169_cal_plate.stl` | calibration plate of the angle node in the case `lcd169_case_back` and `lcd169_case_front` with its clip: 6 recesses, one for each step of CALIBRATE, each engraved with its number and the step's name, floors parallel to the underside, a finger notch at the outer end of each recess and one finger channel between the 2 recesses of a row; 279cm3 as a solid; prints underside down in PETG, no support | 142.7 x 152.0 x 20.0 |
| `lcd169_case_back.step`, `lcd169_case_back.stl` | back half of the case of the Waveshare ESP32-S3-Touch-LCD-1.69 with a cell 702030: 4 posts, 2 hooks and 2 fingers that hold the board by its long edges, cell pocket, 3 flexures for RST, BOOT and PWR, USB-C window 12.8 x 7.0, slot for a sensor lead, 4 counterbores for thread-forming screws 2.0 x 10, 3 sound slots, boss for an M3 insert, 2 pyramid holes, the inertial sensor's axes engraved on the bottom, the bottom's edge rounded 5.0; 6.6cm3; prints bottom down | 47.1 x 39.1 x 15.7 |
| `lcd169_case_back_closed.step`, `lcd169_case_back_closed.stl` | the same back half without the slot for a sensor lead, for a node without a lead; takes no plug; 6.6cm3; prints bottom down | 47.1 x 39.1 x 15.7 |
| `lcd169_case_front.step`, `lcd169_case_front.stl` | front half of that case: solid ring round the glass, round outside, its rim level with the glass and 0.10 off the glass's curved edge, opening 40.1 x 32.1, 4 screw holes, 3 notches for the buttons' flexures, the letters R, B, P; 3.0cm3; prints rim down, split up (turn the file over), with a slicer's standard profile and a brim of 5 outside, no support | 47.1 x 39.1 x 8.8 |
| `lcd169_clip.step`, `lcd169_clip.stl` | clip for that case on control surfaces 5 to 9mm thick: flat jaw 39.9 x 18.0, centered on the case, 3.6mm thick, with 2 blunt pyramids 4 x 4 x 1.0mm and an ear with an M3 countersink, loop 9.4mm inside, tongue with one round nose for a felt of 1.0mm and a lead-in with "5-9" engraved; 5.0cm3; prints on its side | 47.1 x 25.6 x 16.5 |
| `lcd169_clip_2_5.step`, `lcd169_clip_2_5.stl` | the same clip for control surfaces 2 to 5mm thick, "2-5" engraved; 5.0cm3; prints on its side | 47.1 x 25.6 x 16.5 |
| `lcd169_plug.step`, `lcd169_plug.stl` | closes the lead's slot of that case in a node without a lead; prints on its flange | 2.8 x 5.2 x 3.9 |
| `lcd185_cal_plate.step`, `lcd185_cal_plate.stl` | calibration plate of the angle node in the case `lcd185_case` with its clip: 6 recesses, one for each step of CALIBRATE, each engraved with its number and the step's name, floors parallel to the underside, a finger notch at the outer end of each recess and one finger channel between the 2 recesses of a row; 366cm3 as a solid; prints underside down in PETG, no support | 158.4 x 168.9 x 20.0 |
| `lcd185_case.step`, `lcd185_case.stl` | case of the Waveshare ESP32-S3-Touch-LCD-1.85 with the cell 102642, one piece: glass seat flush with the rim, 3 columns for M2 screws into the board's inserts, cell rails and stops, wire channel, 3 flexures for PWR, BOOT and RST with the letters P, B, R, USB-C window 12.8 x 7.0, 2 bores for the LEDs' light pipes, boss for an M3 insert, 2 pyramid holes, the inertial sensor's axes engraved on the bottom; 11.2cm3; prints bottom down | 59.6 x 59.5 x 21.3 |
| `lcd185_case_power.step`, `lcd185_case_power.stl` | the same case for the power node: at the I2C socket J7 an opening of 7.0 x 3.8 for its plug and its 4 leads, up to 1.5 across, under it a bracket 6 long with a tunnel for a cable tie of 2.5 as strain relief; 12.3cm3; not printed yet, the size of J7's plug is estimated from the socket; does not go into `lcd185_cal_plate`; prints bottom down, no support | 59.6 x 62.1 x 21.3 |
| `lcd185_clip.step`, `lcd185_clip.stl` | clip for the case on control surfaces 5 to 9mm thick: flat jaw 48.1 x 24.0, 3.6mm thick, with 2 pyramids 4 x 4 x 1.6mm and a sunk seat for an M3 countersunk screw, loop 9.4mm inside, tongue with one round nose for a felt of 1.0mm and a lead-in with "5-9" engraved; 7.3cm3; prints on its side | 55.4 x 24.0 x 17.2 |
| `lcd185_clip_2_5.step`, `lcd185_clip_2_5.stl` | the same clip for control surfaces 2 to 5mm thick, "2-5" engraved; 7.4cm3; prints on its side | 55.4 x 24.0 x 17.2 |
| `lcd185_light_pipe.step`, `lcd185_light_pipe.stl` | light pipe for the LED CHG or PWR of the case `lcd185_case`: shank 1.8mm, collar 2.6 x 0.6mm; print 2 in clear PETG, standing on the collar | 2.6 x 2.6 x 1.7 |
| `rcbench_case.step` | bench enclosure, the project's Onshape export: assembly `rcbench_case` of 4 solids in 2 levels, 989610 bytes; each solid is valid by OpenCASCADE's check | 172.0 x 109.8 x 37.0 |
| `rcbench_case_body.step`, `rcbench_case_body.stl` | bench enclosure body without the XT60 connector and its 2 contacts, from `rcbench_case.step`, with the GM861S scanner's mount in the e-stop wall (a hole 19.2 across, round in the wall's outer 0.8 and a teardrop behind it, its window 1.2 behind the wall's outer face, and 2 snap clips on the floor; prints without support): one valid solid of 121.33cm3 in the export's frame. The STEP is plain AP214 with no assembly levels and the export's grey (sRGB 165, 165, 165), 2224197 bytes, and opens in Fusion 360 and other CAD. The STL is binary for printing, 405194 triangles, 20.3MB, meshed with a chordal deviation of 0.005mm and an angular deflection of 0.1rad (absolute) | 171.3 x 109.2 x 36.8 |
| `rcbench_case_assembly.stl` | the bench enclosure assembly `rcbench_case.step` (case body, XT60 housing and its 2 contacts) with the M16 emergency stop of `rcbench_estop_in_place.stl`, in the export's frame, for the inlay creator: binary, meshed by `tools/inlay_assembly_stl.py` with Open CASCADE (linear deflection 0.1mm, angular 0.5rad), 30079 triangles, 1.5MB; the head stands 23.4mm out of the wall | 171.3 x 133.1 x 36.8 |
| `ina228_xt90_case_assembly.stl` | the INA228 XT90 module case `ina228_xt90_case.step` (17 solids, rounded walls) with the module `../pcb/ina228_xt90.step` and its XT90 connectors, in the case's frame, for the inlay creator: binary, meshed by `tools/inlay_assembly_stl.py` with Open CASCADE (linear deflection 0.1mm, angular 0.5rad), 27824 triangles, 1.4MB | 85.1 x 53.6 x 19.4 |
| `rcbench_estop_in_place.stl` | the M16 emergency stop (button, body, nut and shim) in its released position, as placed in the project's full assembly, in the frame of `rcbench_case.step` (the assembly's frame turned by 180 degrees about x and moved to the case's): binary, 2656 triangles, 133kB; the head stands 5.0mm above the pressed position that `../parts/estop_m16_button.step` shows, 23.4mm out of the end wall; read by `tools/inlay_assembly_stl.py` | 24.9 x 55.1 x 24.9 |
| `rpn_case_back.step`, `rpn_case_back.stl` | case of the rpn power meter under its ES3C28P display, back: tub from the outer face to the wires' axis, floor 2.0mm, 4 columns with holes of 4.0 x 6.0mm for M3 inserts under the board's standoffs, the lower halves of 8 wire openings of 8.6mm, 2 closed tunnels with ramps for a WS2812B strip in the long walls (outer skin 0.8mm), 4 wedges; 34.7cm3; prints outer face down in white translucent PLA, no support | 60.4 x 122.4 x 18.6 |
| `rpn_case_bezel.step`, `rpn_case_bezel.stl` | case of the rpn power meter, bezel: rim round the display, plate 1.2mm with a window of 44.6 x 59.05mm and a microphone hole of 1.6mm, 4 posts with holes of 3.4mm for M3 x 8 screws, 5 wedges; 14.6cm3; prints front down, no support | 60.4 x 122.4 x 8.5 |
| `rpn_case_frame.step`, `rpn_case_frame.stl` | case of the rpn power meter, frame: wall from the wires' axis to the display's back, the upper halves of the 8 wire openings, USB-C opening 12.4 x 6.6mm and a slot of 26.6 x 2.6mm for RESET and BOOT at +y, 2 cable rebates 2.5 x 5.0mm; 12.8cm3; prints lower edge down, no support | 60.4 x 122.4 x 10.9 |

### The angle nodes' clips and calibration plates

Each angle node has 2 clips with the same mount, one for control surfaces
2 to 5mm thick and one for 5 to 9mm, and one calibration plate that takes
the node with either clip. A clip has one flat jaw and one round nose. The
flat jaw lies on the case and alone sets the angle. The nose on the sprung
tongue is the only contact on the other side of the surface.

| Part | Box, mm | Volume, cm3 | Weight, g | Basis of the weight |
| --- | --- | --- | --- | --- |
| `lcd169_clip` | 47.1 x 25.6 x 16.5 | 4.96 | 6.3 | solid, PETG 1.27g/cm3 |
| `lcd169_clip_2_5` | 47.1 x 25.6 x 16.5 | 4.99 | 6.3 | solid, PETG 1.27g/cm3 |
| `lcd185_clip` | 55.4 x 24.0 x 17.2 | 7.32 | 9.3 | solid, PETG 1.27g/cm3 |
| `lcd185_clip_2_5` | 55.4 x 24.0 x 17.2 | 7.36 | 9.4 | solid, PETG 1.27g/cm3 |
| `lcd169_cal_plate` | 142.7 x 152.0 x 20.0 | 279.4 | 119 | 2 walls of 0.42mm, 15% infill, from volume and surface |
| `lcd185_cal_plate` | 158.4 x 168.9 x 20.0 | 366.2 | 146 | 2 walls of 0.42mm, 15% infill, from volume and surface |

The weights are calculated, not weighed, and no slicer is used. The boxes
of the clips hold their pyramids, 1.0mm high on the 1.69 and 1.6mm on the
1.85, which stand inside the case.

| Node with a clip, no surface in it | Box, mm | Weight, g |
| --- | --- | --- |
| 1.69 | 47.1 x 39.1 x 35.7 | about 41, estimated |
| 1.85 | 59.6 x 59.5 x 36.9 | about 73, estimated |

Print, all parts: PETG, 0.4mm nozzle, no support.

| Part | Position | Infill |
| --- | --- | --- |
| clips | on their side, so that every layer is the clip's profile; 1.69: the face without the ear down, the ear up; 1.85: the face at y +12 down, the points of the round holes up | 100%; the force table takes a solid section |
| plates | underside down, 2 walls | 15%; both fit 170 x 170mm |

The range, "2-5" or "5-9", is engraved 5.0mm high and 0.4mm deep on the
outside of the lead-in, past the nose, where 1.4mm of wall is left. The
lead-in carries no clamping force. The mark is visible from below when the
clip is on the node.

Felt pad, one for each clip, on the nose. The flat jaw stays bare.

| Item | Value |
| --- | --- |
| size | 14.0 x 8.0 x 1.0mm; the 14.0mm run across the clip, the 8.0mm round the nose |
| position | in the middle of the clip's width; along the nose from 30 degrees on the lead-in's side of the top to 36 degrees on the loop's side |
| glue | a thin film of flexible contact adhesive on both faces; a thin cyanoacrylate soaks into felt and hardens it |
| not measured | the grip of each glue on felt and PETG |

The force table includes the pad's 1.0mm.

Mounting, both nodes: one M3 x 6 countersunk screw (DIN 7991, 2.0mm hex
key) and one threaded insert ruthex RX-M3Sx4.0. A countersunk M3 x 6 with a
T10 drive (ISO 14581) fits as well. The screw turns 3.6mm into the insert
and its head ends 1.2mm above the flat jaw's face. The steps for the 1.85
are in [the angle node](../../docs/Nodes-angle.md#mounting-the-clip). The
1.69, in the same order:

1. Melt the insert into the hole of the case's bottom beside the clip, at
   x 0.0, y -13.0, flush with the bottom.
2. Glue the felt pad on the nose and let the glue dry.
3. Set the clip's two pyramids into the two holes of the bottom. The ear
   lies over the insert, the opening points to -x.
4. Drive the screw through the ear. The tool passes beside the tongue.

Forces of the 1.69's clips, calculated; the table of the 1.85's clips is
in [the angle node](../../docs/Nodes-angle.md#what-the-clip-holds).

| Clip | Surface, mm | Force, N | Stress, MPa | Hold on a flat surface | Hold on a 5 degree taper |
| --- | --- | --- | --- | --- | --- |
| `lcd169_clip_2_5` | 2 | 4.5 | 9 | 2.7 / 4.0 | 2.1 / 3.4 |
| `lcd169_clip_2_5` | 4 | 8.3 | 17 | 4.9 / 7.3 | 3.8 / 6.3 |
| `lcd169_clip_2_5` | 5 | 10.2 | 20 | 6.0 / 9.0 | 4.7 / 7.7 |
| `lcd169_clip` | 5 | 4.7 | 10 | 2.8 / 4.2 | 2.2 / 3.6 |
| `lcd169_clip` | 7.5 | 9.5 | 19 | 5.6 / 8.4 | 4.4 / 7.2 |
| `lcd169_clip` | 9 | 12.3 | 25 | 7.3 / 10.9 | 5.7 / 9.3 |

Hold is the friction of both faces, less the push of the taper, divided by
the node's mass times the acceleration. Under 1.0 the node slides off. The
first value takes a friction of 0.2, the second 0.3. Assumptions, none
measured: modulus of PETG along the layers 2000MPa, of felt 0.5MPa;
acceleration 16.5m/s2, a servo's step at full speed on a model aircraft
of 2m span, gravity included; mass 41g. The nose's contact is 3.8 to 5.5mm
wide, with a pressure of 0.27MPa at the most.

Limits of the clips, both nodes:

- No fit, no force, no weight and no hold on a moving control surface is
  measured.
- Curved surfaces: the flat jaw rolls on them under a side load. 1N at the
  case's edge tilts the node by 0.5 to 1.7 degrees when both faces have a
  radius of 300mm, and by 1.0 to 3.2 degrees at 150mm. On a flat surface
  and on a 5 degree taper it is 0.03 degrees at the most. The clamping
  force brings the node back; friction can keep a part of the tilt.
- Steep taper: on 12 degrees the 1.85 holds with 0.8 at a friction of 0.2,
  on 2mm with `lcd185_clip_2_5` and on 5mm with `lcd185_clip`. The 1.69
  holds with 1.3 there.
- Thin edges: the range is the thickness under the nose, not at the
  trailing edge. With the edge at the loop's end of the flat jaw the nose
  lies 24 to 26mm in front of it on the 1.69 and 27 to 29mm on the 1.85. A
  surface under 2mm at the nose is outside the range.
- 1.4 to 1.6N straight up at the case's side lifts the flat jaw at the thin
  end of each range, 3.0N at 7.5mm.
- PETG creeps under load. The loss of force on a surface that stays
  clamped is not known.
- Whether the nose marks film over balsa or foam is not measured.
- A plate takes the node only with these clips and, on the 1.69, only the
  case for the cell 702030. The node of the 1.69 stands in recess 5 without
  its lead.

### The Waveshare ESP32-S3-Touch-LCD-1.69

The board is the 1.69 node ([The 1.69 node](../../docs/Nodes-ws169.md)). The
inlay creator does not list it. Its case is `lcd169_case_front` with
`lcd169_case_back`, whose slot takes a sensor lead or `lcd169_plug`, or with
`lcd169_case_back_closed`, which has no slot. The front and
the back with the slot are printed and fit together, one node (Julian's
statement). The closed back is printed; the calibration plate is not. Nothing
is measured. The rim is level with the glass and lies 0.10mm over its curved
edge: press the case shut by hand before you drive the screws. If a gap stays
at the split, the glass stands higher than drawn; do not pull it shut with the
screws. The gap round the glass is open: nothing stops dust there. The cell
space takes a cell 702030.

Print the front with its flat rim on the bed and the split up: the files are in
the board's frame, so turn them over in the slicer. The first layer is one
closed ring 1.2 to 1.3mm wide. Use a standard profile for a nozzle of 0.4mm and
layers of 0.2mm, a brim of 5mm outside only, and no support. A brim inside the ring
leaves burrs in the gap to the glass.

The cell stays in the case and charges over the board's USB-C socket, with
350mA at most, estimated from three boards
([The charger](../../docs/Nodes-ws169.md#the-charger)).

### The bench enclosure's display

The display window of `rcbench_case` is centered on the display board's
screw holes. The glass of the Waveshare ESP32-P4 7B sits about 0.5mm off
center to those holes: in CAD it overlaps the case by 0.505mm at the top
and leaves 0.495mm at the bottom. The case is drawn for that and holds the
display snugly, without play.

![The display tilted over the case, its long side with the ribbon cables at the recess in the wall of the STOP button](../../docs/img/build-panel-in.png)

1. Set the switch ON OFF on the display board to ON and cut it off, best with a
   sharp side cutter. Otherwise it hits the wall by about 1.3mm.
2. Tilt the display about 30 degrees. Put the long side with the ribbon cables
   and the two 12-pin headers into the recess in the rim first. The recess is at
   the wall of the STOP button, opposite the XT60 socket.
3. Lower the other side and press it in.

The project's print of the case front, from its Bambu Studio 2.8 file
(profile "0.08mm High Quality @BBL A1M", base down; sanded and painted for
a smooth finish):

| Setting | Value |
| --- | --- |
| Printer, plate | Bambu Lab A1 mini, 0.4mm nozzle; Textured PEI Plate |
| Filament | PETG |
| Layers | 0.08mm, first layer 0.2mm; line width 0.42mm |
| Walls | 3, classic generator, inner wall before outer wall, seam aligned |
| Top and bottom | 9 top layers (0.8mm or more), 7 bottom layers, monotonic |
| Infill | 15%, gyroid |
| Support | normal (auto), from 15°, everywhere; Z gap 0.08mm top and bottom, XY gap 0.35mm; 2 interface layers top and bottom at 0.5mm spacing, base spacing 2.5mm |
| Adhesion | brim, outer only, 5mm; no raft |
| Compensation | elephant foot, XY contour and XY hole 0; no ironing |

## Parts and assemblies (`models/parts/`)

| Files | Content | Box, mm |
| --- | --- | --- |
| `acrylic_disc_49_5.step` | clear acrylic disc, 49.5mm across, 2mm thick | 49.5 x 49.5 x 2.0 |
| `balance_node_extra_2m.step` | the ADXL345 balance node in `extra_2m.step` (same frame): sensor case and lid with the GY-291 screwed to the firewall's back face (2 screws ST2.2 x 6.5), node box and lid loose on the battery tray with ESP32-C6-Zero, CD42 board and 300mAh cell, a Cat 5e lead of 4 twisted pairs (8 wires, T568B colours) soldered at both ends, 5 power wires including VBUS to the CD42's VIN, solder; 1221 solids, 58.9MB | 149.1 x 111.2 x 84.4 |
| `bearing_6704_2rs.step` | ball bearing 6704-2RS, 20 x 27 x 4mm | 27.0 x 27.0 x 4.0 |
| `esc_motor_set.step` | the ESC (electronic speed controller) motor bench: ESC, motor and motor simulator | 398.2 x 35.2 x 54.5 |
| `estop_m16_assembly.step` | M16 emergency stop button with nut and shim: all three on a 1.6mm panel | 24.9 x 24.9 x 50.1 |
| `estop_m16_button.step` | M16 emergency stop button: button without nut and shim | 24.9 x 24.9 x 50.1 |
| `estop_m16_nut.step` | M16 emergency stop button, nut: hex nut, 19.0mm across flats, 3.0mm | 19.0 x 21.9 x 3.0 |
| `estop_m16_shim.step` | M16 emergency stop button, shim: square anti-rotation shim, 20.4mm side, bore 16.2mm, 0.8mm, tab 1.4mm tall | 20.4 x 20.4 x 2.2 |
| `extra_2m.step` | aerobatic model aircraft of the Extra 300 type, 2000mm span, 1981mm long, at neutral: airframe with hinged ailerons, split elevators and rudder, horn balances, a removable canopy hatch (dowels at the front, spring latch at the rear) and a cowl on 3 M3 screws, 5 KST A20-4515 servos with arms, 4 titanium pushrods and 2 rudder cables with ball links, horns, 12S motor, ESC with its 3 motor leads through a grommet in the firewall below the thrust line and 3 pairs of 6.5mm bullets, 2 packs, the propeller of `propeller_21x10e.step` seated on the spinner backplate with an M10 nut and washer on the prop adapter's shaft, gear, wheel pants, tail wheel; no maker's marks on the airframe; 652 solids, 56.5MB | 1981.0 x 2000.0 x 754.5 |
| `flap_drive_assembly.step` | KST X10 flap drive with wing: the two files above and the servo in its place; 55 solids, 4.0MB | 230.0 x 88.0 x 56.4 |
| `flap_drive_wing.step` | wing section for the flap drive: wing shell, flap shell, cover of the servo's opening, spar web, rear web, the flap's nose wall, fairing over the rod's slot; 7 solids | 230.0 x 88.0 x 56.4 |
| `flycolor_flydragon_lite_40a.step` | Flycolor FlyDragon Lite 40A ESC | 263.0 x 26.9 x 15.5 |
| `gm861s.step` | Grow GM861S bar code reader module, the panel's QR scanner on P3 and H8, mounted in the bench case's e-stop wall: white housing 20.9 across, black window, board with a 6-pin socket of 1.0 pitch, chip, passives, 3 screws; 155 solids, 0.7MB | 20.9 x 20.9 x 10.0 |
| `gm861s_lead.step` | the GM861S's lead inside the bench case: 6-position plug of 1.0 pitch; 3 wires of 28 AWG 70 long (RXD to IO4, TXD to IO5, VCC to 3V3) to a 12-position plug of 2.0 pitch on P3; the GND wire 130 long to a 4-position plug of 2.0 pitch on H8 pin 2; 85 solids | 41.9 x 132.4 x 5.8 |
| `hitec_d485hw.step` | Hitec D485HW servo: case of 3 shells, 2 ears, boss, shaft, horn HD-X25 with 16 holes, type plate, print "D485HW" on the plate and on 2 sides, lead bushing, 3 wires, plug; 37 solids, 0.6MB | 126.4 x 36.0 x 46.4 |
| `jeti_central_box_220.step` | JETI model Central Box 220 power distribution box (BATT1 and BATT2 4.0V to 8.4V): case 66 x 42 x 18 of 2 shells with a bright top edge, 2 green MPX battery sockets with 6 contacts each, 3 pockets of upright 3-pin headers on a 2.54 x 3.0 grid (outputs 1 to 15, SW, R1, R2, E1/R3; 57 pins, the signal pins towards the middle), 4 mounting lugs with rubber grommets and brass eyelets, port labels; no maker's logo or brand print; from the maker's manual and product photos, depths estimated; 255 solids, 2.7MB | 66.0 x 60.0 x 19.0 |
| `knob_as5600.step` | rotary knob, AS5600 encoder module: the board with its parts, without pin headers, where it stands; 148 solids, 2.0MB | 3.1 x 22.5 x 22.5 |
| `knob_magnets.step` | rotary knob, magnet ring: the 22 magnets where they sit, N red and S blue | 38.0 x 37.7 x 1.5 |
| `kst_a20_4515.step` | KST A20-4515 servo: case of 3 shells, ears with 4 open holes, chamfered top with 4 screw pockets, 2 raised steps, spline with 25 teeth, 8 screws, print "KST", "Brushless Motor" and "A20- 4515", 3 wires 60mm long, plug; measured in the maker's STEP file; 98 solids, 1.3MB | 122.3 x 20.0 x 46.0 |
| `kst_x10.step` | KST X10 servo: the servo: case with red band, 2 ears, tab, shaft, print, 3 wires 15mm long; 25 solids | 51.0 x 45.2 x 10.0 |
| `lipo_102540_1000mah.step` | lithium polymer cell 1000mAh: cell, print 102540 3.7V 1000mAh: pouch, head under black tape, print, 2 wires, plug; 28 solids | 89.4 x 41.1 x 10.0 |
| `lipo_102642_1000mah.step` | lithium polymer cell 1000mAh, the 1.85 angle node's cell: pouch 26.0 x 42.5 x 10.0, head under black tape, 2 wires, plug; 5 solids | 90.4 x 43.1 x 10.0 |
| `lipo_502030_250mah.step` | lithium polymer cell 250mAh: Eastcell 502030, measured from own photos: pouch, folded side seams, head under amber tape, print, 2 wires, plug; the pouch is 20.2 x 33.3 x 5.0; 65 solids, 1.2MB | 84.6 x 33.9 x 5.0 |
| `lipo_602030_300mah.step` | lithium polymer cell 300mAh, the ADXL345 balance node's cell: print 602030 3.7V 300mAh: pouch with folded side seams, head under amber tape, print, 2 wires, plug; sizes from the type number, not measured; 26 solids, 0.4MB | 84.4 x 30.6 x 6.0 |
| `lipo_702030_380mah.step` | lithium polymer cell 380mAh: cell, print 702030 3.7V 380mAh 1.406Wh: pouch with folded side seams, head under amber tape, print, 2 wires, plug; 40 solids | 84.4 x 31.6 x 7.0 |
| `m5dial.step` | M5Stack Dial: dial without the nut, 37 solids, 4.4MB | 50.1 x 50.1 x 32.7 |
| `m5dial_nut.step` | M5Stack Dial, ring nut: ring nut, 50.82mm across, 5.0mm, 20 notches, 0.6MB | 51.1 x 51.1 x 5.2 |
| `motor_simulator.step` | motor simulator: 3 resistors in a triangle | 51.1 x 20.0 x 62.7 |
| `pd_buck_weact_pdmini_case.step` | the PD Power Mini's case under the board: black ribbed back plate, clear end plate with windows and its print "- - + +", "5V/0.3A", clear plate at the USB-C end; 33 solids | 61.0 x 40.0 x 3.2 |
| `propeller_21x10e.step` | the Extra 2m model's propeller in detail, 21 x 10in, 2 blades from APC's published geometry (mean of its 20x10E and 22x10E), hub 33.4 x 13.1, bore 10; one solid, 13.0MB; same frame as `extra_2m.step` | 24.8 x 46.9 x 528.1 |
| `rpn_led_strip.step` | WS2812B strip of 160 LEDs per metre, 2.7mm wide, in the 2 tunnels of `rpn_case_back`, LEDs facing outwards, in the case's frame: 2 pieces of 87.5mm with 14 LEDs each; LED size 2.0 x 2.0mm and board 0.2mm estimated from the seller's picture; 30 solids | 58.4 x 87.5 x 2.7 |
| `servo_extension_jr_1000.step` | servo extension lead from the bench's J1 (PROG PORT) or J2 to a servo in the model: JR female plug, 3 wires of 22 AWG 1000 long laid in an S, JR male plug; 73 solids | 167.6 x 405.4 x 2.5 |
| `servo_standard.step` | standard-size servo: case of 3 shells, 2 ears, boss, shaft hub, horn with 13 holes, print on 2 sides; 34 solids, 0.7MB | 54.9 x 21.0 x 44.1 |
| `supvan_t50m_pro.step` | Supvan KATASYMBOL T50M Pro label printer: lid and base with the joint, sloping top, ribbed grip, orange lid lever, USB-C socket, label slit, control panel with power and print buttons and the LED bar, 4 feet, end slot; 87 solids | 88.8 x 120.8 x 56.0 |
| `tmotor_at2814.step` | T-Motor AT2814 brushless motor | 135.2 x 35.2 x 54.5 |
| `wit_imu.step` | WitMotion BWT901CL inertial sensor: base with 2 slotted ears, body, label with its print; 51 solids | 36.1 x 51.5 x 15.0 |
| `wurstblinker_kinetic.step` | kinetic Wurstblinker node, a joke model for the video `wurstblinker`, not bench hardware: stand, board, antenna, lamp, tank, valve block, barrel, sausage; 18 solids | 341.0 x 110.0 x 159.0 |
| `wurstblinker_node.step` | Wurstblinker node, a joke model for the video `wurstblinker`, not bench hardware: stand, node board, antenna, lamp, servo, arm, sausage in 2 clips; 16 solids | 233.0 x 110.0 x 322.0 |

The models of the discontinued Waveshare ESP32-C6-Touch-LCD-1.47 and its parts
are in [discontinued/](discontinued/README.md).

## Models from users (`models/users/`)

The page [Models from users](https://subtilitas.github.io/rcbench/contributions/) shows them with
their pictures, changes and downloads. `contributions/models.json` lists
them; `tools/contributions_site.py` builds the page.

| Files | Content | Box, mm |
| --- | --- | --- |
| `rcbench_case_dschmibee.step`, `rcbench_case_dschmibee.stl` | bench enclosure body, adapted by dschmibee from [`rcbench_case`](models/casing/rcbench_case.step) by Julian Wingert, [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/), printed and in use by dschmibee. One valid solid of 122.48cm3 in the original's frame. Changes: a hole of 8.5mm for the stop button in the left wall instead of 16.2mm with a collar in the top wall; the PD mini's 4 posts turned by 90 degrees; a recess for a right-angle USB-C plug in the top wall; the display's opening 99.8mm instead of 99.2mm high, its seat 0.2mm deeper, the front edge 0.5mm further out, its screw posts 0.5mm lower; the recess for the display board's switch open to the front edge; the holes at the carrier and the XT60 socket 2.5mm instead of 4.0mm, for M3 threads cut with a tap. The STL is binary, 99598 triangles, 5.0MB (linear deflection 0.02mm, angular 0.2rad) | 171.3 x 106.2 x 37.3 |

![The bench enclosure adapted by dschmibee](renders/users/rcbench_case_dschmibee.png)

## Licence

The models and renders are under CC BY-NC-SA 4.0
([LICENSE](LICENSE)). M5Stack's Dial mesh and the two Dial STEP files
fitted to it keep M5Stack's MIT licence
([vendor/m5stack_dial/LICENSE](vendor/m5stack_dial/LICENSE)).
