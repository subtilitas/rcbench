# The rbmod carrier: hardware files

The rbmod carrier holds the Waveshare RP2350-CAN module, a USB-C PD (Power
Delivery) trigger, two buck converters and an INA3221 current monitor.
[Build the RCbench](../../docs/BuildBench.md) is the guide for beginners, with
pictures, [Build the carrier](../../docs/BuildCarrier.md) the assembly guide,
[The rbmod carrier](../../docs/Carrier.md) the reference of its pins,
connectors and supplies.

| Item | Value |
| --- | --- |
| Revision, date | rev 2, 2026-11-20 |
| Size | 80.0mm x 89.0mm, 1.58mm thick |
| Copper | 4 layers, 35µm each: L1 signals and GND, L2 supplies and GND, L3 GND, L4 signals and GND |
| Smallest track, clearance, copper to edge | 0.20mm, 0.20mm, 0.50mm |
| Vias | 60, all 1.0mm with a 0.5mm hole |
| Holes | 6 mounting holes of 3.0mm in the outline; pad holes 0.75mm to 2.6mm |
| Parts | 31: 17 surface-mounted on the top side, 9 connectors, 5 modules |
| Not fitted | J6 and J8: the leads of the PD mini are soldered into their holes |

| Top | Bottom |
| --- | --- |
| ![The assembled carrier from the top](images/board-top.png) | ![The bare carrier from the bottom](images/board-bottom.png) |

## Files

| Path | Content |
| --- | --- |
| [`rbmod-schematic.pdf`](rbmod-schematic.pdf) | the schematic, 1 sheet A4 |
| `kicad/rbmod.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | the KiCad 10 project, the schematic and the board |
| `kicad/rbmod.kicad_dru` | design rules: the least values of the board as limits |
| `kicad/fp-lib-table`, `kicad/sym-lib-table` | point at the module library [`hardware/kicad`](../kicad/README.md) |
| `fabrication/rbmod-gerber.zip` | Gerber files of 4 copper layers, solder mask, paste and silkscreen of both sides and the outline; Excellon drill files, plated and non-plated |
| `fabrication/rbmod-bom.csv` | the parts list: 17 rows, 31 parts, with the LCSC number of each surface-mounted part |
| `fabrication/rbmod-cpl.csv` | the placement of the 17 surface-mounted parts, in mm |
| `images/` | the board from both sides, the copper layers, and the pads by net from both sides |
| `gen_pad_maps.py` | draws `images/pads-top.png` and `images/pads-bottom.png` from the board file |
| `gen_build_pictures.py`, `build_canvas.py` | draw the pictures of [Build the RCbench](../../docs/BuildBench.md) in `docs/img/` and `docs/img/de/` from `images/pads-top.png`, the board file and the renders |
| `supply_setup_pictures.py` | the pictures of [Set a voltage and feed a device](../../docs/FirstSupply.md) and [Set up the RCbench](../../docs/FirstSetup.md), drawn the same way |
| `menu_pictures.py` | the pictures of [Connect and test a motor](../../docs/FirstMotor.md) and at the start of the menu pages, drawn the same way |
| `first_linkage_pictures.py` | the pictures of [Does my linkage fit?](../../docs/FirstLinkage.md), drawn the same way |
| `first_balance_pictures.py` | the pictures of [Balance a propeller](../../docs/FirstBalance.md), drawn the same way |
| `menu_first_pictures.py` | the pictures of [Connect and check a receiver](../../docs/FirstReceiver.md) and [Look at saved measurements](../../docs/FirstLogs.md), drawn the same way |
| `menu_plan_pictures.py` | the plans of the start page and of SERVO on [The first start](../../docs/FirstRun.md), [Connect and test a servo](../../docs/FirstServo.md), Home and Servo, drawn by `gen_build_pictures.py` without screens |
| `bus_sensor_pictures.py` | the pictures of [Measure with a sensor from a model](../../docs/FirstBusSensor.md), drawn by `gen_build_pictures.py` |
| `first_servo_pictures.py` | the pictures of [Connect and test a servo](../../docs/FirstServo.md), drawn by `gen_build_pictures.py` on the screens of `docs/img/` that `tools/render_ui.py` writes |

![The four copper layers](images/copper-layers.png)

The net labels of the schematic name some pins differently from the panel:
[Connectors J1 and J2](../../docs/Carrier.md#connectors-j1-and-j2).

## Order the board

1. Upload `fabrication/rbmod-gerber.zip` to a board house as a 4-layer
   board of 1.6mm nominal thickness. Rev 2 was ordered from JLCPCB with an
   ENIG (electroless nickel, immersion gold) finish.
2. For assembly of the 17 surface-mounted parts, add
   `fabrication/rbmod-bom.csv` and `fabrication/rbmod-cpl.csv`, top side
   only. The smallest parts are 0402 (1.0mm x 0.5mm). The through-hole rows
   of the parts list carry no LCSC number: solder these parts by hand
   ([Build the carrier](../../docs/BuildCarrier.md)).
3. Compare the position and the rotation of each part in the board house's
   preview with the picture above. D1 and D2 have their cathode mark
   towards the edge with J6 and J8. D1 is the onsemi 1SMB5913BT3G, a 3.3V
   zener (3.13V to 3.47V, 3W at a lead temperature of 75°C); the schematic
   and the parts list name its value `D_Zener 3V`.

The stackup in the board file names the materials of another board house. No
track of the carrier has a controlled impedance, and the stackup of the
JLCPCB order is not recorded.

## Regenerate the files

With `kicad-cli` of KiCad 10.0.7 or newer, from this folder:

```bash
mkdir -p out
kicad-cli pcb export gerbers -o out/ --no-x2 --subtract-soldermask \
  -l F.Cu,In1.Cu,In2.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.SilkS,B.SilkS,Edge.Cuts \
  kicad/rbmod.kicad_pcb
