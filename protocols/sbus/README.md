# sbus

This module decodes and encodes Futaba S.BUS frames (16 channels in 25
bytes) and sends them on one pin of an RP2350.

The module has two parts.

| Part | Files | Depends on |
|---|---|---|
| Core | `sbus.c`, `include/sbus.h` | C11 standard headers |
| RP2350 pin driver | `rp2350/sbus_tx.pio`, `rp2350/out_sbus.c`, `rp2350/out_sbus.h` | the core, pico-sdk |

The wire is an inverted 8E2 UART (universal asynchronous receiver-transmitter)
at 100 kbaud. The pin driver is a transmitter: it takes the 25 bytes of a
frame, sends them on a pin and says nothing of when to send. A receiver is not
written: the decoder in the core reads bytes that a caller received on its own
UART or PIO (programmable input/output) program.

## Constraints

- A frame is 25 bytes: the header 0x0F, 22 bytes of 16 channels at 11 bits
  each, a flag byte and a footer. Channel n starts at bit 11n of the 22
  bytes, least significant bit first. The flag byte carries CH17 in bit 0,
  CH18 in bit 1, frame lost in bit 2 and failsafe in bit 3.
- S.BUS has no checksum. The header value occurs inside channel data, so the
  decoder uses silence to find frame boundaries. A gap of 2000us or more
  (`SBUS_GAP_US`) starts a frame. The caller supplies a timestamp in
  microseconds with every byte.
- Bytes inside a frame are 120us apart. Frames are at least 4ms apart.
- A raw channel value is 0 to 2047. Which count is which pulse width depends
  on the sender: `sbus_scale_t` names three conventions (below).
- The encoder writes the footer 0x00 and clears bits 4 to 7 of the flag
  byte. A channel above 2047 does not fit in 11 bits: the encoder refuses
  the frame and leaves the output unwritten rather than clamping or
  masking the value.
- The decoder reports `failsafe` and `frame_lost` without acting on them.
  A caller that drives outputs from S.BUS must treat `failsafe` as a stop.
- A character is 12 bit times, 120us: a start bit, 8 data bits least
  significant first, an even parity bit and 2 stop bits. A frame of 25
  characters is 3000us on the pin. The frame periods a sender uses are 14000us
  and 7000us (`SBUS_PERIOD_US`, `SBUS_PERIOD_FAST_US`). Which periods a given
  servo accepts is not measured.
- The pin driver takes 1 PIO state machine of 1 instruction and 1 DMA (direct
  memory access) channel per pin. `OUT_SBUS_MAX_PINS` pins are bound at one
  time, 1 unless the build defines another number.
- The pad is inverted in the data, not by a pad override: each character is
  one 32-bit FIFO (first in first out) word of 12 bits that already holds the
  pad's levels (`sbus_char_word()`), and the state machine shifts 12 bits from
  bit 0 and stops when the FIFO is empty. The pad is low while idle: from the
  bind on, between frames and after the last frame. The idle level is in the
  state machine's output latch before the pad is handed to it.
- The state machine runs at 200kHz, 2 cycles a bit: a divider of 750 at
  150MHz, 100000 baud exactly. A frame is one DMA transfer of 25 words; the
  processor is not in the timing path.
- `out_sbus_send()` starts a frame only when the DMA channel is idle and
  3000us have passed since the last start. It refuses otherwise and the caller
  counts the skip. The 3000us is a difference of two stamps of the 32-bit
  microsecond timer, so it holds across the timer's wrap at 2^32us.
- A frame in flight always completes. A caller that stops sending stops
  calling `out_sbus_send()`; the pad stays low after the last stop bit. Only
  `out_sbus_release()` cuts a frame, and it gives the pin back as an input.
- The driver sends no failsafe frame and sets neither the frame-lost bit nor
  the failsafe bit. What a servo does when frames stop is the servo's own stop
  mode.
- Not measured: the pad's rise and fall time with the carrier's 120Ω
  series resistor, the bit time on the pad (the host runs the program's
  words, not the chip), and what a servo does with these frames.

## Interface

`sbus.h`:

```c
void     sbus_decoder_reset(sbus_decoder_t *d);
bool     sbus_decode_byte(sbus_decoder_t *d, uint8_t byte, uint32_t now_us,
                          sbus_frame_t *out);
const char *sbus_scale_name(sbus_scale_t scale);
uint16_t sbus_to_us(sbus_scale_t scale, uint16_t raw);
uint16_t sbus_from_us(sbus_scale_t scale, uint16_t us);
bool     sbus_encode(const sbus_frame_t *f, uint8_t *out);
```

