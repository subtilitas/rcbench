/**
 * @file
 * @brief The rig of the AUTO suites: a receiver that sends frames of one bus
 *         every 10ms (S.BUS 14ms) into the IOmcu's page of rx_link_rig.h, the
 *         control task's pass over it every 5ms, and the oracle of the commands
 *         the page takes.
 *
 * Included by test_rx_link_auto.c and test_rx_auto_pass.c.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RX_AUTO_RIG_H
#define RX_AUTO_RIG_H

#include "rx_link_rig.h"

#include <stdlib.h>

#include "crsf.h"
#include "exbus.h"
#include "link_pages_rx.h"
#include "rx_auto.h"
#include "rxu_cfg.h"
#include "sbus.h"
#include "sumd.h"

static rx_auto_t g_a;
static rxbus_id_t g_stream;     /* the bus the receiver speaks; COUNT: noise */
static uint32_t   g_next_us;    /* when the next frame starts */
static uint32_t   g_period_us;
static uint32_t   g_noise;
static bool       g_sending;
static uint8_t    g_port = 0u;
static bool       g_inject_stop;     /* rx_link_stop() on the next pass */
static bool       g_inject_restart;  /* rx_link_restart() on the next pass */
static bool       g_inject_choice;   /* the user picks g_ask on the next pass */
static bool       g_cap;             /* the IOmcu decodes SUMD and CRSF itself */
static bool       g_open = true;            /* the screen holds the line */
static uint8_t    g_ask = RXBUS_AUTO_ASK;   /* the bus the screen asks */

/* The wire bytes of one frame of @p id. */
static unsigned wire(rxbus_id_t id, unsigned n_frame, uint8_t *w)
{
    switch (id) {
    case RXBUS_SBUS: {
        sbus_frame_t f;

        memset(&f, 0, sizeof(f));
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            f.channel[i] = (uint16_t)(172u + 50u * i + (n_frame & 15u));
        }
        CHECK(sbus_encode(&f, w));
        return SBUS_FRAME_BYTES;
    }
    case RXBUS_SUMD: {
        sumd_frame_t f;

        memset(&f, 0, sizeof(f));
        f.n = 12u;
        for (unsigned i = 0; i < f.n; ++i) {
            f.value[i] = sumd_from_us((uint16_t)(1000u + 30u * i));
        }
        return (unsigned)sumd_encode(&f, w, 128u);
    }
    case RXBUS_CRSF: {
        uint16_t t[CRSF_CHANNELS];
        uint8_t pay[CRSF_RC_PAYLOAD];

        for (unsigned i = 0; i < CRSF_CHANNELS; ++i) {
            t[i] = (uint16_t)(172u + 90u * i + (n_frame & 7u));
        }
        crsf_pack_channels(t, pay);
        return (unsigned)crsf_encode(CRSF_TYPE_RC, pay, sizeof(pay), w, 128u);
    }
    default: {
        uint16_t c[16];

        for (unsigned i = 0; i < 16u; ++i) {
            c[i] = exbus_from_us((uint16_t)(1000u + 40u * i));
        }
        return (unsigned)exbus_encode_channels(EXBUS_KIND_NO_ANSWER,
                                               (uint8_t)n_frame, c, 16u, w,
                                               128u);
    }
    }
}

/* The line format of a bus, as the IOmcu's line is set for it. */
static const rxu_cfg_t *line_of(rxbus_id_t id)
{
    return rxu_cfg_get((unsigned)id);   /* rxbus_id_t and rxu_bus_t agree */
}

/* Whether the line as the page has opened it reads what the receiver sends:
 * the same baud, character format and input level.  A line set otherwise
 * reads noise, which the test models by bytes that no frame is made of. */
static bool line_reads(rxbus_id_t stream)
{
    const rxu_cfg_t *tx = line_of(stream);
    const rxu_cfg_t *rx = line_of((rxbus_id_t)h.last_bus);

    return tx != NULL && rx != NULL && tx->baud == rx->baud
           && tx->even == rx->even && tx->invert == rx->invert;
}

/* Queues the frames due, as the receiver sends them: bytes at the character
 * time of its own bus.  Events are reused once the page has read them all. */
static void feed_stream(void)
{
    static unsigned n_frame;

    if (!g_sending) {
        return;
    }
    if (h.rd == h.n_ev) {
        h.rd = 0u;
        h.n_ev = 0u;
    }
    while ((int32_t)(g_next_us - h.now_us) < 20000 && h.n_ev + 140u < 4096u) {
        uint8_t w[128];

        if (g_stream >= RXBUS_COUNT || !line_reads(g_stream)) {
            /* wrong-baud noise: bytes with the lead bytes of every bus in it */
            for (unsigned i = 0; i < 40u; ++i) {
                static const uint8_t lead[] = { 0x0F, 0xA8, 0x01, 0x81, 0xC8,
                                                0x18, 0x16, 0x3E, 0x03, 0x3D,
                                                0x28, 0x31, 0x20 };

                g_noise ^= g_noise << 13;
                g_noise ^= g_noise >> 17;
                g_noise ^= g_noise << 5;
                h.ev[h.n_ev].byte = (g_noise >> 24) % 3u == 0u
                                        ? lead[(g_noise >> 16) % sizeof(lead)]
                                        : (uint8_t)(g_noise >> 16);
                h.ev[h.n_ev].stamp_us = g_next_us + i * 90u;
                h.ev[h.n_ev].flags = 0u;
                ++h.n_ev;
            }
        } else {
            const unsigned n = wire(g_stream, n_frame, w);
            const uint32_t cu = rxbus_char_us(g_stream);
            for (unsigned i = 0; i < n; ++i) {
                h.ev[h.n_ev].byte = w[i];
                h.ev[h.n_ev].stamp_us = g_next_us + i * cu;
                h.ev[h.n_ev].flags = 0u;
                ++h.n_ev;
            }
        }
        ++n_frame;
        g_next_us += g_period_us;
    }
}

