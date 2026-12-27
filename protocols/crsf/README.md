# crsf

This module decodes and encodes CRSF frames, the receiver-to-flight-controller
stream of the Crossfire protocol: a sync byte, a length, a type, a payload and
a CRC-8 (cyclic redundancy check). It unpacks the RC channels frame (type
0x16) and the link statistics frame (type 0x14).

| Part | Files | Depends on |
|---|---|---|
| Core | `crsf.c`, `include/crsf.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver. The wire is a 8N1 UART, not inverted. The
IOmcu's receiver line (`protocols/rxuart`, bus `RXU_BUS_CRSF`, 416666 baud)
delivers the bytes to the panel, which links the core.

## Source

TBS, "Crossfire protocol" (CRSF) specification:
https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md
The decoder is written from that document. No other implementation is read.
The two example frames the document prints (type 0x32, CRC 0x06 and 0x8E) are
test vectors.

## Constraints

- A frame is the sync byte, the length byte, the type byte, the payload and
  the CRC. The length byte counts the type, the payload and the CRC and is 2
  to 62; a frame is at most 64 bytes. The decoder takes sync byte 0xC8 (the
  flight controller's address). The document names other sync values (0x00 and
  device addresses) for frames between other devices; the decoder drops them.
- The CRC is CRC-8 with the polynomial 0xD5 and the start value 0, over the
  type and the payload.
- Type 0x16 holds 16 channels of 11 bits in 22 bytes, channel 1 first, least
  significant bit first. The count 992 is 1500us and one count is 5/8us. 172
  and 1811 are 988us and 2012us (the formula's values, rounded to the nearest
  microsecond); 0 is 880us and 2047 is 2159us. The document's macro truncates
  toward zero; this module rounds, so the two differ by at most 1us.
- Type 0x14 holds the uplink RSSI of two antennas (dBm times -1), the uplink
  link quality (%), the uplink SNR (dB), the active antenna, the RF profile
  and the power, then the downlink RSSI, link quality and SNR: 10 bytes. A
  frame longer than the document's fields is taken, and its extra bytes are
  ignored, as the document asks.
- There is no failsafe flag. The document says a receiver whose failsafe type
  is "cut" stops sending type 0x16; a receiver set to send failsafe values
  sends frames that look like any other.
- The decoder has no timing: a frame is whole when its length is reached. After
  a wrong CRC it looks for the next sync byte inside the bytes it held.
- The decoder has no clock. On a line that has gone idle the caller asks
  `crsf_decode_idle()` until it returns false: whole frames behind a wrong length
  byte come out, and the rest of the held bytes is dropped.
- A frame of a type this module does not unpack is decoded and returned with
  its payload; the caller ignores it.

## Interface

```c
void     crsf_decoder_reset(crsf_decoder_t *d);
bool     crsf_decode_byte(crsf_decoder_t *d, uint8_t byte, crsf_frame_t *out);
uint8_t  crsf_crc8(uint8_t crc, uint8_t value);
bool     crsf_unpack_channels(const uint8_t *payload, size_t len, uint16_t *ticks);
void     crsf_pack_channels(const uint16_t *ticks, uint8_t *payload);
uint16_t crsf_to_us(uint16_t ticks);
uint16_t crsf_from_us(uint16_t us);
bool     crsf_unpack_link(const uint8_t *payload, size_t len, crsf_link_t *out);
int16_t  crsf_rssi_dbm(const crsf_link_t *l);
size_t   crsf_encode(uint8_t type, const uint8_t *payload, size_t len,
                     uint8_t *out, size_t cap);
```

`crsf_decode_byte()` returns true when `out` holds a frame whose sync byte,
length and CRC are right. The decoder counts frames, bytes dropped looking for
a frame (`resyncs`) and complete frames with a wrong CRC (`bad_crc`).

`crsf_encode()` writes len + 4 bytes and returns that count, or 0 and leaves
`out` unchanged when the payload is over 60 bytes or `cap` is too small.

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/crsf)
target_link_libraries(my_target PRIVATE rcbench_crsf)
```

The header compiles from C++. The caller supplies the received bytes.

## Trademarks

TBS, Crossfire and CRSF are names or trademarks of their respective owners;
they are used here only to say which receivers this module works with. The
project is not affiliated with them. No vendor code is included. The full
notice is in the repository's
[README](../../README.md#legal-notice-and-disclaimer) and in the section
"Trademarks" of [NOTICE](../../NOTICE).

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_crsf` | the decoder on the byte streams of a receiver and of a noisy line: whole and cut frames, a wrong check value, bytes between frames, the counters |
