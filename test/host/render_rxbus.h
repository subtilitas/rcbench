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
#include "supply_screen.h"
#include "ui_screen.h"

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
 * @brief Whether @p view is a PPM view: the lanes (analyser-ppm), RAW DATA
 *        with 8 channels at a positive mark (analyser-raw-ppm) and RAW DATA
 *        with 16 channels at a negative one (analyser-raw-ppm16).
 * @param view The view's name.
 * @return true for the three.
 */
static bool render_rxbus_is_ppm(const char *view)
{
    return strcmp(view, "analyser-ppm") == 0
           || strcmp(view, "analyser-raw-ppm") == 0
           || strcmp(view, "analyser-raw-ppm16") == 0;
}

/**
 * @brief Whether @p view is one of these.
 * @param view The view's name.
 * @return true for analyser-sumd, analyser-crsf, analyser-crsf-old (an IOmcu
 *         before link 4.59 that drops records), analyser-exbus, the PPM
 *         views and the two AUTO views: analyser-auto (a bus on trial, no frame yet) and
 *         analyser-auto-found (a bus found and live).
 */
static bool render_rxbus_view(const char *view)
{
    return strcmp(view, "analyser-sumd") == 0
           || strcmp(view, "analyser-crsf") == 0
           || strcmp(view, "analyser-crsf-old") == 0
           || strcmp(view, "analyser-exbus") == 0
           || render_rxbus_is_ppm(view)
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
    if (render_rxbus_is_ppm(view)) {
        return RXBUS_PPM;
    }
    return strncmp(view, "analyser-crsf", 13) == 0 ? RXBUS_CRSF : RXBUS_SUMD;
}

/**
 * @brief One edge of a PPM signal as the two bytes the line carries.
 * @param out   Receives them.
 * @param level The level after the edge.
 * @param delta The interval since the edge before, us.
 */
static void render_rxbus_edge(uint8_t *out, bool level, unsigned delta)
{
    out[0] = (uint8_t)(delta & 0xFFu);
    out[1] = (uint8_t)(((delta >> 8) & 0x7Fu) | (level ? 0x80u : 0u));
}

/**
 * @brief Frame @p t of a PPM signal as edges: 8 channels and a positive mark
 *        of 300us in a frame of 22.5ms, or on analyser-raw-ppm16 16 channels
 *        and a negative mark in a frame of 30ms; the first frame starts with
 *        the edge that has no edge before it.
 * @param view The view.
 * @param t    The frame.
 * @param out  Receives the bytes.
 * @param cap  Room.
 * @return Bytes written.
 */
static size_t render_rxbus_ppm_wire(const char *view, unsigned t,
                                    uint8_t *out, size_t cap)
{
    const bool wide = strcmp(view, "analyser-raw-ppm16") == 0;
    const unsigned slots = wide ? 16u : 8u;
    const unsigned frame = wide ? 30000u : 22500u;
    unsigned sum = 0u;
    size_t n = 0u;

    if (t == 0u && cap >= 2u) {
        render_rxbus_edge(out, !wide, 32767u);
        n = 2u;
    }
    for (unsigned i = 0u; i <= slots && n + 4u <= cap; ++i) {
        unsigned slot = frame - sum;

        if (i < slots) {
            slot = render_rxbus_us(t, i);
            sum += slot;
        }
        render_rxbus_edge(out + n, wide, 300u);
        render_rxbus_edge(out + n + 2u, !wide, slot - 300u);
        n += 4u;
    }
    return n;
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

    if (render_rxbus_id(view) == RXBUS_PPM) {
        return render_rxbus_ppm_wire(view, t, out, cap);
    }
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
    feed.ppm = true;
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
    if (strcmp(view, "analyser-crsf-old") == 0) {
        feed.behind = true;
        feed.dropped = 412u;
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
                feed.read_ms = feed.now_ms;
                bus->ops->stats(bus, &feed.stats);
                feed.raw_len = (uint8_t)bus->ops->raw(bus, feed.raw,
                                                      sizeof(feed.raw));
                analyser_screen_feed(&feed);
            }
        }
    }
    if (id == RXBUS_PPM) {
        /* A record the IOmcu dropped cut 3 frames during the run. */
        feed.stats.cut = 3u;
        analyser_screen_feed(&feed);
    }
}

/**
 * @brief Whether @p view poses the servo supply box with the pass-through on
 *        and four outputs mapped: analyser-sup-, then the supply (off, on or
 *        none: no PD mini), the bench (safe or armed) and the pane (ch or
 *        raw), then -rbmod for the carrier.
 * @param view The view's name.
 * @return true for one.
 */
static bool render_rxsup_view(const char *view)
{
    return strncmp(view, "analyser-sup-", 13) == 0;
}

/**
 * @brief The PD mini as a RECEIVER view has it: 6.00V and 2.00A set,
 *        answering with its output off; on, switched on by RECEIVER and
 *        read at 6.01V and 0.420A, on analyser-sup-on; not set up, the
 *        panel's model, on analyser-sup-none.
 * @param view The view's name.
 */
static void render_rxsup_pose(const char *view)
{
    supply_state_t st;
    const bool on = strncmp(view, "analyser-sup-on", 15) == 0;

    memset(&st, 0, sizeof(st));
    supply_screen_set_model(strncmp(view, "analyser-sup-none", 17) == 0);
    supply_screen_put(6.0f, 2.0f);
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.set_v = 6.0f;
    st.set_i = 2.0f;
    if (on) {
        st.output = true;
        st.v = 6.01f;
        st.i = 0.42f;
        st.p = st.v * st.i;
        supply_screen_ask_on(SUPPLY_BY_RECEIVER);
        supply_screen_set_output(true);
    }
    supply_screen_push(&st);
    if (on) {
        /* The button's flash as the output comes on runs out: 300ms. */
        for (int k = 0; k < 10; ++k) {
            ui_router_tick(0.05f);
        }
    }
}

#endif /* RCBENCH_RENDER_RXBUS_H */
