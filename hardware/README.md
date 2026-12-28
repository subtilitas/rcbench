# rcbench hardware

This directory holds the production files of the rbmod carrier, the KiCad library and the
mechanical models, and records the planned IO board and the component decisions on which the
firmware depends. The IO board does not yet exist; the [boards](#boards) in use are listed
below.

| Page | Content |
| --- | --- |
| [The rbmod carrier](carrier/README.md) | rev 2 of the board under the RP2350-CAN module: schematic, KiCad project, Gerber and drill files, parts list, placement and pictures. The assembly guide is [Build the carrier](../docs/BuildCarrier.md) |
| [IO (input/output) board](docs/IOBoard.md) | the specification of the IOmcu board: what it does, with the numbers the tree fixes (draft) |
| [Research](docs/Research.md) | the plan for round 1 of the component research, its sourcing rules, the project's answers, and the dates and commits of its run (2026-09-28 to 2026-09-30) |
| [Parts](docs/Parts.md) | one row per part round 1 selected, 49 parts: its function, maker, LCSC number, package, JLCPCB and Digi-Key stock of 2026-09-29, placements, second source, lifecycle and alternate. `tools/jlc_stock.py` reads the stock again |
| [Control](docs/Control.md) | research group A, R1 to R4: the RP2354B's support, CAN (Controller Area Network), the safety gate and the output buffers. The choice, the alternatives, the stock, the reason, the budget of the RP2354B from the research's cross-category check, and what is not known |
| [Supply](docs/Supply.md) | research group B, R5 to R8: the power input and rails, the servo supply and port switches, the charger and bench pack, the monitors and shunts. The choice, the alternatives, the stock, the reason, the power budget from the research's cross-category check, and what is not known |
| [Sensing](docs/Sensing.md) | research group C, R9 to R13: the cell monitor, the accelerometer converter, the rotation and vibration front ends, temperature, the external I²C (Inter-Integrated Circuit) ports, the store and the load cells. The choice, the alternatives, the stock, the reason, and what is not known |
| [Power](docs/Power.md) | four ICs (integrated circuits) of the power path, with their alternatives and the stock at two vendors on 2026-09-01, and round 1's result for each: the TPS55285 refuted at 4.0A continuous and kept by the project, four a board with the adjustable supply, each with a temperature shutdown, the INA238 short of stock and the INA228 fixed by the project in its place, the BQ25713 selected as the charger and the INA3221 kept for the port monitors |
| [Pins](docs/Pins.md) | the draft pin map of the two RP2354B, the main and the measurement IOmcu, checked against the pico-sdk's pin functions by `tools/pinmap_check.py` |
| [Sourcing](docs/Sourcing.md) | how to obtain a stock figure from a vendor's own API (application programming interface), and which sources are not reliable |
| [KiCad library](kicad/README.md) | footprints and symbols of the 21 modules the bench is built from, KiCad 10, generated from specs; the dimension source and accuracy of each |
| [Where things stand](STATUS.md) | decided, open, not planned, and the order of work |

## Boards

The boards an IOmcu image exists for, and the planned one. The IOmcu reports
its board number in the identity page.

| Board | Number | State | Page |
| --- | --- | --- | --- |
| Waveshare RP2350-CAN module, wired by hand | 1 | in use; a bought module | [Bench configurator](https://subtilitas.github.io/rcbench/) |
| rbmod carrier for that module | 2 | in use, rev 1 and rev 2 | [The rbmod carrier](../docs/Carrier.md) |
| Waveshare Core2350B of the servo node | 3 | a bought module | [The servo node in the bench's screens](../docs/RemoteServo.md) |
| Servo node(9x) | 4 | a project board with an RP2354B | [Link: The servo node(9x)](../docs/Link.md#the-servo-node9x) |
| IO board | none | planned: specification and part selection, no schematic | [IO board](docs/IOBoard.md) |

The wireless nodes run on bought boards: [Nodes](../README.md#nodes). The
printed cases and the models are in [Mechanical models](mechanical/README.md).

## Rules

- A part is not chosen until it is available at a vendor. Availability is
  checked at the vendor's own API or page, not at a mirror.
- A footprint is not committed based on one vendor's stock alone. Either the part is
  available at both vendors or the board tolerates the alternative.

## Layout

`hardware/` has its own repository structure (README, STATUS, `docs/`) so
it can be separated later with a `git mv`. While it remains here:

- `tools/check_docs.py` checks its links and anchors, and the pin counts of
  [Pins](docs/Pins.md) against `docs/ioboard-pinmap-draft.json`.
- The pages are English only. The wiki is bilingual because it is a manual;
  this directory is a design record, with translation deferred until the boards exist.

## Licence

Everything in this folder is licensed CC BY-NC-SA 4.0 (Creative Commons
Attribution-NonCommercial-ShareAlike 4.0 International): the board and pin
documents, the part lists and sourcing, the component research, the 3D
models, the KiCad module library and the scripts that draw them. So are the
carrier board's files and its pages, [Carrier](../docs/Carrier.md) and
[Build the carrier](../docs/BuildCarrier.md). They may be used,
changed and shared for non-commercial purposes, with credit and under the
same licence. Commercial use needs a separate licence from the copyright
holder. Terms: [LICENSE](LICENSE).

Under the MIT (Massachusetts Institute of Technology) licence instead:
M5Stack's Dial mesh and the two Dial STEP files fitted to it
([mechanical/LICENSE](mechanical/LICENSE)). The rest
of rcbench, the software, is MIT licensed: [LICENSE](../LICENSE).

Maker, product, protocol and firmware names belong to their owners and are
used only to describe compatibility:
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer).
