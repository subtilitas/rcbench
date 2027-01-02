# sport

This module builds the poll of an S.Port (FrSky Smart Port) sensor and reads
the answer. It names current and pack voltage and gives them in 10mA and 10mV.

| Part | Files | Depends on |
|---|---|---|
| Core | `sport.c`, `include/sport.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver. `protocols/btline` carries the bytes on the
IOmcu of boards 1 and 2.

## Source

- PX4, [frsky_telemetry](https://github.com/PX4/PX4-Autopilot/tree/main/src/drivers/telemetry/frsky_telemetry)
  (BSD-3-Clause), the side of a sensor: 57,600 baud, one inverted wire, the
  layout of the frame, the stuffing, the check byte, the data IDs 0x0200 and
  0x0210, 0.1A and 0.01V a count, a poll every 12ms.
- yaapu, [FrSky SPort protocol specs](https://github.com/yaapu/FrskyTelemetryScript/wiki/FrSky-SPort-protocol-specs):
  the 28 IDs on the wire, the 16 data IDs of a kind, the answer of type 0x00.
- No document of the maker was found.

The code is written from these facts. No code is taken over.

## Constraints

- A poll is 0x7E and the ID byte. The ID byte holds the ID, 0 to 27, in bits 0
  to 4 and 3 check bits in bits 5 to 7.
- An answer is 8 bytes: type, data ID (2), value (4), check byte. Numbers go
  low byte first. Behind the type 0x7E goes out as 0x7D 0x5E and 0x7D as
  0x7D 0x5D, so an answer has 8 to 15 bytes: 1.4ms to 2.6ms.
- The check byte makes the sum of all 8 bytes 0xFF. Each carry goes back into
  the sum.
- Type 0x10 is a value. Type 0x00 says that the sensor has no new value.
- One answer carries one value. Current and voltage take 2 polls.
- A current is signed and holds up to 327.6A. A voltage holds up to 655.35V. A
  value past that is refused.
- The delay from poll to answer and the order in which a sensor sends its
  values are not measured.
- Two sensors of one kind under one ID have data IDs that differ in the last 4
  bits. The module hands out the data ID. The caller picks one.

## Interface

```c
bool           sport_id_byte(uint8_t id, uint8_t *out);
bool           sport_id_of(uint8_t byte, uint8_t *id);
bool           sport_poll(uint8_t id, uint8_t out[SPORT_POLL_BYTES]);
void           sport_rx_start(sport_rx_t *rx);
sport_result_t sport_rx_feed(sport_rx_t *rx, uint8_t byte, sport_value_t *out);
sport_kind_t   sport_kind(uint16_t id);
bool           sport_current_ca(const sport_value_t *v, int16_t *ca);
bool           sport_voltage_cv(const sport_value_t *v, uint16_t *cv);
size_t         sport_answer(uint8_t type, uint16_t id, uint32_t value,
                            uint8_t out[SPORT_ANSWER_MAX]);
```

`sport_rx_start()` follows each poll. `sport_rx_feed()` returns `SPORT_MORE`
until the frame ends, then once what it is.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/sport)
target_link_libraries(my_target PRIVATE rcbench_sport)
```

The header compiles from C++. The caller sends and receives the bytes.

## Trademarks

FrSky and S.Port are names or trademarks of their respective owners; they are
used here only to say which sensors this module works with. The project is not
affiliated with them. No vendor code is included. The full notice is in the
repository's [README](../../README.md#legal-notice-and-disclaimer) and in the
section "Trademarks" of [NOTICE](../../NOTICE).

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_sport` | the ID bytes, frames worked out by hand, every single wrong bit, stuffing at both ends, cut frames, the ranges, a made wire |
