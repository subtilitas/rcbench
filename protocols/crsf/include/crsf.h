/**
 * @file
 * @brief CRSF: the receiver-to-flight-controller stream, with the RC
 *        channels frame and the link statistics frame unpacked.
 *
 * Implements the receive side of the Crossfire serial protocol as written in
 * the TBS Crossfire protocol specification:
 * https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md
 * TBS, Crossfire and CRSF are names or trademarks of their respective
 * owners; they are used here only to say which receivers this module works
 * with (NOTICE, "Trademarks").  The decoder is written from that document
 * and no other implementation.
 *
 * The wire is a 8N1 UART, not inverted, at 416666 baud on the flight
 * controller side of a receiver.  A frame is a sync byte, a length byte, a
 * type byte, the payload and a CRC-8 (polynomial 0xD5, start value 0, over
 * the type and the payload).  The length byte counts the type, the payload
 * and the CRC, and is 2 to 62; a frame is at most 64 bytes with the sync and
 * length bytes.  The decoder takes frames whose sync byte is 0xC8, the
 * address of the flight controller.
 *
 * Type 0x16 carries 16 channels of 11 bits in 22 bytes, least significant bit
 * first; 992 is 1500us and one count is 5/8us.  A receiver in failsafe either
 * stops sending type 0x16 or sends the failsafe values: the frame has no
 * failsafe flag.  Type 0x14 carries the link statistics.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_CRSF_H
#define RCBENCH_CRSF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CRSF_SYNC            0xC8u  /**< sync byte: the flight controller */
#define CRSF_LEN_MIN         2u     /**< smallest length byte: type + CRC */
#define CRSF_LEN_MAX         62u    /**< largest length byte */
#define CRSF_FRAME_MAX       64u    /**< bytes of the longest frame */
#define CRSF_PAYLOAD_MAX     60u    /**< bytes of the longest payload */
#define CRSF_CRC_POLY        0xD5u  /**< the CRC-8 polynomial */
#define CRSF_TYPE_LINK_STATS 0x14u  /**< link statistics */
#define CRSF_TYPE_RC         0x16u  /**< RC channels, packed */
#define CRSF_RC_PAYLOAD      22u    /**< bytes of the RC channels payload */
#define CRSF_CHANNELS        16u    /**< channels of an RC frame */
#define CRSF_LINK_PAYLOAD    10u    /**< bytes of the link statistics */
#define CRSF_TICKS_CENTER    992u   /**< the count of 1500us */
#define CRSF_TICKS_MAX       2047u  /**< the largest count: 11 bits */

/** @brief One frame the decoder took. */
typedef struct {
    uint8_t type;                       /**< the type byte */
    uint8_t len;                        /**< payload bytes, 0 to 60 */
    uint8_t payload[CRSF_PAYLOAD_MAX];  /**< the payload */
} crsf_frame_t;

/** @brief The link statistics (type 0x14) the screen shows. */
typedef struct {
    uint8_t up_rssi_ant1; /**< uplink RSSI of antenna 1, dBm times -1 */
    uint8_t up_rssi_ant2; /**< uplink RSSI of antenna 2, dBm times -1 */
    uint8_t up_lq;        /**< uplink link quality, % */
    int8_t  up_snr;       /**< uplink SNR, dB */
    uint8_t active_ant;   /**< the best antenna */
    uint8_t rf_profile;   /**< the RF profile: 4, 50 or 150 frames a second */
    uint8_t up_rf_power;  /**< the transmit power code */
    uint8_t down_rssi;    /**< downlink RSSI, dBm times -1 */
    uint8_t down_lq;      /**< downlink link quality, % */
    int8_t  down_snr;     /**< downlink SNR, dB */
} crsf_link_t;

/** @brief Decoder state for one CRSF byte stream. */
typedef struct {
    uint8_t  buf[2u * CRSF_FRAME_MAX]; /**< bytes of the frame being collected,
                                       from head on */
    uint8_t  head;                /**< where in buf the held bytes start */
    uint8_t  len;                 /**< bytes held */
    uint8_t  last[CRSF_FRAME_MAX]; /**< the newest complete frame */
    uint8_t  last_len;            /**< bytes of it, 0 before the first */

    uint32_t frames;   /**< complete frames of any type */
    uint32_t resyncs;  /**< bytes thrown away looking for a frame */
    uint32_t bad_crc;  /**< complete frames whose CRC was wrong */
} crsf_decoder_t;

