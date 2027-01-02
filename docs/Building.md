# Building

<sub>**English** · [Deutsch](Building-de.md)</sub>

One source tree holds every build: the host test suite; the firmware of the panel,
the Dial and the nodes (ESP-IDF, Espressif Internet-of-Things Development
Framework); and the firmware of the IOmcu and the rpbb converter (pico-sdk).

## The tree

```
rcbench/
  docs/                   wiki source, English and German
  tools/                  the checks, generators and measurements below
  test/tools/             pytest cases for the tools
  test/web/               Playwright test of the Wi-Fi page's file manager
  shared/                 pure C: no ESP-IDF, no pico-sdk, no FreeRTOS types
    gfx/                  rasteriser, eight fonts and antialiased ring tables
    touch/                coordinate and event mapping; the register decoders of the nodes' touch controllers (FT5x06, CST816)
    theme/                the look all displays share: dark and light palette, brightness and contrast · the panel's geometry and common sizes
    ui/                   the panel's screens and controls, one folder each: frame · controls · servo · servo_run · prog_servo · prog_esc · motor · supply · receiver · outputs · logs · files · setup · update · wireless · servo_node · plane
    label/                the label printer without its screens: bitmap, layout with the QR code, the printer files' index, the Bluetooth LE client and its job
    node_link/            the panel's connection to the nodes: the client every node kind shares, the servo node's controller, its page tunnel and the IOmcu behind it
    settings/             typed schema and values
    logfile/              number and CSV parsing
    files/                file manager and editor core: text buffer · highlighting · names and paths · card table · panes · rules · jobs
    link/                 page protocol · CAN framing · watchdogs · diagnosis
    artwork/              the panel's cache of board drawings
    bench/                bench_state · telemetry simulator · log writer · rotary knob decode
    rxbus/                receiver buses behind one interface: S.BUS, SUMD, CRSF, EX Bus and PPM decoders with their character time and silence timeout · the decoder set; the panel and the IOmcu both use it
    outputs/              channels · driver table · the ARMED state, slew and staleness
    rsn9/                 the servo node(9x)'s servo rail: the board's interface (rsn9_rail.h), TPS55285, HUSB238 and INA3221 drivers and the start, test and stop machine
    safety/               heartbeat generator (panel) and monitor (IOmcu) · IOmcu reset cause · IOmcu loop watchdog
    servo/                limit search · sweep · automatic test · RUDDER AUTO
    can/                  bit timing for both controllers · MCP2515 registers · echo self-test · transmit queue
    esc/                  ESC programming profiles, their JSON reader and registry
    sense/                sensors on the I2C bus and their schedule: INA228 and INA3221 current monitors · AS5600 angle · QMI8658 and ADXL345 acceleration · TMP1075 temperature · TCA9554 port expander
    fwupdate/             panel firmware image check · upload staging · installer · IOmcu update slots and BUY
    devupd/               the wireless devices' update on the panel: the transfer engine and its Bluetooth LE client
    prnfiles/             the release's label printer files bundle: its strict reader and the card files it writes
    plane/                a plane's set-up: types and counts, the servo positions with id, port, goals and result · the file plane.csv and its reads and saves on the card
    webaccess/            Wi-Fi session · card listing and ZIP stream · the page · mDNS
    la_sr/                logic analyser (LA) capture as a sigrok .sr file (srzip version 2), through webaccess's ZIP pieces
    clock/                wall clock rules: real date or not · file stamps · time zones · the NTP request
    text/                 the interface's words, every language in one table (header only)
    mstime/               wrap-safe comparisons of a 32-bit millisecond counter (header only)
    base/                 SHA-256, the CRC-32 of ZIP, little- and big-endian bytes; for several modules
    vibe/                 balance measurement: index comparator · 1x, 2x and blade-pass demodulator · two-run and four-run solvers
    ledstrip/             LED strip light: colour ramp · brightness · POWER and TEMPERATURE modes · 0.80A current cap
    dial/                 the M5Stack Dial's faces: lists, values, readings and rings, link and bind; the Guition JC3636K518C's boot face, faces, encoder decode and still touch; host-rendered
    ncore/                the node core's pure C half, shared by the sensor nodes and the Dial (firmware/nodecore is the ESP-IDF half); one list file per subsystem; power.cmake: the battery, sleep and switch-off policy and the latch board's key, dimming and cutoff (ncore_policy.c, ncore_latch.c); store.cmake: the settings records (ncore_store.c); role.cmake: the role rules (ncore_role.c)
    scanner/              QR scanner: line and answer framer · GM861 command frames, CRC, wanted zones and start sequencer · the port between them and the panel's UART task
  protocols/              one module per external interface: a pure C core, its RP2350 pin driver in rp2350/, a README.md
    dshot/                DShot frames · GCR decode · eRPM · PIO driver, plain and bidirectional
    ppm/                  PPM frame layout · PIO and DMA driver
    ppmin/                PPM sum input decoder: 4 to 16 channels from timed edges; no pin driver
    sbus/                 S.BUS decoder and encoder · rp2350: sbus_tx.pio · out_sbus
    sumd/                 SUMD (Graupner HoTT) decoder and encoder; no pin driver
    crsf/                 CRSF (Crossfire) decoder and encoder: RC channels and link statistics; no pin driver
    exbus/                JETI EX Bus packet decoder and encoder, read only; no pin driver
    sport/                S.Port (FrSky): the poll of a sensor, its answer, current and voltage; no pin driver
    btline/               telemetry line: one wire, half duplex, five line formats · rp2350: btline.pio · btl_line
    rxuart/               receiver line: line formats, DMA ring reader, PPM edge reader, bursts, block queue · rp2350: rxu_line.pio · rxu_line
    openyge/              OpenYGE framing, CRC, status and parameter cache; no pin driver
    pdmini/               PD mini driver · PIO UART
    phase_tap/            ESC tone detector · edge ring reader · PIO capture
    pulse_in/             rpm sensor input: edge ring reader · rpm over whole turns · rp2350: pulse_cap.pio · pulse_cap
    passthru/             servo node pass-through: pulse decoder · ring reader · rp2350: pass.pio (MIRROR, CAPTURE) · pass_cap
    la/                   bench logic analyser: configuration check against each board's pin table · capture formats · trigger · UART decoder · capture session · console words · rp2350: la_edge.pio, la_raw.pio · la_cap
    kst/                  programming of KST and Chaservo servos: frames, registers, limits, write plans, session · rp2350: kst_line.pio · kst_line
    hitec/                Hitec servo wire, both families: frames, transactions, reply decoders · rp2350: hitec_line.pio · hitec_line
    escwire/              ESC settings over the signal wire: protocol A, the text interface, the guard, identification, field maps, session · rp2350: ew_line.pio · ew_line
    hc05/                 HC-05 Bluetooth module AT set-up: probe, scan, bind, connect to any; no pin driver; host suite only
    bleuart/              BLE central for the ISSC transparent-UART service: advertising parser, scan list, connect, discovery, subscribe, writes, reconnect; no pin driver
    i2c_txq/              I2C transaction queue: earliest deadline, timeouts, line check, bus clear · rp2350: i2c_txq_block on an I2C block, no PIO program
    witmotion/            WitMotion IMU frames: parser, decoders, command encoder; no pin driver
    dialknob/             the M5Stack Dial's knob protocol: packets both ways, turn tracker, link state, face model; no pin driver
    rcnode/               the sensor nodes' BLE packets, control writes, advertising, 20ms windows; no pin driver
    bleota/               firmware update over BLE: service, control writes, notifications, chunks, the device side; no pin driver
    supvan/               print protocol of Supvan T50-series label printers: frames, status, material record, print buffers, data frames, job machine, literal-only LZMA encoder; no pin driver; the panel and the host suite
    prnengine/            label printers from description files: the printer file reader, templates, image stream, job machine, the built-in files; no pin driver; panel and host suite
    tps55285/             TPS55285 buck-boost converter registers: fields, reset values, write masks, scaling of each code · target register model: bus events in, register image and change flags out · I2C adapter from an I2C target block's events; pin driver on the RP2350's two I2C blocks (rpbb firmware); host suite
    mcp4728/              MCP4728 4-channel 12-bit DAC on I2C: Multi-Write bytes, read-back parsing, code conversion · PIO I2C controller (RP2350) for its bus (rpbb firmware); host suite
    printers/             label printer description files (.prn), data and no code: the T50M Pro and the format reference
  firmware/
    panel/                ESP-IDF project (ESP32-P4)
    iomcu/                pico-sdk project (RP2350)
    dial/                 ESP-IDF project (ESP32-S3): the M5Stack Dial, and the Guition JC3636K518C with sdkconfig.k518 ([The M5Stack Dial](Dial.md))
    c6/                   configuration and lock file of the C6 radio's image, built from esp_hosted ([The ESP32-C6 radio](C6.md))
    node/                 ESP-IDF project (ESP32-C6 and ESP32-S3): the sensor nodes and the servo node, 6 images ([The sensor nodes](Nodes.md)); main/ has one folder each: common · board · sensor · screen · servo · servo_ble · servo_screen
    devota/               ESP-IDF component: the update's device side on the Dial and the nodes
    nodecore/             ESP-IDF component: the node core the sensor nodes and the Dial share ([The node core](Nodes-core.md)); include/nc_board_*.h holds each board's pins and facts; one list file per subsystem: lcd, touch, power, store, ble, role (no source)
    rpbb/                 pico-sdk project (RP2354B): the rpbb converter firmware, two converters answering as two TPS55285; core/ is its control core and the integration (register map, core 0 supervision, core 1 tick), host-tested; src/ the hardware layer (PWM, ADC, ADS131M08, limit DAC, core 1 tick, watchdog); include/rpbb_pins.h its GPIO map
  test/host/              the host suite, one binary per module or screen
  testbench/              the measuring station: wiring, host scripts, decoders, touch injector
  configurator/           web page: parts list and wiring of a bench
  flasher/                web page: writes firmware over Web Serial and WebUSB
  viewer/                 web page: plots log files
  inlay/                  web page: designs the inlay of a transport box
    web/shared/             what the web pages share: colours, page frame, navigation, language
    web/panel-sim/          web page: the panel's screens in the browser, compiled to WebAssembly
  help/                   the web help: content/ in English and German, site/ its page frame
  privacy/                a privacy policy page
  contributions/          web page: models from users; models.json lists them
  hardware/               the IO board's design record, KiCad library, mechanical models
  third_party/            licence texts and the QR code generator
```

