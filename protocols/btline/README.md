# btline

This module sends a few characters on one wire, lets the wire go and receives
the answer. It is the line of a telemetry sensor that answers when it is
polled. It can also listen without sending.

| Part | Files | Depends on |
|---|---|---|
| Core | `btl_form.c`, `include/btl_form.h` | C11 standard headers |
| RP2350 pin driver | `rp2350/btline.pio`, `rp2350/btl_line.c`, `rp2350/btl_line.h` | the core, pico-sdk |

## Line formats

| Format | Baud | Character | Wire rests | Meant for |
|---|---|---|---|---|
| `BTL_57600_8N1_INV` | 57,600 | 8 data, 1 stop | low | S.Port |
| `BTL_19200_8N1` | 19,200 | 8 data, 1 stop | high | HoTT |
| `BTL_125000_8N1` | 125,000 | 8 data, 1 stop | high | JETI EX Bus |
| `BTL_9600_9O2` | 9,600 | 9 data, odd parity, 2 stop | high | JETI EX |
| `BTL_100000_8E2_INV` | 100,000 | 8 data, even parity, 2 stop | low | S.BUS2 |

The IOmcu uses `BTL_57600_8N1_INV` and no other.

## Constraints

| Fact | Value |
|---|---|
| PIO and DMA | 12 instruction words, 1 state machine, 2 DMA channels |
| Bit | 16 cycles of the state machine; 10ppm off at most at 150MHz |
| Poll | 1 to 16 characters, behind one idle bit |
| Release | one bit after the start of the last stop bit |
| Answer | up to 64 characters; the next poll drops what was not taken |
| Sender | read without pauses at 3% fast and 3% slow |
| Start bit | low at the edge and 8 cycles later; a shorter low is no character |

- PIO is the RP2350's programmable input/output, DMA its direct memory access.
- `tools/pio_budget.py` reserves 20 words for the program: the most that fit
  beside the PD mini and 4 bidirectional DShot outputs.
- The program counts no time. The caller decides when an answer is late.
- A wire held at the busy level is one character with a low stop bit.
- The pull-down of an RP2350 A2 does not hold an open pin low (erratum
  RP2350-E9). A wire that rests low is held by the sensor. Whether a sensor
  does that while nobody sends is not measured.

## Interface

Core, `btl_form.h`:

```c
const btl_form_t *btl_form(unsigned id);
uint32_t   btl_chars_us(const btl_form_t *form, unsigned n);
bool       btl_clock(uint32_t sys_hz, const btl_form_t *form, btl_clock_t *out);
unsigned   btl_stream(const btl_form_t *form, const uint16_t *chars, unsigned n,
                      uint32_t words[BTL_TX_WORDS]);
btl_char_t btl_decode(const btl_form_t *form, uint32_t word);
```

Driver, `btl_line.h`:

```c
void           btl_line_init(btl_line_t *line);
btl_line_err_t btl_line_open(btl_line_t *line, unsigned pin, unsigned form);
bool           btl_line_send(btl_line_t *line, const uint16_t *chars, unsigned n);
bool           btl_line_listen(btl_line_t *line);
unsigned       btl_line_take(btl_line_t *line, btl_char_t *out, unsigned max,
                             bool *lost);
void           btl_line_park(btl_line_t *line);
void           btl_line_close(btl_line_t *line);
```

No call waits for the wire. `btl_line_park()` makes the pad an input before it
stops the DMA channels.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/btline)
target_link_libraries(my_target PRIVATE
    rcbench_btline rcbench_btline_rp2350)
```

`add_subdirectory()` comes after `pico_sdk_init()`. The driver is an INTERFACE
library: `btl_line.c` compiles in the target that links it, and
`btline.pio.h` is generated in the build tree. The headers compile from C++. A
host build links `rcbench_btline` alone.

## Trademarks

FrSky, S.Port, Graupner, HoTT, JETI, EX Bus, Futaba and S.BUS2 are names or
trademarks of their respective owners; they are used here only to say which
wire a format belongs to. The project is not affiliated with them. No vendor
code is included. The full notice is in the repository's
[README](../../README.md#legal-notice-and-disclaimer) and in the section
"Trademarks" of [NOTICE](../../NOTICE).

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_btl_form` | the formats, the divider, every value there and back |
| `test_btl_pio` | the PIO program in a model of the state machine |
| `test_btl_line` | the driver on a fake of the pico-sdk calls it makes |
