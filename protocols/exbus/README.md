# exbus

This module decodes and encodes the packets a JETI receiver (the EX Bus
master) sends: channel values, telemetry requests and JETIBOX requests, each
with a CRC-16 (cyclic redundancy check). It unpacks the channel block (data id
0x31). The module only reads: it has no function that builds an answer for the
slave side.

| Part | Files | Depends on |
|---|---|---|
| Core | `exbus.c`, `include/exbus.h` | C11 standard headers |
| RP2350 pin driver | none | |

The module has no pin driver. The wire is a 8N1 UART, not inverted, at 125000
or 250000 baud. The IOmcu's receiver line (`protocols/rxuart`, buses
`RXU_BUS_EXBUS` and `RXU_BUS_EXBUS_FAST`) delivers the bytes to the panel,
which links the core.

## Source

JETI model, "EX Bus communication protocol", version 1.21, 18.12.2013:
https://www.jetimodel.cz/uloz/c6d00c58-78ab-4c4d-9f15-34e84523479e.pdf/?1626095164
The decoder is written from that document. No other implementation is read.
The five packets the document prints (a channel packet, a telemetry request, a
JETIBOX request and two slave packets) are test vectors for the CRC.

## Constraints

- A master packet is the header bytes 0x3E or 0x3D and 0x01 or 0x03, the
  packet length including the header and the CRC, the packet id, data blocks
  (data id, length, data) and the CRC-16, low byte first. The smallest packet
  is 8 bytes. The document names no largest packet; the decoder holds 128
  bytes, which is 60 channels.
- Header 0x3E 0x03 is a packet that leaves the slave no answer slot. Header
  0x01 releases the bus for at least 4ms. Both carry channel values and both
  are taken.
- The CRC is the CRC-16 CCITT of the document's `crc_ccitt_update()`, start
  value 0, over every byte from the first up to the CRC. This is the
  reflected CRC-16 with the polynomial 0x1021 (CRC-16/KERMIT).
- The channel block has data id 0x31 and holds one 16-bit value for each
  channel, low byte first, 1/8us a count: 0x1F82 (8066) is 1008.25us.
- The master sends no channel packet while it has no channel values. There is
  no failsafe flag.
- A slave packet (header 0x3B) is not a master packet and is dropped. On a
  line nobody answers, none appears.
- A packet is whole when its length is reached; the decoder has no timing.
  After a wrong CRC or blocks that do not fill the packet it looks for the next
  header inside the bytes it held.

## Interface

```c
void     exbus_decoder_reset(exbus_decoder_t *d);
bool     exbus_decode_byte(exbus_decoder_t *d, uint8_t byte, exbus_packet_t *out);
uint16_t exbus_crc16(uint16_t crc, uint8_t data);
const uint8_t *exbus_block(const exbus_packet_t *p, uint8_t data_id, uint8_t *len);
unsigned exbus_channels(const exbus_packet_t *p, uint16_t *counts, unsigned max);
uint16_t exbus_to_us(uint16_t counts);
uint16_t exbus_from_us(uint16_t us);
size_t   exbus_encode(uint8_t head0, uint8_t head1, uint8_t id, uint8_t data_id,
                      const uint8_t *blk, size_t blk_len, uint8_t *out, size_t cap);
size_t   exbus_encode_channels(uint8_t head1, uint8_t id, const uint16_t *counts,
                               unsigned n, uint8_t *out, size_t cap);
```

`exbus_decode_byte()` returns true when `out` holds a packet whose header,
length, CRC and blocks are right. The decoder counts packets (`frames`), bytes dropped
looking for a packet (`resyncs`), packets with a wrong CRC (`bad_crc`) and
packets with a right CRC whose blocks do not fill them (`bad_form`).

## Use in another pico-sdk project

```cmake
add_subdirectory(protocols/exbus)
target_link_libraries(my_target PRIVATE rcbench_exbus)
```

The header compiles from C++. The caller supplies the received bytes.

## Trademarks

JETI and EX Bus are names or trademarks of their respective owners; they are
used here only to say which receivers this module works with. The project is
not affiliated with them. No vendor code is included. The full notice is in
the repository's [README](../../README.md#legal-notice-and-disclaimer) and in
the section "Trademarks" of [NOTICE](../../NOTICE).

## Tests

The suites run on the host. They are in `test/host` of the repository.

| Suite | Holds |
|---|---|
| `test_exbus` | the decoder on the byte streams of a receiver and of a noisy line: whole and cut packets, a wrong check value, bytes between packets, the counters |
