# sumd

This module decodes and encodes Graupner HoTT SUMD frames: 2 to 32 channels
in a frame with a CRC-16 (cyclic redundancy check).

| Part | Files | Depends on |
|---|---|---|
| Core | `sumd.c`, `include/sumd.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver. The wire is a 115200 baud 8N1 UART, not
inverted. The IOmcu's receiver line (`protocols/rxuart`, bus `RXU_BUS_SUMD`)
delivers the bytes to the panel, which links the core.

## Source

"HoTT SUMD Data Protocol", Graupner document HoTT-SUMD-Spec, revision 01,
06/12/12:
https://www.deviationtx.com/media/kunena/attachments/98/HoTT-SUMD-Spec-REV01-12062012-pdf.pdf
The decoder is written from that document. No other implementation is read.

## Constraints

- A frame is the vendor byte 0xA8, a status byte, the channel count (2 to
  32), one 16-bit word per channel, high byte first, and a 16-bit CRC, high
  byte first. The longest frame is 69 bytes.
- Status 0x01 is a live frame. Status 0x81 is a frame with the transmitter's
  failsafe values; the channels are valid numbers and not commands. Every
  other status marks an invalid frame, which the decoder drops.
- A channel word is 8 times the pulse width in microseconds: 0x2EE0 (12000)
  is 1500us. The document names 900us (0x1C20) to 2100us (0x41A0).
- The CRC is CRC-16 with the polynomial 0x1021, bit 15 first, over the header
  and the data. The document gives the update function and does not give the
  register's start value. The module starts it at 0 (`SUMD_CRC_SEED`), which
  makes the function CRC-16/XMODEM. A Graupner GR-16 set to SUMD with 10
  channels sends frames that pass with this value (`bad_crc` stays 0, read on
  a bench on 2026-12-22); a receiver of another make has not been read. A wrong start
  value makes the decoder reject every frame and count it in `bad_crc`;
  `sumd_decoder_seed()` sets another.
- The receiver sends a frame every 10ms, the bytes less than 50us apart. A
  silence of 1000us or more (`SUMD_GAP_US`, chosen, not from the document)
  drops a half-collected frame.
- The module reports the failsafe status without acting on it.

## Interface

```c
void     sumd_decoder_reset(sumd_decoder_t *d);
void     sumd_decoder_seed(sumd_decoder_t *d, uint16_t seed);
bool     sumd_decode_byte(sumd_decoder_t *d, uint8_t byte, uint32_t now_us,
                          sumd_frame_t *out);
uint16_t sumd_crc16(uint16_t crc, uint8_t value);
uint16_t sumd_to_us(uint16_t value);
uint16_t sumd_from_us(uint16_t us);
size_t   sumd_encode(const sumd_frame_t *f, uint8_t *out, size_t cap);
```

`sumd_decode_byte()` returns true when `out` holds a frame whose vendor byte,
status, channel count and CRC are right. The decoder counts frames, bytes
dropped looking for a frame (`resyncs`) and complete frames with a wrong CRC
(`bad_crc`). After a wrong CRC it looks for the next vendor byte inside the
bytes it held.

`sumd_encode()` writes 3 + 2n + 2 bytes and returns that count, or 0 and
leaves `out` unchanged when the channel count is outside 2 to 32 or `cap` is
too small. A frame it writes decodes to the frame it was given.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/sumd)
target_link_libraries(my_target PRIVATE rcbench_sumd)
```

The header compiles from C++. The caller supplies the received bytes and
their arrival times.

## Trademarks

Graupner and HoTT are names or trademarks of their respective owners; they
are used here only to say which receivers this module works with. The project
is not affiliated with them. No vendor code is included. The full notice is
in the repository's [README](../../README.md#legal-notice-and-disclaimer) and
in the section "Trademarks" of [NOTICE](../../NOTICE).

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_sumd` | the decoder on the byte streams of a receiver and of a noisy line: whole and cut frames, a wrong check value, bytes between frames, the counters |
