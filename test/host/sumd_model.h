/**
 * @file sumd_model.h
 * @brief The SUMD decoder as sumd.h describes it: one buffer whose first byte
 *        is dropped by moving the rest, the CRC step by step.  The suites hold
 *        sumd.c, with its table and its moving start, against it.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef SUMD_MODEL_H
#define SUMD_MODEL_H

#include <string.h>

#include "sumd.h"

/** @brief The model's state. */
typedef struct {
    uint8_t  buf[SUMD_FRAME_MAX];
    unsigned len;
    uint8_t  last[SUMD_FRAME_MAX];
    unsigned last_len;
    uint32_t last_us;
    bool     have_time;
    uint32_t frames, resyncs, bad_crc;
} sumd_model_t;

/* The update of the document, bit by bit. */
static inline uint16_t sumd_model_crc(uint16_t crc, uint8_t value)
{
    crc = (uint16_t)(crc ^ ((uint16_t)value << 8));
    for (unsigned i = 0u; i < 8u; ++i) {
        crc = (uint16_t)((crc & 0x8000u) != 0u
                             ? (uint16_t)((crc << 1) ^ SUMD_CRC_POLY)
                             : (uint16_t)(crc << 1));
    }
    return crc;
}

/* What the held bytes are: 0 the start of a frame, 1 a whole frame, 2 no
 * frame, 3 a whole frame with a wrong CRC. */
static inline unsigned sumd_model_judge(const sumd_model_t *m, unsigned *need)
{
    uint16_t crc = (uint16_t)SUMD_CRC_SEED;

    if (m->buf[0] != SUMD_VENDOR
        || (m->len >= 2u && m->buf[1] != SUMD_STATUS_LIVE
            && m->buf[1] != SUMD_STATUS_FAILSAFE)
        || (m->len >= 3u && (m->buf[2] < SUMD_CH_MIN
                             || m->buf[2] > SUMD_CH_MAX))) {
        return 2u;
    }
    *need = m->len >= 3u ? 5u + 2u * m->buf[2] : SUMD_FRAME_MAX + 1u;
    if (m->len < *need) {
        return 0u;
    }
    for (unsigned i = 0u; i < *need - 2u; ++i) {
        crc = sumd_model_crc(crc, m->buf[i]);
    }
    return crc == (((unsigned)m->buf[*need - 2u] << 8) | m->buf[*need - 1u])
               ? 1u : 3u;
}

/* One byte, as sumd_decode_byte(). */
static inline bool sumd_model_byte(sumd_model_t *m, uint8_t byte,
                                   uint32_t now_us, sumd_frame_t *out)
{
    if (m->have_time && now_us - m->last_us >= SUMD_GAP_US) {
        m->resyncs += m->len;
        m->len = 0u;
    }
    m->last_us = now_us;
    m->have_time = true;
    m->buf[m->len++] = byte;
    while (m->len != 0u) {
        unsigned need = 0u;
        const unsigned j = sumd_model_judge(m, &need);

        if (j == 0u) {
            return false;
        }
        if (j == 1u) {
            memset(out, 0, sizeof(*out));
            out->n = m->buf[2];
            out->failsafe = m->buf[1] == SUMD_STATUS_FAILSAFE;
            for (unsigned i = 0u; i < out->n; ++i) {
                out->value[i] = (uint16_t)(((unsigned)m->buf[3u + 2u * i] << 8)
                                           | m->buf[4u + 2u * i]);
            }
            memcpy(m->last, m->buf, need);
            m->last_len = need;
            m->len -= need;
            memmove(m->buf, &m->buf[need], m->len);
            ++m->frames;
            return true;
        }
        m->bad_crc += j == 3u ? 1u : 0u;
        --m->len;
        memmove(m->buf, &m->buf[1], m->len);
        ++m->resyncs;
    }
    return false;
}

/** @brief A stream that looks like SUMD without being it. */
typedef struct {
    uint32_t rnd;
    uint8_t  w[SUMD_FRAME_MAX];
    size_t   n, at;
    uint32_t us;
} sumd_noise_t;

static inline uint32_t sumd_noise_roll(sumd_noise_t *s, uint32_t n)
{
    s->rnd = s->rnd * 1103515245u + 12345u;
    return (s->rnd >> 16) % n;
}

/* The next byte and its time: noise, bytes of few values, A8 01 20 repeated,
 * and true frames, whole, cut or with a byte changed; now and then a gap. */
static inline uint8_t sumd_noise_next(sumd_noise_t *s)
{
    static const uint8_t k_v[] = { 0xA8u, 0xA8u, 0x01u, 0x81u, 0x02u, 0x03u,
                                   0x20u, 0x21u, 0x00u, 0x10u };

    if (s->at >= s->n) {
        const uint32_t kind = sumd_noise_roll(s, 7u);

        s->at = 0u;
        s->n = 1u + sumd_noise_roll(s, SUMD_FRAME_MAX);
        for (size_t i = 0u; i < s->n; ++i) {
            s->w[i] = kind == 0u ? (uint8_t)sumd_noise_roll(s, 256u)
                    : kind == 1u ? (uint8_t)(i % 3u == 0u   ? 0xA8u
                                             : i % 3u == 1u ? 0x01u : 0x20u)
                                 : k_v[sumd_noise_roll(s, sizeof(k_v))];
        }
        if (kind >= 3u) {
            sumd_frame_t f;

            memset(&f, 0, sizeof(f));
            f.n = (uint8_t)(2u + sumd_noise_roll(s, 31u));
            f.failsafe = sumd_noise_roll(s, 8u) == 0u;
            for (unsigned i = 0u; i < f.n; ++i) {
                f.value[i] = (uint16_t)(7200u + sumd_noise_roll(s, 9600u));
            }
            s->n = sumd_encode(&f, s->w, sizeof(s->w));
            if (kind == 3u) {
                s->n = 1u + sumd_noise_roll(s, (uint32_t)s->n);
            } else if (kind == 4u) {
                s->w[sumd_noise_roll(s, (uint32_t)s->n)] ^= 0x10u;
            }
        }
        if (sumd_noise_roll(s, 5u) == 0u) {
            s->us += 900u + sumd_noise_roll(s, 200u);
        }
    }
    s->us += 87u;
    return s->w[s->at++];
}

#endif /* SUMD_MODEL_H */
