# mcp4728

This module drives the Microchip MCP4728, a 4-channel 12-bit DAC
(digital-to-analog converter) on I2C (Inter-Integrated Circuit), as data
sheet DS22187E describes it. The codec builds the Multi-Write bytes that
set a channel's input register, parses the 24-byte read-back and converts
between codes and volts. The RP2350 bus driver is an I2C controller on one
PIO (programmable input/output) state machine, for boards whose hardware
I2C blocks serve other buses. The rpbb converter firmware sets its trip
levels with it.

| Part | Files | Depends on |
|---|---|---|
| Core: codec | `mcp4728.c`, `include/mcp4728.h` | C11 standard headers |
| RP2350 bus driver | `rp2350/mcp4728_i2c.pio`, `rp2350/mcp4728_i2c_rp2350.c`, `rp2350/mcp4728_i2c_rp2350.h` | the codec; pico-sdk `hardware_pio`, `hardware_gpio`, `hardware_clocks` |

## Commands

| Command | Bytes after the address | Effect |
|---|---|---|
| Multi-Write (C2:C0 010, W1:W0 00) | per channel `0100 0 DAC1 DAC0 UDAC`, `VREF PD1 PD0 Gx D11..D8`, `D7..D0` | input register of each named channel; EEPROM unchanged |
| Read | 24 bytes back: per channel A to D the input register, then the EEPROM, 3 bytes each | `RDY/BSY POR DAC1 DAC0 0 A2 A1 A0`, `VREF PD1 PD0 Gx D11..D8`, `D7..D0` |

- Address: `1100 A2 A1 A0`, 60h with the factory A2:A0 = 000.
- VREF 0 selects VDD as the reference, 1 the internal 2.048V. Gx 0 is gain
  1. PD 00 is normal operation.
- With UDAC 0, or the LDAC pin low, a channel's output follows at the
  acknowledge of its last byte.
- The factory EEPROM holds code 0, internal reference, PD normal: every
  output starts at 0V.

`mcp4728_pack_all_vdd()` writes all four channels with VDD as reference,
gain 1. `mcp4728_parse_read()` refuses a read-back whose channel bits do
not run A, A, B, B, C, C, D, D or whose fixed bit 3 is set, so an all-FFh
read (no device, SDA high) is refused. `mcp4728_reg_is_vdd()` holds a
read-back input register to a code, the VDD reference, gain 1 and normal
operation.

Accuracy at gain 1 (DS22187E p.4): offset 5mV typical, 20mV maximum at
code 000h; gain error +-1.25% of full scale maximum; INL +-2 LSB typical,
+-13 LSB maximum.

## RP2350 bus driver

`mcp4728_i2c.pio` runs I2C standard mode on one state machine. Both lines
are open drain: the driver inverts each pin's output enable by GPIO
override and holds the output value 0, so a pin direction of 1 releases
the line and 0 drives it low. The driver selects the PIO function and the
inverted output enable in one register write (`gpio_set_function()`
clears the overrides), with pin direction 1 and output value 0 set
before, so neither line is driven during the set-up. The bus needs
external pull-ups.

| Item | Value |
|---|---|
| Instructions | 22 of 32 |
| Phase | 8 PIO cycles; a bit is 4 phases (SCL low 2, high 2) |
| Bit rate | `bit_hz`; at 100kHz a phase is 2.5us |
| Timing at 100kHz | tLOW 5.0us, tHIGH 5.0us, START setup and hold 5.0us, STOP setup 5.0us, data setup 2.5us |
| Byte | 9 bit times plus the RX wait, about 92us at 100kHz |
| Four-channel write | address and 12 bytes, about 1.25ms |
| Full read | address and 24 bytes, about 2.3ms |

TX word, MSB first: bit 31 START (or repeated START) before the byte,
bit 30 STOP only, bits 29:22 the byte, bit 21 the acknowledge bit the
controller sends (1 releases SDA). Each byte record returns one RX word:
bits 8:1 the byte read on SDA, bit 0 the acknowledge bit (0 = ACK). The
codec builds and reads these words (`mcp4728_pio_byte()`,
`mcp4728_pio_stop()`, `mcp4728_pio_rx_byte()`, `mcp4728_pio_rx_acked()`).

For pins at GPIO32 and above on an RP2350B the driver sets the PIO block's
GPIO base to 16. The calls block the calling core until the transfer
ends; a NAK ends a write with STOP at once.

Current limitations: the controller does not follow clock stretching, and
it does not clock a target out of a stuck SDA (bus recovery) after a reset
in the middle of a transfer.

## Interface

```c
mcp4728_bus_t bus;
mcp4728_bus_init(&bus, 0, 34, 35, 100000);   /* PIO0, SDA GPIO34, SCL GPIO35 */

const uint16_t codes[4] = {3214, 1302, 3214, 1302};
uint8_t out[MCP4728_MULTI_ALL_BYTES];
mcp4728_pack_all_vdd(out, codes);
bool ok = mcp4728_bus_write(&bus, MCP4728_ADDR, out, sizeof out);

uint8_t in[MCP4728_READ_BYTES];
mcp4728_read_ch_t r[MCP4728_CHANNELS];
ok = ok && mcp4728_bus_read(&bus, MCP4728_ADDR, in, sizeof in) &&
     mcp4728_parse_read(in, r) && mcp4728_reg_is_vdd(&r[0], codes[0]);
```

## Constraints

- Plain C11. Every header has `extern "C"` guards and compiles by itself as
  C11 and as C++17 (`tools/check_protocols.py`).
- No core function allocates, blocks or keeps a global.
- The codec does not write the EEPROM, the address bits or the general
  call commands.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/mcp4728)
target_link_libraries(my_target PRIVATE rcbench_mcp4728)
# with the PIO bus driver
target_link_libraries(my_target PRIVATE rcbench_mcp4728_rp2350)
```

## Trademarks

MCP4728 and Microchip are names or trademarks of their owner; they are
used here only to say which device this module describes. The project is
not affiliated with it. The command layout comes from the published data
sheet DS22187E; no vendor code is included. The full notice is in the
repository's [README](../../README.md#legal-notice-and-disclaimer) and in
the section "Trademarks" of [NOTICE](../../NOTICE).

## Tests

`test_mcp4728` runs the codec on the host: the Multi-Write bytes of
Figure 5-8 for each channel, reference, gain and power-down bit, a code
above 12 bits clamped; all four channels with VDD and gain 1; a read-back
of Figure 5-15 parsed with RDY/BSY, POR, input register and EEPROM apart;
a wrong channel order, a set fixed bit and an all-FFh read refused; the
VDD check; code conversion at 0, mid and full scale with rounding; the PIO
record and RX words. The PIO program itself runs on the RP2350 only.