Modules under `shared/` contain the logic and have no hardware dependency.
A module under `protocols/` implements one interface to external hardware
and can be copied into another pico-sdk project: its core includes C standard
headers only, and its `rp2350/` folder includes the core and the pico-sdk
only. Everything else that touches hardware is under `firmware/`.
`tools/check_protocols.py` holds each module to that
([CONTRIBUTING](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#where-code-goes)).

### Layers

Every module of `shared/`, `protocols/`, `firmware/` and the web pages stands
on a level. It includes headers of lower levels only, never of its own or a
higher one, and only of the modules its line in `tools/layers.txt` names. The
levels `web` are the pages' TypeScript, which includes no C module.
`tools/check_layers.py --check` reads every include and fails with the file, the
line, the rule and what to do; it also fails on a cycle, on a private header
(`*_int.h`) used outside its module, and on a name in the list that no include
needs. A test seam (`*_test.h` outside an `include/`) declares what the host tests
call and no product file does. It is private to its module in the same way, so no
firmware file includes one. What two modules of one level both need moves to a level below them, or
the caller passes it in.

A module's `CMakeLists.txt` names the modules it includes, and no other:
`REQUIRES` for ESP-IDF, `target_link_libraries()` for the IOmcu and the host
suite, or the folder of a source it compiles. A module that comes along behind a
third one is named as well, since that one can drop it. A header under `include/`
is read by the module's users, so what it includes stands in `REQUIRES` or
`PUBLIC`. `tools/check_cmake_edges.py --check` holds the CMake files to the
includes.

This table is written from the list with `tools/check_layers.py --update`:

<!-- layers:start -->
| Level | Holds | Modules |
| --- | --- | --- |
| code 11 | The images: one firmware each | `firmware/panel` · `firmware/iomcu` · `firmware/node` · `firmware/dial` · `firmware/rpbb` · `testbench/touch-injector/rp2350` |
| code 10 | Parts of the firmware that build on other parts of it | `firmware/nodecore` · `firmware/panel/components/wifi_access` |
| code 9 | Drivers and glue on an SDK (software development kit) | `firmware/devota` · `firmware/panel/components/art_flash` · `firmware/panel/components/c6_link` · `firmware/panel/components/can_twai` · `firmware/panel/components/display` · `firmware/panel/components/fw_ota` · `firmware/panel/components/gt911` · `firmware/panel/components/settings_nvs` · `firmware/panel/components/storage` · `firmware/rpbb/core` |
| code 8 | Pins of the panel's board; the touch injector's rules | `firmware/panel/components/board` · `testbench/touch-injector/core` |
| code 7 | The panel's screens; the LA's files | `shared/ui` · `shared/la_sr` |
| code 6 | The panel's radio clients: the nodes, the label printer | `shared/label` · `shared/node_link` |
| code 5 | Services on the bench's model | `shared/devupd` · `shared/prnfiles` · `shared/rsn9` · `shared/settings` · `shared/webaccess` |
| code 4 | Outputs, updates, a plane's set-up; the rules every node shares | `shared/fwupdate` · `shared/ncore` · `shared/outputs` · `shared/plane` |
| code 3 | The bench's model, sensors, safety and card files; the small screens | `shared/artwork` · `shared/bench` · `shared/can` · `shared/dial` · `shared/files` · `shared/safety` · `shared/sense` |
| code 2 | The link, logs, receiver buses and servo procedures; the look | `shared/esc` · `shared/link` · `shared/logfile` · `shared/rxbus` · `shared/servo` · `shared/theme` |
| code 1 | Modules that use no other | `shared/base` · `shared/clock` · `shared/gfx` · `shared/ledstrip` · `shared/mstime` · `shared/scanner` · `shared/text` · `shared/touch` · `shared/vibe` |
| code 0 | One wire format or library each | `protocols/*` · `third_party/*` |
| web 4 | Build and size tools | `configurator/tools` · `flasher/tools` · `inlay/tools` · `viewer/tools` |
| web 3 | The pages | `configurator/src` · `flasher/src` · `inlay/src` · `viewer/src` |
| web 2 | Part drawings | `configurator/drawings` |
| web 1 | Rules without a page | `configurator/core` · `viewer/src/reader` |
| web 0 | Shared types and generated tables | `configurator` · `viewer/src/gen` · `web/shared` |
<!-- layers:end -->

### A new C file

A new C file of a module is one entry in the module's `CMakeLists.txt`, in a
subfolder with the subfolder's name (`plane/plane_art.c`). The panel, the IOmcu,
the nodes and the host suite build from that list.
`tools/module_sources.py` reads it for the coverage, the renderers
and the source checks. `tools/module_sources.py --check` fails on a C file no list
names, on a name without a file and on a C file of `shared/` that no source under
`firmware/` reaches: what the tests alone link, a model or a simulator, lies in
`test/host`. A file the renderers must not compile is an
entry with its reason in `EXCLUDED` of `tools/ui_sources.py`; a table without a
function is one in `DATA_ONLY` of `tools/coverage.py`. A test is an entry of its
own in `test/host/CMakeLists.txt`.

A C file under `firmware/node/main`, `firmware/nodecore`, `firmware/devota` or
`firmware/rpbb/core` is in the coverage measurement as soon as it is in the
tree. Without a host test it is an entry in `NO_HOST_TEST` of
`tools/coverage.py`; a file in that list that a suite compiles fails the check.

### A file in a subfolder

`shared/ui` holds its files in subfolders, one for each screen or part
([the folders of shared/ui](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#the-folders-of-sharedui)),
and `firmware/node/main` one for each part of the nodes
([the folders of firmware/node/main](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#the-folders-of-firmwarenodemain)).
`shared/bench`, `shared/outputs`, `firmware/iomcu/src` and
`firmware/panel/main` can have subfolders too. A C file and its private
header (`*_int.h`) stand side by side in the subfolder, and the test seam
`plane_screen_test.h` of the public `plane_screen.h` beside them. A public header of
`shared/` stands in the module's `include/`, or in a subfolder of it with the same name.
The subfolder belongs to the module: its component, library, level and
CMake edges are the module's. A subfolder of a `shared/` module with sources has a `@dir`
block in `tools/doxygen/modules_shared.dox`.

`rcbench_header_dirs()` of `shared/header_dirs.cmake` reads the folders with a
header from the tree, for the panel, the IOmcu, the nodes and the host suite, and
`header_dirs()` of `tools/module_sources.py` reads them for the renderers and
checks. A new header or subfolder is no entry in a CMake file, and an include
names the header without its folder: `#include "plane_int.h"`.

When the files of a folder lie in subfolders, the folder is in `MOVED` of
`tools/module_sources.py` with the files that stay in it.
`tools/module_sources.py --check` then fails on any other C file or header in
the folder itself. `MOVED` names `shared/ui`,
`shared/ui/include` and `firmware/node/main`.
`tools/move_files.py` moves files and the paths that name them
([Moving files](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#moving-files)).

### Two directories, three builds

Each module under `shared/` and `protocols/` carries a `CMakeLists.txt`
that registers an IDF component under `ESP_PLATFORM` and a plain static
library otherwise:

```cmake
if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_gfx STATIC ${SRCS})
    target_include_directories(rcbench_gfx PUBLIC include)
endif()
```

The panel sets `EXTRA_COMPONENT_DIRS` to `shared/` and to each required module under
`protocols/`; the IOmcu and the host suite use
`add_subdirectory()` for the modules they need. A module with an `rp2350/`
folder adds its pin driver as the INTERFACE library `rcbench_<module>_rp2350`
in a pico-sdk build only. Includes are flat: `#include "gfx.h"`.

| Module | panel | iomcu | host |
| --- | :-: | :-: | :-: |
| `gfx` · `theme` · `touch` · `ui` · `settings` · `logfile` · `files` | yes | | yes |
| `link` · `bench` · `outputs` · `servo` · `safety` · `can` · `text` · `mstime` · `base` · `fwupdate` · `rxbus` · `sumd` · `crsf` · `exbus` | yes | yes | yes |
| `artwork` · `esc` · `webaccess` · `clock` | yes | | yes |
| `ppm` · `i2c_txq` | | yes | yes |
| `sense` · `pdmini` · `phase_tap` · `kst` · `hitec` · `dshot` · `passthru` | yes | yes | yes |
| `escwire` · `openyge` · `la` · `rxuart` · `sbus` · `ppmin` · `sport` · `btline` | yes | yes | yes |
| `witmotion` · `la_sr` | yes | | yes |
| `hc05` · `dial` · `ledstrip` · `mcp4728` · `pulse_in` | | | yes |
| `tps55285` · `rsn9` | | yes | yes |
| `ncore` | | | yes |
| `bleuart` · `dialknob` · `vibe` · `rcnode` · `bleota` · `devupd` · `scanner` · `supvan` · `prnengine` · `prnfiles` · `plane` · `label` · `node_link` | yes | | yes |

## Toolchains

| | Version | Notes |
| --- | --- | --- |
| ESP-IDF | v6.1 | the panel's ESP32-P4 is chip revision 3.2, which Espressif's advisory AR2026-004 pairs with v5.5.5, v6.0.1 or later; the build sets `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=n` and minimum revision 3.1. The panel's TWAI (two-wire automotive interface) code uses the legacy driver, which v6.1 deprecates with a `#warning`; `components/can_twai` compiles with `-Wno-cpp`. v6.1's legacy driver sends a CAN frame with DLC (data length code) 0 as DLC 0; v5.5.0 and v5.5.1 send it as DLC 8, and the IOmcu refuses every link read sent that way. The SD card code (`storage.c`) follows v6.1's SDMMC slot handling, and v5.5.5 is not built. CI (continuous integration) builds v6.1 |
| pico-sdk | 2.0 or newer | RP2350 support; CI builds 2.3.0 |
| ARM GNU toolchain | 14.2 | any `arm-none-eabi` release targeting Cortex-M33 |

`firmware/panel/sdkconfig.defaults` sets the ESP32-P4 at chip revision 3.1
or later and 400MHz, 32MB of flash, the in-package PSRAM (pseudo-static
random-access memory) at 200MHz, code and constants in flash rather than
PSRAM, the zero-initialised data that `main/psram_bss.lf` names in PSRAM
([Internal RAM](Performance.md#internal-ram)), the DSI (Display Serial
Interface) host's interrupt running during a flash operation
(`CONFIG_LCD_DSI_ISR_CACHE_SAFE`), the partition table at 0xC000, which
leaves the bootloader 40,960 bytes from 0x2000 (it takes 0x6140 bytes with
rollback and its log at INFO), `-O2`, and the
console on UART0 with USB-Serial-JTAG (the chip's built-in USB (Universal
Serial Bus) serial and debug bridge) as secondary. Start from it rather
than from `menuconfig`.

ESP-IDF reads `sdkconfig.defaults` only when it generates `sdkconfig`. An existing
`firmware/panel/sdkconfig` takes precedence. Delete
that file after changing the defaults; otherwise the change has no effect
on the image.

## Rotary knob wiring

The rotary knob is an MT6701 magnetic angle sensor on an I2C
(Inter-Integrated Circuit) bus of its own, the ESP32-P4's second I2C
controller, on two free header pins of the 7-inch ESP32-P4 display board:
`BOARD_KNOB_PIN_SDA` and `BOARD_KNOB_PIN_SCL` in
`firmware/panel/components/board/include/board_pins.h`: GPIO30 (SDA) and
GPIO31 (SCL), the pins IO30 and IO31 of the 12-pin header P3 (3V3, GND, IO2
to IO5, IO28 to IO31, IO34, IO36). The sensor takes 3.3V and GND from the
same header. The panel switches on the ESP32-P4's internal pull-ups; whether
they alone hold 400kHz on the knob's wires is not measured, so a sensor
without pull-ups of its own gets 4.7kΩ ones to 3.3V, as the datasheet's
I2C circuit has.

The sensor has to be in its I2C/SSI (synchronous serial interface) mode,
MODE high. MODE low selects the ABZ encoder outputs, and the sensor then does
not answer on I2C. No EEPROM (electrically erasable programmable read-only
memory) setting is needed. Pins of the SOP-8 MT6701CT, from the
[MagnTek MT6701 datasheet, version 1.9](https://atta.szlcsc.com/upload/public/pdf/source/20260616/FEB700C1922508565884FF0A90656B50.pdf)
(2024-05), section 1 and figure 17:

| MT6701 pin | Connect to |
| --- | --- |
| 1 VDD | 3.3V from the header. The datasheet's supply is 3.3 to 5.0V |
| 2 MODE | VDD. An internal 200kΩ pull-up holds an open pin high; figure 17 ties it to VDD. Never GND |
| 3 OUT | not connected; the panel reads the angle over I2C |
| 4 GND | GND |
| 5 PUSH | not connected |
| 6A/SDA | SDA |
| 7B/SCL | SCL |
| 8 Z/CSN | VDD, as figure 17 |

A breakout board exposes fewer pins. Check that MODE is connected to VDD
(through a pin, jumper or pull-up) and that its supply pin accepts 3.3V. The
datasheet's I2C circuit has 4.7kΩ pull-ups on SDA and SCL to VDD; a
breakout's own pull-ups go to its VDD, here 3.3V.

- Address: 0x06, the datasheet's default. The panel reads 0x06 only. EEPROM
  programming can move the address to 0x46 (version 1.9; version 0.1 of the
  datasheet gives 0x26); a sensor moved there is not read.
- No other part of the board uses this bus. The panel refuses an address in the
  table of `shared/bench/include/panel_i2c.h`, which holds 0x00 to 0x03 and
  0x78 to 0x7F, which the I2C specification reserves, and 0x14 and
  0x5D, the GT911 touch controller's two addresses on the touch bus. 0x06 is outside it. It is one of
  the specification's Hs-mode (high-speed mode) master codes, 0x04 to 0x07,
  which no device on this bus uses.
- Bus clock: 400kHz. The datasheet allows an SCL (serial clock) period down
  to 1us and a rise and fall time of 150ns at most. The rise time on the
  terminal is not measured.
- The magnet is a diametrically magnetised disc centered over the chip.
- The I2C registers carry no field status: the magnet-too-weak and
  too-strong bits are in the SSI frame only. A sensor with no magnet over it
  still answers with an angle, and the panel takes it as a reading.
- Each poll reads 0x03, 0x04 and 0x03 again and drops a poll whose two 0x03
  bytes differ. A high byte that changes and changes back between them is
  accepted, so one step of up to 64 counts (0.52% of the span at 270deg)
  at a slider end stop remains possible; how often is not measured.
- Direction: on the MT6701CT-STD with DIR (register 0x29 bit 1, in EEPROM)
  at its default 0, the angle rises counter-clockwise seen from the chip's
  top. The panel counts the other way, so with the magnet above the chip's
  top face a clockwise turn raises the throttle. An MT6701CT-STV, whose
  angle rises clockwise, a part with DIR = 1, or a sensor mounted to be seen
  from below turns the knob the other way.

The knob is off until SETUP, PANEL, Rotary knob is switched on.
[Screens](Screens-setup.md#panel-the-rotary-knob) describes what it does.

## QR scanner wiring

The QR scanner is a GM861S module on UART1 (universal asynchronous
receiver-transmitter) of the ESP32-P4, on two free pins of the 12-pin header
P3: `BOARD_SCAN_PIN_TX` GPIO4 and `BOARD_SCAN_PIN_RX` GPIO5 in
`firmware/panel/components/board/include/board_pins.h`, at 9600 baud 8N1
(8 data bits, no parity, 1 stop bit). The module's 6-pin connector goes to
P3 and to header H8 as follows:

| GM861S pin | Signal | Panel |
|---|---|---|
| 1 | D+ | open |
| 2 | D- | open |
| 3 | GND | H8 pin 2, GND (own 4-position plug) |
| 4 | RXD | P3 IO4 (the panel sends) |
| 5 | TXD | P3 IO5 (the panel receives) |
| 6 | VCC 3.3V | P3 3V3, 70mA at most |

- Cable: 30cm at most. Both sides run at 3.3V; no level shifter.
- P3 has one GND pin; the e-stop's lead takes it. The scanner's GND wire
  goes on its own 4-position plug (2.0mm pitch) to pin 2 of H8. In
  Waveshare's schematic of the board (2025-09-25) H8's pin 2 and its
  mounting pads are on the GND net, pin 1 is VCC and pin 3 is GPIO37.
- The module sits inside the case, in the e-stop wall, its window facing
  out: a round hole 19.2mm across at x -14.0mm, z 16.6mm of the bench's
  frame (`hardware/mechanical/models/casing/rcbench_case_body.step`). The
  flange bears on the wall's inner face, the window lies 1.2mm behind the
  outer face, and 2 clips on the floor snap over the housing's rear rim.
  The lead stays inside the case: 70mm to P3, 130mm to H8
  (`parts/gm861s_lead.step`).
- To read a servo's label, hold the label to the window. The maker's
  manual gives 5cm to 30cm; the nearest distance that reads is estimated
  at 5cm from the window, not measured.
- IO34 and IO36 of P3 are strapping pins and stay unused. IO2 and IO3 are
  the other free pair. Header H8 is UART0, the console's: its UART pins
  (1, 3 and 4) stay free; its GND pin carries the scanner's GND.
- With SETUP, SENSORS, Scanner OFF, UART1 is not installed and IO4 and IO5
  are inputs without pulls. ON installs UART1 with the pull-down on IO5: a
  pin with no module reads low (NOT CONNECTED), a module idling high is
  seen. The task `scan` (core 0, priority 2, every 20ms) finds the module's
  rate, sets the zones the bench needs and saves them in the module
  (`shared/scanner/include/gm861.h`).
- The load on the 3V3 rail with the module's light on is not measured.

## The touch bus header

The touch bus is `I2C_NUM_0` with `BOARD_I2C_PIN_SDA` GPIO7 and
`BOARD_I2C_PIN_SCL` GPIO8 at `BOARD_I2C_FREQ_HZ` 400,000Hz
(`firmware/panel/components/board/include/board_pins.h`). On the 7-inch
ESP32-P4 display board (schematic of 2025-09-25) it reaches the GT911 touch
controller (0x5D), the ES8311 audio codec, the ES7210 audio ADC, the camera
connector and a 4-pin I2C header. The header carries this bus's SDA (GPIO7)
and SCL (GPIO8). The silkscreen
orders its four pins VCC, GND, SDA, SCL (photo of the board,
2026-10-22). A jumper by the VCC pin selects 5V or 3V3 for it; its factory
position is not known. Check the jumper with a meter before connecting a lead.
Whether the bus has pull-ups on the board is not measured. The touch
injector (`testbench/touch-injector/README.md`)
and the analyser leads of `testbench/WIRING.md` connect here. The knob is not on this header: it has its own bus
([Rotary knob wiring](#rotary-knob-wiring)).

## The panel's clock

The 7-inch ESP32-P4 display board (Waveshare ESP32-P4-WIFI6-Touch-LCD-7B,
schematic of 2025-09-25) carries no RTC (real-time clock) chip. Its I2C bus
(GPIO7, GPIO8) reaches the GT911 touch controller (0x5D), the ES8311 audio
codec, the ES7210 audio ADC (analog-to-digital converter), the camera
connector and the 4-pin I2C header; none of them keeps time. Waveshare's
board support package 3.0.1 and its demo firmware (commit 9fcd49a8 of
2026-08-21) have no RTC driver; the demo sets its clock by SNTP (Simple
Network Time Protocol). The board has the ESP32-P4's own clock parts:

| Part | What it is | Use in the panel |
| --- | --- | --- |
| Y3 | 32.768kHz crystal, 2.0 x 1.2mm, 22pF to GND on each side, 10MΩ across, on GPIO0 (XTAL_32K_N) and GPIO1 (XTAL_32K_P) | used: the RTC timer counts it (`CONFIG_RTC_CLK_SRC_EXT_CRYS` in `firmware/panel/sdkconfig.defaults`); a crystal that does not start leaves it on the internal RC oscillator |
| BAT1 | CR1220 coin-cell holder, "RTC BAT", on the ESP32-P4's VDD_BAT (pin 102); 3V3 charges it through D1 (B5819WS) with no series resistor; C41 1uF | not used. Waveshare: rechargeable 3 to 3.3V cells only. Whether a board ships with a cell is not known |

The ESP32-P4 can keep its RTC timer running on VDD_BAT, but only from deep
sleep: Espressif's battery backup guide for the ESP32-P4 (esp-iot-solution,
"ESP32-P4 Battery Backup Solution") switches the low-power domain to VBAT
in the sleep configuration, calls it a test scheme, and patches ESP-IDF to
do it. The panel loses its power without warning, from the link cable or
the switch, and never enters deep sleep. A cell in BAT1 therefore keeps no
time for the panel.

What the panel does instead
([Screens](Screens-setup.md#panel-time-zone-and-the-clock)):

- A power-on starts the system time at 1970-01-01 00:00:00 UTC. A software
  restart keeps it: ESP-IDF keeps the time in the RTC timer and two of its
  store registers, which only a power-on resets
  (`CONFIG_LIBC_TIME_SYSCALL_USE_RTC_HRT`, the default).
- The clock is as good as the RTC timer's slow clock. With the 32.768kHz
  crystal Y3 the drift is at most about 30ppm, measured over 65min. On the
  internal RC oscillator, the fallback, it is not a fixed figure: 584ppm
  over 2h04min in one run, under 15ppm over 1h51min in another. Drift
  accumulates only across a hardware reset; a software restart
  (`esp_restart`) re-anchors the clock to NTP time on the next join.
- Each join of the home network asks `pool.ntp.org` once
  (`components/wifi_access/wifi_ntp.c`, `shared/clock/wall_clock.c`).
  lwIP's random start-up delay is off (`CONFIG_LWIP_SNTP_STARTUP_DELAY=n`),
  so the request goes out at the join.
- FatFs stamps files from `time()` through `localtime_r()`
  (ESP-IDF `components/fatfs/diskio/diskio.c`, `get_fattime()`), so SETUP >
  PANEL's Time zone applies to the stamps. A year before 1980 is stamped
  as 1980. FAT keeps no zone: a stamp is the local time at the write, and
  a later zone change does not move it.
- If the network session ends while the request is pending, the radio stays on for it,
  30000ms from the request at most (`wall_ntp_holds()`, `wa_lingers()` in
  `shared/webaccess/wa_session.c`).
- The SNTP client runs in lwIP's task on core 0. The Wi-Fi worker task
  advances the request. The control task on core 1, which owns STOP and
  the heartbeat, reads no wall time and waits for none of it.

### The RTC slow clock

The RTC timer counts the 32.768kHz crystal Y3 on GPIO0 and GPIO1. No
other function of the panel firmware uses those two pins. ESP-IDF v6.1
starts the crystal and falls back to the internal RC oscillator (136kHz
nominal) when it does not start:

1. The bootloader enables the crystal early, so it starts while the
   application loads (`components/bootloader_support/src/bootloader_clock_init.c`,
   lines 75 to 84). On the ESP32-P4 the bootstrap cycles
   (`CONFIG_ESP_SYSTEM_RTC_EXT_XTAL_BOOTSTRAP_CYCLES`) do nothing:
   `rtc_clk_32k_bootstrap()` only enables the crystal
   (`components/esp_hw_support/port/esp32p4/rtc_clk.c`, lines 44 to 50).
2. The application's start-up counts 3000 crystal cycles against the
   40MHz main crystal (`CONFIG_RTC_CLK_CAL_CYCLES=3000`), about 92ms. A
   count that times out, or one more than 0.05% off 32.768kHz, returns 0
   (`components/esp_hw_support/port/esp32p4/rtc_time.c`, lines 177 to
   195).
3. A result of 0 triggers another attempt, up to 4 attempts in total. After the fourth, ESP-IDF
   logs `clk: 32 kHz clock not found, switching to internal 150 kHz
   oscillator`, switches the crystal off and runs the RC
   (`components/esp_system/port/soc/esp32p4/clk.c`, `select_rtc_slow_clk()`,
   lines 127 and 143 to 152). The panel starts on the RC. ESP-IDF's message
   says 150kHz; the ESP32-P4's RC is 136kHz nominal.
4. `CONFIG_RTC_CLK_CAL_CYCLES` stays above 0: at 0 the count is skipped
   and the crystal is selected unchecked (`clk.c`, line 143).

At each start the console names the slow clock and its calibrated
frequency (`log_clock_at_start()`, `firmware/panel/main/panel_settings.c`):

```text
I (...) clock: rtc slow clock 32k crystal, 32768.012Hz calibrated
W (...) clock: rtc slow clock internal RC, 136012.345Hz calibrated: the 32k crystal did not start
```

Estimated start-up times, calculated from the source code's cycle counts, not measured:

| Slow clock | Counts at start | Time |
| --- | --- | --- |
| Internal RC, `CONFIG_RTC_CLK_SRC_INT_RC` | 1024 cycles at 136kHz | about 8ms |
| Crystal that passes the first try | 3000 cycles at 32.768kHz, twice | about 183ms |
| Crystal that gives no clock | 4 tries to the time-out, then 3000 RC cycles | about 1.25s, if the time-out of 3000 x 4096 counts is in 40MHz cycles; ESP-IDF's sources do not name the unit |

An update from the panel writes an application slot and leaves the
bootloader as it was flashed. A bootloader built before this setting does
not enable the crystal early; the application's start-up enables it and
counts at once. Whether a crystal then passes within the 4 tries is not
measured. A USB flash of the whole image writes the bootloader too.

Current limitation: a crystal that stops after the start is not detected.
ESP-IDF v6.1 offers no XTAL32K watchdog on the ESP32-P4. The system time
continues from the main crystal (esp_timer), while the RTC timer stops.
The next software restart sets the clock back by the time the RTC timer lost.

## Commands

`./rc` is the one command for the daily work; `python rc` and `tools/rc` are the same:

```bash
./rc setup                          # the tools this machine lacks with the way to get them; --install gets some
./rc build iomcu iomcu-rbmod panel  # images, as CI builds them; the panel carries the IOmcu images in the tree
./rc test arming                    # the tests of the host suite and of the tools whose name matches; all without a pattern
./rc check --fast                   # CI's checks of every change
./rc check                          # the same and the host suite; for C code also sanitizers, analysers and 3 images
./rc check --changed                # every CI job the change concerns, web pages and all images included
./rc render overview --de           # draw a screen into docs/img/de/; English into docs/img/ without --de
./rc size                           # hold the built images and pages to their size limits
./rc release --check                # tools/release.py with the words behind it
./rc list                           # images, checks and tools
./rc help                           # this list; ./rc help check the options of a command
```

It needs Python 3.11 or newer and runs on Linux and in Git Bash on Windows. On
Windows it starts `idf.py` in `cmd.exe`, because ESP-IDF does not support the
shell of Git Bash. The builds of the images and of the host suite are measured on
Linux; on Windows they are not measured. `rc` reads the images, their options
and the checks from the files in `.github/workflows/`. `tools/checks.toml` adds
what they do not say: the paths a job concerns, its needs, its length, and the
reason when `rc` leaves it to CI. It takes ESP-IDF from `IDF_PATH` or from `~/esp/`, and the pico-sdk from
`PICO_SDK_PATH`. The image `panel` goes to `firmware/panel/build/` and every other
one to a folder of its own (`rc list images`), each with its own `sdkconfig`,
which `rc` makes again when `sdkconfig.defaults` is newer.

`rc check --changed` compares the tree with `--base` (`origin/main`). It starts
with the Doxygen check against the base and with cppcheck over the changed C files,
those of the tests included. The checks of every change follow, up to 8 at once.
A failure up to here ends the run. Then come the jobs the change concerns, from
the shortest to the longest. A job of 5min or more on CI's runner says so before
it starts. The images build in a folder of the run, and the panel carries the
IOmcu images built before it. The run of a web page uses its folder in the tree:
`npm ci` runs there when `package-lock.json` is newer than `node_modules/`. The end
of the output names what did not run and why.

`rc setup --install` shows each command before it runs it and calls neither
`sudo` nor `winget`. It gets the Python packages, Doxygen and cppcheck (Linux), the
pico-sdk and Chromium for Playwright. What is no Python package goes to
`~/.local/share/rcbench-tools`, or to the folder `RC_TOOLS` names; Chromium goes to
the folder Playwright uses.

The commands below are the single steps:

```bash
# host suite
cmake -S test/host -B test/host/build -DCMAKE_BUILD_TYPE=Debug
cmake --build test/host/build
ctest --test-dir test/host/build --output-on-failure
# With ESP-IDF v6.1 in IDF_PATH it has two suites more on the FatFs source of ESP-IDF,
# the power gone after each write: plane_store_fat, PLANE's RENAME and DELETE, and
# storage_mkfs_fat, the card's format. CMake says when they are left out. The CI job of
# the host suite has no ESP-IDF; panel.yml runs the two beside the default panel image.

# browser test of the Wi-Fi page's file manager (The file manager's browser
# test)
cmake --build test/host/build --target wa_page_dump
(cd test/web && npm ci && npx playwright install chromium \
  && WA_PAGE_DUMP=../host/build/wa_page_dump npm run e2e)

# panel
. $IDF_PATH/export.sh
idf.py -C firmware/panel set-target esp32p4
idf.py -C firmware/panel build
idf.py -C firmware/panel -p /dev/ttyACM0 flash monitor    # COMx on Windows

# panel showing the DSI host's colour bars for 3s at start-up, for a first
# look at a board
idf.py -C firmware/panel -B firmware/panel/build-bars -D RCBENCH_DISPLAY_BARS=ON build

# panel carrying the IOmcu images it offers over CAN, the module's and
# the rbmod carrier's; build both IOmcu images first
idf.py -C firmware/panel -D RCBENCH_IOMCU_BIN=$PWD/firmware/iomcu/build/rcbench-iomcu.bin \
    -D RCBENCH_IOMCU_RBMOD_BIN=$PWD/firmware/iomcu/build-rbmod/rcbench-iomcu-rbmod.bin build

# the wireless devices' images a panel sends over Bluetooth LE, the
# Dial's and five node builds' (power, balance, display, 1.85 round, 1.69),
# checked, and named as the release names them, for the SD card's BENCH/UPDATES
# (Screens: Device images)
python3 tools/c6_image.py device dial firmware/dial/build/rcbench-dial.bin
python3 tools/c6_image.py device node-pwr firmware/node/build-pwr/rcbench-node.bin
python3 tools/c6_image.py device node-bal firmware/node/build-bal/rcbench-node.bin
python3 tools/c6_image.py device node-display firmware/node/build-display/rcbench-node.bin
python3 tools/c6_image.py device node-ws185 firmware/node/build-ws185/rcbench-node.bin
python3 tools/c6_image.py device node-ws169 firmware/node/build-ws169/rcbench-node.bin
v=$(python3 tools/release.py version)   # the tree's version, shared/link/include/rcbench_version.h
cp firmware/dial/build/rcbench-dial.bin /media/sdcard/BENCH/UPDATES/rcbench-dial-$v.bin
cp firmware/node/build-pwr/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-pwr-$v.bin
cp firmware/node/build-bal/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-bal-$v.bin
cp firmware/node/build-display/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-display-$v.bin
cp firmware/node/build-ws185/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-ws185-$v.bin
cp firmware/node/build-ws169/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-ws169-$v.bin

# the node images, one build directory each (The sensor nodes, Building and
# flashing); the board and the image come from the sdkconfig files named in
# SDKCONFIG_DEFAULTS, the chip from IDF_TARGET (ESP32-C6 where it is not set)
cd firmware/node
idf.py -B build-pwr -D SDKCONFIG=build-pwr/sdkconfig build
idf.py -B build-bal -D SDKCONFIG=build-bal/sdkconfig \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.balance" build
idf.py -B build-display -D SDKCONFIG=build-display/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p" build
idf.py -B build-srv -D SDKCONFIG=build-srv/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p;sdkconfig.servo" build
idf.py -B build-ws185 -D SDKCONFIG=build-ws185/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws185" build
idf.py -B build-ws169 -D SDKCONFIG=build-ws169/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws169" build
cd ../..

# panel without the touch injector: every panel build, a release's too,
# looks once at start-up for one at 0x14 beside the glass
# (testbench/touch-injector), and RCBENCH_TOUCH_INJECTOR=OFF leaves that
# code out; the option defaults to ON
idf.py -C firmware/panel -B firmware/panel/build-noinject -D RCBENCH_TOUCH_INJECTOR=OFF build

# panel without the console's frame, stack and heap lines (Performance.md,
# On the board); the option RCBENCH_PERF_LOG defaults to ON, and the
# release workflow builds with it OFF; for a release's image with the lines,
# build without the flag
idf.py -C firmware/panel -B firmware/panel/build-noperf -D RCBENCH_PERF_LOG=OFF build

# panel, as one image at offset 0 (the ESP32-P4's bootloader sits at
# 0x2000 inside it); it erases the settings in nvs: the image fills
# 0xD000 to 0x12FFF (nvs, 24,576 bytes) with 0xFF. `idf.py flash` writes
# 0x2000, 0xC000, 0x14000 and 0x20000 only and keeps nvs.
idf.py -C firmware/panel merge-bin -o rcbench-panel-merged.bin
esptool.py -p /dev/ttyACM0 write_flash 0x0 \
    firmware/panel/build/rcbench-panel-merged.bin

# IOmcu
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S firmware/iomcu -B firmware/iomcu/build
cmake --build firmware/iomcu/build

# IOmcu for the rbmod carrier: files rcbench-iomcu-rbmod.*
cmake -S firmware/iomcu -B firmware/iomcu/build-rbmod -DIOMCU_BOARD=rbmod
cmake --build firmware/iomcu/build-rbmod

# IOmcu for the servo node(9x) (RP2354B, 2MB flash): files rcbench-iomcu-rsn9.*
cmake -S firmware/iomcu -B firmware/iomcu/build-rsn9 -DIOMCU_BOARD=rsn9
cmake --build firmware/iomcu/build-rsn9

# IOmcu, debug build that prints INA3221 CH1's 1ms samples
cmake -S firmware/iomcu -B firmware/iomcu/build-trace -DSENSE_TRACE=ON
cmake --build firmware/iomcu/build-trace

# IOmcu, bench build that reads and writes link pages from the USB console
# (The bench console, BenchConsole.md); not with SENSE_TRACE
cmake -S firmware/iomcu -B firmware/iomcu/build-console -DIOMCU_CONSOLE=ON
cmake --build firmware/iomcu/build-console

# rpbb converter firmware: rcbench-rpbb.uf2; console on UART0, 115200 baud
cmake -S firmware/rpbb -B firmware/rpbb/build
cmake --build firmware/rpbb/build
```

The IOmcu build produces three UF2 (USB Flashing Format) files:

| File | Holds | For |
| --- | --- | --- |
| `rcbench-iomcu-install.uf2` | the partition table at 0x0 and the image in slot A | a module without the table: the one USB load of [First run](FirstRun.md#the-iomcus-partition-table) |
| `rcbench-iomcu.uf2` | the image alone | a module with the table; the boot ROM writes it into the slot that is not running |
| `rcbench-iomcu-pt.uf2` | the partition table alone | `picotool` |

Copy one to the module's mass-storage drive while the module is held in
BOOTSEL. `rcbench-iomcu.bin` is the image the panel carries: the panel build
option `RCBENCH_IOMCU_BIN` takes its path, and the panel then offers it over
CAN ([Link](Link.md#firmware-update-over-the-link)). A panel built without
the option offers no IOmcu update.

`IOMCU_BOARD` chooses the board the image is for: `rp2350_can` (default),
the module wired by hand, or `rbmod`, the carrier whose pins are soldered
([Link: Boards with soldered pins](Link.md#boards-with-soldered-pins)). The
carrier's files are named `rcbench-iomcu-rbmod-install.uf2`,
`rcbench-iomcu-rbmod.uf2`, `rcbench-iomcu-rbmod-pt.uf2`,
`rcbench-iomcu-rbmod.bin` and `rcbench-iomcu-rbmod.elf`. The panel option
`RCBENCH_IOMCU_RBMOD_BIN` takes the carrier's `.bin`. The panel offers each
IOmcu the image for its reported board. It offers no update if it carries no
image for that board.

`IOMCU_BOARD=rsn9` builds board 4, the servo node(9x)'s RP2354B
([Link: The servo node(9x)](Link.md#the-servo-node9x)). It takes its own
board header, `firmware/iomcu/boards/rcbench_rsn9.h` (2MB flash in the
package, no PSRAM), and `firmware/iomcu/partitions-rsn9.json`: slots A and B
of 1012KiB each and the 8KiB store, inside the 2MB. Its files are named
`rcbench-iomcu-rsn9-install.uf2`, `rcbench-iomcu-rsn9.uf2`,
`rcbench-iomcu-rsn9-pt.uf2`, `rcbench-iomcu-rsn9.bin` and
`rcbench-iomcu-rsn9.elf`. No logic analyser image is built for it. A
release carries the five files as `rcbench-iomcu-rsn9-vX.Y.Z.zip`, signed
like the others, and the web flasher writes its install image
([flasher/README.md](../flasher/README.md)). With `-DIOMCU_CONSOLE=ON` the
files are named `rcbench-iomcu-rsn9-console.*`, and a release carries them
as `rcbench-iomcu-rsn9-console-vX.Y.Z.zip`
([The bench console](BenchConsole.md#bring-up-of-the-servo-node9x)).

`PICO_BOARD` defaults to `pimoroni_pico_plus2_rp2350`. The module used for
bring-up is a Waveshare RP2350-CAN (RP2350A, 4MB flash), which has no board
file in the SDK (software development kit); the default builds and runs on it.
Override with `-DPICO_BOARD=`. The IO board needs the RP2350B: its draft
pin map uses 44 and 32 of 48 GPIO (general-purpose input/output) on its two
IOmcu ([Pins](../hardware/docs/Pins.md)).

`tools/c6_image.py device ROLE IMAGE` checks a wireless device's image
before a release publishes it: an ESP-IDF application of the role's chip
(the Dial's ESP32-S3 for `dial`, ESP32-C6 for `node-pwr` and
`node-bal`, ESP32-S3 for `node-display`, `node-srv`, `node-ws185` and
`node-ws169`) and project
(`rcbench-dial`, `rcbench-node`), no larger than its slot (3,145,728 or
1,572,864 bytes), with its appended SHA-256 right and the version of the
tree and the role's update kind, read from the role record at byte 288 (`node-srv`: kind 0, and a missing record fails). It tells the node roles apart by the
balance node's console text and fails on a swapped pair. The panel image carries none of them: a device
step's hold downloads the file of the release the panel runs, or reads it
from the SD card's `BENCH/UPDATES`, and checks it again before it sends it
([Screens: Device images](Screens-setup.md#device-images)).

## Tools

| Tool | Purpose |
| --- | --- |
| `rc`, `tools/rc`, `tools/rc.py`, `tools/rc_ci.py`, `tools/rc_table.py`, `tools/rc_changed.py`, `tools/rc_setup.py`, `tools/checks.toml` | one command to build, test, check and render ([Commands](#commands)); `rc` at the root is a shell script and a Python program in one, `tools/rc` finds a Python, `rc.py` holds the commands, `rc_ci.py` reads the checks, the images and the tool releases from the workflows, `rc_table.py` reads `checks.toml` and holds it to them (`rc list --check`, which CI runs), `rc_changed.py` is `check --changed`, `rc_setup.py` is `setup` and `size`; `rc check` exits with 0 when everything ran and passed, 1 when a check failed, 2 when a tool is missing |
| `tools/coverage.py` | measures the host-suite line coverage of `shared/`, `protocols/` and the node and rpbb firmware files with a host test, enforces the floors (94% total, 85% per file), for `shared/safety`, `shared/outputs` and the files that read outside input (`security_parsers.py`) those of the branches as well (`BRANCH_FLOORS`, for each group and each file), and writes the whole percent in `README.md` and `README-de.md`; `--check` fails below a floor, when that figure is more than 1 percentage point from the measurement, and on a C file under `shared/` or a core file under `protocols/` that is not in the measurement or has no counters, and on a node or rpbb core firmware file that no suite compiles and `NO_HOST_TEST` does not name; `--table` writes the table per file, `--json` the raw numbers and `--from-json` reads them |
| `tools/mutate.py` | changes one line of `shared/` or of a core under `protocols/` at a time in a copy of the tree (a comparison flipped, a bound plus or minus 1, a stored assignment dropped), builds and runs the host suite and reports the changes the suite passes with; by default the lines changed since `origin/main`, at most 60 mutants and 2700s; CI runs it on a pull request and on a run started by hand on a branch other than `main`, and does not fail on a survivor |
| `tools/check_cmake_edges.py` | holds the modules the CMake files name (`REQUIRES`, `PRIV_REQUIRES`, `target_link_libraries()`, include folders and sources of another module) to the `#include` lines, for the ESP-IDF branch and the plain one apart; `--check` fails on an included module that is not named, on a named one nothing includes, and on one a public header includes and only `PRIV_REQUIRES` or `PRIVATE` names; `EXCEPTIONS` in the tool holds what stays, with the reason ([Layers](#layers)) |
| `tools/check_mutants.py` | counts the mutants `tools/mutate.py` makes of every `.c` and `.h` file under `shared/safety` and `shared/outputs`, as the weekly run in `mutation.yml` names them, reads the shards and the budget from that run's call, and derives the share one week reaches (the budget divided by 84s a mutant per shard; the mutants of `shared/safety` lead every shard); without an option it prints the counts; `--check` fails when `mutation.yml`, `STATUS.md`, `CONTRIBUTING.md`, `docs/Building.md` or `docs/Building-de.md` gives other shards, another budget or another reach, says more mutants than there are, or lacks one of the sentences, when a week does not reach every mutant of `shared/safety`, and when the turns do not reach those of `shared/outputs`; `--update` writes the shards, the budget and the reach |
| `tools/mutation_accepted.py` | compares the survivors of the weekly mutation run with `test/mutation_accepted.toml`: `--judge DIR --shards N` exits 1 on a new one in `shared/safety` or a missing shard, `--entries DIR` prints the new ones as entries, `--check` fails on an entry without a reason or whose line is not in the tree |
| `tools/check_sanitizers.py` | configures the sanitizer build and fails unless every compile command under `shared/`, `protocols/` and `test/host/` carries `-fsanitize=address,undefined`, `-fno-sanitize-recover=all` and `-fno-omit-frame-pointer`, and no other flag of that family |
| `tools/check_loop_waits.py` | reads the C files of `firmware/iomcu/src` and of every `shared/` and `protocols/` directory `firmware/iomcu/CMakeLists.txt` adds, `rp2350/` folders included, and fails on `tight_loop_contents()` inside a `while`, `do` or `for` loop, on a `while` or `for` loop with an empty body, on a loop that reads the microsecond clock (`time_us_32()`, `time_us_64()`, `get_absolute_time()`, `to_ms_since_boot()`, `to_us_since_boot()`), on a call of `busy_wait_*()` or `sleep_*()`, on a call of a function with `_blocking` in its name (`pio_sm_put_blocking()`, `spi_write_blocking()`, `spin_lock_blocking()`), and on a call of `printf()`, `vprintf()`, `puts()`, `fputs()` or `putchar()` or of a macro defined as one of them, in a place its allow list does not name by file, function, kind and, for a print, the start of its first literal, for a loop, its keyword and condition, for a blocking call, the start of the called function's name; the list names the main loop, core 1's code, the CAN controller's SPI transfers (15 bytes at 10MHz at most, 12us), the spin lock of the hand-overs between the two cores, the boot's waits (core 1's start, 100ms; the PD mini's switch-off, 3500ms; the CAN controller's reset, 11ms), the update restart's `can_drain()` (35,000us at most, arming held), a TONE rewire (5000us), the capture's stamped PWM write (5us), the receive settle of the Hitec and ESC wire drivers (64 FIFO reads), the bench console build's driver test, the trace build's stamps, the boot lines and the store's lines; an entry that matches nothing fails; the reading is textual, so a wait behind another macro and code in a header are not read; `--check` exits 1 on a finding |
| `tools/check_ram.py` | reads the ELF of each IOmcu image (a build directory's `rcbench-iomcu*.elf`, the logic analyser images included) and prints its SRAM figures: code and data, `.bss`, the DMA rings at the top of the SRAM, the margin from the end of `.bss` to the heap limit, and the step that 1 byte of code can move `.bss` by; fails when a margin is under 4,096 bytes, and when an `rsn` or `rsn9` image's margin less its step is ([Performance: IOmcu SRAM](Performance.md#iomcu-sram)); `--check` exits 1 on a failure, `--min-margin` sets the floor |
| `tools/check_protocols.py` | holds every module under `protocols/` to the rule that lets it be built in another pico-sdk project: a core file includes C standard headers and the core's own headers only, a file under `rp2350/` also the module's driver headers, its generated `.pio.h` and pico-sdk headers, a driver's header includes no pico-sdk header, every public header carries `extern "C"` and compiles by itself as C11 and as C++17 with `-Wall -Wextra -Werror`, every C file of a core compiles by itself as strict C11 with `-std=c11 -pedantic -Wall -Wextra -Werror` and calls no function but the module's own and the ones of C11 the tool lists, no core file defines a feature test macro such as `_GNU_SOURCE`, has a pragma other than `#pragma once` or a conditional on a macro other than `__cplusplus`, `__GNUC__` and the module's own, no module holds code in a `.C` or `.inc` file or a second `rp2350/` folder, no include of a module names a path with `..` or an absolute path or a macro, or has a token after its operand, no `#include_next` names a header other than a C standard header or, in a C file under `rp2350/`, a pico-sdk header, the name `__has_include` stands outside a literal only as the operand of `#ifdef`, `#ifndef`, `#elifdef` or `#elifndef`, or of a `defined` term on an `#if` or `#elif` line that holds nothing but such terms, white space, `(`, `)`, `!`, `&` and `|`, no line holds only `#`, read under the literal rules of ISO C, GNU C, C23 and C++ and, in a `.pio` file, in the C that pioasm writes into the generated header, no C file, header or C of a `.pio` file holds a trigraph (`??` followed by one of `= / ' ( ) ! < > -`), no file holds a NUL byte, the module has a `README.md` with an "Interface" heading, a heading with "Trademark" in it where it names a brand (matched anywhere in the file, in any case, also inside an identifier, file name, address or number, not next to a letter, so not in `KSTART` or `KstSession`), and the words "no pin driver" where it has no `rp2350/` folder and "no PIO program" where its `rp2350/` folder has no `.pio` file, its CMake files name no other module, a core that decodes a stream of bytes has the functions and the counter names of the others, every `_Static_assert` outside `protocols/` on a module's constants is listed by file and condition in the tool and still present, and the data folder `protocols/printers/` is no module and holds no C file, header, `.pio` file or `CMakeLists.txt` (CMake include directories and link targets are not checked, and a `__has_include` pasted together with `##` passes, and `""R"(` and `''R"(` are read as C reads them, a literal and a raw string, so an include that such a sequence hides in C and that C++11 or later reads, with `R` as a literal suffix, is not found); `--check` prints the broken rules only |
| `tools/check_same_text.py` | holds the set-up text the pin drivers of `kst`, `hitec`, `escwire` and `openyge` share to one text, because no module takes code from another: `--check` compares the blocks between the marks `/* same text: NAME */` and `/* end of same text: NAME */` word by word, without comments and with the module's prefix read as one name, and fails on a difference, a missing block and a block `BLOCKS` in the tool does not list |
| `tools/pio_budget.py` | reads the length of every PIO (programmable input/output) program from the `.pio` files under `protocols/` as pioasm 2.3.0 counts it, loads each board's programs into a model of the RP2350's 3 PIO blocks of 4 state machines and 32 instruction words and its 16 DMA (direct memory access) channels, placed as pico-sdk 2.3.0 places them, and prints per block the words used and free and the state machines used, and the DMA channels used, for every mix in a board's table: boards 1 and 2 in the firmware's boot order, and each logic analyser (LA) mode alone in their LA image, board 3, the servo node, with MIRROR and CAPTURE from `protocols/passthru` pinned to PIO0; for board 3 it also runs every order of up to 9 plain DShot, bidirectional DShot and PPM (pulse-position modulation) slots with each programming session and holds the capture ring's event rate against the 42ms flash window; it exits 1 when a mix a table allows does not fit or a mix it refuses fits; `--check` prints the failures only |
| `tools/security_parsers.py` | lists the modules under `shared/` and `protocols/` whose public headers declare a `parse`, `decode`, `unpack`, `_rx`, `_feed`, `_write`, `_read`, `_done` or `_utf8_next` function, plus the forced modules in the tool, which take outside input under other names, each with a reason (`shared/settings`, `shared/touch`); `--check` fails when the parser table in `SECURITY.md` and that list differ, or when a forced entry names a module that does not exist or that the name rule finds, a module being excused only by an entry with a reason in the tool |
| `tools/check_docs.py` | holds the pages to the tree: links and anchors resolve, every image is used, the sidebar is complete, every page has a German counterpart, every suite `STATUS.md` names is built by CMake, `STATUS.md` has at most 4,000 words, the list of suites in `test/host/CMakeLists.txt` is one name a line and sorted, a count given as "more than N" (suites, screenshots, views, texts) is below the tree's (`--figures` prints them), every view has a screenshot in both languages, the stick programming pages' red light table matches `esc_stick_reason_is_fault()`, the tree above lists every module under `shared/` and `protocols/`, `README.md` and `README-de.md` have a table row for every top-level folder git tracks, a table cell of `docs/Link.md` and `docs/Link-de.md` has at most 600 characters, the C sources of `shared/`, `protocols/`, `firmware/` and `test/` and the scripts of `tools/` and `test/tools/` carry an SPDX (Software Package Data Exchange) line, the protocol version, the heartbeat and link timings, the heartbeat and CAN pins, the coverage floors and the stack margin a page states are the constants in the headers and tools (`FACTS` in the tool lists each sentence), a table row that names a C constant gives its value, [Performance](Performance.md) has the ceilings of `CEILINGS` in `tools/frame_cost.py`, which a step of `ci.yml` runs with `--check`, the pin counts in `hardware/docs/Pins.md` match `hardware/docs/ioboard-pinmap-draft.json`, a German page of `docs/`, `README-de.md` or the web help quotes in backticks the German the screen shows: interface strings and formats, setting labels, help, options and categories, and the servo test's words |
| `tools/wiki_links.py` | rewrites the links of a copy of `docs/` for the wiki, where pages are addressed by title: `Page.md` becomes `Page`, a target above `docs/` a repository URL (`blob`, `tree`, `raw` for an image); compares each page with its rewrite through markdown-it-py 3.0.0 and exits 1 on any other difference, with page and line; `--stamp` then writes the line under each title that names the version of the tree, read from `rcbench_version.h`, which `tools/release.py bump` sets; `--check` changes nothing; `--verify` fails on a converted page whose links a wiki cannot open |
| `tools/printer_files.py` (with `printer_spec.py`, `printer_steps.py`) | reads label printer files as `prn_parse()` does (`protocols/printers/README.md`); `--check FILE...` fails on a file the reader refuses, with its code E01 to E30 and line, and on a file without `licence MIT`, the line `# SPDX-License-Identifier: MIT` or a `source`; CI runs it on `protocols/printers/*.prn`; `--dump FILE...` prints one line a file of what the reader took, which `test/host/prn_parity.py` compares with `prn_parse_dump` on 3,000 changed files |
| `tools/check_formats.py` | compiles `shared/` with every `TR()` lookup and report word replaced by its English literal, under `-Wformat=2 -Wformat-nonliteral -Wformat-signedness`, and fails on any warning: each English format against the arguments of its call ([Language](Language.md)) |
| `tools/check_literals.py` | reads the C literals of the SERVO NODE screens, the YGE programmer's values and the nodes' own screens; `--check` fails on a word in capitals that does not come from a text table, but for the terms it lists as English in both languages, on a listed term that no file draws, on ARM, DISARM, ARMED, ARMING or SAFE in a literal of any file that draws, and on a pair of English and German in any C source outside the tables |
| `tools/check_web_texts.py` | reads the sources and the `index.html` of the configurator, the flasher, the log viewer and the inlay creator; `--check` fails on a text that stands in one language, and on a choice by the language outside the page's table |
| `tools/gen_panel_words.py`, `tools/panel_words_literal.tsv` | generates `configurator/core/panel_words.ts` and `flasher/src/panel_words.ts`, the words of the panel these pages quote, from the text table at the tag of the release each describes; `--check` fails when a file differs, when a quoted ID is missing at the tag and when a word of the panel in capitals stands as a literal without a row in the list; it lists the words the next release changes. Without the tag it checks the IDs only, with `--strict` it fails |
| `tools/check_changelog.py`, `tools/changelog_changed.txt` | holds `CHANGELOG.md` to what `merge=union` in `.gitattributes` can break: `--check` fails when a released section differs from the one at its tag and from the digest `changelog_changed.txt` pins with a reason, and when two unreleased entries have the same first 60 characters or share 65% of their words; a section without its tag in the clone is named and not compared; `--fetch` gets the missing tags, `--pin VERSION REASON` accepts a corrected section |
| `tools/check_units.py` | holds a number and its unit to no space between (`40s`, `6.00V`, `%ums`, a cell count `6S`) in the docs, the interface's texts and reports (`ui_text.def` and the string literals of `shared/ui/` and the report writers) and the code's comments; `--check` fails on a number, a space and a unit symbol, on a unit in capitals after a number in the texts the panel shows (`500MS`, `50 HZ`; S alone is the cell count) and on an entry of `tools/check_units_allow.txt` that matches nothing, `--fix` removes the space; log and console lines, CSV headers, data files other than the ESC profiles' panel texts and released CHANGELOG sections are not covered |
| `tools/check_twins.py` | compares each English page with its German twin by structure: `docs/X.md` with `docs/X-de.md`, `README.md` with `README-de.md`, `help/content/en/X.md` with `help/content/de/X.md`; `--check` fails on a heading level that differs in the sequence of headings and on a table under a heading whose number of rows differs; text inside a fenced code block is skipped; words, numbers, images and links are not compared |
| `tools/texts.py`, `tools/text_preview.py` | find, show, preview and check a text of the interface ([Interface language](Language.md#adding-a-text)); `text_preview.py` finds the views that draw it: on the panel by the trace of `render_ui.py`, on the Dial and the nodes by the pictures that differ when its letters do |
| `tools/textdb.py` | the one reader of the texts in English and German for the Python tools: the tables `ui_text.def` and `node_text.def`, the ESC profiles, the sources of the web pages and `shared/text/glossary.tsv`; an entry of the table in an unknown form is an error with its line, and a table without a text is one too |
| `tools/gen_status_suites.py` | prints the host suites, one line a suite of `test/host/CMakeLists.txt`, with the `@brief` of each test file; `--check` fails when a suite has no file or no brief |
| `tools/gen_glossary.py` | writes the glossary's table of `docs/Language.md` and `docs/Language-de.md` from `shared/text/glossary.tsv`; `--check` fails when a page differs |
| `tools/check_texts.py` | finds the words `shared/text/glossary.tsv` forbids in the texts `textdb.py` reads and in the prose of the Markdown pages; `--check` fails when a file holds more uses of a term than `tools/check_texts_baseline.txt` counts, or when a text of the two tables refuses something, names no action and does not stand in `tools/check_texts_refusals.txt` (`tools/refusal_texts.py`), or when a buffer of the C code is shorter than a text formatted into it, in either language (`tools/text_buffers.py`), or when a device's name is written otherwise than in the glossary (`tools/device_names.py`), or when an error text has more words than its limit (`tools/text_length.py`), or when a German text gives RCbench another gender than the feminine (`tools/rcbench_gender.py`), or when SICHER stands in an entry not named for it, or a text says "Halte EIN" (`tools/state_words.py`); `--list TERM` names every use, `--update` lowers the counts, `--update PATH` or `--update TERM` writes the present ones; the console, log lines and CSV headers are not covered |
| `tools/merge_texts.py`, `tools/old_texts.py`, `tools/c_tables.py` | move the interface's words from the per-file form (English in `ui_text.def` and the schema, German in `ui_text_de.c`) into the one table, `shared/text/include/ui_text.def`; `merge BASE THEIRS` carries the text changes of a branch still in the per-file form into the table during a merge ([Interface language](Language.md#adding-a-text)) |
| `tools/gen_font.py` | regenerates the eight embedded fonts from DejaVu Sans Mono, the six text faces with the German letters; `--check` fails if the committed tables differ |
| `tools/render_ui.py` | renders every screen to PNG (Portable Network Graphics) with the code the panel runs, in English into `docs/img/` and in German into `docs/img/de/`; `--check` compares with the committed images; `--fit` fails when a string overflows where it is drawn, in either language, except the English overflows the tool lists as known ([Language](Language.md)) |
| `tools/check_palette.py`, `tools/ui_contrast.py`, `tools/check_shapes.py` | the colours of both themes (`shared/theme/ui_theme.c`): `check_palette.py` measures the contrast of every ink on its grounds and the distance of the quantities and of the files LOGS compares, for normal and colour-blind eyes, checks that a fill's word has the better of the two inks at 20, 50 and 100% BRIGHTNESS, and finds a colour written in a screen of the panel, a node or a dial; `ui_contrast.py` draws every view in both themes and measures every word on what is under it. `--check` fails under a limit (4.5 to 1, 7 to 1 for the light theme's text, labels and notes). `check_shapes.py` holds the screens to the shapes of `ui_shapes.c`, a cut card and a round key: `--check` fails on a file of `shared/ui` that draws a round or a cut corner itself and is not in the tool's list, or draws another number of them |
| `tools/frame_cost.py` | measures L2 cache-line fills per frame under cachegrind with the ESP32-P4's L1 and L2 caches at 1024 x 600px; `--check`, which CI runs, measures every mode once, fails when a mode exceeds its ceiling (`CEILINGS` in the tool), and does what `--check-doc` does; `--max-lines N` fails when a mode named on the command line exceeds N; `--check-doc` holds the block in [Performance](Performance.md) to the measurement, to a tolerance of 3%, with a minimum allowance of 500 fills, and the table of the board's probe row to `PROBE_CLEAR_US`; `--update-doc` writes the block |
| `tools/stack_check.py` | reads every panel task's deepest call chain out of the built ELF (Executable and Linkable Format) file and fails when one exceeds its stack less 1024 bytes; decodes the ESP32-P4's RISC-V code with `tools/stack_riscv.py` and stops on an ELF of another machine; CI runs it after both panel builds; takes the build directory, default `firmware/panel/build`; `-v` prints each deepest chain and every call it cannot follow; `--check-doc` holds the task table in [Performance](Performance.md#stacks) to the build; `--iomcu` reads the IOmcu image instead and fails when a core's deepest chain, one interrupt and 256 bytes exceed its stack; with `--check-doc` it holds core 0's row of the IOmcu table, the count of calls through a register reachable from `main` in both Performance pages and core 0's sentence in `testbench/OPEN.md`; the ELF reader and the call graph are in `tools/stack_elf.py`, the IOmcu's half in `tools/stack_iomcu.py` |
| `tools/check_panel_console.py` | reads a panel ELF file for the console relay's symbols and its link line: `off ELF` fails when the image holds any of them, `on ELF` fails when it lacks one. CI and the release workflow hold every released build to `off` |
| `tools/check_perf_log.py` | reads a panel ELF file for the start-up probe's text, the stack scan's text and the `scan_stacks` symbol: `off ELF` fails when the image holds any of them, `on ELF` fails when it lacks any; `ci.yml` runs both on its two panel builds and `release.yml` runs `off` on the release image, so a release build that omits `-D RCBENCH_PERF_LOG=OFF` fails |
| `tools/image_facts.py` | reads from each node and Dial build the facts a device in the field depends on: project, chip, update kind, partition table, USB console commands, and which NVS (non-volatile storage) namespaces and keys, UUIDs (universally unique identifiers) and name patterns the image holds; `--check NAME=BUILD ...` fails on a fact that differs from `tools/image_facts.json`, `--update NAME=BUILD ...` writes the baseline after a deliberate change; node.yml and dial.yml run the check on every build; the baseline holds `node-pwr`, `node-bal`, `node-display`, `node-srv`, `node-ws185`, `node-ws169`, `dial`, `dial-hooks` and `dial-k518` ([The node core](Nodes-core.md#tests-and-baselines)) |
| `tools/image_slot.py` | reads the partition table of a panel build and fails when the image is larger than the smaller of the two OTA (over-the-air) application slots, when the table has fewer than two such slots, or when they differ in size; prints the room left; takes the build directory, default `firmware/panel/build` |
| `tools/psram_bss.py` | reads the linker map of a panel build and fails when a line in the entries of a mapping in `firmware/panel/main/psram_bss.lf` is not `<object> (rcbench_extram_bss)`, when an object that the fragment maps to PSRAM (pseudo-static random-access memory) holds no .bss in `.ext_ram.bss` or keeps any .bss in internal RAM; prints the bytes moved; `--list N` also lists every object with more than N bytes of .bss in internal RAM; takes the build directory, default `firmware/panel/build` |
| `tools/check_sizes.py` | counts the code lines of every file git tracks (a code line is not blank and not comment-only: comments and Doxygen blocks in C, C++, headers, TypeScript and JavaScript, and `#` comments and docstrings in Python, are left out; other file kinds count their non-blank lines) and holds the files over 1,000 code lines to `tools/check_sizes.txt`, which gives each one's reason to stay whole and, for some, a code-line count with a tolerance; `--check` fails on a file over 1,000 code lines that the list does not name, a listed file at or under 1,000 code lines, a count outside its tolerance and an exclusion that covers nothing; a file whose head names the `tools/gen_*.py` that generates it, when CI runs that generator with `--check`, is not listed |
| `tools/sense_trace.py` | reads a captured console of an IOmcu built with `-DSENSE_TRACE=ON`: reads each line against the line format and each trace of INA3221 CH1's 1ms samples against its end line, writes one CSV (comma-separated values) file per trace, and replays every move through `shared/servo/servo_move.c` with the filter at 1, 4 and 8 samples and the band at 0.02, 0.05 and 0.10A; `--servo-csv` adds the arrival less the AS5600's travel time, `--loaded-channel` names the output channels with a servo connected and leaves the commands of the others out ([First run](FirstRun.md#89-ch1s-1ms-samples-on-the-console)) |
| `tools/bus_capture.py` | turns a logic analyser's CSV (comma-separated values) export of a telemetry wire into a test file under `test/host/fixtures/`: one line a character with its start in us, its value and a mark for a wrong parity or stop bit; `--bus` names the line format (`sport`, `hott`, `jeti`, `exbus`, `sbus2`), `--sensor` ends the file's name, `--column` picks the channel; it prints the longest gap inside a burst and the shortest between two |
| `tools/pinmap_check.py` | checks the IO board's draft pin map, `hardware/docs/ioboard-pinmap-draft.json`, against the pin functions in the pico-sdk's `io_bank0.h`; needs a pico-sdk checkout |
| `tools/gen_board_drawing.py`, `tools/gen_esc_profiles.py` | generate the checked-in board drawings and ESC profile tables from their JSON sources (the board drawing from the configurator's `configurator/drawings/panel.json`); `--check` fails if the committed tables differ |
| `tools/check_prose.py` | holds the Markdown pages to the writing rules, each a rule name in the output (`dash`, `marketing`, `narrator-en`, `history-en`, `exclamation`, `emoji`, `stale-esp32s3`, `stale-simulation`, `stale-coprocessor`, `stale-usable` and the German `narrator-de`, `history-de` and `thousands-de`); reads the READMEs, `STATUS.md`, `SECURITY.md`, `CONTRIBUTING.md` and the pages under `docs/`, `help/content/`, `testbench/` and `hardware/`; each exception is an entry of `tools/check_prose_allow.txt` with its reason; `--check` fails on a hit and on an entry that matches nothing; `--long` also lists sentences of more than 40 words |
| `tools/check_sdkconfig.py` | compares an ESP-IDF `sdkconfig` with the `sdkconfig.defaults` it is built from, by default `firmware/panel/sdkconfig`, or with the list a build names in `SDKCONFIG_DEFAULTS` (`--defaults`, once for each file; `node.yml` checks the six node builds this way), and fails on a setting of the defaults that it holds at another value or not at all; a local `sdkconfig` takes precedence over the defaults in a build, so a local build that keeps an old one is not CI's build |
| `tools/check_wifi_secrets.py` | fails on a use of the HOTSPOT PASSWORD or ACCESS CODE names in a source of `firmware/panel/` or `shared/` that is not on the tool's list, and on a log or console call whose arguments name one |
| `tools/gen_cats.py` | generates the cat drawings of the panel's screens as run-length encoded tables; `--check` fails if the committed files differ, `--preview DIR` writes each pose as a PNG; needs Pillow 12.3.0, the version CI pins |
| `tools/gen_scanner_codes.py` | writes `shared/scanner/scanner_codes.c`, the QR scanner's "Serial Output" setup code as a 21 x 21 module matrix, and checks it as a QR code: finder and timing patterns, the dark module, the format bits, the Reed-Solomon check; `--check` fails if the committed file differs or a check fails, `--from-png IMAGE` prints an image's matrix (needs Pillow) |
| `tools/gen_log_presets.py` | generates `viewer/src/gen/tables.ts`, the browser log viewer's presets, word lists, ceilings, kind texts, marker words and comparison colours, from the C tables of `shared/logfile`, `ui_text.def` and `shared/theme/ui_theme.c`; `--check` fails if the committed file differs. The host test `log_figures` holds `viewer/test/reader-figures.json`, the C reader's figures of `test/host/fixtures` and `viewer/test/cases`, to the C reader; the viewer's unit tests hold its reader to that file ([viewer/README.md](../viewer/README.md)). The host test `cursor_figures` holds `viewer/test/cursor-figures.json`, the figures between LOGS' two cursors of 16 files, to `shared/logfile/log_meas.c`; `cursor_figures --write` with that path rewrites it |
| `tools/gen_plane_tables.py` | generates `viewer/src/gen/plane_tables.ts` and `plane_words.ts`, what the browser log viewer knows of a [plane](Planes.md): the positions, the counts of a type, the files' heads and words, the reasons by number and the words of SUMMARY, from `shared/plane`, `shared/ui/plane/plane_batch_why.c` and `ui_text.def`; `--check` fails if a committed file differs. The host test `plane_web` holds `viewer/test/plane-sums.json`, 51 batches with the panel's summary and 59 files with one change each, to the C code; the viewer's unit tests hold `viewer/src/plane` to that file |
| `tools/inlay_catalogue.py` | generates `inlay/src/catalogue.json`, the inlay creator's elements (names, source files, height and the top-down outline with 0.5mm clearance), from the STL and STEP models of `hardware/mechanical/models`; `--check` fails if the committed file differs ([inlay/README.md](../inlay/README.md)) |
| `tools/inlay_assembly_stl.py` | writes `hardware/mechanical/models/casing/rcbench_case_assembly.stl` with Open CASCADE: the assembly `rcbench_case.step` with the M16 emergency stop of `estop_m16_assembly.step` in its bore, meshed with 0.1mm linear deflection; `--check` compares the committed file with the STEP files (box within 0.1mm, silhouette area within 0.5%) |
| `tools/inlay_step_check.py` | reads a STEP file of the inlay creator with Open CASCADE (the `cadquery-ocp` package) and checks one valid closed solid, its face count and its volume; `--designs inlay/test/ocp-designs.txt` exports and checks each design of the file |
| `tools/gen_web_blob.py` | generates `shared/webaccess/wa_web_blob.c` from the files under `shared/webaccess/web/`; `--check` fails if the committed file differs, `--sizes` prints the bytes of each file as served |
| `tools/check_comment_only.py` | proves that a change between two commits touches comments and docstrings only, by comparing the C token streams and the Python syntax trees: `tools/check_comment_only.py BASE [HEAD]` |
| `tools/ui_sources.py` | the C sources that `render_ui.py` and `frame_cost.py` compile: `shared/ui` and the modules the screens use whole from their `CMakeLists.txt`, less `EXCLUDED`, and single files of the other modules; data only |
| `tools/lib/` | what several tools share and no command: `git.py` runs git, gives its output, and lists the tracked files (`tracked()`) for every check that reads the tree; `test_lib_git.py` fails on a tool that lists them with a call of its own or defines a `git()` of its own; the other functions give git's output with a tool's own error, run git where its exit code is an answer, and give a command's output, its output tail or a run with a time limit (`proc.py`) |
| `tools/module_sources.py` | reads the C files of each module under `shared/` and `protocols/` from its CMake files, for `coverage.py`, `ui_sources.py`, `check_holds.py` and `stack_check.py`; `--check` fails on a C file at any depth that no CMake file of its module names, on a name without a file, on a file named twice in one list, on two C files of one name and on a C file of `shared/` no firmware reaches ([A new C file](#a-new-c-file)) |
| `tools/move_files.py` | moves files to other folders by a table (old path, TAB, new path) and rewrites every place that names them ([Moving files](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#moving-files)); `--check BASE` proves that the working tree is `BASE` moved and that no code token changed, `--left` lists what is by hand, `--objects` compares the objects of two builds |
| `tools/check_layers.py`, `tools/layers.txt` | holds the includes between the modules of `shared/`, `protocols/`, `firmware/`, the touch injector and the web pages to the list of levels in `layers.txt`; `--check` fails on an upward or sideways include, a cycle, a use the list does not name or no include needs, a private header outside its module and a stale table; `--update` writes the tables of `docs/Building*.md` ([Layers](#layers)) |
| `tools/check_prefixes.py`, `tools/prefixes.txt` | holds the first word of file and function names to one table: for each folder of `shared/`, `protocols/` and `firmware/` the words its C files and headers begin with, and for each short form of at most 5 characters that begins a function and is no word of a file name (`nsp_`) the header that declares it; `--check` fails on a name the table lacks and on an entry no name uses. A function whose first word is a word of a file name is not held to that file |
| `tools/check_link_pages.py` | holds the headers of the link's pages apart: `--check` fails on a C file that uses a name of `link_pages_*.h`, `link_page_ids.h` or `link_version.h` without including that header, on an include of one without a use, on `link_pages.h`, on a name two of them define and on a header over 200 code lines; `--write` corrects the include lines ([The headers of the pages](Link.md#the-headers-of-the-pages)) |
| `tools/check_screens.py` | holds the screens of `shared/ui` to their own files; `--check` fails on a screen's table (`ui_screen_t`) without `.invalidate`, on a press of `ui_press.h` that no `.leave` drops, on an include of a screen's header from another folder or another screen's file that `OPEN` in the tool does not name with its reason, on an entry of that list no include needs, and on two headers of one name under `shared/` |
| `tools/install_arm_toolchain.sh` | installs the Ubuntu packages of the IOmcu build, keeping the `.deb` files in a directory a CI cache saves: `cache-keys` or `install ARCHIVE_DIR` |
| `tools/jlc_stock.py` | reads the stock of every part in `hardware/docs/Parts.md` from JLCPCB's and Digi-Key's interfaces; `--check N` exits 1 on a failing part for a build of N boards |
| `tools/ci_gate.py` | takes the result of the CI runs on a commit: goes on at once when one passed, waits up to 5400s while one is under way, fails at the second look, 30s after the first, when each one failed or none exists; run by `release.yml` and by a manual run of `docs.yml` before anything is published |
| `tools/wiki_order.py` | says whether a commit is older than the one the wiki holds, from the commit history in a clone without trees (`git merge-base --is-ancestor`); prints `state=ahead`, `identical`, `diverged` or `behind`, and exits 2 when a commit is not in the history; run by `docs.yml`, which publishes in every state but `behind` |
| `tools/ci_changes.py` | decides which firmware images the CI run of a pull request builds; `--join` is the step of the required checks that accepts a skipped image job only on that decision; `--covers AREA BUILD_DIR` holds a build's compile commands to the folders the decision uses; `--check`, which CI runs, fails on a source of an image with an `#include` that has `../` |
| `tools/ci_shards.py` | the C files clang-tidy and cppcheck read in CI and their shards: `files ANALYSER --shard I/N`, `options` (cppcheck's options), `pack` (the records of a cppcheck shard); `--check`, which CI runs, fails unless every C file is in exactly one shard of each |
| `tools/suite_shards.py` | `run BUILD --shard I/N` builds the programs that a part of the host suite needs and runs that part, `list` prints it; reads the tests and their programs from the build folder CMake configured with Ninja, keeps tests that hand files to each other in one part, and stops when CTest would run another set |
| `tools/release.py`, `tools/release_texts.tsv` | `bump X.Y.Z[-rcN]` moves the version of the tree, `pages X.Y.Z[-rcN]` moves the web pages to a published release, `size` writes the size of the built release image of the panel into Performance, `version` prints the tree's version; `--check` fails when a text of the docs names another version than `rcbench_version.h` ([Cutting a release](#cutting-a-release)) |
| `tools/release_kind.py` | reads a release tag and prints its kind, `testing` for a release candidate (`-rcN`) or an odd minor number and `stable` for an even one, with the `prerelease` and `latest` flags `release.yml` publishes by; with the tags of the full releases on GitHub after it, `latest` is `false` for a stable tag older than one of them; exits 1 on a tag out of form ([Releases](#releases)) |
| `tools/doc_check.py`, `Doxyfile` | runs Doxygen 1.18.0 with the `Doxyfile` over the C of `shared/`, `protocols/`, `firmware/panel/`, `firmware/iomcu/`, `firmware/dial/`, `firmware/node/`, `firmware/devota/`, `firmware/nodecore/` and `testbench/touch-injector/core/`, without the generated tables, and compares its warnings, as file, message and the text of the line they name, without the line number, with `tools/doc_check_baseline.txt`; adds a warning for a C file without a `@file` block or without its `@brief`, and those of `tools/doc_forms.py`: text behind `@file` in any C file, a `@return` that names no value (`true then`, `it`) and a `@param` whose unit its text does not name (`now_ms The clock.`); `tools/doc_forms.py --write` takes the text behind `@file` out; `--check` fails on a warning not in the baseline and on a baseline line the tree does not produce, and with `--base REF` on any warning in a C file added since the merge base with `REF`, on a changed line or its comment block, for a missing `@file` block in a changed file, and on a comment block without `@brief` that the change adds or edits; a renamed file counts as new; `--update` rewrites the baseline. It also counts, with `tools/doc_gaps.py`, static helpers without `@param` or `@return`, comment blocks without `@brief` and enumerators without a text, and the limits of `tools/doc_forms.py`: a `@brief` of more than 40 words (`long_brief`), a `@param` whose text names only a type or says "the value" (`type_param`) and a trailing `/**< */` comment whose text stands more than 3 times in a file (`same_field`); it fails on a file with more of them than `tools/doc_gaps_baseline.txt` holds; `--update` only lowers those counts, `--update FILE` writes a file's, `--update --take KIND` takes every gap of a kind new to the limits. `tools/doc_gaps_names.txt` lists the enumerators whose name says it all, with the reason. The HTML in `build/doxygen/html/` is the [C API (application programming interface) reference](https://subtilitas.github.io/rcbench/api/) |
| `tools/check_file_comments.py` | `--check` fails on a TypeScript or JavaScript file of the web apps (`configurator/`, `flasher/`, `viewer/`, `inlay/`, `web/`) that opens with no comment of 3 words or more, on an export outside `test/` and `e2e/` with no `/** */` block that says more than its name, on a `test/host/` C or C++ file that does not open with a `/** */` block holding `@file` and a `@brief`, and on a shell script, CMake file or workflow whose first comment (after the shebang, the licence line and `name:`) is missing; it also fails on a comment or docstring of C, C++ and Python (`firmware/`, `shared/`, `protocols/`, `test/`, `testbench/`, `tools/`) that holds the number of a pull request or an issue (`PR 12`, `(#345)`), `previously`, `formerly`, `we`, `our` or a `used to` that tells what a thing did before; a word in quotation marks or backticks is a mention and passes |
| `tools/check_comment_refs.py` | `--check` fails on a comment of the tracked sources (C, headers, PIO, Python, shell, YAML, CMake, TypeScript, JavaScript) that names a test (`test_<name>`), a call (`name()`), a type (`name_t`), a macro, variable or function without brackets (`PDMINI_READ_STATE`, `press_pane`) or a file that the tree does not have: a test is a file stem or an identifier of the code; a call, type or name is judged in C under `shared/`, `protocols/`, `firmware/`, `testbench/` and `test/host/` when its prefix starts at least 3 definitions of the tree; a file with a path when its first folder is one of the tree (a module's `include/` folder may be left out), a file without one when it starts with such a prefix; a paragraph of a comment that names an SDK may name its symbols and files; placeholders (`x.h`, `BRAND_panel.c`) and the file names in `test/tools/` are left alone; a name may be short by whole segments of an identifier; `tools/check_comment_refs_allow.txt` holds the names of chips, schematics and SDKs with their reasons, and a line no comment needs fails |
| `tools/check_stamps.py` | `--check` fails on a clock minus an `atomic_load()` in one expression in the C sources under `shared/`, `protocols/`, `firmware/` and `testbench/`: a stamp another task writes between the two reads is 1ms ahead, and the unsigned age reads as 49.7 days. The stamp is loaded first, then the clock is read. A stamp handed over under a lock, in a structure or to a function is not seen |
| `tools/check_api_modules.py`, `tools/doxygen/` | `modules_shared.dox`, `modules_protocols.dox` and `modules_firmware.dox` hold one `@dir` page for each module folder of the Doxygen input, `mainpage.dox` the levels and the module tables; `--check` fails on a module with no page, a page for no module, a page with no `@brief` and a generated line in a file; `--filter FILE`, which the `Doxyfile` names, adds the `Level`, `Entry points`, `Uses`, `Used by` and `Documentation` lines, the tables and the groups while Doxygen reads, from the `#include` lines, `tools/layers.txt`, the READMEs and the briefs; `--update` takes generated lines out of the files; `layout.xml` puts a module's text above its files and `reference.css` fits the pages to a phone |
| `tools/flash_manifest.py` | picks the releases the web flasher offers (the 6 newest and the newest stable one) and writes its `fw/` folder from their downloaded assets: per release a `manifest.json` with board, chip, file, size, SHA-256 and offset of each image, the images, and an index; holds every asset to `SHA256SUMS` and every ESP-IDF image to its chip, and every RP2350 install image and its board's partition table to the board's flash (4MB, 2MB on the servo node(9x)) ([flasher/README.md](../flasher/README.md)) |
| `tools/gen_web_tokens.py` | writes the colours of the web pages from `shared/theme/ui_theme.c`: `web/shared/tokens.css`, the tokens in `help/site/help.css` and `privacy/index.html`, and the sign `rc` as the icon of every page and of the panel's Wi-Fi page. `--check` fails when a file differs and when a pair of colours is under its contrast (7 to 1 for the light theme's text, 4.5 to 1 for every other word, 3 to 1 for a border) |
| `tools/web_nav.py` | holds the list of the project's web pages (configurator, the panel in the browser, web flasher, log viewer, inlay creator, panel help, models from users, "What belongs to the bench") and writes it, with its rules, between two marks into the `index.html` and `src/style.css` of the four tools, into `web/panel-sim/index.html` and into `help/site/help.css`; `tools/help_site.py` and `tools/contributions_site.py` take the list from it; `--check` fails when a block differs |
| `tools/contributions_site.py` | builds the page of the models from users from `contributions/models.json` (title, by whom, original, licence, files, pictures, texts in both languages) into `build/contributions/`; a missing file, language, author or list of changes stops it; `--check` writes nothing |
| `tools/problems.py` | writes `docs/Problems.md`, `docs/Problems-de.md`, the web help's pages `help/content/en/problems.md` and `help/content/de/problems.md` and `help/problems.json` and the panel's table of problem numbers, `shared/text/include/ui_problems.def`, from the folder `help/problems/`, which holds every problem once in English and German; `--check` fails when a file differs, when a text ID of a problem is not in the text tables or its prose does not quote the text word for word, when English and German differ in the number of steps or the shape of a table, when a problem has no number or shares one, and when a link goes nowhere; `--coverage` lists the alerts, bus-fault texts and refusals of the text table that no problem names |
| `tools/pages_changes.py` | decides whether a pull request's run of `pages.yml` has any web work, and whether a run is a full one, with the configurator's tests and browser tests, or builds the configurator page, the help and the API reference only: full when a changed path is under `configurator/`, `flasher/`, `viewer/`, `help/` or `docs/img/`, or is `pages.yml`, `rcbench_version.h`, `ui_screen.h`, `tools/help_site.py`, `tools/render_ui.py`, `tools/flash_manifest.py` or its test, or a file the configurator's tests read (`FULL_PATHS` in the tool), and while the release of `configurator/package.json` has no tag; every job but the configurator's tests when it changes a file another web part reads, such as a partition table or `test/host/fixtures/` (`PART_PATHS`), the `Doxyfile` or `tools/install_doxygen.sh`; without web work otherwise. `test/tools/test_pages_reads.py` collects what the web tests and checks read outside their own folder and fails on a file in no list; a push counts its changes from the newest successful push run of `pages.yml` on `main`, and is full when there is none |
| `tools/check_doc_names.py` | holds the names the Markdown pages quote to the tree: a quoted path or file name exists and a line number behind it is in the file, in "`name` in `file`" the file holds the name, a title or comment quoted with its file stands there, and on a German page two or more words in capitals and quoted messages are the German of the interface; each exception is a line of `tools/check_doc_names_allow.txt` with its reason; `--check` fails on a hit and on an exception that matches nothing |
| `tools/check_holds.py` | holds every 2s hold of the panel in the C sources of `shared/ui/` to its flash and its colour: a hold that is begun is stepped each frame and drawn with one of the hold's draw calls |
| `tools/check_privacy_page.py` | holds `privacy/index.html` to what a static policy page may contain: no script, link, image, frame or form beyond the named ones, no placeholder, both language sections and the language switch |
| `tools/gen_dial_rings.py` | writes `shared/dial/dial_rings.c`, the coverage tables of the 6 rings of the Dial's face; `--check` fails when the file differs |
| `tools/gen_ledstrip_ramp.py` | writes `shared/ledstrip/ledstrip_ramp.c`, the 256 colours of the display node's strip light, 768B; `--check` fails when the file differs |
| `tools/gen_licenses.py` | holds the list of the third-party components in the panel's and the IOmcu's images and writes `shared/ui/setup/about_gen.c` and the tables of [Licenses](Licenses.md) from it; `--check` fails when a file differs |
| `tools/gen_printer_builtin.py` | writes `protocols/prnengine/prn_builtin_gen.c`, the printer files the firmware carries, from `protocols/printers/`; `--check` fails when the table differs or a file is refused |
| `tools/gen_sign_vectors.py` | writes `test/host/sign_vectors.h`: 48 signatures of throw-away keys made with `openssl`, for the host test of the signature check; `--check` verifies the committed header against `openssl` |
| `tools/gen_supvan_fixtures.py`, `tools/lzlit.py` | write the generated fixtures of the Supvan label printer's host tests; `lzlit.py` is the reference encoder that `protocols/supvan/lzlit.c` is a port of; `gen_supvan_fixtures.py --check` fails when a fixture differs |
| `tools/printer_bundle.py` | the format of a release's printer files bundle, `rcbench-printers-vX.Y.Z.txt`; `tools/printer_files.py --bundle` writes one and `--check-bundle` checks one with it |
| `tools/protocols_asserted.py` | the table of the limits a module under `protocols/` shares with the project, which `tools/check_protocols.py` holds the callers' `_Static_assert`s to |
| `tools/render_dial.py`, `tools/render_node.py`, `tools/render_rnode.py` | render the Dial's faces, the screens of the display node and the servo node, and those of the two touch nodes on the host to PNG, in English and German; `--check` fails when a committed image differs |
| `tools/render_diff.py` | lists the views whose render differs between a base commit (`origin/main`) and the working tree, in both languages; `--check` exits 1 on a difference, `--keep DIR` keeps the images |
| `tools/sign_images.sh` | signs the firmware images and the printer files bundle of a release with the key in `SIGNING_KEY` (`sign DIR`) and verifies them against a public key (`verify PUBKEY DIR`) |
| `test/tools/` | pytest cases for the tools above and for the file manager's mock server: `python3 -m pytest test/tools` |
| `test/host/wa_page_dump.c`, `test/host/wa_mock_server.py`, `test/web/` | the browser test of the Wi-Fi page's file manager, below |
| `.clang-tidy`, `.cppcheck-suppress`, `ruff.toml` | static analysis and lint configuration; every finding is an error. `ruff.toml` selects the docstring (D) rules and the pydoclint rules DOC201, DOC402 and DOC501 for `tools/`; no file is excused the D rules |

`doc_check.py` needs Doxygen 1.18.0 and stops with exit code 2 on another
release: `tools/install_doxygen.sh 1.18.0 <SHA-256 from ci.yml> PREFIX`
installs it as `PREFIX/bin/doxygen`.

`gen_font.py` looks for the font in `RCBENCH_FONT_DIR`, then
`~/.local/share/fonts`, then the system font directories. `frame_cost.py` needs
`valgrind`; the other tools need a C compiler and Pillow. `mutate.py` needs
git and CMake as well, and `ci_gate.py` the `gh` command. `sense_trace.py`
needs CMake and a C compiler: it builds `test/host/sense_trace_replay.c`
into `build-trace/` unless `--replay` names a built one.

## The file manager's browser test

The Wi-Fi page's file manager (`shared/webaccess/web/`) runs in Chromium
against a mock of the panel. The test needs no panel, no card and no network.

| Part | What it does |
| --- | --- |
| `test/host/wa_page_dump.c` | a host program, the CMake target `wa_page_dump`: writes the page `wa_page_main()` builds, in English and German, with the panel's highlighter words and colours, and the servo test's reports as the panel writes them, with the spans `text_hl_line()` gives each of their lines |
| `test/host/wa_mock_server.py` | serves the dumped page byte for byte and answers `/api/status`, `/api/list`, `/api/info`, `/api/file`, `PUT /api/file`, `/api/mkdir`, `/api/rename`, `/api/delete` and `/card/PATH` from a card in memory, with the JSON, headers, status codes and refusals of `wa_api.c`, `If-Match` and `If-None-Match` with 412 and 409, and the request guard of `wa_guard.c` (Host 421, Origin and `X-Rcbench-Upload` 403, body limits of 1MiB for a PUT and 1,024B for a form 413). One request at a time. The reason words and their statuses are read from `wa_api.c`, the sentences from `ui_text.def`. Python standard library only |
| `test/web/` | Playwright 1.64.0, the configurator's version, one worker, Chromium: `files.spec.ts` runs 28 tests in English and in German; `pictures.spec.ts` writes the picture of the page that [FirstLogs](FirstLogs.md) shows, into the folder `WEB_PICTURES` names, and is skipped without it |
| `test/tools/test_wa_mock_server.py` | pytest cases of the mock's contract: the guard, the status codes, the PUT checks, paging, the rules of rename, move and delete |

The 28 tests: the page opens on both log folders with the newest log of each
selected, with 3, 48, 49 and 97 logs; an empty and a missing Auto log folder;
one folder for both settings; the places a tab keeps and a swapped card;
a folder of 49 entries pages as 48 and 1; a report is viewed and every line
carries the classes of `text_hl_line()`; an edit is saved with `If-Match`;
a save over a changed file gets 412 and the unsaved question, STAY keeps the
edit and READ AGAIN drops it; the 2s hold on OVERWRITE saves with the ETag
of the refusal; upload, upload over an existing name with the question,
new folder, rename, move and delete (also cancelled, a labelled run with
its plain report, and a folder that holds a file); DOWNLOAD and INFO; the write buttons while the bench is ARMED,
with Browser writes OFF and with HOLD. Each test also fails on an uncaught
script error of the page.

```bash
cmake -S test/host -B test/host/build -DCMAKE_BUILD_TYPE=Debug
cmake --build test/host/build --target wa_page_dump
cd test/web
npm ci
npx playwright install chromium
WA_PAGE_DUMP=../host/build/wa_page_dump npm run e2e
```

The test needs Node.js 24. `E2E_PORT` names another port than 4180. The
test makes 44 runs; 36 of them take 29s on the development machine; the job's time on the CI
runner is not measured.

What the mock does not do: the access code (Browser writes ACCESS CODE), the ZIP
of the card, the firmware update, `PANEL_BUSY`, a full card and the panel's
hold on WI-FI. Its Host and Origin checks take the mock's own port where the
panel takes port 80 only. The page's behaviour with the panel's 4 sockets and
its timing on the ESP32-P4 are not covered.

## The panel in the browser

`web/panel-sim/build.sh --fetch-emsdk DIR` installs Emscripten 7.0.5 into DIR (1.6GB) and compiles the panel's screens to
WebAssembly for the page [Try RCbench in the browser](https://subtilitas.github.io/rcbench/panel-sim/). The browser test, the
host suite `test_panel_sim` and what the page runs: [web/panel-sim/README.md](../web/panel-sim/README.md).

## The ESP32-C6 radio

Wi-Fi and Bluetooth LE through the ESP32-C6 are described in [The ESP32-C6
radio](C6.md): the SDIO wiring, the managed components, the C6's firmware, its
update and recovery, failures and the Bluetooth LE service.

## CI

| Workflow | Trigger | Jobs |
| --- | --- | --- |
| `ci.yml` | push to `main`, tag `v*`, the label `ci` added to a pull request, once its reviews are clean (a push to a pull request starts no run; any other label starts a run that builds nothing and fails the required checks within 2min, and the head then needs `ci` taken off and added again), manual (`gh workflow run ci.yml --ref <branch>`, whose checks a pull request does not take) | host suite in parallel jobs, joined by the job the branch ruleset requires; the same suite under AddressSanitizer and UBSan (UndefinedBehaviorSanitizer), in three jobs over a third of the tests each; coverage floors and the Codecov upload in a job of its own that no required check needs, which fails when the upload fails; the checks that hold generated files to their sources (fonts, board drawings, cat tables, ESC profile tables, file manager strings); the file-size, docs, mutation-run figure, Wi-Fi secret, units, writing-rule, web help, `SECURITY.md` parser, wiki-link, screenshot and string-fit checks; the translated-format check; the check of the code the IOmcu builds for busy waits, sleeps, blocking calls and blocking prints (`tools/check_loop_waits.py`); the frame-cost job; the protocol module check; `tools/pio_budget.py --check`, the PIO and DMA budget of every board; clang-tidy 22.1.8 in 3 shards and cppcheck 2.17.1 in 4 (`tools/ci_shards.py`) over `shared/`, the cores under `protocols/` and `test/host/`, cppcheck's warning, performance and portability classes over `firmware/` and the pin drivers under `protocols/`, and ruff; the tools' pytest cases; the Doxygen comment check of `tools/doc_check.py` against `tools/doc_check_baseline.txt`, which in a pull request also fails on any warning in a C file the pull request adds or on a line it changes, on a C file it changes that has no `@file` block with a `@brief`, and on a comment block without `@brief` it adds or edits; on a pull request the mutation check of the changed lines of `shared/` and of the cores under `protocols/`, which reports and does not fail on a survivor; the firmware images a pull request can reach, and all of them on `main`, on a tag and on a manual run (`tools/ci_changes.py`); the C6 radio's image from esp_hosted's `slave/` folder on ESP-IDF v6.1 for the ESP32-C6 (`c6.yml`, [The C6 image](C6.md#the-c6-image)); panel builds on ESP-IDF v6.1 for the ESP32-P4 in four variants (`panel.yml`), the one a release publishes among them, each with the check of the generated sdkconfig against `sdkconfig.defaults` (`tools/check_sdkconfig.py`), the check of the image against its update slot, its stack check, and the check that it holds what its variant names and nothing else: the IOmcu images, the touch injector, the console's frame lines (`tools/check_perf_log.py`), the console relay and exFAT; the nodes' and the Dial's images with their checks (`node.yml`, `dial.yml`); IOmcu build on pico-sdk 2.3.0 with the pin map check and the stack check of its two cores, once more with `-DSENSE_TRACE=ON`, with the same stack check, failing when the default image holds a trace symbol, and once more with `-DIOMCU_CONSOLE=ON`, with the same stack check, failing when the default image holds a console symbol, and the SRAM margin check of every IOmcu image (`tools/check_ram.py`); the touch injector build on pico-sdk 2.3.0 for `waveshare_rp2350_zero`, not uploaded; the file manager's browser test (`Web file manager browser test`: the `wa_page_dump` target, then `test/web` on Node.js 24 and Chromium, traces and screenshots kept for 14 days on a failure only); firmware artifacts including a merged panel image for offset 0 |
| `docs.yml` | the end of a passed CI run of a push to `main`; manual, which goes on when a CI run on the commit passed and waits for one under way (`tools/ci_gate.py`, at most 5400s) | mirrors `docs/` of that commit to the GitHub wiki, unless the wiki holds a later commit |
| `mutation.yml` | Sunday 03:17 UTC, manual | the mutants of the lines of `shared/safety` and `shared/outputs` (more than 10,000 mutants) in 12 parallel shards, 6 at a time, no mutant limit; `shared/safety` leads the list, `arming.c`, `heartbeat.c`, `stop_latch.c`, `touch_loss.c` and `prog5v_lost.c` at its head, and shard i takes every 12th mutant from place i; no mutant is started after 18000s in a shard, about 214 mutants at 84s each, so every mutant of `shared/safety` runs every week and a part of those of `shared/outputs`, which starts 10 runs in turn at another tenth of its list; a shard that leaves mutants unrun says so in a warning annotation and in its summary, with the count for each file; the last job fails on a survivor in `shared/safety` that `test/mutation_accepted.toml` does not list, and on a shard without a result, and names new survivors in `shared/outputs` ([Accepted survivors](../CONTRIBUTING.md#accepted-survivors)); the result is the artifacts `mutation-full-0` to `mutation-full-11` and the job summaries |
| `iomcu.yml` | called by `ci.yml` and `release.yml` | the IOmcu's images on pico-sdk 2.3.0 in three parallel jobs (`module`, `carriers`, `rsn9`) with their stack and SRAM checks; a release leaves out the trace, console and `rsn` builds |
| `panel.yml` | called by `ci.yml` and `release.yml` | the panel's image, one job a variant: `release` (`-D RCBENCH_PERF_LOG=OFF`), `default`, `noinject` and `console`; a release builds `release` alone, with the steps and checks CI runs; artifacts `panel-release` and `panel` (the default build) |
| `node.yml`, `dial.yml` | called by `ci.yml` and `release.yml` | the six node images, one job each; the Dial's image for the ESP32-S3 on ESP-IDF v6.1, its test build with `RCBENCH_DIAL_HOOKS=ON` and the image of the Guition knob, with the generated sdkconfig checked against `sdkconfig.defaults`, the images against their update slot and no hook in the released image; artifacts `node`, `dial` and `dial-k518` |
| `rpbb.yml` | called by `ci.yml` | the rpbb converter firmware on pico-sdk 2.3.0 for the RP2354B, with every function of its GPIO map checked against the SDK's `io_bank0.h` at compile time; no release carries it; artifact `rpbb` |
| `c6.yml` | called by `ci.yml` and `release.yml` | the C6 radio's image and its checks (`tools/c6_image.py`); artifact `c6` |
| `release.yml` | tag `v*`, manual for a tag | takes the result of the CI runs on the tagged commit, waits for one under way (`tools/ci_gate.py`) and, when one passed, builds the images with `iomcu.yml`, `panel.yml`, `c6.yml`, `node.yml` and `dial.yml`, the panel's carrying the IOmcu images, packages them with checksums and creates a release, a pre-release for a release candidate or an odd minor number ([Releases](#releases)), then starts `pages.yml` on `main` so the web flasher offers the release; beside that, without holding the release back, runs the configurator data check (`configurator/core/tools/check-annotate.sh --warn-only`) and shows each warning, such as a release tag newer than the configurator data, as an annotation and in the run summary |
| `pages.yml` | the label `ci` added to a pull request, whatever it changes; a push to `main` touching `configurator/`, `flasher/`, `viewer/`, `inlay/`, `web/shared/`, `web/panel-sim/`, `privacy/`, `contributions/`, `help/`, `docs/img/`, the help generator, `tools/flash_manifest.py`, the `Doxyfile` or `tools/install_doxygen.sh` (a push to a pull request starts no run); a push to `main` touching the C sources as well; a manual run on `main`, which `release.yml` starts after a release | type check, tests, data check, size budget and browser tests of the configurator; type check, tests, licence file check, size budget and browser tests of the web flasher; the table check, type check, tests, size budget and browser tests of the log viewer; the catalogue check, type check, tests, size budget, single-file build and browser tests of the inlay creator, and in a job of its own the STEP files it writes read by Open CASCADE (`tools/inlay_step_check.py`); type check, Emscripten build, size budget and browser tests of the panel in the browser; the firmware images of the 6 newest releases and the newest stable one for the flasher (`tools/flash_manifest.py`); the web help build of `tools/help_site.py`; the page of the models from users (`tools/contributions_site.py`); the C API reference built by Doxygen 1.18.0; on a push to `main` or a manual run on `main` it publishes the built page to GitHub Pages, with the web help under `help/`, the API reference under `api/`, the flasher under `flash/`, the log viewer under `logs/`, the inlay creator under `inlay/`, the panel in the browser under `panel-sim/` and the models from users under `contributions/`. A run that changes only the C sources, the `Doxyfile` or `tools/install_doxygen.sh` builds the configurator page without its checks and runs no browser test. A pull request that touches none of these paths runs no job but `Web apps`. That check reports on every run: it passes when each needed job succeeded or none is needed, and fails when a needed job failed, was cancelled or was skipped |

Every job runs on Ubuntu 26.04 (`runs-on: ubuntu-26.04`), not on
`ubuntu-latest`. The host suite runs in parallel jobs: `Host suite, build and
ctest`, `Host suite under sanitizers (1/3)` to `(3/3)`, `Host suite coverage`,
`Checks that hold prose and generated files to the tree` and `Frame cost of
every screen`. Each of the three under sanitizers builds and runs a third of the
tests (`tools/suite_shards.py`). Each job
installs its packages through the composite action
`.github/actions/host-deps`. Every apt install in CI first runs
`.github/actions/apt-prepare`: it removes the runner's Google and Microsoft
package lists, makes a download that receives no data for 30s retry up to 3
times, and runs `apt-get update`. `host-deps` keeps the downloaded `.deb`
files in an `actions/cache` entry keyed on its own file, so a slow mirror
costs only the packages that changed since the entry was saved. valgrind comes with
the input `valgrind` alone: it needs the debug files of the exact C library. The job `Host suite, coverage and the checks that
hold prose to the tree` needs them, `Tool tests` and `Web file manager
browser test`, runs also when one of them fails, and fails unless all succeed;
it is the name the branch ruleset requires.
The compilers of that image are gcc 15.2 for the host build and
arm-none-eabi-gcc 14.2.1 for the IOmcu.

A checkout leaves out the STEP models of `hardware/` (more than 100 files,
more than 500MB) unless the job reads them. It takes the patterns `/*` and
`!/hardware/**/*.step` with `sparse-checkout-cone-mode: false`, and
`actions/checkout` then fetches without file contents it does not check out.
The jobs with the whole tree run `tools/inlay_catalogue.py`,
`tools/inlay_assembly_stl.py`, `tools/check_docs.py`, `tools/check_sizes.py`,
`tools/contributions_site.py` or `pytest test/tools`, or read files of release
tags with `git show`. `test/tools/test_ci_checkout.py` lists them with the
reason and fails for a job that runs one of those tools with the sparse
patterns.

Every workflow with a checkout sets `GIT_HTTP_LOW_SPEED_LIMIT: 1000` and
`GIT_HTTP_LOW_SPEED_TIME: 60` in its `env`. A git request that receives less
than 1000 bytes/s for 60s fails, and `actions/checkout` runs its fetch up to
3 times, 10s to 20s apart. Without the limit a stalled fetch stands until the
timeout of the job (10min for a web page job).

The image jobs run when a change can reach them. On a pull request the job
`Which images the change reaches` runs `tools/ci_changes.py`: it reads from the
CMake files of each firmware project which folders the project is built from,
and compares the changed files with them. A changed tool or workflow of the
image jobs, and a file the tool does not know, start every image. A push to
`main`, a tag and a manual run build every image. The host suite, the analysers
and the checks run whatever changed. The required checks `IOmcu (pico-sdk
2.3.0)` and `Panel (ESP-IDF v6.1, ESP32-P4)` join the image jobs. They take a
skipped job only when the decision succeeded and names that job as not reached;
a job that failed, was cancelled or was skipped for any other reason fails
them. A pull request whose base is not `main` reports the two and `Doxygen
comments` with the suffix ` (base is not main)`: the decision and the changed
lines hold for one base, so after a change of the base to `main` the required
names are missing until a new run. Each image
job but the C6's also compares the compile commands of its
build with the folders the tool found, and fails on one outside them.

Four results depend on the runner image that produces them.
`tools/render_ui.py` and `tools/frame_cost.py` compile with
`-ffp-contract=off`, because that gcc targets x86-64-v3, fuses a multiply and
an add into one rounding, and moves single pixels of the arcs and plot lines.
The coverage figures are gcov's line counts for gcc 15.2; another gcc counts
some lines differently. The READMEs state the total in whole percent, and
`tools/coverage.py --check` fails when that is more than 1 percentage point
from the measurement. The floors, 94% in total and 85% in each file, have no
tolerance. The job `Host suite coverage` runs the same check on a pull
request, on a push to `main` or a tag and on a manual run. The table per file
is in the summary of that run and, as `coverage.md` beside the raw numbers in
`coverage.json`, in its `coverage` artifact. When the check asks for a new
figure, write it with `python3 tools/coverage.py --from-json coverage.json`.
The IOmcu stack
figures of `docs/Performance.md` are those of arm-none-eabi-gcc 14.2.1,
which ARM GNU 14.2.Rel1 also gives. The fills of the frame-cost table in the
same file are cachegrind counts of a build on that image, run with a fixed
environment (the length of the environment shifts the stack, and with it a
count by up to 9%); a machine with another libc can differ, and
`tools/frame_cost.py --check-doc` accepts 3% of a mode, with a minimum allowance of 500 fills.

clang-tidy does not run over `firmware/`: it compiles each file and needs
the ESP-IDF and pico-sdk headers, which the analysis job does not have.
cppcheck's style class does not run over `firmware/` either. The host tests
are built with the library flags `-Wall -Wextra -Werror -Wshadow -Wconversion
-Wno-sign-conversion`; `test/host/.clang-tidy` lists the checks that are off
for them, each with its reason.

clang-tidy and cppcheck run in shards, jobs over a part of the files each: 3
for clang-tidy, 4 for cppcheck over `shared/`, `protocols/` and `test/host/`.
`tools/ci_shards.py` splits the files, and its `--check` holds every C file to
exactly one shard. clang-tidy reads every file on every run; `Lint and static
analysis` joins its shards and the lint job. cppcheck keeps its build directory
(`--cppcheck-build-dir`) between CI runs: it re-reads a file when the file or
an included file differs from its record, and replays the findings of the
files it skips. The job `cppcheck` puts the records of the shards together and
runs cppcheck over every file; that run reads no file again and does the checks
across files. The cache of the directory is keyed on the cppcheck version. Only
a run on `main` saves it, and every branch restores `main`'s newest.

CI installs pillow 12.3.0, gcovr 8.6, ruff 0.16.5 and pytest 9.1.1 at these
exact versions, Doxygen 1.18.0 from the official Linux release archive
(`tools/install_doxygen.sh` checks its SHA-256 against the value in
`ci.yml`), and cppcheck 2.17.1 built from the official source archive of
the tag (`tools/install_cppcheck.sh` checks its SHA-256 against the value in
`ci.yml` and fails on a mismatch; the build is cached on version and hash). The
distribution's cppcheck is older (2.13 on Ubuntu 24.04) and reports differently;
install 2.17.1 locally with `tools/install_cppcheck.sh 2.17.1 <SHA-256 from
ci.yml> ~/cppcheck-2.17.1` or from a distribution package of 2.17.1. Every job has a `timeout-minutes` limit: 100min for the jobs that wait for CI with `tools/ci_gate.py` (up to 5400s, 90min), 360min for the weekly mutation run of `mutation.yml`, 5 to 75min for the others. ctest stops a
test after 300s. With the environment variable `CI` set, a missing C++
compiler fails the CMake configure step of the host suite, and a missing `git`, `cmake` or `cc`
fails the end-to-end cases of `tools/mutate.py`. `tools/check_docs.py` holds
the pico-sdk and ESP-IDF tags of this page to those in `ci.yml`, `iomcu.yml`
and `panel.yml`, and fails when a build page has no ESP-IDF tag statement.

Every check runs locally;
[CONTRIBUTING.md](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md)
lists the commands.

The wiki must contain at least one page before the first `docs.yml` run;
otherwise the wiki repository does not exist and the clone fails.

## Releases

A release is a tag `vMAJOR.MINOR.PATCH` on `main`, or a release candidate
`vMAJOR.MINOR.PATCH-rcN`. The rc and the minor number name its kind:

| Tag | Kind | On GitHub | Examples |
| --- | --- | --- | --- |
| `-rcN`, any minor number | testing release | pre-release, never marked latest | 0.24.0-rc1, 0.23.19-rc2 |
| odd minor number | testing release | pre-release, never marked latest | 0.21.0, 0.21.3, 0.23.0, 1.3.0 |
| even minor number | stable release | full release, marked latest unless a newer full release exists | 0.22.0, 0.22.3, 1.4.0 |

The patch number carries fixes in either kind: 0.21.1 is a fix of the
testing release 0.21.0, 0.22.1 a fix of the stable release 0.22.0.

A release candidate's N is 1 to 255, digits only, without a leading zero,
after a lower-case `-rc`. It sorts below its final release and above the
patch release before it: 0.23.18 < 0.24.0-rc1 < 0.24.0-rc2 < 0.24.0.
`RCBENCH_VERSION_RC` in `shared/link/include/rcbench_version.h` holds N,
0 for a final release; the images carry `MAJOR.MINOR.PATCH-rcN` as their
version text and in their file names (`rcbench-panel-p4-v0.24.0-rc1.bin`,
`rcbench-dial-0.24.0-rc1.bin`). The IOmcu's IDENTITY page carries N in
register 9 from protocol 4.50, so an IOmcu on a release candidate reports
its `-rcN` and its image differs from the image of every other rc. The
nodes' STATUS packet carries N from 0.24.1-rc8. The Dial's Bluetooth LE
status and BLE OTA (over-the-air update) carry MAJOR.MINOR.PATCH alone: a
Dial on 0.24.0-rc1 reports 0.24.0.

`release.yml` reads the kind with `tools/release_kind.py` before it waits
for CI (continuous integration). A tag in the wrong format fails the job, and
nothing is built. Before publishing, it runs the tool again with the tags of
the full releases then available on GitHub. Only one release is published
at a time across all tags. A stable release older than a published one is not marked latest:

```bash
python3 tools/release_kind.py v0.21.0   # kind=testing prerelease=true latest=false
python3 tools/release_kind.py v0.22.0   # kind=stable prerelease=false latest=true
python3 tools/release_kind.py v0.22.0 v0.20.0 v0.24.0   # kind=stable prerelease=false latest=false
```

### Cutting a release

`shared/link/include/rcbench_version.h` is the one source of the version.
Two commands move the numbers, one before the tag and one after the release:

```bash
python3 tools/release.py bump X.Y.Z-rcN    # in the release's pull request
python3 tools/release.py pages X.Y.Z-rcN   # once the release is published
```

| | `bump` | `pages` |
| --- | --- | --- |
| Follows | the tree | the published release: a reader of the web pages has its panel, not the tree's |
| Writes | the header, the places of `docs/` and `help/` that `tools/release_texts.tsv` names, every picture of the panel, the Dials and the nodes in both languages | `configurator/package.json` and its lock file, `configurator/drawings/anchors.json`, the anchors of `configurator/core/catalogue.ts`, and with `tools/gen_panel_words.py` the panel's words in the configurator and the flasher |
| Refuses | a version that is not newer (`--back` takes an older one and undoes a bump), a tree whose version texts disagree | a release whose tag is not in the clone |

Both end with the list of what a person does. After `bump` that is the
section of `CHANGELOG.md`, the panel image's size, and the statements that name
the version left behind. On the release's commit,
`./rc build iomcu iomcu-rbmod panel-release` and then
`python3 tools/release.py size` write the size into
[Performance](Performance.md) and its German page. The command makes no commit and no tag: the tag goes on the merged
commit on `main`.

`python3 tools/release.py --check` runs in CI. A page that needs no exact
release says "the current release". A text that names the tree's version has
a row in `tools/release_texts.tsv`: `place` for one `bump` writes, `measured`
for a figure taken on a version, `limit` for the last or first version of a
behaviour, and `fact` for a date or an example. While the tree is at a
release candidate, its version outside the table fails the check; at a final
release the check lists such a text and passes, because examples name final
releases too.

`https://github.com/subtilitas/rcbench/releases/latest` names the newest
stable release. 0.22 is the last release line for the ESP32-S3 panel, and
later releases are for the 7-inch ESP32-P4 display board from Waveshare.
The panel's check reads GitHub's latest release with RELEASES set to
STABLE on SETUP > UPDATES, the default, and the 5 newest releases with
TESTING. The ESP32-P4 panel's line is uncapped: on both settings
it offers any release newer than the version it runs. The 0.22.x cap, with
the second read STABLE makes for it, belongs to the ESP32-S3 panel's
line only ([Screens: The release line](Screens-setup.md#the-release-line)).
A release can also be loaded manually: its
`rcbench-panel-p4-vX.Y.Z.bin` through the panel's browser page, or its
archives over USB (Universal Serial Bus), as described in
[First run, §1](FirstRun.md#1-flash-both-boards). The release's
`rcbench-iomcu-vX.Y.Z.zip` and the image the panel carries are of the same
commit. So are `rcbench-c6-2.13.0.bin`, the C6 image a panel of the release
downloads for its C6 update, and
`rcbench-c6-merged-2.13.0.bin`, the one for header H4; their names carry
esp_hosted's version, and SHA256SUMS lists both. The release's
`rcbench-dial-<version>.bin` and `rcbench-node-<role>-<version>.bin` are the images a panel of the
release downloads for the Dial's and the nodes' updates; SHA256SUMS holds
the SHA-256 each download is checked against
([Screens: Device images](Screens-setup.md#device-images)).
