# la

This module is the core of the bench logic analyser (LA). The LA samples
up to 4 pins of an RP2350 and drives none of them. The core checks a
capture request against a board's pin table, defines the capture formats,
and evaluates the trigger over a stream of edges, with a UART (universal
asynchronous receiver-transmitter) decoder for byte patterns.

The module has two parts.

| Part | Files | Depends on |
|---|---|---|
| Core | `la_cfg.c`, `la_board.c`, `la_uart.c`, `la_trig.c`, `include/la_cfg.h`, `include/la_fmt.h`, `include/la_uart.h`, `include/la_trig.h` | C11 standard headers |
| PIO programs | `rp2350/la_edge.pio`, `rp2350/la_raw.pio` | pioasm 2.x (`.pio_version 1`: `wait jmppin` is RP2350 only) |

There is no pin driver: no DMA (direct memory access) setup and no code
that loads a PIO (programmable input/output) program.

- `rp2350/la_edge.pio`, `la_edge` (9 words): edge mode. It pushes the
  span at the start, then after every change; the span is read every 2
  cycles (13.3ns at 150MHz).
- `rp2350/la_raw.pio`, `la_raw4` and `la_raw8` (8 words each): raw mode
  for a span of 1 to 4 and 5 to 8 pins, one `in pins` every n cycles,
  autopush at 32 bits, shift right.
- Entry points: `start` (no trigger; in edge mode also the first-edge
  trigger), `high` and `low` (level, on the JMP pin), `edge` (raw mode's
  first-edge trigger).

- `la_fmt.h` holds the capture formats: the edge layouts, the ring view and
  the raw sample packing.
- `la_cfg.c` checks a request and returns a plan or one refusal.
- `la_board.c` holds the pin tables of rcbench's three IOmcu boards.
- `la_uart.c` decodes 8N1 bytes from the edges of one line.
- `la_trig.c` evaluates a trigger over the events of a capture.

## Constraints

- 1 to 4 pins a capture. Every pin is an input; the LA never drives it.
- A pin the bench holds is watched, not refused: its holder keeps driving
  it. The plan names those pins (`watched`).
- Refused pins: not on the board, ADC (analog-to-digital converter) pins,
  pins without a connector on the carrier (GPIO 20, 21), the CAN (Controller Area
  Network) controller's SPI (Serial Peripheral Interface) and INT on GPIO 8
  to 12, the sensor bus, any bus the caller names busy, and pins whose
  input is off (a plain DShot or PPM pad reads 0).
- The span: the state holds the contiguous pins from the lowest selected
  pin to the highest, at most 8. A span that holds a CAN SPI, sensor bus or
  busy pin is refused, also when that pin is not selected. Unselected pins
  inside the span are recorded, such as the heartbeat on GPIO 3.
- The remote servo node has no LA program. It reads the pass-through
  capture's ring: GPIO 16 to 33, state bit k for GPIO 16 + k, edge mode
  only.
- Raw rates are 150MHz / n for whole n from 6 to 65,535: 25MHz down to
  2,289Hz. The divider is the nearest whole n.
- Capacity, boards 1 and 2 (96KiB, 98,304B):

  | Mode | Unit | Capacity |
  |---|---|---|
  | Edge | 5B an event | 19,660 events |
  | Edge with a UART trigger (a ring) | 5B an event, a power of two | 8,192 events |
  | Raw, span 1 to 4 pins | 4 bits a sample | 196,608 samples |
  | Raw, span 5 to 8 pins | 1B a sample | 98,304 samples |

  The remote servo node: 4,096 events of 8B (32KiB).
- The pre-trigger share is 0 to 90%. It applies to a capture that runs as
  a ring until the CPU sees the trigger: the UART trigger, and every
  trigger on the remote servo node. A trigger the PIO program waits for
  starts the record, and nothing is kept before it.
- The UART trigger: edge mode, 300 baud up to a bit of 4 stamp ticks
  (250,000 baud at 1us stamps), 1 to 8 bytes. A framing error clears the
  bytes seen. A sender off by 3% decodes.
