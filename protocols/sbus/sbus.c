/**
 * @file
 * @brief S.BUS frame decoder and encoder: framing on the byte gap, footer
 *        check, channel unpacking and packing, and the microsecond mapping
 *        both ways.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sbus.h"

#include <string.h>

/**
 * @brief A footer of zero is what the specification says.
 *
 * Receivers in the field also send 0x04, 0x14, 0x24 and 0x34 -- the low nibble
 * carries a frame counter on some of them -- so the check is on the bits that
 * are always clear rather than on the whole byte.  Rejecting those would refuse
 * frames from hardware that works.
 *
 * @param b the frame's last byte
 * @return true for a low nibble of 0x0 or 0x4
 */
static bool footer_ok(uint8_t b)
{
    return (b & 0x0Fu) == 0x00u || (b & 0x0Fu) == 0x04u;
}

void sbus_decoder_reset(sbus_decoder_t *d)
{
    if (d != NULL) {
        memset(d, 0, sizeof(*d));
    }
}

/**
 * @brief Sixteen channels of eleven bits, packed little-endian end to end
 *        across the twenty-two payload bytes with no alignment.
 *
 * Channel n starts at bit 11n, which lands mid-byte for all but the first, so
 * each value is read as a three-byte window shifted down and masked.
 *
 * Written as arithmetic rather than as sixteen expanded expressions: a
 * transposed shift in an expanded form produces a channel that looks
 * plausible and moves the wrong surface.
 *
 * @param p the frame, SBUS_HEADER at p[0], 25 bytes
 * @param out takes SBUS_CHANNELS raw values, 0 to 2047
 */
static void unpack(const uint8_t *p, uint16_t *out)
{
    for (unsigned ch = 0; ch < SBUS_CHANNELS; ++ch) {
        const unsigned bit  = ch * 11u;
        const unsigned byte = 1u + (bit / 8u);   /* 1: past the header */
        const unsigned shift = bit % 8u;
        const uint32_t win = (uint32_t)p[byte]
                             | ((uint32_t)p[byte + 1u] << 8)
                             | ((uint32_t)p[byte + 2u] << 16);
        out[ch] = (uint16_t)((win >> shift) & 0x7FFu);
    }
}

/**
 * @brief The mirror of unpack(): channel n at bit 11n of the payload, least
 *        significant bit first, each value ORed into a three-byte window.
 *
 * @p p must be cleared beforehand; the windows of neighbouring channels
 * share bytes.  Every value is at most SBUS_RAW_MAX, so the window is at
 * most eighteen bits wide and fits the three bytes.
 *
 * @param in SBUS_CHANNELS raw values
 * @param p the frame; bytes 1 to 22 are filled
 */
static void pack(const uint16_t *in, uint8_t *p)
{
    for (unsigned ch = 0; ch < SBUS_CHANNELS; ++ch) {
        const unsigned bit  = ch * 11u;
        const unsigned byte = 1u + (bit / 8u);   /* 1: past the header */
        const uint32_t win  = (uint32_t)in[ch] << (bit % 8u);
        p[byte]      |= (uint8_t)(win & 0xFFu);
        p[byte + 1u] |= (uint8_t)((win >> 8) & 0xFFu);
        p[byte + 2u] |= (uint8_t)((win >> 16) & 0xFFu);
    }
}

bool sbus_encode(const sbus_frame_t *f, uint8_t *out)
{
    if (f == NULL || out == NULL) {
        return false;
    }
    /*
     * Refused rather than clamped or masked.  Masking sends 2048 as 0, the
     * other end of the travel; clamping sends a value the caller did not ask
     * for as full travel.  A value above eleven bits is a fault in the
     * caller, and the caller is the one that knows what to send instead.
     * Checked before the first write, so a refused frame leaves out as it
     * was.
     */
    for (unsigned ch = 0; ch < SBUS_CHANNELS; ++ch) {
        if (f->channel[ch] > SBUS_RAW_MAX) {
            return false;
        }
    }
    memset(out, 0, SBUS_FRAME_BYTES);
    out[0] = SBUS_HEADER;
    pack(f->channel, out);
    out[23] = (uint8_t)((f->ch17 ? SBUS_FLAG_CH17 : 0u)
                        | (f->ch18 ? SBUS_FLAG_CH18 : 0u)
                        | (f->frame_lost ? SBUS_FLAG_FRAME_LOST : 0u)
                        | (f->failsafe ? SBUS_FLAG_FAILSAFE : 0u));
    out[SBUS_FRAME_BYTES - 1u] = SBUS_FOOTER;
    return true;
}

uint32_t sbus_char_word(uint8_t byte)
{
    /*
     * The UART's levels first: start 0, data least significant bit first,
     * even parity, two stop bits at 1.  Even parity makes the ones of data
     * and parity an even count, so the parity bit is the data's own parity.
     */
    unsigned ones = 0u;
    for (unsigned b = 0; b < 8u; ++b) {
        ones += (unsigned)(byte >> b) & 1u;
    }
    const uint32_t uart = ((uint32_t)byte << 1)
                          | ((uint32_t)(ones & 1u) << 9)
                          | (3u << 10);
    /* The pad carries the complement. */
    return ~uart & ((1u << SBUS_CHAR_BITS) - 1u);
}

bool sbus_frame_words(const uint8_t *bytes, uint32_t *words)
{
    if (bytes == NULL || words == NULL) {
        return false;
    }
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        words[i] = sbus_char_word(bytes[i]);
    }
    return true;
}

uint16_t sbus_period_us(uint16_t rate_hz)
{
    if (rate_hz == SBUS_RATE_HZ) {
        return (uint16_t)SBUS_PERIOD_US;
    }
    if (rate_hz == SBUS_RATE_FAST_HZ) {
        return (uint16_t)SBUS_PERIOD_FAST_US;
    }
    return 0u;
}

