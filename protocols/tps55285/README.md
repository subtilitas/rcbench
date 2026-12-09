# tps55285

This module holds the I2C (Inter-Integrated Circuit) register map of the
TI TPS55285 buck-boost converter, as data sheet SLVSI72A (revision A,
October 2025) section 7 describes it. The codec turns the eight registers
into fields and back, gives each register's reset value and write mask,
and converts each code to volts, amperes, seconds or hertz. The target
model answers bus events as a TPS55285 does and gives a firmware the
register image, the VREF in force and change flags. The I2C adapter
feeds the model from the events of an I2C target block that ACKs by
itself, and the RP2350 pin driver runs two such blocks on one bus. A
driver of a real TPS55285 uses the codec; a firmware that answers as one
uses all of them.

| Part | Files | Depends on |
|---|---|---|
| Core: codec | `tps55285_codec.c`, `include/tps55285.h` | C11 standard headers |
| Core: target model | `tps55285_target.c`, `include/tps55285_target.h` | the codec; C11 standard headers |
| Core: I2C adapter | `tps55285_i2c.c`, `include/tps55285_i2c.h` | the target model |
| RP2350 pin driver | `rp2350/tps55285_i2c_rp2350.c`, `rp2350/tps55285_i2c_rp2350.h` | the adapter; pico-sdk `hardware_i2c`, `hardware_gpio`, `hardware_irq` |

The pin driver uses the chip's I2C blocks: no PIO program, no DMA
channel.

## Registers

| Addr | Name | Reset | Bits |
|---|---|---|---|
| 00h | REF_LSB | A4h | VREF[7:0] |
| 01h | REF_MSB | 01h | [7:3] reserved; VREF[10:8] |
| 02h | IOUT_LIMIT | E4h | [7] Current_Limit_EN; [6:0] Current_Limit_Setting |
| 03h | VOUT_SR | 01h | [7:6] reserved; [5:4] OCP_DELAY; [3:2] reserved; [1:0] SR |
| 04h | VOUT_FS | 03h | [7] FB; [6] FB_OVP; [5:2] reserved; [1:0] INTFB |
| 05h | CDC | F0h | [7] SC_MASK; [6] OCP_MASK; [5] OVP_MASK; [4] TSD_MASK; [3] CDC_OPTION; [2:0] CDC |
| 06h | MODE | 20h | [7] OE; [6] SPREADSPECTRUM; [5] HICCUP; [4] DISCHG; [3:2] FSW; [1] FPWM; [0] DISCHG_2 |
| 07h | STATUS | 01h | [7] SCP; [6] OCP; [5] OVP; [4] TSD; [3:2] reserved; [1:0] operating status, read only |

Every other address is undefined. Reserved bits read 0, and a write to
them changes nothing (`tps55285_write_mask()`, `tps55285_read_mask()`).

## Scaling

| Field | Formula | Range |
|---|---|---|
| VREF | 45mV + code x 0.5645mV | code 0 to 2047: 45.000mV to 1200.532mV |
| VOUT, internal feedback (FB = 0) | VREF / ratio; INTFB 00b 0.2256, 01b 0.1128, 10b 0.0752, 11b 0.0564 | 0.199V to 21.286V; one code is 2.502mV, 5.005mV, 7.506mV, 10.009mV |
| VOUT, external feedback (FB = 1) | VREF x (1 + RFB_UP / RFB_BT) | |
| Output current limit | 500mA for codes 0 to 10, code x 50mA above | 500mA to 6350mA |
| OCP_DELAY | 00b 128µs, 01b 3.072ms, 10b 6.144ms, 11b 12.288ms | |
| SR | 00b 1.25mV/µs, 01b 2.5mV/µs, 10b 5mV/µs, 11b 10mV/µs | |
| FSW | 00b 400kHz, 01b 800kHz, 10b 1.6MHz, 11b 2.1MHz | |
| CDC | code x 0.1V at 5A, linear in the output current: code x 20mV/A | 0V to 0.7V at 5A |