/* The oracle of the tokens, kept by the test and not by the module: events in
 * the order they happen.  g_ev_ask is the latest ask of the user (a pick, a
 * tap, a change of the screen's ask, a link that came up), g_ev_stop the
 * latest stop (the panel's STOP, or the page entering STOPPED for whatever
 * reason).  A command that opens or reformats the line is legal only when the
 * latest ask is newer than the latest stop. */
static unsigned g_ev, g_ev_ask, g_ev_stop;
static uint32_t g_ev_stop_ms;       /* the time of the latest stop, ms */
static bool     g_ev_stopped;       /* the page was STOPPED when last looked */
static unsigned g_ev_cmds;          /* OPEN and REFORMAT the page executed */
static bool     g_ev_check = true;  /* the oracle judges the commands */
static unsigned g_ev_bad;           /* commands the oracle did not allow */
static uint8_t  g_ev_port, g_ev_ask_bus;
static bool     g_ev_open;

static void note_stopped(void)
{
    const bool now = rx_port_state(&g_p) == LINK_RX_STOPPED;

    if (now && !g_ev_stopped) {
        g_ev_stop = ++g_ev;
        g_ev_stop_ms = now_ms;
    }
    g_ev_stopped = now;
}

/* The bus the pass-through holds the line on, on g_port; 0xFF while it is off. */
static uint8_t  g_pass_bus = 0xFFu;

/* One ms of both ends, with the control task's pass before the service. */
static void auto_ms(unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        feed_stream();
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rx_frame_page_line(&g_fpage, &g_p, now_ms);
        rig_pwm_tick();
        note_stopped();
        if (now_ms % 5u == 0u) {
            unsigned cmds;

            /* The control task's pass (panel_rx.c): the user's asks, the
             * search, then the stop, then the service: a stop that arrives
             * with a choice in the same pass wins. */
            if (g_inject_restart) {
                rx_link_restart(&g_l);
                g_inject_restart = false;
                g_ev_ask = ++g_ev;
            }
            if (g_inject_choice) {
                rx_auto_choice(&g_a, &g_l);
                g_inject_choice = false;
                g_ev_ask = ++g_ev;
            }
            if (g_open != g_ev_open || g_port != g_ev_port
                || g_ask != g_ev_ask_bus) {
                g_ev_open = g_open;
                g_ev_port = g_port;
                g_ev_ask_bus = g_ask;
                g_ev_ask = ++g_ev;      /* a change of the screen's ask */
            }
            if (g_pass_bus != 0xFFu) {
                rx_auto_pass_on(&g_a, &g_l, &g_set, g_ask, g_port, g_pass_bus);
            } else {
                rx_auto_pass(&g_a, &g_l, &g_set, g_open, g_port, g_ask, now_ms);
            }
            if (g_inject_stop) {
                rx_link_stop(&g_l);
                g_inject_stop = false;
                g_ev_stop = ++g_ev;
                g_ev_stop_ms = now_ms;
            }
            cmds = h.n_take;
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
            if (h.n_take != cmds) {
                g_ev_cmds += h.n_take - cmds;
                if (g_ev_check && g_ev_ask <= g_ev_stop) {
                    ++g_ev_bad;
                }
            }
            note_stopped();
        }
    }
}

static void begin(rxbus_id_t stream)
{
    rig_fresh(RXBUS_SBUS);
    if (g_cap) {
        rig_frames_cap();
    }
    rx_auto_init(&g_a);
    g_stream = stream;
    g_period_us = stream == RXBUS_SBUS ? 14000u : 10000u;
    g_next_us = 5000u;
    g_sending = true;
    g_noise = 12345u;
    h.n_take = 0u;
    g_inject_stop = false;
    g_inject_restart = false;
    g_inject_choice = false;
    g_ask = RXBUS_AUTO_ASK;
    g_open = true;
    g_ev = 1u;
    g_ev_ask = 1u;
    g_ev_stop = 0u;
    g_ev_stop_ms = 0u;
    g_ev_stopped = false;
    g_ev_cmds = 0u;
    g_ev_bad = 0u;
    g_ev_port = g_port;
    g_ev_ask_bus = g_ask;
    g_ev_open = true;
}

__attribute__((unused)) static unsigned find(rxbus_id_t stream, unsigned max_ms)
{
    unsigned t = 0u;

    begin(stream);
    while (t < max_ms && rx_auto_state(&g_a) != RXBUS_AUTO_FOUND) {
        auto_ms(1u);
        ++t;
    }
    return t;
}

#endif /* RX_AUTO_RIG_H */
