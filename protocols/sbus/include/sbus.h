/**
 * @file
 * @brief Futaba S.BUS: sixteen channels in twenty-five bytes.
 *
 * Implements the S.BUS protocol of Futaba in both directions.  Futaba and
 * S.BUS are names or trademarks of their respective owners; they are used
 * here only to say which receivers and devices this module works with
 * (NOTICE, "Trademarks").
 *
 * The wire is an inverted 8E2 UART (universal asynchronous
 * receiver-transmitter) at 100 kbaud.  This file decodes the bytes a
 * receiver sends, encodes the bytes of a frame to send and turns each byte
 * into the 12 bits of its character as the pad carries them.  The RP2350
 * pin driver in rp2350/ sends those characters; no pin driver receives.
 *
 * S.BUS has no checksum and no escaping.  A frame is a header byte, a
 * bit-packed payload and a footer, and the header value 0x0F is an ordinary
 * value inside channel data, so the header alone cannot locate a frame start:
 * a decoder that trusts it locks onto the middle of a frame and reports
 * sixteen plausible channels that are all wrong.
 *
 * The frame boundary is the gap.  Frames arrive every 7ms or 14ms and take
 * 3ms to send, so there are at least 4ms of silence between them, against
 * 120 microseconds between bytes within one.  The decoder is fed a timestamp
 * per byte and frames on that gap; the header and footer confirm.
 *
 * Two flags outrank the channels.  failsafe means the receiver has lost the
 * transmitter and is generating the values it sends; frame lost means this
 * frame did not arrive intact.  Anything driven from S.BUS input treats
 * failsafe as a stop, not as sixteen valid channels.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_SBUS_H
#define RCBENCH_SBUS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Frame layout: byte count, header byte and channel count. */
#define SBUS_FRAME_BYTES 25u   /**< bytes per frame, header to footer */
#define SBUS_HEADER      0x0Fu /**< first byte of every frame */
#define SBUS_FOOTER      0x00u /**< last byte of a frame the encoder writes */
#define SBUS_CHANNELS    16u   /**< channels per frame */

/** @brief Raw channel range: eleven bits. */
#define SBUS_RAW_MIN 0u
#define SBUS_RAW_MAX 2047u   /**< the highest raw value */

/**
 * @brief The two ends of the range a transmitter at its endpoints actually
 *        sends, and what they mean in microseconds.
 *
 * Not the raw limits: 172 and 1811 are what the protocol settled on, and a
 * receiver can send outside them.
 */
#define SBUS_RAW_1000US 172u  /**< raw value of a 1000us pulse */
#define SBUS_RAW_2000US 1811u /**< raw value of a 2000us pulse */

/**
 * @brief Silence that means a frame boundary.
 *
 * Bytes within a frame are 120 microseconds apart at 100 kbaud 8E2; frames are
 * at least 4ms apart. Two milliseconds sits clear of both, so it cannot split
 * a frame and cannot join two.
 */
#define SBUS_GAP_US 2000u

/**
 * @name The line
 * 100000 baud, 8 data bits, even parity, 2 stop bits: a character is 12 bit
 * times, 120us, and a frame of 25 characters 3000us.
 * @{
 */
#define SBUS_BAUD         100000u /**< bits a second                        */
#define SBUS_CHAR_BITS    12u     /**< start, 8 data, parity, 2 stop        */
#define SBUS_CHAR_US      120u    /**< one character, in us                 */
#define SBUS_FRAME_US     (SBUS_FRAME_BYTES * SBUS_CHAR_US) /**< 3000us    */
/** @} */

/**
 * @name Frame periods a sender uses
 * The OUTPUTS page names a period by its frame rate in Hz, which is the
 * period rounded to a whole number: 71 for 14000us, 143 for 7000us.
 * @{
 */
#define SBUS_PERIOD_US       14000u /**< the normal period, in us           */
#define SBUS_PERIOD_FAST_US   7000u /**< the high speed period, in us       */
#define SBUS_RATE_HZ            71u /**< SBUS_PERIOD_US as a rate           */
#define SBUS_RATE_FAST_HZ      143u /**< SBUS_PERIOD_FAST_US as a rate      */
/** @} */

/** @brief Flag bits in byte 23. */
#define SBUS_FLAG_CH17       0x01u /**< digital channel 17 */
#define SBUS_FLAG_CH18       0x02u /**< digital channel 18 */
#define SBUS_FLAG_FRAME_LOST 0x04u /**< frame did not arrive intact */
#define SBUS_FLAG_FAILSAFE   0x08u /**< receiver is in failsafe */

/** @brief One S.BUS frame: decoded, or to be encoded. */
typedef struct {
    uint16_t channel[SBUS_CHANNELS]; /**< 0..2047, as sent */
    bool     ch17;                   /**< the two digital channels */
    bool     ch18;                      /**< digital channel 18 */
    /** @brief This frame did not arrive intact at the receiver. */
    bool     frame_lost;
    /**
     * @brief The receiver has lost the transmitter and is generating these
     *        values.
     */
    bool     failsafe;
} sbus_frame_t;

/** @brief Decoder state for one S.BUS byte stream. */
typedef struct {
    uint8_t  buf[SBUS_FRAME_BYTES]; /**< bytes of the frame being collected */
    uint8_t  len;                   /**< bytes held in buf */
    uint32_t last_byte_us;          /**< arrival time of the last byte, in us */
    bool     have_time;             /**< true once last_byte_us is set */

    /* Diagnostics, for the analyser view. */
    uint32_t frames;        /**< frames decoded */
    uint32_t resyncs;       /**< bytes thrown away looking for a boundary */
    uint32_t bad_footer;    /**< right length, right header, wrong tail */
} sbus_decoder_t;