/**
 * @brief Clears a decoder, the counters included.
 * @param d Decoder to clear.  NULL is ignored.
 */
void crsf_decoder_reset(crsf_decoder_t *d);

/**
 * @brief Feeds one byte; true when @p out holds a frame.
 *
 * A frame is taken when its sync byte is 0xC8, its length byte is 2 to 62 and
 * its CRC is right, whatever its type.  A byte that cannot start a frame is
 * dropped and counted in `resyncs`.  After a wrong CRC the decoder looks for
 * the next sync byte inside the bytes it held, so a frame that began inside
 * the broken one is not lost.  The decoder has no timing: a frame is whole
 * when its length is reached.
 *
 * @param d    Decoder state.  NULL returns false.
 * @param byte Received byte.
 * @param out  Receives the frame; may be NULL.
 * @return true when a frame with a right CRC completes.  Its bytes are
 *         copied to `last`; bytes that followed it inside the buffer stay in
 *         `buf` for the next call.
 */
bool crsf_decode_byte(crsf_decoder_t *d, uint8_t byte, crsf_frame_t *out);

/**
 * @brief Looks through the held bytes on a line that has gone idle: no byte
 *        will complete what is not whole, so a held start is given up and the
 *        bytes behind it are searched.
 *
 * Call it until it returns false; no byte is held then.  Every byte given up
 * is counted in `resyncs`, a whole frame with a wrong CRC in `bad_crc`.
 *
 * @param d   Decoder state.  NULL returns false.
 * @param out Receives the frame; may be NULL.
 * @return true when a whole frame with a right CRC was among them; the bytes
 *         behind it are held still.
 */
bool crsf_decode_idle(crsf_decoder_t *d, crsf_frame_t *out);

/**
 * @brief The CRC-8 of the specification: polynomial 0xD5, start 0.
 * @param crc   The register.
 * @param value The byte.
 * @return The register after the byte.
 */
uint8_t crsf_crc8(uint8_t crc, uint8_t value);

/**
 * @brief Unpacks an RC channels payload.
 * @param payload The payload.
 * @param len     Its length; 22 or more.
 * @param ticks   Receives 16 counts, 0 to 2047.
 * @return true when @p len is at least 22; false leaves @p ticks unchanged.
 */
bool crsf_unpack_channels(const uint8_t *payload, size_t len,
                          uint16_t *ticks);

/**
 * @brief Packs 16 counts into an RC channels payload.
 * @param ticks   16 counts; each is cut to 11 bits.
 * @param payload Receives 22 bytes.
 */
void crsf_pack_channels(const uint16_t *ticks, uint8_t *payload);

/**
 * @brief The pulse width of a count: (ticks - 992) x 5/8 + 1500, rounded to
 *        the nearest microsecond.
 * @param ticks The count.
 * @return 880 for 0, 1500 for 992, 2159 for 2047; a count above 2047 is
 *         treated as 2047.
 */
uint16_t crsf_to_us(uint16_t ticks);

/**
 * @brief The count of a pulse width; the inverse of crsf_to_us() within one
 *        count.
 * @param us The width, us.
 * @return The count, clamped to 0 to 2047.
 */
uint16_t crsf_from_us(uint16_t us);

/**
 * @brief Reads a link statistics payload.
 * @param payload The payload.
 * @param len     Its length; 10 or more.
 * @param out     Receives the fields.
 * @return true when @p len is at least 10; false leaves @p out unchanged.
 */
bool crsf_unpack_link(const uint8_t *payload, size_t len, crsf_link_t *out);

/**
 * @brief The uplink RSSI of the stronger antenna.
 * @param l The statistics.
 * @return dBm, 0 to -255.  An antenna that reports 0 is taken as absent;
 *         0 when both do.
 */
int16_t crsf_rssi_dbm(const crsf_link_t *l);

/**
 * @brief Writes a frame: sync 0xC8, length, type, payload, CRC.
 * @param type    The type byte.
 * @param payload The payload, or NULL for none.
 * @param len     Its length, 0 to 60.
 * @param out     Receives len + 4 bytes.
 * @param cap     Room in @p out.
 * @return Bytes written; 0 for a payload over 60 bytes, a NULL @p out or too
 *         small a @p cap, with @p out unchanged.
 */
size_t crsf_encode(uint8_t type, const uint8_t *payload, size_t len,
                   uint8_t *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_CRSF_H */
