# tps55285

This module holds the I2C (Inter-Integrated Circuit) register map of the
TI TPS55285 buck-boost converter, as data sheet SLVSI72A (revision A,
October 2025) section 7 describes it. The codec turns the eight registers
into fields and back, gives each register's reset value and write mask,
and converts each code to volts, amperes, seconds or hertz. A driver of a
real TPS55285 and a firmware that answers as one both use it.

| Part | Files | Depends on |
|---|---|---|
| Core | `tps55285_codec.c`, `include/tps55285.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver and no bus code. The caller moves the bytes.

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

`tps55285_decode_reg()` returns false for STATUS, an undefined address or
a NULL configuration and leaves the configuration unchanged. A field wider
than its bits is cut to them on encoding. A code-to-unit function cuts its
code to the field's width; VREF clamps at 2047. A unit-to-code function
returns the nearest code and clamps at both ends; `tps55285_ilim_code()`
returns the highest limit at or below the request and never less than
500mA. A result that does not fit 32 bits is UINT32_MAX.

## Constraints

- Plain C11. The header has `extern "C"` guards and compiles by itself as
  C11 and as C++17 (`tools/check_protocols.py`).
- No function allocates, blocks or keeps a global.
- The data-sheet typical values of section 5 and 6 that a converter model
  needs (soft start 3.9ms, hiccup off time 76ms, output OVP 115% with
  2.3% hysteresis, input OVP 22.5V with 0.9V hysteresis, discharge 100mA,
  average inductor limit 8A) are macros in the header. They are typical
  values, not limits.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/tps55285)
target_link_libraries(my_target PRIVATE rcbench_tps55285)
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