Voltages are computed in units of 0.1µV, in which one VREF step is
exactly 5645, and rounded once to the nearest microvolt, a half up. The
codes 0780h give 5.004V, 10.007V, 15.011V and 20.015V for INTFB 00b to
11b; the data sheet names them 5V, 10V, 15V and 20V and holds the first
three to 4.93V to 5.07V, 9.85V to 10.15V and 14.78V to 15.22V.

## Data-sheet readings

SLVSI72A leaves some points open or states them twice. The codec takes one
reading each:

- FSW: Table 7-8 lists 11b twice, as 1.6MHz and as 2.1MHz. The codec reads
  10b as 1.6MHz, in the order section 6.3.7 lists the four frequencies.
- CDC mask bits: named "mask", but 1 enables the indication on FB/INT
  (Table 7-7). The fields `sc_mask` to `tsd_mask` hold the bit as named:
  true enables the indication.
- FB_OVP: 1 disables the 115% output overvoltage protection, and
  DISCHG_2: 1 disables the discharge while VREF falls. The fields hold
  the bit as named.
- STATUS reset: Figure 7-8 gives the operating status bits as 11b; Table
  7-9 and Table 7-10 give 01b (buck). The codec uses 01h.
- VREF 7FFh: the data sheet names 7FEh as 1200mV and does not list 7FFh.
  The formula gives 1200.532mV.
- Default OE: a MODE pin resistor of 24.9kΩ or 82.5kΩ (or open) sets OE and
  FB at power-up (section 6.3.2); `tps55285_cfg_reset()` with
  `default_oe` true does both.

## Target model

`tps55285_target_t` holds one modelled TPS55285. An I2C target driver
calls it after its own address match; the model does not see addresses.
The behaviour follows SLVSI72A sections 6.3.6, 6.5 and 7:

| Event | Effect |
|---|---|
| START or repeated START, write | the next byte is the register address |
| register address 00h to 07h | ACK; the next bytes write from there |
| register address 08h to FFh | NACK; every byte up to the next START is ignored, and a read there returns 00h |
| data byte | writes the register at the address with the R/W bits only, then moves the address on by one; at STATUS it is ACKed and changes nothing; at 08h to FFh it is dropped |
| START or repeated START, read | each read clock returns the register at the address and moves the address on by one; 08h to FFh read 00h; FFh is followed by 00h |
| read of STATUS | returns the flags, then clears SCP, OCP, OVP and TSD and sets again each one whose cause is still present |
| STOP | ends the transaction |
| EN low | every register to its reset value, flags cleared, transaction ended, register address 00h; START is NACKed and a read returns FFh until EN is high |

The firmware gives the model the fault causes present at the moment
(`tps55285_target_set_faults()`) and the operating status
(`tps55285_target_set_op()`). A cause sets its flag, which stays set until
a host reads STATUS. `tps55285_target_int()` is the FB/INT indication: a
set flag whose CDC mask bit is 1, with internal feedback (FB = 0).

Change flags collect until `tps55285_target_take()`: `TPS55285_CHG_VREF`
when the VREF in force changes, one flag per register 02h to 06h when a
write changes its value, `TPS55285_CHG_STATUS_READ` after a read of
STATUS, `TPS55285_CHG_RESET` when EN falls. A write of the value a
register holds raises no flag. `tps55285_target_clear_oe()` clears OE as
the firmware's own action, for a fault that turns the output off; it
raises no flag, and the host reads OE 0 and writes it again.

Readings taken where SLVSI72A is silent:

- VREF takes effect on the write of 01h, or at STOP after a write of 00h
  without 01h; a repeated START does not commit it. The register image
  shows each byte at once. SLVSI72A asks for 00h first, then 01h
  (section 7.1).
- A read with no register address written since reset or since EN low
  starts at 00h. A
  read without an address write continues where the last access ended.
