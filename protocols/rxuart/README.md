# rxuart

This module receives the bytes of a receiver's signal wire on one pin and
carries them, with the time each arrived, to a host. It reads the line: baud,
8N1 or 8E2, an inverted input, an idle pull. It does not know the frames on
it. The host finds them in the bytes with the decoder of the bus
(`protocols/sbus` for S.BUS).

| Part | Files | Depends on |
|---|---|---|
| Core | `rxu_cfg.c`, `rxu_ring.c`, `rxu_burst.c`, `rxu_block.c`, 4 headers under `include/` | C11 standard headers |
| RP2350 pin driver | `rp2350/rxu_line.pio`, `rp2350/rxu_line.c`, `rp2350/rxu_line.h` | pico-sdk 2.3.0 |

## Constraints

- Plain C11. Every header has `extern "C"` guards and compiles by itself as
  C11 and as C++17.
- Includes the C standard headers and nothing outside this folder. No heap, no
  floating point, no global or static mutable state.
- The line receives and never drives. No instruction of the PIO programs sets
  the pin's direction or level.
- Non-blocking. Every function returns without waiting for the wire.

## Line formats

| Bus | Baud | Format | Input | Idle pull | Character | Burst gap |
|---|---|---|---|---|---|---|
| `RXU_BUS_SBUS` | 100000 | 8E2 | inverted | down | 120us | 480us |
| `RXU_BUS_IBUS` | 115200 | 8N1 | | up | 87us | 348us |
| `RXU_BUS_SUMD` | 115200 | 8N1 | | up | 87us | 348us |
| `RXU_BUS_CRSF` | 416666 | 8N1 | | up | 25us | 100us |
| `RXU_BUS_SRXL2` | 115200 | 8N1 | | up | 87us | 348us |
| `RXU_BUS_EXBUS` | 125000 | 8N1 | | up | 80us | 320us |
| `RXU_BUS_EXBUS_FAST` | 250000 | 8N1 | | up | 40us | 160us |

The table says how the line is read. It does not say that a decoder for the
bus exists: SRXL2 is received without its handshake, so a receiver that waits
for the handshake sends nothing.

The state machine runs 16 cycles a bit. The divider at 150MHz is 93.75 for
100000 baud, 81.379 for 115200, 22.5 for 416666. `rxu_clock()` refuses a
divider under 4 and a bit time more than 500ppm off.

## Reception

- The program waits for a start bit, samples each bit in its middle, tests the
  first stop bit in its middle, and pushes the character as one word. A low
  stop bit is a framing error: the word is pushed with the stop bit clear and
  the program waits for the line to go high, so a line held low is one word.
- Parity is checked by the reader (`rxu_ring_take()`): even, over the data
  and the parity bit.
- A sender up to 3% fast or slow that sends 8N1 with no gap between
  characters is received; 8E2 up to 5% fast or 4% slow. At 8% the program
  loses characters (`test/host/test_rxu_pio.c`).
- There is no start-bit filter. A low pulse shorter than half a bit that is
  followed by an idle line reads as the byte 0xFF with a good stop bit; in
  8E2 its parity bit is wrong and the reader flags it.
- Two chained DMA channels write each word and the 1us timer into two rings of
  2048 entries (16KiB). The reader writes nothing into them. The slot before the
  reader's tail holds the stamp of the last entry read; a slot that changed
  means the line wrote the ring right round (2048 entries or more, a stall of
  at least 178ms at 87us a character). The reader then gives up the ring,
  jumps to the DMA head, counts a lap and 2048 lost entries (how many were
  written is unknown past one ring), and reports one loss through
  `rxu_ring_take_lost()` before any byte after it. A stalled FIFO or a DMA
  error is handled the same way: `rxu_ring_skip()` gives up the entries
  waiting, counted exactly, because the lost character's place among them is
  unknown. The loss ends the burst under way, so the next byte starts a new
  record that carries `RXU_F_LOST`: no record spans a loss.

