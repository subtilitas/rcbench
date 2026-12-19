/**
 * @file render_rxbus.h
 * @brief The RECEIVER screen's views for the buses other than S.BUS, for
 *        render_screen.c: each bus's frames are built by its encoder, go
 *        through its decoder behind rxbus.h and reach the screen as the
 *        control task's feed (analyser_screen_feed()).
 *
 * The channels move as in the S.BUS view: one stick swept, one switch
 * thrown a third of the way in, one knob wound, one spike.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_RXBUS_H
#define RCBENCH_RENDER_RXBUS_H

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "analyser_screen.h"
#include "rx_link.h"
#include "rxbus_auto.h"
#include "rxbus_set.h"
#include "settings.h"
#include "crsf.h"
#include "exbus.h"
#include "sumd.h"

/** @brief Frames a scene runs: every lane's 200 samples filled. */
#define RENDER_RXBUS_FRAMES 212u

/**
 * @brief Channel @p ch of step @p t, in microseconds.
 * @param t  The frame, 0 to RENDER_RXBUS_FRAMES - 1.
 * @param ch The channel.
 * @return 1000 to 2000.
 */
static unsigned render_rxbus_us(unsigned t, unsigned ch)
{
    float v = 1500.0f;

    if (ch == 1u) {
        v = 1500.0f + 400.0f * sinf((float)t * 0.06f);
    } else if (ch == 4u) {
        v = (t > 70u) ? 2000.0f : 1000.0f;
    } else if (ch == 7u) {
        v = 1100.0f + (float)t * 4.0f;
    } else if (ch == 10u && t == 160u) {
        v = 2000.0f;
    }
    return (unsigned)v;
}

/**
 * @brief Whether @p view is one of these.
 * @param view The view's name.
 * @return true for analyser-sumd, analyser-crsf, analyser-exbus and the two
 *         AUTO views: analyser-auto (a bus on trial, no frame yet) and
 *         analyser-auto-found (a bus found and live).
 */
static bool render_rxbus_view(const char *view)
{
    return strcmp(view, "analyser-sumd") == 0
           || strcmp(view, "analyser-crsf") == 0
           || strcmp(view, "analyser-exbus") == 0
           || strcmp(view, "analyser-auto") == 0
           || strcmp(view, "analyser-auto-found") == 0;
}

/**
 * @brief The bus of a view.
 * @param view The view's name.
 * @return The bus.
 */
static rxbus_id_t render_rxbus_id(const char *view)
{
    if (strcmp(view, "analyser-exbus") == 0
        || strcmp(view, "analyser-auto") == 0) {
        return RXBUS_EXBUS_FAST;
    }
    return strcmp(view, "analyser-crsf") == 0 ? RXBUS_CRSF : RXBUS_SUMD;
}

/**
 * @brief The wire bytes of frame @p t of @p view.
 * @param view The view.
 * @param t    The frame.
 * @param out  Receives them.
 * @param cap  Room.
 * @return Bytes written.
 */
static size_t render_rxbus_wire(const char *view, unsigned t, uint8_t *out,
                                size_t cap)
{
    sumd_frame_t f;

    if (render_rxbus_id(view) == RXBUS_CRSF) {
        uint16_t ticks[CRSF_CHANNELS];
        uint8_t pay[CRSF_PAYLOAD_MAX];

        for (unsigned i = 0u; i < CRSF_CHANNELS; ++i) {
            ticks[i] = crsf_from_us((uint16_t)render_rxbus_us(t, i));
        }
        crsf_pack_channels(ticks, pay);
        return crsf_encode(CRSF_TYPE_RC, pay, CRSF_RC_PAYLOAD, out, cap);
    }
    if (render_rxbus_id(view) == RXBUS_EXBUS_FAST) {
        uint16_t counts[12];

        for (unsigned i = 0u; i < 12u; ++i) {
            counts[i] = exbus_from_us((uint16_t)render_rxbus_us(t, i));
        }
        return exbus_encode_channels(EXBUS_KIND_NO_ANSWER, (uint8_t)t, counts,
                                     12u, out, cap);
    }
    memset(&f, 0, sizeof(f));
    f.n = 8u;
    for (unsigned i = 0u; i < f.n; ++i) {
        f.value[i] = sumd_from_us((uint16_t)render_rxbus_us(t, i));
    }
    return sumd_encode(&f, out, cap);
}

/**
 * @brief Poses @p view: the bus chosen, its frames fed one by one.
 * @param view The view's name.
 */
static void render_rxbus_pose(const char *view)
{
    rxbus_set_t set;
    const rxbus_id_t id = render_rxbus_id(view);
    rxbus_t *bus;
    rx_link_feed_t feed;
    uint32_t gen = 0u;
    uint32_t us = 100000u;

    const bool search = strncmp(view, "analyser-auto", 13) == 0;

    rxbus_set_init(&set);
    bus = rxbus_set_get(&set, id);
    settings_set(SET_RX_BUS, search ? 0.0f : (float)((unsigned)id + 1u));
    memset(&feed, 0, sizeof(feed));
    feed.status = (uint8_t)RX_LINK_S_RUN;
    feed.bus = (uint8_t)id;
    feed.open_bus = (uint8_t)id;
    if (strcmp(view, "analyser-auto") == 0) {
        /* The search is on EX Bus at 250000 baud and no frame has come. */
        feed.silent = true;
        feed.auto_state = (uint8_t)RXBUS_AUTO_TRYING;
        feed.now_ms = 300u;
        analyser_screen_feed(&feed);
        return;
    }
    feed.auto_state = search ? (uint8_t)RXBUS_AUTO_FOUND : 0u;
    for (unsigned t = 0u; t < RENDER_RXBUS_FRAMES; ++t) {
        uint8_t w[RXBUS_RAW_MAX];
        const size_t n = render_rxbus_wire(view, t, w, sizeof(w));

        us += 10000u;
        if (id == RXBUS_CRSF && t % 10u == 0u) {
            /* The link statistics frame ahead of every tenth RC frame. */
            const uint8_t pay[CRSF_LINK_PAYLOAD] = { 62u, 0u, 98u, 9u, 0u, 2u,
                                                     3u, 60u, 97u, 0xFEu };
            uint8_t lw[CRSF_FRAME_MAX];
            const size_t ln = crsf_encode(CRSF_TYPE_LINK_STATS, pay,
                                          sizeof(pay), lw, sizeof(lw));

            for (size_t i = 0u; i < ln; ++i) {
                rxbus_frame_t lf;

                (void)bus->ops->byte(bus, lw[i],
                                     us - 2000u + (uint32_t)i * 25u, &lf);
            }
        }
        for (size_t i = 0u; i < n; ++i) {
            rxbus_frame_t f;

            if (bus->ops->byte(bus, w[i], us + (uint32_t)i * rxbus_char_us(id),
                               &f)) {
                {
                    uint32_t seq = 0u;

                    feed.link_have = bus->ops->link != NULL
                                     && bus->ops->link(bus, &feed.link, &seq);
                }
                feed.frame = f;
                feed.have = true;
                feed.gen = ++gen;
                feed.now_ms = t * 10u;
                bus->ops->stats(bus, &feed.stats);
                feed.raw_len = (uint8_t)bus->ops->raw(bus, feed.raw,
                                                      sizeof(feed.raw));
                analyser_screen_feed(&feed);
            }
        }
    }
}

#endif /* RCBENCH_RENDER_RXBUS_H */
