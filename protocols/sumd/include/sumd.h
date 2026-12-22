/**
 * @file
 * @brief Graupner HoTT SUMD: 2 to 32 channels in a frame with a CRC-16.
 *
 * Implements the receiver-to-device direction of the SUMD data protocol as
 * "HoTT SUMD Data Protocol", document HoTT-SUMD-Spec, revision 01, dated
 * 06/12/12, which Graupner published:
 * https://www.deviationtx.com/media/kunena/attachments/98/HoTT-SUMD-Spec-REV01-12062012-pdf.pdf
 * Graupner and HoTT are names or trademarks of their respective owners; they
 * are used here only to say which receivers this module works with (NOTICE,
 * "Trademarks").  The decoder is written from that document and no other
 * implementation.
 *
 * The wire is a 115200 baud 8N1 UART, not inverted.  A frame is the vendor
 * byte 0xA8, a status byte, the channel count, a 16-bit big-endian word per
 * channel and a 16-bit CRC, high byte first.  The status byte is 0x01 for a
 * live frame and 0x81 for a frame whose channels are the transmitter's
 * failsafe values; every other status marks an invalid frame.  A channel word
 * is 8 times the pulse width in microseconds.  The receiver sends a frame
 * every 10ms (100Hz), the bytes of a frame less than 50us apart.
 *
 * The CRC is CRC-16 with the polynomial 0x1021, bytes taken high bit first,
 * over the header and the data.  The document gives the update function and
 * not the value the register starts at.  SUMD_CRC_SEED holds 0, the start of
 * the CRC-16/XMODEM that this update function makes.  A Graupner GR-16 set to
 * SUMD with 10 channels sends frames that pass with it (read on a bench on
 * 2026-12-22); a receiver of another make has not been read.  A decoder with a
 * wrong seed accepts no frame: it counts each as a CRC error and reports
 * nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_SUMD_H
#define RCBENCH_SUMD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SUMD_VENDOR          0xA8u  /**< byte 0: Graupner */
#define SUMD_STATUS_LIVE     0x01u  /**< byte 1: a live frame */
#define SUMD_STATUS_FAILSAFE 0x81u  /**< byte 1: the transmitter's failsafe */
#define SUMD_CH_MIN          2u     /**< fewest channels a frame holds */
#define SUMD_CH_MAX          32u    /**< most channels a frame holds */
#define SUMD_HEADER_BYTES    3u     /**< vendor, status, channel count */
#define SUMD_CRC_BYTES       2u     /**< the CRC, high byte first */
/** @brief Bytes of the longest frame: 3 + 2 x 32 + 2 = 69. */
#define SUMD_FRAME_MAX       (SUMD_HEADER_BYTES + 2u * SUMD_CH_MAX \
                              + SUMD_CRC_BYTES)
#define SUMD_CRC_POLY        0x1021u  /**< the CRC polynomial */
/** @brief The CRC register's start; see the file comment. */
#define SUMD_CRC_SEED        0u
/**
 * @brief Silence that ends a half-collected frame, us.
 *
 * The bytes of a frame are less than 50us apart and frames are 10ms apart.
 * 1000us is a chosen value between them, not one the document names.
 */
#define SUMD_GAP_US          1000u

/** @brief One SUMD frame: decoded, or to be encoded. */
typedef struct {
    uint16_t value[SUMD_CH_MAX]; /**< channel words, 8 per microsecond */
    uint8_t  n;                  /**< channels, 2 to 32 */
    bool     failsafe;           /**< status 0x81: failsafe values */
} sumd_frame_t;

/** @brief Decoder state for one SUMD byte stream. */
typedef struct {
    uint8_t  buf[2u * SUMD_FRAME_MAX]; /**< bytes of the frame being collected,
                                       from head on */
    uint8_t  head;                /**< where in buf the held bytes start */
    uint8_t  len;                 /**< bytes held */
    uint8_t  last[SUMD_FRAME_MAX]; /**< the newest complete frame */
    uint8_t  last_len;            /**< bytes of it, 0 before the first */
    uint32_t last_byte_us;        /**< arrival time of the last byte, us */
    bool     have_time;           /**< true once last_byte_us is set */
    uint16_t seed;                /**< the CRC register's start */

    uint32_t frames;   /**< frames decoded */
    uint32_t resyncs;  /**< bytes thrown away looking for a frame */
    uint32_t bad_crc;  /**< complete frames whose CRC was wrong */
} sumd_decoder_t;

/**
 * @brief Clears a decoder, the counters included, with the CRC seed
 *        SUMD_CRC_SEED.
 * @param d Decoder to clear.  NULL is ignored.
 */
void sumd_decoder_reset(sumd_decoder_t *d);

/**
 * @brief Sets the value the CRC register starts at.
 * @param d    Decoder.  NULL is ignored.
 * @param seed The start value.
 */
void sumd_decoder_seed(sumd_decoder_t *d, uint16_t seed);

/**
 * @brief Feeds one byte with the time it arrived; true when @p out holds a
 *        frame.
 *
 * A frame is taken only when its vendor byte, status, channel count and CRC
 * all hold.  A byte that cannot start or continue a frame is dropped and
 * counted in `resyncs`; after a wrong CRC the decoder looks for the next
 * vendor byte inside the bytes it held, so a frame that began inside the
 * broken one is not lost.  A silence of SUMD_GAP_US or more drops a
 * half-collected frame.
 *
 * @param d      Decoder state.  NULL returns false.
 * @param byte   Received byte.
 * @param now_us Arrival time of the byte, us; the 32-bit clock may wrap.
 * @param out    Receives the frame; may be NULL.
 * @return true when a frame with a right CRC completes.  Its bytes are
 *         copied to `last`; bytes that followed it inside the buffer stay in
 *         `buf` for the next call.
 */
bool sumd_decode_byte(sumd_decoder_t *d, uint8_t byte, uint32_t now_us,
                      sumd_frame_t *out);

/**
 * @brief The CRC update of the document: one byte into the register.
 * @param crc   The register.
 * @param value The byte.
 * @return The register after the byte.
 */
uint16_t sumd_crc16(uint16_t crc, uint8_t value);

/**
 * @brief The pulse width of a channel word, rounded to the nearest
 *        microsecond.
 * @param value The word.
 * @return The word over 8, 0 to 8192.
 */
uint16_t sumd_to_us(uint16_t value);

/**
 * @brief The channel word of a pulse width.
 * @param us The width, us; above 8191 the word saturates at 65535.
 * @return 8 times @p us.
 */
uint16_t sumd_from_us(uint16_t us);

/**
 * @brief Packs a frame into the bytes sent on the wire.
 * @param f   The frame; NULL returns 0.
 * @param out Receives 3 + 2n + 2 bytes; NULL returns 0.
 * @param cap Room in @p out.
 * @return Bytes written; 0 when an argument is NULL, the channel count is
 *         outside 2 to 32 or @p cap is too small, with @p out unchanged.
 */
size_t sumd_encode(const sumd_frame_t *f, uint8_t *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SUMD_H */