kicad-cli pcb export drill -o out/ --format excellon --excellon-separate-th \
  --excellon-units in kicad/rbmod.kicad_pcb
kicad-cli pcb export pos -o out/pos.csv --format csv --units mm --side both \
  --smd-only kicad/rbmod.kicad_pcb
kicad-cli sch export bom -o out/bom.csv \
  --fields 'Reference,Value,Footprint,${QUANTITY},LCSC' \
  --group-by Value,Footprint,LCSC kicad/rbmod.kicad_sch
kicad-cli sch export pdf --exclude-pdf-property-popups \
  -o out/rbmod-schematic.pdf kicad/rbmod.kicad_sch
kicad-cli sch erc --severity-all -o out/erc.rpt kicad/rbmod.kicad_sch
kicad-cli pcb drc --severity-all --schematic-parity -o out/drc.rpt \
  kicad/rbmod.kicad_pcb
```

The two pad pictures need Python with matplotlib 3.10.8 and no KiCad. From the
top of the repository:

```bash
uv run --with matplotlib==3.10.8 python hardware/carrier/gen_pad_maps.py
uv run --with matplotlib==3.10.8 python hardware/carrier/gen_pad_maps.py --check
```

The script prints the position and the GPIO of each row of J1 and J2. `--check`
writes nothing and ends with 1 where a picture differs from its file. A
machine with another font renderer can draw the text differently.

The pictures of the assembly guide and of the first servo are drawn the same way,
after the pad pictures and the panel's screens:

```bash
uv run --with matplotlib==3.10.8 python hardware/carrier/gen_build_pictures.py
uv run --with matplotlib==3.10.8 python hardware/carrier/gen_build_pictures.py --check
```

The files in `fabrication/` are exported from the files in `kicad/`. In the two
tables the column names are those of a board house, and the parts list has an
added column `Mounting`.
Each of the 11 layers and both drill files holds the same pads, tracks,
vias, copper areas and holes as the files rev 2 was ordered with.

## Checks

KiCad 10.0.7, with KiCad's stock libraries of release 10.0.8:

| Check | Result |
| --- | --- |
| Unconnected items | 0 |
| Board against schematic | 0 differences |
| DRC (design rule check) | 0 errors, 47 warnings: 34 silkscreen items cut by the board edge, 5 footprints that differ from their library copy, 5 texts of 0.7mm under the 0.8mm limit, 2 footprints whose library is not in the project (J1, J2), 1 silkscreen overlap |
| ERC (electrical rules check) | 15 errors, 31 warnings |

The 15 ERC errors come from pin types and from open pins without a
no-connect mark:

| Errors | Pins | Reason |
| --- | --- | --- |
| 5 | M5 PV, CRI, WAR, TC and M8 EN | not connected; M8's EN reads open as on |
| 1 | M8 EN | the same open input, "not driven" |
| 5 | the + pins of J1 and J2 | typed as power outputs and joined on one rail |
| 4 | M1 VSYS, ADC_VREF and AGND, and VCC_PDMINI at J8 | power inputs without a source on the sheet |

## Libraries

| Parts | Source | Licence |
| --- | --- | --- |
| M1, M5, M6, M7, M8 | rcbench's module library, [`hardware/kicad`](../kicad/README.md) | CC BY-NC-SA 4.0, as this folder |
| Resistors, capacitors, diodes, JST PH and Molex connectors, supply symbols | [KiCad's libraries](https://gitlab.com/kicad/libraries), in the board and schematic files only, no library copy | CC BY-SA 4.0 with an exception: a design that uses them is not bound by it |
| J1, J2: `PinHeader_3x04_P2.54mm_Horizontal` and its symbol | changed from KiCad's libraries; in the board and schematic files only, no library copy | as above |

The carrier's copies of the symbols and footprints are inside the
`.kicad_sch` and `.kicad_pcb` files, so both open without the libraries.
AISLER's rule file, which this project used, states no licence and is not
included; AISLER publishes it in
[aisler-support](https://github.com/AislerHQ/aisler-support).

## Licence

Copyright 2026 Julian Wingert, CC BY-NC-SA 4.0 (Creative Commons
Attribution-NonCommercial-ShareAlike 4.0 International): non-commercial use,
with credit and under the same licence. Commercial use needs a separate
licence from the copyright holder. Terms: [hardware/LICENSE](../LICENSE).