/**
 * @brief Clear a decoder, including its diagnostic counters.
 *
 * @param d  Decoder to clear.  NULL is ignored.
 */
void sbus_decoder_reset(sbus_decoder_t *d);

/**
 * @brief Feed one byte with the time it arrived; true when @p out holds a
 *        frame.
 *
 * @p now_us paces the framing.  A gap of SBUS_GAP_US or more starts a new
 * frame, whatever was half-collected before it; the gap is the only reliable
 * boundary this protocol has.
 *
 * @param d       Decoder state.  NULL returns false.
 * @param byte    Received byte.
 * @param now_us  Arrival time of the byte, in us.
 * @param out     Receives the frame; may be NULL.
 * @return true when a frame with a valid footer completes.
 */
bool sbus_decode_byte(sbus_decoder_t *d, uint8_t byte, uint32_t now_us,
                      sbus_frame_t *out);

/**
 * @brief Microseconds for a raw channel value, clamped to a sane pulse.
 *
 * @param raw  Raw channel value.
 * @return Pulse width in us, clamped to 800 to 2200.
 */
uint16_t sbus_to_us(uint16_t raw);

/**
 * @brief Raw channel value for a pulse width: the inverse of sbus_to_us().
 *
 * The same line as sbus_to_us(), 1000us = 172 and 2000us = 1811, solved for
 * the raw value, rounded to the nearest and halves away from 1000us, then
 * clamped to SBUS_RAW_MIN to SBUS_RAW_MAX.  1500us is a half and gives 992.
 *
 * The microseconds are those of this line, not of every device.  A device
 * that reads 0.625us per count from 880us puts 1811 at 2011.9us, 11.9us
 * higher, and 172 at 987.5us, 12.5us lower; these figures are worked out
 * from the formula and not measured on a device.  A caller that holds a
 * ceiling on the pulse a device produces applies it in raw counts.
 *
 * For every @p us from 895 to 2144, sbus_to_us(sbus_from_us(us)) == us.
 * Below 895us the result is 0 and above 2144us it is 2047, which
 * sbus_to_us() reads as 895us and 2144us.  The other direction does not
 * round-trip: 2048 raw values share 1250 pulse widths, so
 * sbus_from_us(sbus_to_us(raw)) is within one count of @p raw.
 *
 * @param us  Pulse width in us.  Every value is accepted.
 * @return Raw channel value, 0 to 2047.
 */
uint16_t sbus_from_us(uint16_t us);

/**
 * @brief Pack a frame into the SBUS_FRAME_BYTES bytes sent on the wire.
 *
 * Byte 0 is SBUS_HEADER.  Bytes 1 to 22 hold the sixteen channels, channel
 * n at bit 11n of the payload, least significant bit first, as
 * sbus_decode_byte() reads them.  Byte 23 holds SBUS_FLAG_CH17,
 * SBUS_FLAG_CH18, SBUS_FLAG_FRAME_LOST and SBUS_FLAG_FAILSAFE from the four
 * flags of @p f, with bits 4 to 7 clear.  Byte 24 is SBUS_FOOTER.
 *
 * A channel above SBUS_RAW_MAX does not fit in eleven bits and is refused,
 * not clamped: the whole frame is refused and @p out is not written, so the
 * caller decides what to send in its place.  On false the caller does not
 * send @p out, which holds whatever it held before.  It sends a frame with
 * the throttle channel at its stop value and the failsafe flag set, or it
 * stops sending and lets the device's own failsafe act.
 *
 * @param f    Frame to pack.  NULL returns false.
 * @param out  Receives SBUS_FRAME_BYTES bytes.  NULL returns false.
 * @return true when @p out holds the frame; false when an argument is NULL
 *         or a channel is above SBUS_RAW_MAX, with @p out unchanged.
 */
bool sbus_encode(const sbus_frame_t *f, uint8_t *out);

/**
 * @brief The 12 bits a character puts on the pad, first bit in bit 0.
 *
 * Bit 0 is the start bit, bits 1 to 8 the data least significant bit first,
 * bit 9 the even parity bit (1 when the data holds an odd number of ones)
 * and bits 10 and 11 the stop bits.  The line is inverted: a logical 1 is a
 * low pad, so the word holds the complement of the UART's levels, and the
 * idle pad is low.  Bits 12 to 31 are 0.
 *
 * @param byte  The data byte.
 * @return The word a state machine shifts out from bit 0, 12 bits.
 */
uint32_t sbus_char_word(uint8_t byte);

/**
 * @brief The words of a whole frame: sbus_char_word() of each byte.
 *
 * @param bytes  SBUS_FRAME_BYTES bytes, as sbus_encode() wrote them.  NULL
 *               returns false.
 * @param words  Receives SBUS_FRAME_BYTES words.  NULL returns false.
 * @return true when @p words holds the frame; false for a NULL argument,
 *         with @p words unchanged.
 */
bool sbus_frame_words(const uint8_t *bytes, uint32_t *words);

/**
 * @brief The frame period a rate on the OUTPUTS page stands for.
 *
 * @param rate_hz  The page's rate register.
 * @return SBUS_PERIOD_US for SBUS_RATE_HZ, SBUS_PERIOD_FAST_US for
 *         SBUS_RATE_FAST_HZ, 0 for any other value.
 */
uint16_t sbus_period_us(uint16_t rate_hz);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SBUS_H */