bool sbus_decode_byte(sbus_decoder_t *d, uint8_t byte, uint32_t now_us,
                      sbus_frame_t *out)
{
    if (d == NULL) {
        return false;
    }

    /*
     * The gap is the frame boundary, and it outranks everything else.  S.BUS
     * has no checksum and 0x0F is an ordinary channel value, so a decoder that
     * frames on the header alone locks onto the middle of a frame, reports
     * sixteen plausible channels that are all wrong, and stays locked because
     * the next header it finds is in the same wrong place.
     */
    if (d->have_time && (uint32_t)(now_us - d->last_byte_us) >= SBUS_GAP_US) {
        if (d->len != 0u) {
            ++d->resyncs;
        }
        d->len = 0;
    }
    d->have_time    = true;
    d->last_byte_us = now_us;

    /* Nothing but a header can start a frame. */
    if (d->len == 0u && byte != SBUS_HEADER) {
        ++d->resyncs;
        return false;
    }

    d->buf[d->len++] = byte;
    if (d->len < SBUS_FRAME_BYTES) {
        return false;
    }
    d->len = 0;

    if (!footer_ok(d->buf[SBUS_FRAME_BYTES - 1u])) {
        /* Counted apart from a resync: a whole frame of the right length with
         * the wrong tail is a receiver speaking a variant, or a decoder framed
         * one byte out -- not noise. */
        ++d->bad_footer;
        return false;
    }

    ++d->frames;
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        unpack(d->buf, out->channel);
        const uint8_t flags = d->buf[23];
        out->ch17       = (flags & SBUS_FLAG_CH17) != 0u;
        out->ch18       = (flags & SBUS_FLAG_CH18) != 0u;
        out->frame_lost = (flags & SBUS_FLAG_FRAME_LOST) != 0u;
        out->failsafe   = (flags & SBUS_FLAG_FAILSAFE) != 0u;
    }
    return true;
}

/**
 * @brief One convention as data: the line us = us_ref + (raw - raw_ref) *
 *        num / den.
 */
typedef struct {
    const char *name;   /**< the name the screens show                   */
    int32_t     raw_ref; /**< the count of the reference point            */
    int32_t     us_ref;  /**< its pulse, us                               */
    int32_t     num;     /**< us a count, numerator                       */
    int32_t     den;     /**< us a count, denominator                     */
} sbus_scale_row_t;

/** @brief The conventions, in sbus_scale_t's order. */
static const sbus_scale_row_t k_scales[SBUS_SCALE_COUNT] = {
    [SBUS_SCALE_FUTABA]    = { "FUTABA",    1024, 1500, 5,    8    },
    [SBUS_SCALE_FRSKY]     = { "FRSKY",      992, 1500, 5,    8    },
    [SBUS_SCALE_RADIOLINK] = { "RADIOLINK",  171,  988, 1024, 1703 },
};

/**
 * @brief The quotient of @p n by @p d rounded down, for a positive @p d.
 * @param n The numerator.
 * @param d The denominator.
 * @return floor(n / d).
 */
static int32_t floor_div(int32_t n, int32_t d)
{
    return n >= 0 ? n / d : -((-n + d - 1) / d);
}

const char *sbus_scale_name(sbus_scale_t scale)
{
    return (unsigned)scale < (unsigned)SBUS_SCALE_COUNT
               ? k_scales[scale].name : k_scales[SBUS_SCALE_DEFAULT].name;
}

uint16_t sbus_to_us(sbus_scale_t scale, uint16_t raw)
{
    /*
     * The line of the convention, in integers, rounded to the nearest
     * microsecond with a half going up: floor(x + 1/2) with x over 2 * den.
     * A receiver may send outside the points a transmitter's endpoints land
     * on, so the result is clamped to 800..2200us, a pulse width no servo is
     * damaged by, rather than to the raw range.  The largest product,
     * 2 * 2047 * 1024, fits an int32_t.
     */
    const sbus_scale_row_t *r = &k_scales[(unsigned)scale < (unsigned)SBUS_SCALE_COUNT
                                              ? scale : SBUS_SCALE_DEFAULT];
    const int32_t n = ((int32_t)raw - r->raw_ref) * r->num * 2 + r->den;
    int32_t us = r->us_ref + floor_div(n, 2 * r->den);

    if (us < 800) {
        us = 800;
    }
    if (us > 2200) {
        us = 2200;
    }
    return (uint16_t)us;
}

uint16_t sbus_from_us(sbus_scale_t scale, uint16_t us)
{
    /*
     * The line of sbus_to_us() solved for the raw value, with the same
     * rounding: to the nearest count, a half going up.  A raw count is at
     * most 0.625us, so rounding the count moves the pulse by at most 0.32us,
     * less than the 0.5us at which sbus_to_us() rounds to a neighbour:
     * sbus_to_us() gives the same pulse back wherever the count is not
     * clamped.  The largest product, 2 * 64535 * 1703, fits an int32_t.
     */
    const sbus_scale_row_t *r = &k_scales[(unsigned)scale < (unsigned)SBUS_SCALE_COUNT
                                              ? scale : SBUS_SCALE_DEFAULT];
    const int32_t n = ((int32_t)us - r->us_ref) * r->den * 2 + r->num;
    int32_t raw = r->raw_ref + floor_div(n, 2 * r->num);

    if (raw < (int32_t)SBUS_RAW_MIN) {
        raw = (int32_t)SBUS_RAW_MIN;
    }
    if (raw > (int32_t)SBUS_RAW_MAX) {
        raw = (int32_t)SBUS_RAW_MAX;
    }
    return (uint16_t)raw;
}