- The timeout is 1 to 600,000ms.

## Interface

`la_fmt.h`:

```c
uint32_t  la_edge_capacity(uint32_t bytes, uint32_t event_bytes);
uint32_t *la_edge_stamps(void *buf);
uint8_t  *la_edge_states(void *buf, uint32_t cap);
bool      la_edges_at(const la_edges_t *e, uint32_t i, uint32_t *state, uint32_t *stamp);
uint8_t   la_raw_bits(uint32_t width);
uint32_t  la_raw_capacity(uint32_t bytes, uint32_t width);
uint8_t   la_raw_get(const uint8_t *buf, uint8_t bits, uint32_t k);
void      la_raw_put(uint8_t *buf, uint8_t bits, uint32_t k, uint8_t v);
```

`la_cfg.h`, `la_uart.h`, `la_trig.h`:

```c
void          la_req_default(la_req_t *r);
la_err_t      la_cfg_check(const la_board_t *b, const la_req_t *r,
                           const la_pinstate_t *s, la_plan_t *out);
int           la_cfg_text(const la_plan_t *p, char *buf, size_t n);
void          la_uart_init(la_uart_t *u, uint32_t baud, uint32_t stamp_hz, uint8_t level);
la_uart_res_t la_uart_edge(la_uart_t *u, uint8_t level, uint32_t stamp,
                           uint32_t index, la_uart_byte_t *out);
la_uart_res_t la_uart_until(la_uart_t *u, uint32_t now, la_uart_byte_t *out);
void          la_trig_init(la_trig_t *t, const la_trigdef_t *d, const la_plan_t *p);
bool          la_trig_event(la_trig_t *t, uint32_t state, uint32_t stamp);
bool          la_trig_idle(la_trig_t *t, uint32_t now);
uint32_t      la_trig_ring(la_trig_t *t, const uint32_t *stamps, const uint8_t *states,
                           uint32_t cap, uint32_t from, uint32_t count);
```

A check, then the trigger over a capture's ring:

```c
la_req_t r;
la_plan_t p;
la_req_default(&r);
r.pin_count = 1;
r.pins[0] = 13;
r.trig.kind = LA_TRIG_UART;
r.trig.gpio = 13;
r.trig.baud = 19200;
r.trig.len = 2;
r.trig.pattern[0] = 0x55;
r.trig.pattern[1] = 0xAA;
if (la_cfg_check(&la_board_rbmod, &r, NULL, &p) != LA_OK) {
    char line[64];
    la_cfg_text(&p, line, sizeof(line)); /* "gpio 13 is ..." */
}
la_trig_t t;
la_trig_init(&t, &r.trig, &p);
la_trig_ring(&t, stamps, states, p.capacity, first, count);
```

## Tests

`test/host/test_la_cfg.c` holds every refusal and its line, the span of 8
and 9 pins, the divider at 6 and 65,535, the capacities and the packing.
`test/host/test_la_pio.c` assembles the PIO programs, holds them to
`test/host/fixtures/la_*_words.txt` and runs them in a model of the
state machine: event 0 and the first change, a 2-cycle pulse, the level
wait, raw packing at 4 and 8 bits, the dividers 6 and 65,535, and the
stamp's lag at 1us and 83.3ns. The firmware build of boards 1 and 2 holds
pioasm's words to the same fixtures.
`test/host/test_la_trig.c` holds each trigger, a pattern across the end of
a ring, a low stop bit, senders 3% and 6% off, and stamps that wrap inside
a byte.

## Trademarks

DShot is the name of a protocol; it is used here only to say which pads
read 0. The project claims no right in the name. The full notice is in the
repository's [README](../../README.md#legal-notice-and-disclaimer) and in
the section "Trademarks" of [NOTICE](../../NOTICE).

## Licence

MIT. Every file carries `SPDX-License-Identifier: MIT`.
