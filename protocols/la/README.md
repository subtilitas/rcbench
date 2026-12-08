# la

This module is the bench logic analyser (LA). The LA samples up to 4
pins of an RP2350 and drives none of them. The core checks a capture
request against a board's pin table, defines the capture formats,
evaluates the trigger over a stream of edges, with a UART (universal
asynchronous receiver-transmitter) decoder for byte patterns, and runs a
capture session with its console words. The driver loads the PIO
(programmable input/output) programs and their DMA (direct memory access)
and takes the pads.

The module has two parts.

| Part | Files | Depends on |
|---|---|---|
| Core | `la_cfg.c`, `la_board.c`, `la_uart.c`, `la_trig.c`, `la_run.c`, `la_con.c`, `include/la_cfg.h`, `include/la_fmt.h`, `include/la_uart.h`, `include/la_trig.h`, `include/la_run.h`, `include/la_con.h` | C11 standard headers |
| RP2350 driver | `rp2350/la_edge.pio`, `rp2350/la_raw.pio`, `rp2350/la_cap.c`, `rp2350/la_cap.h` | pioasm 2.x (`.pio_version 1`: `wait jmppin` is RP2350 only), pico-sdk `hardware_pio`, `hardware_dma`, `hardware_gpio`, `hardware_timer` |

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
- `la_run.c` runs a capture session on a board's hardware through
  `la_ops_t`: the bank and pin checks, the pins taken and given back, the
  copy out of the engine's ring, the trigger, the end, the byte stream and
  its CRC-32.
- `la_con.c` holds the console words `la`, `la pins`, `la arm`, `la stop`,
  `la clear` and `la dump`.
- `rp2350/la_cap.c` loads a program into a PIO block with room, runs its
  DMA and takes the pads; it fills `la_ops_t` on boards 1 and 2.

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
- Capacity at the board table's buffer, boards 1 and 2: 408KiB
  (417,792B, `LA_BUF_MODULE`), the RAM of the logic analyser image
  `rcbench-iomcu-la` (firmware/iomcu/src/la_hw.h). `la_run_init()` takes
  a smaller buffer, and the capacities follow it:

  | Mode | Unit | 408KiB (the LA image) | 384KiB (its console build) |
  |---|---|---|---|
  | Edge | 5B an event | 83,558 events | 78,643 events |
  | Edge with a UART trigger (a ring) | 5B an event, a power of two | 8,192 events | 8,192 events |
  | Raw, span 1 to 4 pins | 4 bits a sample | 835,584 samples | 786,432 samples |
  | Raw, span 5 to 8 pins | 1B a sample | 417,792 samples | 393,216 samples |

  The remote servo node's table: 4,096 events of 8B (32KiB). No image runs
  the LA on the remote servo node.
- The pre-trigger share is 0 to 90%. It applies to a capture that runs as
  a ring until the CPU sees the trigger: the UART trigger, and every
  trigger on the remote servo node. A trigger the PIO program waits for
  starts the record, and nothing is kept before it.
- The UART trigger: edge mode, 300 baud up to a bit of 4 stamp ticks
  (250,000 baud at 1us stamps), 1 to 8 bytes. A framing error clears the
  bytes seen. A sender off by 3% decodes.
- The timeout is 1 to 600,000ms.
- The session refuses `la arm` while a capture runs, while the bank is
  ARMED, while an ARM request waits, and during an update session or a
  trial image. An ARM request ends a running capture in the same pass and
  keeps its data. STOP and the failsafe leave it running and are counted.
- A pin the LA takes is a plain SIO input with the pull asked for. It is
  checked every pass: a pin found with another function, its output enable
  on or its output enable overridden ends the capture (`end=pin`) and is
  not set back. Every other taken pin returns to the IO_BANK0 control
  word, PADS_BANK0 word and output latch saved at `la arm`.
