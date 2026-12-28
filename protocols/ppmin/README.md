# ppmin

This module decodes a PPM (pulse-position modulation) sum signal: 4 to 16
channels on one wire, fed one edge at a time. It is the receiving side; the
sending side is `protocols/ppm`.

| Part | Files | Depends on |
|---|---|---|
| Core | `ppmin.c`, `include/ppmin.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver. The IOmcu's receiver line (`protocols/rxuart`)
times the edges; the decoder takes the level after each edge and the time
since the edge before, in microseconds. The caller supplies both.

## Source

There is no specification of the PPM sum signal. The decoder is written from
two public pages and from the physics of the signal, and no other
implementation is read:

- Wikipedia, "Pulse-position modulation", section on PPM encoding for radio
  control: https://en.wikipedia.org/wiki/Pulse-position_modulation
- EdgeTX manual, model setup pages "Internal / External RF" and "Trainer":
  https://manual.edgetx.org/color-radios/model-settings/model-setup/internal-external-rf
  https://manual.edgetx.org/color-radios/model-settings/model-setup/trainer

What each page gives, and what it does not:

| Fact | Where it comes from |
|---|---|
| A frame is about 22.5ms and "can vary between implementation" | Wikipedia |
| The fixed pulse (mark) is 0.3ms; a channel is the time of the other level plus the mark, which is the servo pulse width | Wikipedia |
| A start (sync) period of more than 2ms ends the frame | Wikipedia |
| The article describes up to 8 channels | Wikipedia |
| A transmitter sets the frame length, the pulse length and the polarity; the frame length follows the channel count | EdgeTX manual; it gives no numbers |
| 4 to 16 channels, channel slot 700us to 2300us | the project's brief |
| Every other value in the table below | chosen here, with the reason given |

The mark of Wikipedia's description is the low level (idle high); EdgeTX lists
the polarity as a setting, so both occur. The module accepts both.

## Rules and chosen values

A slot is the time from one rising edge to the next. A frame is the run of
channel slots between two sync slots. Each rule has a counter in
`ppmin_stats_t`.

| Rule | Value | Source | Result and counter |
|---|---|---|---|
| Channels in a frame | 4 to 16 (`PPMIN_CH_MIN`, `PPMIN_CH_MAX`) | project's brief | a frame outside it is dropped: `bad_count` |
| Channel slot | 700us to 2300us, both included (`PPMIN_SLOT_MIN_US`, `PPMIN_SLOT_MAX_US`) | project's brief | outside it, and below the sync slot: the frame in progress is dropped, `bad_slot` |
| Sync slot | 2700us or more (`PPMIN_SYNC_MIN_US`) | chosen: the longest channel slot plus 400us, so a slot that is a little long does not read as a sync slot | closes the frame in progress and starts the next |
| Slots from 2301us to 2699us | | chosen: the gap between the two ranges is not a valid slot | `bad_slot` |
| Shortest interval between two edges | 20us (`PPMIN_GLITCH_US`) | chosen: a mark of 100us is the shortest expected (the EdgeTX pages give no range of the pulse length), and ringing after an edge on a 120ohm line is expected to last a few microseconds (not measured) | the frame in progress is dropped and the decoder waits for the next sync slot: `glitches` |
| Two edges of one level in a row | | the signal alternates, so one edge was missed | the frame in progress is dropped, the decoder waits for the next sync slot: `missed_edges` |
| Channel count lock | the first frame is shown when the frame before it had the same count (`PPMIN_LOCK_FIRST`, 2); a new count needs 3 frames in a row (`PPMIN_LOCK_CHANGE`) | chosen: PPM has no check value, and one missed edge merges two slots (the count falls by 1) while one spurious pair splits a slot (the count rises by 1) | frames before the lock: `pending`; a frame with another count while locked: `bad_count` |
| Largest interval told apart | 32767us (`PPMIN_DELTA_MAX`) | chosen: the link carries an interval in 15 bits | a longer interval is cut to it and is a sync gap |

A drop never changes the lock, and ends a run of frames with a new count: the
3 frames are consecutive complete frames.

The polarity is the level that is long in the sync slot, which is the idle
level; the mark is the other level. `mark_us` is the mean of the mark
intervals of the frame's channel slots and its sync slot, rounded to the
nearest microsecond.

The rising edge that ends a sync slot may be the start of a spurious pulse,
and the width of a pulse is known only at the edge that ends it. The decoder
therefore does nothing with that rising edge but note it. At the next edge,
if it alternates in level and is 20us or more after the rising edge, the sync
slot stands: the frame in progress is shown, the channel-count lock and the
counters take it, and the next frame starts. If the next edge is a glitch or
repeats the level, the frame in progress is dropped and nothing of it is shown
or counted (`glitches` or `missed_edges` counts the edge). `ppmin_resync()` and
`ppmin_init()` between the two edges drop it as well.

Channel 1 of a frame is therefore one frame old when it is shown, plus the
first mark of the next frame in a positive signal and its first space in a
negative one (the next edge after the rising edge): 18ms to 40ms for the frame
lengths expected, plus up to about 2ms. A frame whose sync slot is ended by
a spurious pulse is lost, and so is the frame after it, which the decoder
collects only from the next sync slot.

## Constraints

- An edge measured to 1us gives a slot error of at most 1us when both edges
  are stamped by the same clock. The error of the capture hardware is not
  measured.
- A missed edge is found when two edges of one level follow each other. A
  missed pair of edges (a whole mark) merges two slots; the frame is
  then dropped by the channel count when the merged slot is in range, and by
  the slot rules when it is not. Two merges and two splits in one frame that
  leave the count unchanged are not found (not measured).
- A change of count by a transmitter shows no frame for 2 frames (the 3rd
  frame with the new count is shown).
- Silence is not detected by the decoder, which has no clock. The caller
  watches for a frame in time and calls `ppmin_init()` after a silence it does
  not trust. The first edge after the silence is then a reference and the
  decoder waits for a sync slot.
- `ppmin_stamp()` takes a 16-bit stamp: an interval of 65536us or more reads as
  a shorter one. `ppmin_edge()` with a saturated interval does not have this
  limit.
- A sync gap of 32767us or more is cut to 32767us (`PPMIN_DELTA_MAX`) by the
  interval it comes in, so `frame_us` of such a frame is a lower bound. The
  slot rules are not affected. Frame lengths of 18ms to 40ms with 4 or more
  channels of 700us or more leave a sync gap under 36.5ms; a transmitter with
  a longer frame and few channels is measured short.
- No failsafe flag exists in the signal. The module reports none.
- The level and the 5V limit of a wire are the board's concern, not the
  module's.

## Interface

```c
void ppmin_init(ppmin_t *d);
bool ppmin_edge(ppmin_t *d, bool level, uint16_t delta_us, ppmin_frame_t *out);
bool ppmin_stamp(ppmin_t *d, bool level, uint16_t stamp_us, ppmin_frame_t *out);
void ppmin_resync(ppmin_t *d);
void ppmin_stats(const ppmin_t *d, ppmin_stats_t *out);
```

`ppmin_edge()` and `ppmin_stamp()` return true when `out` holds a frame:
`n` slot widths in `slot_us`, `mark_us`, `negative` (the mark is the low
level) and `frame_us`. `ppmin_resync()` drops the frame in progress and keeps
the lock; use it after a lost record. No static state, no heap, no float.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/ppmin)
target_link_libraries(my_target PRIVATE rcbench_ppmin)
```

The header compiles from C++. The caller supplies the edges and the time
between them.

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_ppmin` | the decoder on edge streams built from channel widths, a frame length, a mark and a polarity |
| `test_rxu_ppm_pio` | the decoder behind the PIO program of `rxuart` |