## Bursts and blocks

Bytes less than 4 character times apart are one burst. A burst is stored as
records of up to 56 bytes: 6 bytes of header (length, flags, the 32-bit timer
of the record's first byte) and the data. A longer burst continues in the next
record with `RXU_F_CONT`. Records are packed into blocks of 62 bytes; a record
is never cut across two blocks. The queue holds 4 blocks. A block that does not
fit a full queue is dropped, counted, and the next record stored says
`RXU_F_DROP`. The host reads the oldest block and acknowledges its sequence
number (1 to 65535, then 1 again; never 0) to release it.

## Interface

`rxu_cfg.h`:

```c
const rxu_cfg_t *rxu_cfg_get(unsigned bus);
uint32_t rxu_char_us(const rxu_cfg_t *cfg);
uint32_t rxu_gap_us(const rxu_cfg_t *cfg);
bool     rxu_clock(uint32_t sys_hz, uint32_t baud, rxu_clock_t *out);
```

`rxu_ring.h`, `rxu_burst.h`, `rxu_block.h`:

```c
void   rxu_ring_init(rxu_ring_t *r, bool nine, const uint32_t *stamps);
size_t rxu_ring_take(rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max);
bool   rxu_ring_take_lost(rxu_ring_t *r);
void   rxu_ring_skip(rxu_ring_t *r, const uint32_t *stamps, uint32_t head);
void   rxu_burst_init(rxu_burst_t *b, rxu_block_t *sink, uint32_t gap_us);
void   rxu_burst_byte(rxu_burst_t *b, const rxu_ev_t *ev);
void   rxu_burst_idle(rxu_burst_t *b, uint32_t now_us);
void   rxu_burst_lost(rxu_burst_t *b);
void   rxu_block_init(rxu_block_t *b);
bool   rxu_block_put(rxu_block_t *b, const rxu_rec_t *rec);
void   rxu_block_seal(rxu_block_t *b);
uint16_t rxu_block_front(const rxu_block_t *b, uint16_t *regs);
bool   rxu_block_ack(rxu_block_t *b, uint16_t seq);
```

`rp2350/rxu_line.h`:

```c
rxu_line_err_t rxu_line_open(rxu_line_t *line, rxu_rings_t *rings,
                             unsigned pin, unsigned bus);
void   rxu_line_listen(rxu_line_t *line);
bool   rxu_line_quiesce(rxu_line_t *line);
void   rxu_line_park(rxu_line_t *line);
size_t rxu_line_take(rxu_line_t *line, rxu_ev_t *out, size_t max, bool *lost);
void   rxu_line_close(rxu_line_t *line);
```

`rxu_line_open()` claims 1 state machine, 11 words of program space and 2 DMA
channels, and leaves the pad an input with its pull-down. The caller keeps the
rings (`rxu_rings_t`, 16KiB on an 8KiB boundary). `rxu_line_listen()` sets the
idle pull and, for S.BUS, inverts the input with `gpio_set_inover()`.
`rxu_line_quiesce()` is the first step of a stop that keeps what was received:
it disables the state machine, waits at most 2 character times (240us on
S.BUS) until the receive FIFO is empty and both channels stand on the same ring
entry, and aborts the channels. It returns false when an entry did not arrive.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/rxuart)
target_link_libraries(my_target PRIVATE rcbench_rxuart rcbench_rxuart_rp2350)
```

## Trademarks

S.BUS is a name or trademark of Futaba; SRXL2 of Spektrum; EX Bus of Jeti;
SUMD of Graupner; iBUS of FlySky; CRSF of Team BlackSheep. They are used here
only to say which line format a table row is. The project is not affiliated
with them. No vendor code is included. The full notice is in the repository's
[README](../../README.md#legal-notice-and-disclaimer) and in the section
"Trademarks" of [NOTICE](../../NOTICE).
