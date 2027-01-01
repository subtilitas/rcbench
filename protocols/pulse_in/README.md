# pulse_in

This module reads an rpm sensor on one input pin. It stamps the rising edges
and gives their frequency and the rpm of the motor.

| Part | Files | Depends on |
|---|---|---|
| Core | `pulse_in.c`, `include/pulse_in.h` | C11 standard headers |
| RP2350 pin driver | `rp2350/pulse_cap.pio`, `rp2350/pulse_cap.c`, `rp2350/pulse_cap.h` | the core, pico-sdk |

No rcbench firmware links the module.

## Constraints

| Fact | Value |
|---|---|
| System clock | 150MHz (`PULSE_IN_SYS_HZ`); the capture refuses any other |
| Resolution | 4 clocks, 26.7ns; the counter has 32 bits and wraps every 114.5s |
| Frequency | 4Hz to 20kHz; above 20.2kHz there is no value (`PULSE_IN_FAST`) |
| Pulses a mechanical turn | 1 to 84 |
| Rpm | 240rpm to 1,200,000rpm at 1 pulse a turn, 17rpm to 85,714rpm at 14 |
| Window | the fewest whole turns of 20ms or more; where a turn is longer than 250ms, the pulses that fit into 250ms |
| No pulse | `PULSE_IN_QUIET` 250ms after the newest edge |
| PIO and DMA | 10 instruction words, 1 state machine, 1 DMA channel |
| Memory | a ring of 4,096 bytes on a 4,096-byte boundary, a reader of about 2,100 bytes |

- PIO is the RP2350's programmable input/output, DMA its direct memory access.
- The capture serves one pin at a time. The pin is never driven. Its pull-up
  is on while the capture runs, which serves an open collector and an output
  that drives both levels.
- The sensor's own limits are the caller's: the pin is high from 2.0V and low
  under 0.8V.

## Pulses a turn

`pulse_in_per_turn(poles, per_eturn)` gives the pulses of a sensor on one
motor phase: half the motor's magnets times the pulses the sensor gives in one
electrical turn. That number is a parameter. For the SM-Modellbau sensor 2213
it is not documented; a wrong guess between 1 and 2 halves or doubles the rpm.
For an optical or magnetic sensor the pulses are the marks on the part that
turns.

## Hold-off

A rise counts after the line has been low for the hold-off, sampled every
26.7ns. One high sample in between starts it again. Chatter on a rise and on a
fall ends in short lows, so a pulse is counted once.

- `PULSE_IN_HOLD_NS` is 5,000ns. The range is 1ns to 25,000ns, in steps of
  26.7ns, rounded up.
- The sensor's low has to be longer than the hold-off.
- A high pulse of 46.7ns or longer after a long low is one more pulse. The
  hold-off does not remove a single spike there.

One missing or one added edge changes the value by one pulse of the window
until the window has passed it: 1 in 21 at 1kHz and 7 pulses a turn.

## Loss

The ring holds 1,024 edges, 51ms at 20kHz and 5ms at the 200kHz that the 5us
hold-off lets through. These end the window and set `overrun`:

- the DMA channel lapped the reader;
- the state machine found its FIFO (first in, first out) full and dropped an
  edge;
- two calls of `pulse_in_step()` are more than 57.2s apart.

The next value follows after 20ms of new pulses or more.

## Facts from the RP2350 datasheet

Build 2025-07-29 of the
[datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf).

| Fact | Section | Use here |
|---|---|---|
| The input synchroniser adds 2 cycles | 11.5.6.3 | it cancels in every difference |
| With `FJOIN_RX` the receive FIFO is 8 words deep and the transmit FIFO is gone; a change empties both | 11.5.3, SHIFTCTRL | the hold-off goes through the transmit FIFO before the join |
| A push that does not block drops the word of a full FIFO and sets `FDEBUG.RXSTALL` | 11.4.6.2 | `pulse_cap_dropped()` |
| `TRANS_COUNT` mode 0xF runs without an end | 12.6.2.2.1 | the channel never stops |
| `RING_SIZE` n wraps the address on 2^n bytes, up to 32,768 | CTRL | n is 12 |
| With a wrapping address `WRITE_ADDR` is not corrected for transfers in flight | 12.6.1 | the reader leaves a slot that still holds an older word for the next call |
| An abort needs the channel's enable cleared first (RP2350-E5) | Appendix E | `pulse_cap_stop()` |
| The pull-down does not overcome the leakage of an open pin, the pull-up does (RP2350-E9) | Appendix E | the pull-up |
| The timers tick from `clk_ref` | 8.5.1 | with `clk_sys` from the same crystal the counter does not drift against the timer |

## Interface

Core, `pulse_in.h`:

```c
uint64_t pulse_in_ticks(uint64_t us);
uint32_t pulse_in_hold_ticks(uint32_t ns);
uint32_t pulse_in_per_turn(uint32_t poles, uint32_t per_eturn);
void     pulse_in_init(pulse_in_t *p);
bool     pulse_in_step(pulse_in_t *p, const volatile uint32_t *ring,
                       uint32_t wr, uint64_t now, bool dropped,
                       uint32_t per_turn, pulse_in_reading_t *out);
```

Driver, `pulse_cap.h`:

```c
pulse_cap_result_t       pulse_cap_start(uint8_t pin, uint32_t hold_ns);
void                     pulse_cap_stop(void);
bool                     pulse_cap_running(void);
uint64_t                 pulse_cap_start_us(void);
const volatile uint32_t *pulse_cap_ring(void);
uint32_t                 pulse_cap_wr(void);
bool                     pulse_cap_dropped(void);
```

One pass, every 20ms:

```c
pulse_in_reading_t r;
const bool     dropped = pulse_cap_dropped();   /* before the position */
const uint32_t wr      = pulse_cap_wr();        /* before the time */
const uint64_t now     = pulse_in_ticks(time_us_64() - pulse_cap_start_us());
if (pulse_in_step(&p, pulse_cap_ring(), wr, now, dropped, per_turn, &r)
    && r.state == PULSE_IN_RUNS) {
    show(r.rpm, r.age_ms);
}
```

`r.rpm` and `r.chz` (0.01Hz) hold a value in the state `PULSE_IN_RUNS` only.
`pulse_in_init()` follows every `pulse_cap_start()`.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/pulse_in)
target_link_libraries(my_target PRIVATE
    rcbench_pulse_in rcbench_pulse_in_rp2350)
```

`add_subdirectory()` comes after `pico_sdk_init()`. The driver is an
INTERFACE library: `pulse_cap.c` compiles in the target that links it, and
`pulse_cap.pio.h` is generated in the build tree. The headers compile from
C++. A host build links `rcbench_pulse_in` alone.

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_pulse_in` | the reader and the window: range, missing and double edges, silence, wraps, laps |
| `test_pulse_pio` | the PIO program in a model of the state machine, and the reader behind it with jitter and chatter |
| `test_pulse_cap` | the driver on a fake of the pico-sdk calls it makes |