- `tps55285_target_init()` with `TPS55285_START_POWER_ON` applies the
  MODE pin strap's default OE (OE and FB set). Any other start, such as
  after a watchdog or brown-out reset of the firmware, leaves OE and FB 0.
  An EN cycle afterwards is a TPS55285 reset and applies the strap.
- The RP2350 I2C block ACKs every byte by itself. A driver on it ignores
  the result of `tps55285_target_write()`; an undefined register address
  is then ACKed, its bytes are still dropped, and its reads return 00h.

## I2C adapter

An RP2350 I2C block in target mode (Synopsys DW_apb_i2c) reports no START
with a direction bit. `tps55285_i2c_t` turns what it reports into the
model's events:

| Block event | Model events |
|---|---|
| byte received with FIRST_DATA_BYTE, or with no transaction open, or after a read | START (write), then the byte |
| byte received inside a write | the byte |
| RD_REQ with no transaction open, after a write, or after a repeated START | START (read), then one read |
| RD_REQ inside a read | one read |
| RESTART_DET | none; the next RD_REQ opens a read |
| STOP_DET in an open transaction | STOP |
| STOP_DET reported by the other target's block (`tps55285_i2c_bus_stop()`) | STOP for every open transaction |
| target taken off the bus (`tps55285_i2c_abort()`) | STOP; the next event opens a new segment |
| STOP_DET with no byte (an address probe) | none |

A repeated START reaches the model as a START and not as a STOP, so a VREF
low byte written without its high byte commits at the STOP, as on a
TPS55285.

## RP2350 pin driver

`tps55285_i2c_rp2350_open(sda, scl, addr, model)` runs the I2C block of
the pin pair in target mode at `addr`. A pair is an even SDA GPIO and an
odd SCL GPIO, both at most GPIO47, of the same block (GPIO number / 2)
mod 2 (`tps55285_i2c_rp2350_pair()`): I2C0 for GPIO16/17 or GPIO4/1, I2C1
for GPIO18/19 or GPIO2/7. Two calls with pin
pairs of the two blocks, wired to one bus, answer two addresses, as two
TPS55285 at 75h and 74h. A block holds one address and has no address
mask. The interrupt runs at the lowest priority; it reads the receive
FIFO, then RESTART_DET, then RD_REQ, then STOP_DET. RD_REQ holds SCL low
until the model's byte is in the transmit FIFO. The pads' pulls are off;
the bus needs its own pull-ups. The spike filter and SDA hold are set for
1MHz. Each block reports every STOP on the bus (STOP_DET_IFADDRESSED
clear), and a STOP from either block first feeds both blocks' waiting
receive bytes to their adapters and then ends the open transactions of
both:
a host that writes the VREF low byte to 75h, sends a repeated START to
74h and then STOP commits the low byte at that STOP.
`tps55285_i2c_rp2350_listen(block, false)` also ends the block's open
transaction. Both blocks are opened on one core.

### Deviation from a TPS55285

The RP2350 I2C block ACKs every byte it receives and its address whenever
it is enabled. A TPS55285 NACKs:

- an undefined register address 08h to FFh, and every byte after it up to
  the next START (SLVSI72A section 6.5.6);
- its address while EN is low (section 6.3.6).

On the RP2350 these bytes are ACKed. The model drops them and a read at an
undefined address returns 00h, so the register image matches a TPS55285;
only the ACK bit on the bus differs. `tps55285_i2c_rp2350_acked()` counts
the bytes ACKed that a TPS55285 NACKs. A firmware that calls
`tps55285_i2c_rp2350_listen(block, false)` while EN is low takes the block
off the bus and gives the address NACK of a TPS55285. A host driver that
checks the ACK of a register address to find out whether a register
exists reads the difference.

The block's IC_SLV_DATA_NACK register NACKs data bytes only, from the
byte after the one in progress; the driver does not use it.

## Interface

`tps55285.h`:

