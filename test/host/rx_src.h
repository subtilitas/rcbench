/**
 * @file rx_src.h
 * @brief A receiver in front of rx_link_rig.h's rig: CRSF or SUMD frames at a
 *        period, each with other channel values, and CRSF's link reports.
 *
 * start() opens the line on an IOmcu that decodes the two buses itself,
 * start_with() on one of a given link minor and capabilities; run_ms() runs
 * both ends while the frames come.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RX_SRC_H
#define RX_SRC_H

#include "rx_link_rig.h"

#include "crsf.h"
#include "link_pages_identity.h"
#include "link_version.h"
#include "sumd.h"

/* What the receiver sends. */
typedef struct {
    rxbus_id_t bus;
    unsigned   ch;          /* SUMD: channels */
    uint32_t   period_us;
    uint32_t   link_us;     /* CRSF: a link report this often; 0 none */
} src_t;

static src_t    g_src;
static uint32_t g_next_us, g_next_link_us;
static unsigned g_sent;
static uint8_t  g_last[SUMD_FRAME_MAX];
static size_t   g_last_n;
static uint8_t  g_flags;    /* of byte 5 of the next frame */

static void put(const uint8_t *b, size_t n, uint32_t at)
{
    const unsigned cap = (unsigned)(sizeof(h.ev) / sizeof(h.ev[0]));

    if (h.n_ev + n > cap) {
        memmove(h.ev, &h.ev[h.rd], (size_t)(h.n_ev - h.rd) * sizeof(h.ev[0]));
        h.n_ev -= h.rd;
        h.rd = 0u;
    }
    CHECK(h.n_ev + n <= cap);
    for (size_t i = 0u; i < n; ++i) {
        h.ev[h.n_ev++] = (rxu_ev_t){
            .stamp_us = at + (uint32_t)i * (g_src.bus == RXBUS_CRSF ? 24u : 87u),
            .byte = b[i], .flags = i == 5u ? g_flags : 0u
        };
    }
}

/* Channel k of frame @p f in the bus's own count. */
static uint16_t value(unsigned f, unsigned k)
{
    return (uint16_t)(300u + (f * 7u + k * 60u) % 1400u);
}

static void send_frame(uint32_t at)
{
    if (g_src.bus == RXBUS_CRSF) {
        uint16_t t[CRSF_CHANNELS];
        uint8_t p[22];

        for (unsigned k = 0u; k < CRSF_CHANNELS; ++k) {
            t[k] = value(g_sent, k);
        }
        crsf_pack_channels(t, p);
        g_last_n = crsf_encode(CRSF_TYPE_RC, p, sizeof(p), g_last,
                               sizeof(g_last));
    } else {
        sumd_frame_t f;

        memset(&f, 0, sizeof(f));
        f.n = (uint8_t)g_src.ch;
        for (unsigned k = 0u; k < g_src.ch; ++k) {
            f.value[k] = sumd_from_us((uint16_t)(1000u + value(g_sent, k) / 2u));
        }
        g_last_n = sumd_encode(&f, g_last, sizeof(g_last));
    }
    put(g_last, g_last_n, at);
    g_flags = 0u;
    ++g_sent;
}

/* Antenna 1 at -61dBm, quality 97%, SNR 9dB. */
static void send_link(uint32_t at)
{
    static const uint8_t k_p[10] = { 61u, 0u, 97u, 9u };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    put(b, crsf_encode(CRSF_TYPE_LINK_STATS, k_p, sizeof(k_p), b, sizeof(b)),
        at);
}

static void run_ms(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        while (g_src.period_us != 0u
               && (int32_t)(g_next_us - (h.now_us + 1000u)) <= 0) {
            send_frame(g_next_us);
            g_next_us += g_src.period_us;
        }
        if (g_src.link_us != 0u
            && (int32_t)(g_next_link_us - (h.now_us + 1000u)) <= 0) {
            send_link(g_next_link_us);
            g_next_link_us += g_src.link_us;
        }
        ms(1u);
    }
}

static void start_with(const src_t *s, uint16_t minor, uint16_t caps)
{
    rig_fresh(s->bus);
    rx_link_came_up(&g_l, minor, caps);
    g_src = *s;
    g_src.period_us = 0u;
    open_line(1u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    g_src = *s;
    g_sent = 0u;
    g_flags = 0u;
    g_next_us = h.now_us + 2000u;
    g_next_link_us = h.now_us + 2000u + 900u;
}

__attribute__((unused)) static void start(const src_t *s)
{
    start_with(s, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER | LINK_CAP_RX_FRAMES);
    CHECK(g_p.frames);
}

#endif /* RX_SRC_H */