`sbus_decode_byte()` returns true when `out` contains a complete frame.
The decoder counts frames (`frames`), the times it dropped bytes (`drops`: 1 for
a frame that a gap cut, 1 for each byte in front of a header) and frames with an
invalid footer (`bad_footer`).

`sbus_encode()` writes `SBUS_FRAME_BYTES` bytes to `out` and returns true.
It returns false and leaves `out` unchanged when an argument is NULL or a
channel is above 2047. A frame it writes decodes with `sbus_decode_byte()`
to the frame it was given. On false the caller does not send `out`. It
sends a frame with the throttle channel at its stop value and the failsafe
flag set, or it stops sending and lets the device's own failsafe act.

`sbus_char_word()` returns the 12 bits of one character as the pad carries
them, first bit in bit 0. `sbus_frame_words()` does it for the 25 bytes of a
frame. `sbus_period_us()` returns 14000 for the rate 71 and 7000 for the rate
143, and 0 for any other value.

```c
uint32_t sbus_char_word(uint8_t byte);
bool     sbus_frame_words(const uint8_t *bytes, uint32_t *words);
uint16_t sbus_period_us(uint16_t rate_hz);
```

Three conventions map a raw count to a pulse width. Each is a line,
`us = reference pulse + (raw - reference count) * slope`:

| `sbus_scale_t` | Reference | Slope |
| --- | --- | --- |
| `SBUS_SCALE_FUTABA` (default) | 1024 is 1500us | 0.625us a count |
| `SBUS_SCALE_FRSKY` (EdgeTX) | 992 is 1500us | 0.625us a count |
| `SBUS_SCALE_RADIOLINK` | 171 is 988us | 1024/1703us a count (0.601) |

Counts measured for a transmitter that shows 988, 1500 and 2012us at -100%,
0% and +100%:

| Receiver | -100% | 0% | +100% |
| --- | --- | --- | --- |
| Graupner GR-16 (Futaba style) | 205 | 1024 | 1841 |
| Radiolink R8XM behind a MULTI RadLink module | 171 | 1023 | 1874 |
| FrSky convention | 172 | 992 | 1811 |

`sbus_to_us()` works in integers, rounds to the nearest microsecond with a
half going up (FRSKY: 172 is 987.5us and gives 988us) and clamps to 800us to
2200us; the clamp is out of reach of the 11-bit range in every convention
(860us to 2159us). `sbus_from_us()` is its inverse: it rounds to the nearest
count, a half going up, and clamps to 0 to 2047. From the pulse of count 0
to that of count 2047 (860us to 2139us in FUTABA, 880us to 2159us in FRSKY, 885us to
2116us in RADIOLINK), `sbus_to_us(sbus_from_us(us))` returns `us`; outside it the
count is 0 or 2047. The other direction lands within 1 count of the start.
A value past `SBUS_SCALE_COUNT` reads as `SBUS_SCALE_FUTABA`.

Driver, `out_sbus.h`:

```c
bool out_sbus_bind(uint8_t pin);
bool out_sbus_send(uint8_t pin, const uint8_t *frame);
bool out_sbus_busy(uint8_t pin);
void out_sbus_release(uint8_t pin);
```

`out_sbus_bind()` returns true when the pin is bound; it refuses a pin no PIO
block can reach beside its other programs, a shortage of state machines or
DMA channels, and a second pin while `OUT_SBUS_MAX_PINS` are bound, and keeps
nothing it claimed. `out_sbus_send()` returns true when the frame started.
`out_sbus_busy()` is true while a frame is on the pin.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/sbus)
target_link_libraries(my_target PRIVATE rcbench_sbus rcbench_sbus_rp2350)
# Optional: another number of pins.
target_compile_definitions(my_target PRIVATE OUT_SBUS_MAX_PINS=2u)
```

`add_subdirectory()` comes after `pico_sdk_init()`. The driver is an INTERFACE
library: `out_sbus.c` compiles in the target that links it, and `sbus_tx.pio.h`
is generated in the build tree. A caller that only decodes or encodes links
`rcbench_sbus` alone. Both headers compile from C++. A host build links
`rcbench_sbus`; the folder `rp2350/` is added only where
`pico_generate_pio_header` exists.

## Trademarks

Futaba and S.BUS are names or trademarks of their respective owners; they
are used here only to say which receivers and devices this module works
with. The
project is not affiliated with them. No vendor code is included.
The full notice is in the repository's
[README](../../README.md#legal-notice-and-disclaimer) and in the section
"Trademarks" of [NOTICE](../../NOTICE).

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_sbus` | the decoder on the byte streams of a receiver and of a noisy line, and the encoder |
| `test_sbus_pio` | the PIO program run in a model of the state machine, its pad read back as a UART |
| `test_sbus_line` | the pin driver on a fake of the pico-sdk calls it makes |