```c
bool     tps55285_reg_defined(uint8_t addr);
uint8_t  tps55285_reset_value(uint8_t addr);
uint8_t  tps55285_write_mask(uint8_t addr);
uint8_t  tps55285_read_mask(uint8_t addr);
void     tps55285_cfg_reset(tps55285_cfg_t *c, bool default_oe);
uint8_t  tps55285_encode_reg(const tps55285_cfg_t *c, uint8_t addr);
bool     tps55285_decode_reg(tps55285_cfg_t *c, uint8_t addr, uint8_t value);
void     tps55285_encode(const tps55285_cfg_t *c, uint8_t regs[TPS55285_CFG_REGS]);
void     tps55285_decode(const uint8_t regs[TPS55285_CFG_REGS], tps55285_cfg_t *c);
uint8_t  tps55285_status_encode(const tps55285_status_t *s);
void     tps55285_status_decode(uint8_t value, tps55285_status_t *s);
uint8_t  tps55285_mode_pin_addr(tps55285_mode_pin_t pin);
bool     tps55285_mode_pin_default_oe(tps55285_mode_pin_t pin);
uint32_t tps55285_vref_uv(uint16_t code);
uint16_t tps55285_vref_code(uint32_t vref_uv);
uint32_t tps55285_intfb_ratio_e6(uint8_t intfb);
uint32_t tps55285_vout_uv(uint16_t code, uint8_t intfb);
uint16_t tps55285_vout_code(uint32_t vout_uv, uint8_t intfb);
uint32_t tps55285_vout_ext_uv(uint16_t code, uint32_t up_ohm, uint32_t bt_ohm);
uint32_t tps55285_ilim_ma(uint8_t setting);
uint8_t  tps55285_ilim_code(uint32_t ma);
uint32_t tps55285_ocp_delay_us(uint8_t code);
uint32_t tps55285_sr_uv_per_us(uint8_t code);
uint32_t tps55285_fsw_hz(uint8_t code);
uint32_t tps55285_cdc_rise_uv(uint8_t code, uint32_t iout_ma);
```

`tps55285_target.h`:

```c
void     tps55285_target_init(tps55285_target_t *t, bool strap_oe, tps55285_start_t start);
bool     tps55285_target_start(tps55285_target_t *t, bool read);
bool     tps55285_target_write(tps55285_target_t *t, uint8_t byte);
uint8_t  tps55285_target_read(tps55285_target_t *t);
void     tps55285_target_stop(tps55285_target_t *t);
void     tps55285_target_set_en(tps55285_target_t *t, bool en);
void     tps55285_target_set_faults(tps55285_target_t *t, uint8_t causes);
void     tps55285_target_set_op(tps55285_target_t *t, tps55285_op_t op);
void     tps55285_target_clear_oe(tps55285_target_t *t);
uint8_t  tps55285_target_reg(const tps55285_target_t *t, uint8_t addr);
void     tps55285_target_cfg(const tps55285_target_t *t, tps55285_cfg_t *c);
bool     tps55285_target_int(const tps55285_target_t *t);
uint16_t tps55285_target_take(tps55285_target_t *t);
```

`tps55285_i2c.h`:

```c
void    tps55285_i2c_init(tps55285_i2c_t *a, tps55285_target_t *t);
void    tps55285_i2c_rx(tps55285_i2c_t *a, uint8_t byte, bool first);
uint8_t tps55285_i2c_tx(tps55285_i2c_t *a);
void    tps55285_i2c_restart(tps55285_i2c_t *a);
void    tps55285_i2c_stop(tps55285_i2c_t *a);
void    tps55285_i2c_bus_stop(tps55285_i2c_t *units, unsigned n, tps55285_i2c_drain_fn drain, void *ctx);
void    tps55285_i2c_abort(tps55285_i2c_t *a);
```

`rp2350/tps55285_i2c_rp2350.h`:

