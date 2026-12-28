# rxuart

This module receives the bytes of a receiver's signal wire on one pin and
carries them, with the time each arrived, to a host. It reads the line: baud,
8N1 or 8E2, an inverted input, an idle pull. It does not know the frames on
it. The host finds them in the bytes with the decoder of the bus
(`protocols/sbus` for S.BUS). One bus is not a UART: the PPM (pulse-position
modulation) sum signal is carried as the edges of the pin, 2 bytes an edge,
and its decoder is `protocols/ppmin`.

| Part | Files | Depends on |
|---|---|---|
| Core | `rxu_cfg.c`, `rxu_ring.c`, `rxu_edge.c`, `rxu_burst.c`, `rxu_block.c`, 5 headers under `include/` | C11 standard headers |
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
| `RXU_BUS_PPM` | none: edges | | | up | none | 2400us |

The table says how the line is read. It does not say that a decoder for the
bus exists: SRXL2 is received without its handshake, so a receiver that waits
for the handshake sends nothing.

The state machine runs 16 cycles a bit. The divider at 150MHz is 93.75 for
100000 baud, 81.379 for 115200, 22.5 for 416666. `rxu_clock()` refuses a
divider under 4 and a bit time more than 500ppm off. The PPM bus has no baud
and no divider: its state machine runs at the system clock, divider 1.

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

## PPM edges

`RXU_BUS_PPM` carries a PPM sum signal as its edges, not as characters. The
program `rxu_ppm` in `rp2350/rxu_line.pio` is 5 words: every 2 cycles it reads
the pin, and when the level differs from the level it pushed last, it pushes
the new level (0 or 1) as one word and remembers it. The first sample after a
start is pushed, so the first word is the level of the pin at the start. The
IN count is 1, so only the pin is read. The program never sets a pin or a
direction.

| Item | Value |
|---|---|
| Clock | system clock, divider 1: 6.7ns a cycle at 150MHz |
| Word to the ring after an edge | 6 to 8 cycles, 40ns to 53ns (host model) |
| Shortest pulse that is two words at every phase of the edge | 17ns (host model); a shorter pulse is two words or none, never one |
| Edges the receive FIFO (first in, first out) holds | 4; a fifth is dropped and sets `FDEBUG.RXSTALL` |
| Time stamp | the 1us timer, written by the second DMA channel |

A dropped word leaves the next edge's word with the level of the edge before
it. The decoder finds two edges of one level in a row and drops the frame in
progress (`missed_edges` in `protocols/ppmin`).

`rxu_edge_take()` (`rxu_edge.c`) turns each ring entry into 2 bytes with the
entry's stamp:

| Byte | Bits |
|---|---|
| 0 | bits 0 to 7 of the interval since the edge before, in us |
| 1 | bits 0 to 6: bits 8 to 14 of the interval; bit 7: the level after the edge, 1 for high |

`rxu_edge_take()` returns whole edges only: an odd `max` is used as the even
number below it, and a `max` under 2 returns nothing. No byte of an edge is
kept between calls, so a record, a loss or a burst close never leaves half an
edge.

The interval is the difference of two stamps modulo 2^32, cut to 32767us
(`RXU_EDGE_DELTA_MAX`). The first edge after a start, a lap of the ring or a
loss has no edge before it and carries 32767us. `ppmin_edge()` takes the level
and the interval as they are.

The burst gap is 2400us (`RXU_EDGE_GAP_US`). The longest interval between two
edges inside a frame of 4 to 16 channels is 2200us and the sync slot is 2700us
or more, so a burst is one frame when the mark is 300us or less. A burst is
cut into records of 56 bytes, which is whole edges; a record that follows a
loss starts at the first byte of an edge. The record's stamp is the first
edge's. The reader of the block needs no knowledge of the format to keep the
pairs together: it takes the bytes of a record in pairs from the record's
start.

A reader that stalls long enough for the line to write the ring of 2048
entries right round loses it, as on the UART buses: 16 channels at 18ms
frames are 34 edges a frame, 1,889 edges a second, so the ring holds 1.08s.

Idle pull: up, as for the UART buses but S.BUS. A source that pushes and pulls
overrides it; an open-collector output needs it. With nothing connected the
line is high, no edge follows the first word, and the decoder shows no frame.