- Edge mode copies a staging ring of 1,024 events (8KiB) into the buffer
  every pass. The ring covers a pass of 250us at 4.1 million edges a
  second and a 42ms flash window at 24,381. A copy that falls a whole ring
  behind counts one `overflow` and goes on at the newest event. A state
  lost on a full FIFO or behind a DMA bus error counts one `dropped`.
  Either loss makes a UART trigger drop the byte in progress and the
  pattern bytes seen; a trigger fired on a copy that lapped is taken
  back, and after a drop the trigger only counts the events of that pass
  and the next.
- A UART trigger fires at the last byte's stop bit. The events from the
  first byte's start bit to that stop bit count against the share after
  the trigger.
- After the end the CRC-32 of the byte stream takes 512B a pass.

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
void          la_trig_lost(la_trig_t *t, uint32_t state);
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

`la_run.h`, `la_con.h`:

```c
void     la_run_init(la_run_t *r, const la_board_t *b, const la_ops_t *ops,
                     void *ctx, void *buf, uint32_t buf_bytes);
la_arm_t la_run_arm(la_run_t *r, const la_req_t *q, char *why, size_t n);
bool     la_run_stop(la_run_t *r);
bool     la_run_clear(la_run_t *r);
void     la_run_pass(la_run_t *r, bool arm);
void     la_run_note_off(la_run_t *r);
void     la_run_status(const la_run_t *r, la_status_t *s);
uint32_t la_run_read(const la_run_t *r, uint32_t off, uint8_t *dst, uint32_t n);
uint8_t  la_run_news(la_run_t *r);
uint32_t la_crc32(uint32_t crc, const uint8_t *p, size_t n);
void     la_con_init(la_con_t *c, la_run_t *run, const la_con_io_t *io);
bool     la_con_line(la_con_t *c, char **tok, unsigned n);
void     la_con_pass(la_con_t *c);
```

`la_run_read()` gives the finished capture as one byte stream, oldest
event first: edge mode, the stamps (32 bits little-endian each), then the
states (8 bits each, 32 bits little-endian on the remote servo node); raw
mode, the samples packed as `la_fmt.h` gives them. `la_status_t` holds its
length in bytes and its CRC-32 (IEEE 802.3).

`rp2350/la_cap.h`:

```c
la_start_t la_cap_start(const la_plan_t *p, const la_req_t *r, void *buf,
                        la_ring_t *ring);
uint32_t   la_cap_head(void);
bool       la_cap_stalled(void);
void       la_cap_halt(void);
void       la_cap_release(void);
uint32_t   la_cap_now_us(void);
void       la_cap_pad_save(uint8_t gpio, la_pad_t *pad);
void       la_cap_pad_take(uint8_t gpio, la_pull_t pull);
bool       la_cap_pad_driven(uint8_t gpio);
void       la_cap_pad_restore(uint8_t gpio, const la_pad_t *pad);
bool       la_cap_pad_blind(uint8_t gpio);
```

The CMake lines of a pico-sdk project, after `pico_sdk_init()`:

```cmake
add_subdirectory(protocols/la)
target_link_libraries(my_target PRIVATE rcbench_la_rp2350)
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
`test/host/test_la_console.c` runs the session and the console words
against a model of the pins, the bank and the engine: every refusal of
`la arm` with every pad left as it was, a taken pin returned as found, a
held pin watched and never written, an ARM request in each state, a pin
found driving, the edge copy and its lap, the first-edge and UART
triggers, raw samples, the timeout, STOP and the failsafe, the remote
servo node's running ring, `la pins` and `la dump` at the console's pace,
and the CRC-32. The driver `rp2350/la_cap.c` compiles in the logic
analyser image `rcbench-iomcu-la` only.

## Trademarks

DShot is the name of a protocol; it is used here only to say which pads
read 0. The project claims no right in the name. The full notice is in the
repository's [README](../../README.md#legal-notice-and-disclaimer) and in
the section "Trademarks" of [NOTICE](../../NOTICE).

## Licence

MIT. Every file carries `SPDX-License-Identifier: MIT`.
