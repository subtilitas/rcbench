/**
 * @file
 * @brief JETI EX Bus: the master's packets, read only, with the channel
 *        block unpacked.
 *
 * Implements the receiving side of the EX Bus packets a JETI receiver (the
 * master) sends, as written in "EX Bus communication protocol", version 1.21
 * of 18.12.2013:
 * https://www.jetimodel.cz/uloz/c6d00c58-78ab-4c4d-9f15-34e84523479e.pdf/?1626095164
 * JETI and EX Bus are names or trademarks of their respective owners; they
 * are used here only to say which receivers this module works with (NOTICE,
 * "Trademarks").  The decoder is written from that document and no other
 * implementation.  This module only reads: it never builds an answer for the
 * slave side.
 *
 * The wire is a 8N1 UART, not inverted, at 125000 baud (low speed) or 250000
 * baud (high speed); the master picks one and does not change it.  A packet
 * is two header bytes (0x3E or 0x3D, then 0x01 or 0x03), the packet length
 * including the header and the CRC, a packet id, then data blocks of a data
 * id, a length and the data, and a 16-bit CRC, low byte first.  The CRC is
 * the CRC-16 CCITT of the document's `crc_ccitt_update()`, starting at 0, over
 * every byte from the first.  The channel block has data id 0x31 and holds
 * 16-bit values, low byte first, 1/8us a count.  The master sends no channel
 * packet while it has no channel values: there is no failsafe flag.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_EXBUS_H
#define RCBENCH_EXBUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EXBUS_HEAD_CHANNELS  0x3Eu  /**< first header byte of a channel packet */
#define EXBUS_HEAD_REQUEST   0x3Du  /**< first header byte of a request */
#define EXBUS_KIND_ANSWER    0x01u  /**< second header byte: the bus is released */
#define EXBUS_KIND_NO_ANSWER 0x03u  /**< second header byte: no answer slot */
#define EXBUS_ID_CHANNELS    0x31u  /**< data id of the channel block */
#define EXBUS_ID_TELEMETRY   0x3Au  /**< data id of a telemetry request */
#define EXBUS_ID_JETIBOX     0x3Bu  /**< data id of a JETIBOX menu request */
#define EXBUS_LEN_MIN        8u     /**< bytes of the smallest packet */
/**
 * @brief Bytes of the longest packet the decoder holds.  The document gives no
 *        limit; 128 holds 24 channels (56 bytes) twice over.
 */
#define EXBUS_LEN_MAX        128u
#define EXBUS_CH_MAX         60u    /**< channels the longest packet holds */

/** @brief One packet the decoder took. */
typedef struct {
    uint8_t len;                   /**< bytes of the packet, 8 to 128 */
    uint8_t bytes[EXBUS_LEN_MAX];  /**< the packet, header to CRC */
} exbus_packet_t;

/** @brief Decoder state for one EX Bus byte stream. */
typedef struct {
    uint8_t  buf[EXBUS_LEN_MAX]; /**< bytes of the packet being collected */
    uint8_t  len;                /**< bytes held in buf */

    uint32_t packets;   /**< complete packets of any kind */
    uint32_t resyncs;   /**< bytes thrown away looking for a packet */
    uint32_t bad_crc;   /**< complete packets whose CRC was wrong */
    uint32_t bad_form;  /**< packets with a right CRC whose blocks do not fill them */
} exbus_decoder_t;

/**
 * @brief Clears a decoder, the counters included.
 * @param d Decoder to clear.  NULL is ignored.
 */
void exbus_decoder_reset(exbus_decoder_t *d);

/**
 * @brief Feeds one byte; true when @p out holds a packet.
 *
 * A packet is taken when its header bytes are 0x3E or 0x3D and 0x01 or 0x03,
 * its length byte is 8 to 128, its CRC is right and its data blocks fill it
 * exactly.  A byte that cannot start a packet is dropped and counted in
 * `resyncs`.  After a wrong CRC, or a packet whose blocks do not fill it, the
 * decoder looks for the next header inside the bytes it held.  The decoder has
 * no timing.
 *
 * @param d    Decoder state.  NULL returns false.
 * @param byte Received byte.
 * @param out  Receives the packet; may be NULL.
 * @return true when a packet completes.
 */
bool exbus_decode_byte(exbus_decoder_t *d, uint8_t byte, exbus_packet_t *out);

/**
 * @brief The CRC update of the document, one byte.
 * @param crc  The register.
 * @param data The byte.
 * @return The register after the byte.
 */
uint16_t exbus_crc16(uint16_t crc, uint8_t data);

/**
 * @brief The data block of a packet with a data id.
 * @param p       The packet.
 * @param data_id The id to look for.
 * @param len     Receives the block's length; may be NULL.
 * @return The block's first byte inside @p p, or NULL when the packet has no
 *         such block.
 */
const uint8_t *exbus_block(const exbus_packet_t *p, uint8_t data_id,
                           uint8_t *len);

/**
 * @brief The channel values of a packet's channel block.
 * @param p      The packet.
 * @param counts Receives up to @p max counts, 1/8us each.
 * @param max    Room in @p counts.
 * @return The channels in the block (0 when the packet has none), also when
 *         that is more than @p max; only @p max are written.
 */
unsigned exbus_channels(const exbus_packet_t *p, uint16_t *counts,
                        unsigned max);

/**
 * @brief The pulse width of a count, rounded to the nearest microsecond.
 * @param counts The count, 1/8us.
 * @return The count over 8, 0 to 8192.
 */
uint16_t exbus_to_us(uint16_t counts);

/**
 * @brief The count of a pulse width.
 * @param us The width, us; above 8191 the count saturates at 65535.
 * @return 8 times @p us.
 */
uint16_t exbus_from_us(uint16_t us);

/**
 * @brief Writes a packet with one data block.
 * @param head0   0x3E or 0x3D.
 * @param head1   0x01 or 0x03.
 * @param id      The packet id.
 * @param data_id The block's data id.
 * @param blk     The block's data, or NULL for none.
 * @param blk_len Its length.
 * @param out     Receives 8 + blk_len bytes.
 * @param cap     Room in @p out.
 * @return Bytes written; 0 for a header outside the two pairs, a block that
 *         makes the packet over 128 bytes, a NULL @p out or too small a
 *         @p cap, with @p out unchanged.
 */
size_t exbus_encode(uint8_t head0, uint8_t head1, uint8_t id, uint8_t data_id,
                    const uint8_t *blk, size_t blk_len, uint8_t *out,
                    size_t cap);

/**
 * @brief Writes a channel packet: header 0x3E, @p head1, data id 0x31.
 * @param head1  0x01 or 0x03.
 * @param id     The packet id.
 * @param counts The channel values, 1/8us each.
 * @param n      The channels, 0 to 60.
 * @param out    Receives 8 + 2n bytes.
 * @param cap    Room in @p out.
 * @return Bytes written; 0 on a refusal, as exbus_encode().
 */
size_t exbus_encode_channels(uint8_t head1, uint8_t id, const uint16_t *counts,
                             unsigned n, uint8_t *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_EXBUS_H */
