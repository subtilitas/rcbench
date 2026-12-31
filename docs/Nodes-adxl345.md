# The ADXL345 balance node

<sub>**English** · [Deutsch](Nodes-adxl345-de.md)</sub>

This is the simpler version of the balance node to build yourself. It measures the
vibration alone and needs no line on the motor bell. In return the motor runs more
often for a balancing: 3 runs with two blades, 4 otherwise.

To connect it and to balance: [Balancing](Balance.md). Choose 3 RUNS or 4 RUNS there
instead of 2 RUNS. To build it you need a soldering iron and the parts in the first
table.

## Details

The ADXL345 node is the balance node with an ADXL345 breakout on SPI
(serial peripheral interface) and nothing else: no TCRT5000, no index. It
runs the balance image. At start the image reads the ADXL345's DEVID over
SPI; 0xE5 starts this path, anything else the analogue path of [The sensor nodes](Nodes.md). Its
report is the same `RCNODE_T_BAL_REPORT`, always with `RCNODE_BF_NO_INDEX`:
the 1x magnitude, no phase. The balance runs without an index:
3 RUNS for a two-blade propeller ([Balancing](Balance.md)),
4 RUNS for any rotor.

| Part | Use |
| --- | --- |
| Waveshare ESP32-C6-Zero | as the power node |
| GERUI CD42 module, a 1S LiPo cell, 2 × 200kΩ and 1 × 100nF | as the power node: power and the battery divider on GPIO3; the USB-C charge wire from USB VBUS to CD42 VIN as the balance node ([The balance node](Nodes.md#the-balance-node)) |
| ADXL345 breakout (Analog Devices), GY-291 or similar, with CS and SDO on its header | the vibration; X is used |

| ESP32-C6-Zero | GY-291 | ADXL345 |
| --- | --- | --- |
| 3V3 | VCC | the supply |
| GND | GND | |
| GPIO22 | CS | chip select, low active |
| GPIO18 | SCL | SCLK |
| GPIO19 | SDA | SDI, the node's MOSI |
| GPIO21 | SDO | SDO, the node's MISO; the pad's pull-up holds it high |
| GPIO14 | INT1 | the FIFO's (first-in, first-out buffer) watermark |
| not connected | INT2 | |

The bus runs at 2MHz, the lowest SPI clock the data sheet (Rev. G) gives
for the 3,200Hz rate; the part allows up to 5MHz at 100pF (Table 9). The
lead is up to 50cm of twisted-pair Ethernet cable (Cat 5e or better, about
50pF a metre), the pairs:

| Pair | Wires |
| --- | --- |
| 1 | SCL (SCLK) and GND |
| 2 | SDO and GND |
| 3 | SDA (SDI) and CS |
| 4 | INT1 and VCC |

Each clock and data-out wire is twisted with a ground. None of these pins is
used by the analogue node, so the probe drives nothing of its wiring;
GPIO22, GPIO18, GPIO19 and GPIO21 go back to inputs when nothing answers.
A GY-291 carries a regulator from VCC to the part; on 3V3 the part's supply
sits below 3.3V by the regulator's dropout, which is not measured. The
ADXL345 takes 2.0V to 3.6V.

Placement: the breakout flat on a rigid part close to the bearing, X in
the plane of the mount and across the shaft, as the analogue node's axis.

| Stage | Figure |
| --- | --- |
| Rate | 3,200Hz, bandwidth 1,600Hz (Rev. G, Table 7); over I2C (inter-integrated circuit) the part allows 800Hz at 400kHz, so the node uses SPI |
| Scale | 3.9mg a count, 3.5 to 4.3mg (Rev. G, Table 1), full resolution at ±16g; at 3,200Hz the lowest bit is always 0: 7.8mg steps |
| Noise | 0.75 counts rms at 100Hz, about √2 more per doubling of the rate (Rev. G, "Noise Performance"): about 16mg rms at 3,200Hz |
| FIFO | stream mode, watermark 16 samples (5ms) on INT1; 16 more samples (5ms) before the FIFO overwrites |
| Clock | the part's own; Rev. G gives no tolerance. The node stamps each watermark with esp_timer and measures the rate over up to 128 watermarks (640ms) |
| 1x | a 2,048-sample spectrum (640ms, 1.5625Hz a bin) every 250ms: within ±8% of the panel's rpm when the panel sends one, 10Hz to 640Hz without; the demodulator of shared/vibe in its no-index mode at that frequency |
| rpm range | 5 samples a revolution at the least: up to 38,400rpm |
| Report | every 800 samples, 250ms on the part's clock; rpm on the node's clock |
| Memory | the path's state, 56,008 bytes of static RAM: the demodulator, the spectrum's tables and work space, 2 × 2,048 samples |

Without a peak in the spectrum and without an rpm from the panel no
frequency is known: the report carries no `RCNODE_BF_VALID` and its
magnitudes read 0 (`NO INDEX` on the panel). The same holds, with
`RCNODE_BF_AMBIG`, when two peaks are each other's harmonic (see Current
limitations).

**Self-test.** At start the node takes the mean of 32 samples with the
part's self-test off and on and compares the change with Rev. G's limits
(Table 15, scaled by Table 14 for any supply from 2.0V to 3.6V). The console
line says how it came out; a rotor turning at start can fail it. The
measurement runs either way.

**STATUS.** As the analogue node: the sensor state from the report's DC
(within ±2g of 0 sets `RCNODE_BF_DC_OK`), `RCNODE_SENSOR_REFUSED` when the
set-up or the interrupt does not start, `RCNODE_SENSOR_OFFLINE` when no
watermark comes for 100ms and DEVID reads wrong. `errors` counts a full
FIFO that overwrote samples and a watermark stamp off the clock's line;
each starts the path again (`resets`) and loses the open report.

**Sleep.** The task stops and the part goes to standby: 0.1µA (Rev. G,
Table 1).

The console line of an ADXL345 node:

```text
I (5123) node: bal 4 rep/s, adxl 3200/s, odr 3199.981Hz, 8420rpm, peak 4810, 1x 412mg, 2x 38mg, blade 120mg (2), rms 530mg, panel 8400rpm, flags 0x01d1, self-test pass; link up -58dBm, sub 1, bat 3.92V, errors 0, resets 0, dropped 0
```

| Field | Meaning |
| --- | --- |
| `adxl` | samples taken in the last second |
| `odr` | the part's rate as measured |
| the rpm | the last report's rpm |
| `peak` | the last search's peak power over the band's median; 0 when none cleared 20 |
| `panel` | the rpm the panel sent, 0 none |
| `self-test` | `pass`, `fail` or `not run` |

## Current limitations

- Without the panel's rpm, a folded blade-pass can mirror the 1x: the
  blade-pass b·f folds at 1,600Hz to g in the band, and g's own
  blade-pass or 2x folds back onto f. Each line is then the other's
  harmonic, and the spectrum cannot tell which is the 1x. The node then
  reports no frequency with `RCNODE_BF_AMBIG` (0x1000) set, and the panel
  shows `RPM NEEDED`; an rpm from
  the panel, typed or from the ESC (electronic speed controller), settles
  it. The condition needs 5 blades or more and holds at 0.3% to 0.6% of
  the 600 to 38,400rpm range, in windows 10rpm to 40rpm wide. Example:
  6 blades at 25,945rpm, the 1x at 432.4Hz, the blade-pass folded to
  605.5Hz.
- The ADXL345 node's rate, noise, interrupt latency and the 2MHz bus over
  a 50cm lead to a GY-291 are not measured; the figures above are the data sheet's and
  the host tests'. The ADXL345's group delay is not in the data sheet; a
  constant delay does not affect 3 RUNS or 4 RUNS, which use magnitudes.