```c
tps55285_i2c_err_t tps55285_i2c_rp2350_open(unsigned sda, unsigned scl, uint8_t addr, tps55285_target_t *model);
void     tps55285_i2c_rp2350_close(unsigned block);
void     tps55285_i2c_rp2350_listen(unsigned block, bool on);
uint32_t tps55285_i2c_rp2350_acked(unsigned block);
```

`tps55285_target_write()` returns true where a TPS55285 ACKs.
`tps55285_target_reg()` reads a register without the side effect of a
read. `tps55285_target_cfg()` decodes the image with the VREF in force in
place of the two REF bytes. Every function takes NULL and does nothing.

`tps55285_decode_reg()` returns false for STATUS, an undefined address or
a NULL configuration and leaves the configuration unchanged. A field wider
than its bits is cut to them on encoding. A code-to-unit function cuts its
code to the field's width; VREF clamps at 2047. A unit-to-code function
returns the nearest code and clamps at both ends; `tps55285_ilim_code()`
returns the highest limit at or below the request and never less than
500mA. A result that does not fit 32 bits is UINT32_MAX.

## Constraints

- Plain C11. Every header has `extern "C"` guards and compiles by itself as
  C11 and as C++17 (`tools/check_protocols.py`).
- No core function allocates, blocks or keeps a global. The pin driver
  keeps the state of the two blocks in a static array.
- The data-sheet typical values of section 5 and 6 that a converter model
  needs (soft start 3.9ms, hiccup off time 76ms, output OVP 115% with
  2.3% hysteresis, input OVP 22.5V with 0.9V hysteresis, discharge 100mA,
  average inductor limit 8A) are macros in the header. They are typical
  values, not limits.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/tps55285)
target_link_libraries(my_target PRIVATE rcbench_tps55285)
# with the pin driver on the RP2350's I2C blocks
target_link_libraries(my_target PRIVATE rcbench_tps55285_rp2350)
```

## Trademarks

TPS55285 and Texas Instruments are names or trademarks of their owner;
they are used here only to say which device this module describes. The
project is not affiliated with it. The register layout and the scaling
come from the published data sheet SLVSI72A; no vendor code is included.
The full notice is in the repository's
[README](../../README.md#legal-notice-and-disclaimer) and in the section
"Trademarks" of [NOTICE](../../NOTICE).

## Tests

`test_tps55285_codec` runs the codec on the host: every reset value and
mask, every field on its bits from an all-zero image, all 256 values of
every configuration register against the write mask, the VREF anchors of
Table 7-2, VOUT at REF 0000h and 0780h for all four ratios, every VREF
code back and forth for every ratio, the current limit table and the
electrical-characteristics bytes 94h, BCh and E4h, the OCP_DELAY, SR,
FSW and CDC tables, and every clamp and saturation.

`test_tps55285_target` runs the model on the host with the transactions
of Figures 6-9 to 6-12: reset values at power-on and the default OE strap
at power-on only; single and multi-byte writes and reads; a read across
STATUS into 08h; the address wrap from FFh to 00h; every undefined
register address class NACKed with no change; a write run past MODE;
reserved and read-only bits; VREF committed on 01h, at STOP and not at a
repeated START; change flags only on a new value; STATUS clear on read
with a cause present, gone, transient and two at once; the indication
against each mask bit and FB; EN low in and outside a transaction; bytes
out of place; the firmware's OE clear; a host sequence of the data sheet
(feedback ratio, REF low then high, limit, slew rate, frequency, OE).

`test_tps55285_i2c` runs the adapter on the host with the event
sequences of an RP2350 I2C block: single and multi-byte writes; write,
repeated START, read; a current-address read; read, repeated START, read
and write; VREF committed at STOP and not at a repeated START; an
undefined register address ACKed, counted and dropped; EN low; an address
probe; STATUS cleared by the read; a STOP after a repeated START to the
other target, which commits both; the other block's waiting byte fed
before the STOP; EN low mid-read with the next read
starting fresh; NULL; the counter's top.
