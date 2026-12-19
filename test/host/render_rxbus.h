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
#include "rxbus_set.h"
#include "settings.h"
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
 * @return true for analyser-sumd.
 */
static bool render_rxbus_view(const char *view)
{
    return strcmp(view, "analyser-sumd") == 0;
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
    (void)view;
    sumd_frame_t f;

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
    rxbus_id_t id = RXBUS_SUMD;
    rxbus_t *bus;
    rx_link_feed_t feed;
    uint32_t gen = 0u;
    uint32_t us = 100000u;

    rxbus_set_init(&set);
    bus = rxbus_set_get(&set, id);
    settings_set(SET_RX_BUS, (float)((unsigned)id + 1u));
    memset(&feed, 0, sizeof(feed));
    feed.status = (uint8_t)RX_LINK_S_RUN;
    feed.bus = (uint8_t)id;
    for (unsigned t = 0u; t < RENDER_RXBUS_FRAMES; ++t) {
        uint8_t w[RXBUS_RAW_MAX];
        const size_t n = render_rxbus_wire(view, t, w, sizeof(w));

        us += 10000u;
        for (size_t i = 0u; i < n; ++i) {
            rxbus_frame_t f;

            if (bus->ops->byte(bus, w[i], us + (uint32_t)i * rxbus_char_us(id),
                               &f)) {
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