Level: 5.0V at most at the pin, no divider on the carrier; a source above it
needs the user's own divider. The pin is 3.3V logic through the carrier's 120
ohm series resistor. The pad's input current at 5.0V with the pull-up is not
measured, and no level of a transmitter's trainer jack is measured.

Source: the program is written from the RP2350 datasheet's PIO chapter and the
pico-sdk documentation, and it has the shape of this repository's pass-through
capture (`protocols/passthru/rp2350/pass.pio`). No program of another project
was read.

## Bursts and blocks

Bytes less than 4 character times apart are one burst. A burst is stored as
records of up to 56 bytes: 6 bytes of header (length, flags, the 32-bit timer
of the record's first byte) and the data. A longer burst continues in the next
record with `RXU_F_CONT`. Records are packed into blocks of 62 bytes; a record
is never cut across two blocks. `rxu_block_seal()` at the end of a pass seals
the block being filled only into an empty queue; while sealed blocks wait it
stays open, so two records of 31 bytes share a block. `rxu_block_flush()` seals
it whatever waits: at an acknowledgement, and when the next record does not
fit. The queue holds 16 blocks. A record that does not fit a full queue is
dropped, counted, and the next record stored says `RXU_F_DROP`. The host reads
the oldest block and acknowledges its sequence number (1 to 65535, then 1
again; never 0) to release it.

## Interface

`rxu_cfg.h`:

```c
const rxu_cfg_t *rxu_cfg_get(unsigned bus);
uint32_t rxu_char_us(const rxu_cfg_t *cfg);
uint32_t rxu_gap_us(const rxu_cfg_t *cfg);
bool     rxu_clock(uint32_t sys_hz, uint32_t baud, rxu_clock_t *out);
```

`rxu_ring.h`, `rxu_edge.h`, `rxu_burst.h`, `rxu_block.h`:

```c
void   rxu_ring_init(rxu_ring_t *r, bool nine, const uint32_t *stamps);
size_t rxu_ring_take(rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max);
bool   rxu_ring_take_lost(rxu_ring_t *r);
bool   rxu_ring_lapped(rxu_ring_t *r, const uint32_t *stamps, uint32_t head);
void   rxu_ring_skip(rxu_ring_t *r, const uint32_t *stamps, uint32_t head);
void   rxu_edge_init(rxu_edge_t *e);
void   rxu_edge_lost(rxu_edge_t *e);
size_t rxu_edge_take(rxu_edge_t *e, rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max);
void   rxu_burst_init(rxu_burst_t *b, rxu_block_t *sink, uint32_t gap_us);
void   rxu_burst_byte(rxu_burst_t *b, const rxu_ev_t *ev);
void   rxu_burst_idle(rxu_burst_t *b, uint32_t now_us);
void   rxu_burst_lost(rxu_burst_t *b);
void   rxu_block_init(rxu_block_t *b);
bool   rxu_block_put(rxu_block_t *b, const rxu_rec_t *rec);
void   rxu_block_seal(rxu_block_t *b);
void   rxu_block_flush(rxu_block_t *b);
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

`rxu_line_open()` claims 1 state machine, 11 words of program space (5 on the
PPM bus) and 2 DMA channels, and leaves the pad an input with its pull-down.
The caller keeps the rings (`rxu_rings_t`, 16KiB on an 8KiB boundary). `rxu_line_listen()` sets the
idle pull and, for S.BUS, inverts the input with `gpio_set_inover()`.
`rxu_line_quiesce()` is the first step of a stop that keeps what was received:
it disables the state machine, waits at most 2 character times (240us on
S.BUS; 20us on the PPM bus) until the receive FIFO is empty and both channels
stand on the same ring entry, and aborts the channels. It returns false when an entry did not arrive.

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

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_rxu_cfg` | each bus's baud, character format and gap, and the divider's limits |
| `test_rxu_ring` | the reader of the DMA (direct memory access) ring |
| `test_rxu_edge` | the edge reader of the PPM line |
| `test_rxu_burst` | the grouping of bytes into records |
| `test_rxu_block` | the queue of sealed blocks and its acknowledgements |
| `test_rxu_pio` | the PIO programs `rxu_rx8` and `rxu_rx9` run in a model of the state machine |
| `test_rxu_ppm_pio` | the PIO program `rxu_ppm`, run the same way |
| `test_rxu_line` | the pin driver on a fake of the pico-sdk calls it makes |
