/*
 * AUTO from a byte stream to the screen's feed.  A receiver of one bus sends
 * its frames every 10ms into the IOmcu's page (rx_port.c); the control task's
 * pass (rx_auto.c) opens the buses in the search's order over the link
 * module, and the bus is found by the frames its own decoder takes.  The
 * stream reaches every decoder as it is, which holds each decoder to its own
 * header and checksum: a stream of one bus must give no frames on the
 * decoders of the buses before it in the order.  The commands the page takes
 * are logged (rx_link_rig.h's `take_log`: the bus of each OPEN).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include <stdlib.h>

#include "crsf.h"
#include "exbus.h"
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

static unsigned find(rxbus_id_t stream, unsigned max_ms)
{
    unsigned t = 0u;

    begin(stream);
    while (t < max_ms && rx_auto_state(&g_a) != RXBUS_AUTO_FOUND) {
        auto_ms(1u);
        ++t;
    }
    return t;
}

TEST_CASE(each_bus_is_found_from_its_own_stream_and_none_before_it)
{
    const rxbus_id_t order[5] = { RXBUS_SBUS, RXBUS_SUMD, RXBUS_CRSF,
                                  RXBUS_EXBUS_FAST, RXBUS_EXBUS };

    for (unsigned k = 0; k < 5u; ++k) {
        const unsigned t = find(order[k], 6000u);
        rx_link_feed_t f;

        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
        auto_ms(100u);
        f = feed();
        CHECK_EQ(f.bus, order[k]);
        CHECK_EQ(f.open_bus, order[k]);
        CHECK(f.have);
        CHECK(!f.silent);
        CHECK(f.stats.frames >= RXBUS_AUTO_FRAMES);
        /* The buses before it were opened one after the other, once each,
         * and it was the last. */
        CHECK_EQ(h.n_take, k + 1u);
        for (unsigned i = 0; i <= k; ++i) {
            CHECK_EQ(h.take_log[i], order[i]);
        }
        /* Found within the dwells of the buses before it and its own frames:
         * k x (600ms + the switch) + 3 frames. */
        CHECK(t < (k + 1u) * (RXBUS_AUTO_DWELL_MS + 80u) + 100u);
        CHECK(t >= k * RXBUS_AUTO_DWELL_MS);
    }
}

/* The search against an IOmcu that decodes SUMD and CRSF itself: the counters
 * of RX_FRAME stand in for the panel's decoder.  Every bus is found in its
 * first turn, CRSF at 150Hz and at 1000Hz, and a turn on one bus leaves no
 * count for the next. */
TEST_CASE(each_bus_is_found_in_one_turn_when_the_iomcu_decodes_the_frames)
{
    static const struct { rxbus_id_t bus; unsigned k; uint32_t us; } k_s[] = {
        { RXBUS_SBUS, 0u, 14000u },     { RXBUS_SUMD, 1u, 10000u },
        { RXBUS_CRSF, 2u, 6667u },      { RXBUS_CRSF, 2u, 1000u },
        { RXBUS_EXBUS_FAST, 3u, 10000u }
    };

    g_cap = true;
    for (unsigned c = 0u; c < sizeof(k_s) / sizeof(k_s[0]); ++c) {
        rx_link_feed_t f;
        unsigned t = 0u;

        begin(k_s[c].bus);
        g_period_us = k_s[c].us;
        while (t < 6000u && rx_auto_state(&g_a) != RXBUS_AUTO_FOUND) {
            auto_ms(1u);
            ++t;
        }
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
        CHECK(t < (k_s[c].k + 1u) * (RXBUS_AUTO_DWELL_MS + 80u) + 100u);
        CHECK_EQ(h.n_take, k_s[c].k + 1u);
        auto_ms(100u);
        f = feed();
        CHECK_EQ(f.open_bus, k_s[c].bus);
        CHECK(f.have && !f.silent);
        CHECK(f.stats.frames >= RXBUS_AUTO_FRAMES);
        CHECK_EQ(g_p.frames, rxbus_on_iomcu(k_s[c].bus));
        CHECK_EQ(f.dropped, 0u);
        CHECK_EQ(g_ev_bad, 0u);
    }
    /* Noise is found on no bus. */
    begin(RXBUS_COUNT);
    for (unsigned t = 0u; t < 7000u; ++t) {
        auto_ms(1u);
        if (t >= 10u) {
            CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
        }
    }
    CHECK(h.n_take >= 10u);
    g_cap = false;
}

TEST_CASE(noise_with_every_buss_lead_bytes_finds_no_bus_and_the_search_goes_round)
{
    begin(RXBUS_COUNT);
    for (unsigned t = 0; t < 7000u; ++t) {
        auto_ms(1u);
        if (t >= 10u && rx_auto_state(&g_a) != RXBUS_AUTO_TRYING) {
            CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
            printf("  found a bus in noise at %u ms\n", t);
            break;
        }
    }
    CHECK(feed().stats.frames < RXBUS_AUTO_FRAMES);
    /* 7000ms is 11 dwells: the buses were opened in the order, PPM last
     * on an IOmcu that takes it, and the order began again after the sixth. */
    CHECK(h.n_take >= 10u);
    for (unsigned i = 0; i < h.n_take && i < 10u; ++i) {
        const rxbus_id_t want[6] = { RXBUS_SBUS, RXBUS_SUMD, RXBUS_CRSF,
                                     RXBUS_EXBUS_FAST, RXBUS_EXBUS,
                                     RXBUS_PPM };

        CHECK_EQ(h.take_log[i], want[i % 6u]);
    }
}

TEST_CASE(a_stream_of_one_bus_gives_no_frame_on_the_decoder_of_another)
{
    /* Whatever the baud, a decoder takes only frames with its own header and
     * checksum.  SUMD and a bus that is not decoded, iBUS, share 115200 baud
     * 8N1; the pair that is told apart here is every pair of the decoded
     * buses.  The two EX Bus rates carry the same packets and differ in the
     * baud only: the line tells them apart, not the decoder. */
    const rxbus_id_t ids[5] = { RXBUS_SBUS, RXBUS_SUMD, RXBUS_CRSF,
                                RXBUS_EXBUS, RXBUS_EXBUS_FAST };

    for (unsigned s = 0; s < 5u; ++s) {
        for (unsigned d = 0; d < 5u; ++d) {
            rxbus_set_t set;
            rxbus_t *bus;
            rxbus_frame_t out;
            rxbus_stats_t st;
            uint32_t at = 1000u;
            const bool same = ids[s] == ids[d]
                              || (ids[s] >= RXBUS_EXBUS && ids[d] >= RXBUS_EXBUS);

            rxbus_set_init(&set);
            bus = rxbus_set_get(&set, ids[d]);
            for (unsigned n = 0; n < 60u; ++n) {
                uint8_t w[128];
                const unsigned len = wire(ids[s], n, w);

                at += 8000u;
                for (unsigned i = 0; i < len; ++i) {
                    (void)bus->ops->byte(bus, w[i],
                                         at + i * rxbus_char_us(ids[d]), &out);
                }
            }
            bus->ops->stats(bus, &st);
            if (same) {
                CHECK_EQ(st.frames, 60u);
            } else {
                CHECK_EQ(st.frames, 0u);
            }
        }
    }
}

TEST_CASE(a_found_bus_that_goes_quiet_is_dropped_after_its_timeout_plus_2000ms)
{
    unsigned t;

    (void)find(RXBUS_SUMD, 3000u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
    h.n_take = 0u;
    g_sending = false;
    /* The decoder's silence (100ms for SUMD) and then 2000ms. */
    for (t = 0u; t < 2300u && rx_auto_state(&g_a) == RXBUS_AUTO_FOUND; ++t) {
        auto_ms(1u);
    }
    CHECK(t >= RXBUS_AUTO_LOSS_MS + 100u - 20u);
    CHECK(t <= RXBUS_AUTO_LOSS_MS + 100u + 40u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
    auto_ms(100u);
    /* The search started again at the first bus. */
    CHECK_EQ(h.n_take, 1u);
    CHECK_EQ(h.take_log[0], RXBUS_SBUS);
}

TEST_CASE(a_silent_sbus_receiver_does_not_keep_the_search_on_sbus)
{
    bool tried[RXBUS_COUNT] = { false };

    /* S.BUS is first in the order and its line stays open on the restart:
     * the frames of the first find are not evidence of the second trial. */
    (void)find(RXBUS_SBUS, 3000u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
    g_sending = false;
    h.n_take = 0u;
    for (unsigned t = 0; t < 8000u; ++t) {
        auto_ms(1u);
    }
    for (unsigned i = 0; i < h.n_take; ++i) {
        tried[h.take_log[i]] = true;
    }
    CHECK(tried[RXBUS_SUMD]);
    CHECK(tried[RXBUS_CRSF]);
    CHECK(tried[RXBUS_EXBUS_FAST]);
    CHECK(tried[RXBUS_EXBUS]);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
}

TEST_CASE(a_stop_on_the_pass_the_dwell_ends_parks_the_line_and_the_search)
{
    rx_link_feed_t f;
    unsigned takes;
    rxbus_id_t held;

    begin(RXBUS_COUNT);
    /* Run to the last pass of S.BUS's turn. */
    for (unsigned i = 0; i < 3000u; ++i) {
        auto_ms(1u);
        if (g_a.m.counting
            && (uint32_t)(now_ms - g_a.m.start_ms) >= RXBUS_AUTO_DWELL_MS - 5u) {
            break;
        }
    }
    CHECK_EQ(rxbus_auto_bus(&g_a.m), RXBUS_SBUS);
    takes = h.n_take;
    g_inject_stop = true;
    auto_ms(300u);
    f = feed();
    /* The pass that ended the dwell asked SUMD before the STOP came; the STOP
     * parked the line before anything was opened. */
    held = rxbus_auto_bus(&g_a.m);
    CHECK(held == RXBUS_SBUS || held == RXBUS_SUMD);
    CHECK_EQ(h.n_take, takes);              /* no OPEN after the STOP */
    CHECK_EQ(f.status, RX_LINK_S_STOPPED);
    CHECK(rx_link_parked(&g_l));
    /* A link that drops and comes back is a new session: not parked. */
    rx_link_lost(&g_l);
    CHECK(!rx_link_parked(&g_l));
    rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    rx_link_stop(&g_l);
    CHECK(rx_link_parked(&g_l));
    /* The search stands still however long the line is parked. */
    auto_ms(5000u);
    CHECK_EQ(h.n_take, takes);
    CHECK_EQ(rxbus_auto_bus(&g_a.m), held);
    /* The user's tap opens the line again on the bus asked, and the search
     * goes on from there with a full turn. */
    g_inject_restart = true;
    auto_ms(200u);
    CHECK_EQ(h.n_take, takes + 1u);
    CHECK_EQ(h.take_log[h.n_take - 1u], held);
    CHECK(!rx_link_parked(&g_l));
    auto_ms(RXBUS_AUTO_DWELL_MS - 300u);
    CHECK_EQ(rxbus_auto_bus(&g_a.m), held);
    auto_ms(500u);
    CHECK(rxbus_auto_bus(&g_a.m) != held);
}

TEST_CASE(a_stop_while_the_line_is_closed_between_two_buses_parks_it_too)
{
    unsigned takes;

    begin(RXBUS_COUNT);
    for (unsigned i = 0; i < 4000u; ++i) {
        auto_ms(1u);
        if (feed().status != RX_LINK_S_RUN && h.n_take >= 2u) {
            break;
        }
    }
    takes = h.n_take;
    g_inject_stop = true;
    auto_ms(3000u);
    CHECK_EQ(h.n_take, takes);
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
}

TEST_CASE(a_stop_parks_and_only_an_ask_of_the_user_ends_the_park)
{
    begin(RXBUS_COUNT);
    g_ask = RXBUS_SBUS;
    auto_ms(100u);
    CHECK(!rx_link_parked(&g_l));
    rx_link_stop(&g_l);
    CHECK(rx_link_parked(&g_l));
    CHECK(!g_l.tok);
    rx_link_resume(&g_l);
    CHECK(!rx_link_parked(&g_l));
    CHECK(g_l.tok);
    /* a stop after the ask cancels its token */
    rx_link_stop(&g_l);
    CHECK(rx_link_parked(&g_l));
    CHECK(!g_l.tok);
    rx_link_restart(&g_l);
    CHECK(!rx_link_parked(&g_l));
    CHECK(g_l.tok && g_l.tok_force);
    /* the search's step gives no token to a parked line and ends no park */
    rx_link_stop(&g_l);
    rx_link_step(&g_l, rxbus_set_get(&g_set, RXBUS_SUMD));
    CHECK(rx_link_parked(&g_l));
    CHECK(!g_l.tok);
    /* a link that drops starts afresh */
    rx_link_lost(&g_l);
    CHECK(!rx_link_parked(&g_l));
    CHECK(!g_l.tok);
    rx_link_step(NULL, NULL);
}

TEST_CASE(a_stop_lost_before_it_runs_then_an_ask_then_a_park_of_the_iomcu_stays_stopped)
{
    /* The panel's STOP never reaches the page; the user asks again; the line
     * runs 100ms; then the IOmcu parks it itself.  The park of the IOmcu is
     * no ask: no REFORMAT follows, however the STOP and the park are
     * numbered. */
    for (unsigned lost = 1u; lost <= 8u; ++lost) {
        unsigned takes;

        begin(RXBUS_COUNT);
        g_ask = RXBUS_SBUS;
        auto_ms(100u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
        g_drop = 40u;                     /* every write and read is lost */
        g_inject_stop = true;
        auto_ms(5u * lost);
        g_inject_choice = true;
        auto_ms(1u);
        g_drop = 0u;
        auto_ms(100u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
        takes = h.n_take;
        g_stop = true;                    /* the IOmcu's stop edge */
        auto_ms(20u);
        g_stop = false;
        auto_ms(1000u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
        CHECK_EQ(h.n_take, takes);
        CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    }
}

TEST_CASE(a_page_that_gives_the_line_up_without_a_close_parks_the_screen)
{
    /* The page reads FREE after RUN with no CLOSE of the panel's and no ask
     * owed: no OPEN follows. */
    begin(RXBUS_COUNT);
    g_ask = RXBUS_SBUS;
    auto_ms(100u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    {
        const uint16_t close[4] = { LINK_RX_OP_CLOSE,
                                    (uint16_t)(g_p.seq + 1u), 0u, 0u };
        unsigned takes = h.n_take;

        CHECK_EQ(rx_port_write(&g_p, LINK_RC_W_CMD, 4u, close, now_ms), 0u);
        auto_ms(1000u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
        CHECK_EQ(h.n_take, takes);
        CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
        g_inject_choice = true;
        auto_ms(100u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
        CHECK_EQ(h.n_take, takes + 1u);
    }
}

TEST_CASE(auto_changes_the_bus_without_the_port_getting_its_pin_or_its_pwm_back)
{
    /* The port's PWM is armed on the receiver's pin: whenever the page does
     * not hold the pin, the port renders pulses onto the signal line. */
    begin(RXBUS_COUNT);
    h.pwm_armed = true;
    auto_ms(8000u);                    /* more than a round of 5 buses */
    CHECK_EQ(h.pwm_pulses, 0u);
    CHECK_EQ(h.pwm_windows, 0u);
    CHECK_EQ(h.gives, 0u);
    CHECK_EQ(h.takes, 1);
    CHECK(h.reforms >= 9u);
    CHECK(rx_port_state(&g_p) != LINK_RX_FREE);
    /* A bus found, lost and the search begun again, over several rounds. */
    for (unsigned k = 0u; k < 3u; ++k) {
        g_stream = rxbus_auto_at(1u + k, false);
        g_sending = true;
        auto_ms(4000u);
        g_sending = false;
        auto_ms(3000u);
    }
    CHECK_EQ(h.pwm_pulses, 0u);
    CHECK_EQ(h.gives, 0u);
    CHECK_EQ(h.takes, 1);
    /* The user's choices, a STOP and the tap after it: the same. */
    g_inject_stop = true;
    auto_ms(200u);
    g_inject_restart = true;
    auto_ms(200u);
    g_ask = RXBUS_CRSF;
    g_inject_choice = true;
    auto_ms(300u);
    CHECK_EQ(feed().bus, RXBUS_CRSF);
    CHECK_EQ(h.pwm_pulses, 0u);
    CHECK_EQ(h.gives, 0u);
    /* Leaving the screen gives the pin back, and only then the port is
     * free. */
    rx_auto_pass(&g_a, &g_l, &g_set, false, 0u, RXBUS_CRSF, now_ms);
    auto_ms(0u);
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    for (unsigned i = 0u; i < 20u; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rx_auto_pass(&g_a, &g_l, &g_set, false, 0u, RXBUS_CRSF, now_ms);
        (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    }
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.gives, 1u);
    CHECK_EQ(h.pwm_windows, 1u);
}

TEST_CASE(an_on_after_a_stop_on_the_same_port_and_bus_runs_the_line_again_with_the_pin_kept)
{
    /* The pass-through's ON is one ask of the user (rx_auto_choice(), as
     * panel_rx.c's rx_pass() takes it): one token, a REFORMAT, never a CLOSE
     * and OPEN of the module's own.  The port's PWM is armed on the pin. */
    begin(RXBUS_SBUS);
    g_ask = RXBUS_SBUS;
    h.pwm_armed = true;
    auto_ms(400u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(rx_link_running(&g_l, g_port, (uint8_t)RXBUS_SBUS));
    g_inject_stop = true;                      /* STOP, from the panel */
    auto_ms(200u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(!rx_link_running(&g_l, g_port, (uint8_t)RXBUS_SBUS));
    g_inject_choice = true;                    /* ON, the same port and bus */
    auto_ms(400u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(rx_link_running(&g_l, g_port, (uint8_t)RXBUS_SBUS));
    CHECK_EQ(h.takes, 1);                      /* the pin was taken once */
    CHECK_EQ(h.gives, 0u);                     /* and never given back */
    CHECK_EQ(h.pwm_windows, 0u);
    CHECK_EQ(h.pwm_pulses, 0u);
    CHECK(h.reforms >= 1u);
}

TEST_CASE(an_iomcu_before_4_54_has_no_receiver_page_for_the_panel_and_opens_nothing)
{
    /* 4.51 to 4.53 never shipped in a release and cannot keep the pin through
     * a change of bus: the panel takes them for IOmcus without the page. */
    for (unsigned minor = LINK_MINOR_RX; minor <= LINK_MINOR_RX_REFORMAT; ++minor) {
        for (unsigned a = 0u; a < 2u; ++a) {
            begin(RXBUS_COUNT);
            rx_link_came_up(&g_l, (uint16_t)minor, LINK_CAP_RECEIVER);
            g_ask = a != 0u ? (uint8_t)RXBUS_AUTO_ASK : (uint8_t)RXBUS_SBUS;
            g_inject_choice = true;
            h.pwm_armed = true;
            auto_ms(2000u);
            if (minor < LINK_MINOR_RX_REFORMAT) {
                CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
                CHECK_EQ(h.takes, 0);
                CHECK_EQ(h.n_take, 0u);
                CHECK_EQ(h.gives, 0u);
                CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
                CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_OFF + (a != 0u ? 1 : 0));
            } else {
                CHECK(feed().status != RX_LINK_S_NO_PAGE);
                CHECK(h.takes >= 1);
                CHECK_EQ(h.gives, 0u);
            }
        }
    }
}

TEST_CASE(a_stop_whose_answer_and_reads_are_lost_leaves_a_line_the_next_ask_opens)
{
    /* The STOP executes at the page; its acknowledgement and the reads that
     * follow are lost; the user picks a bus.  The page reads STOPPED after
     * the pick, and a STOPPED page with no token stays STOPPED: the line is
     * either running the bus picked or stopped, never another bus, and the
     * next pick opens it. */
    for (unsigned lost = 1u; lost <= 12u; ++lost) {
        for (unsigned delay = 5u; delay <= 35u; delay += 3u) {
            begin(RXBUS_COUNT);
            g_ask = RXBUS_SBUS;
            auto_ms(100u);
            CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
            g_lose_reply = lost;
            g_inject_stop = true;
            auto_ms(delay);              /* the STOP's pass is behind us */
            g_ask = RXBUS_SUMD;
            g_inject_choice = true;
            auto_ms(600u);
            if (rx_port_state(&g_p) == LINK_RX_RUN) {
                CHECK_EQ(feed().bus, RXBUS_SUMD);
            } else {
                CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
            }
            g_inject_choice = true;
            auto_ms(300u);
            CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
            CHECK_EQ(feed().bus, RXBUS_SUMD);
            CHECK(!rx_link_parked(&g_l));
        }
    }
}

TEST_CASE(a_refused_or_failed_reformat_is_not_sent_again_and_the_next_ask_tries)
{
    uint16_t seq0;

    begin(RXBUS_COUNT);
    g_ask = RXBUS_SBUS;
    auto_ms(200u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    /* The heartbeat is not trusted: the page parks and refuses a REFORMAT
     * (UNSAFE) while the user asks for another bus. */
    g_safe = false;
    auto_ms(100u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    g_ask = RXBUS_SUMD;
    g_inject_choice = true;
    auto_ms(200u);
    seq0 = g_p.seq;
    auto_ms(1000u);
    CHECK(g_p.seq <= (uint16_t)(seq0 + 1u));      /* no flood of commands */
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(h.gives, 0u);
    /* The heartbeat is back and the user asks again: the line runs. */
    g_safe = true;
    g_inject_choice = true;
    auto_ms(300u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(feed().bus, RXBUS_SUMD);
    /* The hook finds no line: the page is parked, the pin still its own. */
    h.reform_ok = false;
    g_ask = RXBUS_CRSF;
    g_inject_choice = true;
    auto_ms(200u);
    seq0 = g_p.seq;
    auto_ms(1000u);
    CHECK(g_p.seq <= (uint16_t)(seq0 + 1u));
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(h.gives, 0u);
    h.reform_ok = true;
    g_inject_choice = true;
    auto_ms(300u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(feed().bus, RXBUS_CRSF);
}

TEST_CASE(a_stop_after_a_restart_is_never_undone_by_what_the_page_reports_next)
{
    /* STOPPED line, the user's restart, some exchanges unanswered so that the
     * CLOSE and the status that shows FREE fall in different passes, and a
     * STOP at each pass from the restart's on: no OPEN follows the STOP. */
    for (unsigned drop = 0u; drop <= 8u; ++drop) {
        for (unsigned after = 0u; after <= 6u; ++after) {
            unsigned takes;

            begin(RXBUS_COUNT);
            g_ask = RXBUS_SBUS;
            auto_ms(100u);
            g_inject_stop = true;
            auto_ms(100u);
            CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
            g_drop = drop;
            g_inject_restart = true;
            auto_ms(1u + 5u * after);       /* the restart's pass, then more */
            takes = h.n_take;               /* what opened before the STOP */
            g_inject_stop = true;
            auto_ms(1000u);
            g_drop = 0u;
            auto_ms(500u);
            CHECK_EQ(h.n_take, takes);
            CHECK(rx_link_parked(&g_l));
            CHECK(feed().status != RX_LINK_S_RUN);
            /* The user's ask after the STOP opens it. */
            g_inject_restart = true;
            auto_ms(300u);
            CHECK_EQ(h.n_take, takes + 1u);
            CHECK(!rx_link_parked(&g_l));
        }
    }
}

TEST_CASE(a_choice_of_auto_or_of_the_same_bus_while_parked_resumes_the_line)
{
    unsigned takes;

    /* A manual S.BUS line, stopped. */
    begin(RXBUS_COUNT);
    g_ask = RXBUS_SBUS;
    auto_ms(100u);
    g_inject_stop = true;
    auto_ms(200u);
    takes = h.n_take;
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    auto_ms(2000u);
    CHECK_EQ(h.n_take, takes);
    /* The same bus picked again is a request: the line opens again. */
    g_inject_choice = true;
    auto_ms(40u);
    CHECK_EQ(h.n_take, takes + 1u);
    CHECK_EQ(h.take_log[h.n_take - 1u], RXBUS_SBUS);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    /* Stopped again, then AUTO picked: the search starts with S.BUS. */
    g_inject_stop = true;
    auto_ms(200u);
    takes = h.n_take;
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    g_ask = RXBUS_AUTO_ASK;
    g_inject_choice = true;
    auto_ms(40u);
    CHECK_EQ(h.n_take, takes + 1u);
    CHECK_EQ(h.take_log[h.n_take - 1u], RXBUS_SBUS);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
    CHECK(!rx_link_parked(&g_l));
    /* ... and the search runs on to SUMD. */
    auto_ms(900u);
    CHECK_EQ(h.take_log[h.n_take - 1u], RXBUS_SUMD);
    /* A port picked again counts the same. */
    g_inject_stop = true;
    auto_ms(200u);
    takes = h.n_take;
    g_inject_choice = true;
    auto_ms(40u);
    CHECK_EQ(h.n_take, takes + 1u);
    CHECK_EQ(h.take_log[h.n_take - 1u], RXBUS_SBUS);
    /* A choice of a line that runs changes nothing it does not ask for. */
    g_ask = RXBUS_SBUS;
    auto_ms(100u);
    takes = h.n_take;
    g_inject_choice = true;
    auto_ms(100u);
    CHECK_EQ(h.n_take, takes);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    /* The screen's calls: a pick posts one choice, read once. */
    CHECK(!rx_want_choice_poll());
    rx_want_choose();
    rx_want_choose();
    CHECK(rx_want_choice_poll());
    CHECK(!rx_want_choice_poll());
    rx_auto_choice(NULL, NULL);
    rx_link_resume(NULL);
}

TEST_CASE(a_bus_chosen_by_hand_while_parked_opens_the_line_as_the_documented_retry)
{
    unsigned takes;

    begin(RXBUS_SBUS);
    auto_ms(100u);
    g_inject_stop = true;
    auto_ms(200u);
    takes = h.n_take;
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    /* A choice of bus is the user's ask: it opens that bus. */
    for (unsigned i = 0; i < 100u; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rig_pwm_tick();
        if (now_ms % 5u == 0u) {
            rx_auto_pass(&g_a, &g_l, &g_set, true, 0u, RXBUS_CRSF, now_ms);
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
        }
    }
    CHECK_EQ(h.n_take, takes + 1u);
    CHECK_EQ(h.take_log[h.n_take - 1u], RXBUS_CRSF);
}

/* Seeds of the property test; RX_PROP_SEEDS in the environment sets more. */
static uint32_t prop_seeds(void)
{
    const char *e = getenv("RX_PROP_SEEDS");
    const long v = e != NULL ? strtol(e, NULL, 10) : 0;

    return v > 0 ? (uint32_t)v : 60u;
}

TEST_CASE(no_open_or_reformat_goes_without_a_token_newer_than_the_last_stop)
{
    /* Random stops of the panel and of the page, aborts, silences, picks,
     * taps, a link that goes and comes, requests lost, and commands the page
     * executes whose answer is lost.  Every OPEN and REFORMAT the page
     * executes needs an ask of the user newer than the latest stop, the
     * panel's STOP or the page entering STOPPED by whatever cause. */
    const uint32_t seeds = prop_seeds();

    for (uint32_t seed = 1u; seed <= seeds; ++seed) {
        uint32_t r = seed * 2654435761u | 1u;
        uint32_t seg_end = 0u;
        uint32_t deaf_until = 0u;     /* the IOmcu answers nothing until then */
        uint32_t resume_by = 0u;      /* a user ask must have resumed the line */
        uint32_t ask_ms = 0u;
        bool stop_since_ask = false;
        unsigned runs = 0u;

        begin(RXBUS_SBUS);
        for (uint32_t t = 0u; t < 30000u; ++t) {
            r ^= r << 13;
            r ^= r >> 17;
            r ^= r << 5;
            if (t >= seg_end) {
                /* the receiver changes protocol, goes silent or noisy */
                const unsigned k = (r >> 8) % 7u;

                g_sending = k != 5u;
                g_stream = k == 6u ? RXBUS_COUNT
                                   : rxbus_auto_at((r >> 12) % rxbus_auto_count(false), false);
                g_period_us = g_stream == RXBUS_SBUS ? 14000u : 10000u;
                seg_end = t + 300u + (r >> 16) % 4000u;
            }
            switch (r % 1500u) {
            case 5:                       /* the carrier loses exchanges */
                g_drop = (r >> 9) % 6u;
                break;
            case 6:                       /* commands run, answers are lost */
                g_lose_reply = 1u + (r >> 9) % 4u;
                break;
            case 7:                       /* the link goes and comes back */
                rx_link_lost(&g_l);
                rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
                g_ev_ask = ++g_ev;
                break;
            case 4:                       /* the user picks a bus or AUTO */
                g_ask = (r >> 11) % 3u == 0u
                            ? (uint8_t)rxbus_auto_at((r >> 14) % rxbus_auto_count(false), false)
                            : (uint8_t)RXBUS_AUTO_ASK;
                g_inject_choice = true;
                deaf_until = t + 10u + (r >> 8) % 150u;
                resume_by = t + 2500u;
                ask_ms = now_ms;
                stop_since_ask = g_inject_stop;
                break;
            case 0:                       /* a STOP of the screen */
                stop_since_ask = true;
                g_inject_stop = true;
                break;
            case 1:                       /* the stop edge parks the page */
                stop_since_ask = true;
                g_stop = true;
                break;
            case 2:                       /* a safety stop: the page parks */
                stop_since_ask = true;
                g_safe = false;
                break;
            case 3:                       /* the user's tap */
                g_inject_restart = true;
                deaf_until = t + 10u + (r >> 8) % 150u;
                resume_by = t + 2500u;
                ask_ms = now_ms;
                stop_since_ask = g_inject_stop;
                break;
            default:
                break;
            }
            if (r % 1500u > 7u && (r >> 10) % 40u == 0u) {
                g_stop = false;
                g_safe = true;
            }
            g_deaf = t < deaf_until;
            auto_ms(1u);
            if (rx_port_state(&g_p) == LINK_RX_RUN) {
                ++runs;
            }
            if (resume_by != 0u && t == resume_by) {
                /* A line parked 2500ms after an ask has a stop to show: one
                 * since the ask, or one the page took shortly before it and
                 * the module read after (answers lost, the IOmcu deaf). */
                if (rx_link_parked(&g_l) && !stop_since_ask && g_safe
                    && !g_stop) {
                    CHECK((int32_t)(g_ev_stop_ms - (ask_ms - 600u)) >= 0);
                }
                resume_by = 0u;
            }
            if (g_ev_bad != 0u) {
                break;
            }
        }
        CHECK_EQ(g_ev_bad, 0u);
        CHECK(g_ev_cmds > 0u);
        CHECK(runs > 0u);
    }
}

TEST_CASE(a_reformat_that_gets_no_answer_four_times_parks_the_search_and_a_tap_goes_on)
{
    rx_link_feed_t f;
    unsigned takes;
    rxbus_id_t on;

    begin(RXBUS_COUNT);
    auto_ms(300u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    g_drop_cmd = RX_LINK_CMD_TRIES;       /* the next step's REFORMATs are lost */
    auto_ms(1500u);
    f = feed();
    CHECK_EQ(g_drop_cmd, 0u);
    CHECK_EQ(f.status, RX_LINK_S_REFUSED);
    CHECK_EQ(f.refusal, RX_LINK_REF_NO_REPLY);
    CHECK(rx_link_parked(&g_l));
    CHECK(!g_l.tok);
    /* The line stays as it is, nothing goes again and the search stands
     * still. */
    takes = h.n_take;
    on = rxbus_auto_bus(&g_a.m);
    auto_ms(6000u);
    CHECK_EQ(h.n_take, takes);
    CHECK_EQ(rxbus_auto_bus(&g_a.m), on);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.gives, 0u);
    /* A tap gives a fresh token: the bus asked is opened and the search
     * runs again. */
    g_inject_restart = true;
    auto_ms(100u);
    CHECK(!rx_link_parked(&g_l));
    CHECK_EQ(h.n_take, takes + 1u);
    CHECK(feed().status != RX_LINK_S_REFUSED);
    auto_ms(RXBUS_AUTO_DWELL_MS + 200u);
    CHECK(rxbus_auto_bus(&g_a.m) != on);
}

TEST_CASE(a_receiver_that_comes_back_as_another_bus_is_found_again)
{
    (void)find(RXBUS_CRSF, 3000u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
    g_sending = false;
    auto_ms(2600u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
    g_stream = RXBUS_EXBUS;
    g_sending = true;
    h.n_take = 0u;
    for (unsigned t = 0; t < 5000u && rx_auto_state(&g_a) != RXBUS_AUTO_FOUND;
         ++t) {
        auto_ms(1u);
    }
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
    CHECK_EQ(feed().bus, RXBUS_EXBUS);
    CHECK_EQ(h.take_log[h.n_take - 1u], RXBUS_EXBUS);
}

/* The pass-through runs on the bus AUTO found: the find stands, whatever the
 * receiver does meanwhile, and its end leaves the line as it is. */
TEST_CASE(the_pass_through_keeps_what_auto_found)
{
    for (unsigned stop = 0u; stop < 2u; ++stop) {
        unsigned cmds;

        (void)find(RXBUS_CRSF, 3000u);
        auto_ms(100u);
        cmds = h.n_take;
        g_pass_bus = (uint8_t)RXBUS_CRSF;
        auto_ms(100u);
        /* Another receiver comes: the pass-through stays on its bus. */
        g_stream = RXBUS_SUMD;
        auto_ms(5000u);
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
        CHECK_EQ(feed().bus, RXBUS_CRSF);
        if (stop != 0u) {
            g_inject_stop = true;
            auto_ms(10u);
            CHECK(rx_link_parked(&g_l));
        }
        g_pass_bus = 0xFFu;
        auto_ms(1500u);
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
        CHECK_EQ(h.n_take, cmds);
        CHECK_EQ(rx_link_parked(&g_l), stop != 0u);
        /* Off, a lost bus is searched for as always, on a line that runs. */
        auto_ms(5000u);
        CHECK_EQ(h.n_take != cmds, stop == 0u);
        CHECK_EQ(feed().bus, stop == 0u ? RXBUS_SUMD : RXBUS_CRSF);
        CHECK_EQ(g_ev_bad, 0u);
    }
}

TEST_CASE(a_pass_through_on_another_bus_or_port_ends_the_search)
{
    for (unsigned k = 0u; k < 4u; ++k) {
        (void)find(RXBUS_SUMD, 3000u);
        if (k == 1u) {
            g_port ^= 1u;
        } else if (k == 2u) {
            g_ask = (uint8_t)RXBUS_SUMD;
        } else if (k == 3u) {
            g_sending = false;                  /* lost: searching again */
            auto_ms(2600u);
            g_sending = true;
        }
        g_pass_bus = (uint8_t)(k == 0u ? RXBUS_SBUS : RXBUS_SUMD);
        auto_ms(20u);
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_OFF);
        auto_ms(100u);
        CHECK_EQ(feed().open_bus, g_pass_bus);
        g_pass_bus = 0xFFu;
        g_ask = RXBUS_AUTO_ASK;
    }
    rx_auto_pass_on(NULL, &g_l, &g_set, 0u, 0u, 0u);
    rx_auto_pass_on(&g_a, NULL, &g_set, 0u, 0u, 0u);
    rx_auto_pass_on(&g_a, &g_l, NULL, 0u, 0u, 0u);
}

TEST_CASE(a_change_of_port_or_a_chosen_bus_stops_the_search)
{
    rx_link_feed_t f;

    begin(RXBUS_COUNT);
    auto_ms(700u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
    CHECK_EQ(feed().bus, RXBUS_SUMD);
    /* a new port: the search begins again at S.BUS */
    g_port = 2u;
    auto_ms(100u);
    CHECK_EQ(feed().bus, RXBUS_SBUS);
    CHECK_EQ(h.last_port, 2u);
    g_port = 0u;
    /* a chosen bus is opened as it is and the search is off */
    for (unsigned i = 0; i < 40u; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rig_pwm_tick();
        if (now_ms % 5u == 0u) {
            rx_auto_pass(&g_a, &g_l, &g_set, true, 0u, RXBUS_CRSF, now_ms);
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
        }
    }
    f = feed();
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_OFF);
    CHECK_EQ(f.bus, RXBUS_CRSF);
    CHECK_EQ(h.last_bus, RXBUS_CRSF);
    /* the screen gives the line back */
    for (unsigned i = 0; i < 40u; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rig_pwm_tick();
        if (now_ms % 5u == 0u) {
            rx_auto_pass(&g_a, &g_l, &g_set, false, 0u, RXBUS_AUTO_ASK,
                         now_ms);
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
        }
    }
    CHECK_EQ(feed().status, RX_LINK_S_IDLE);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_OFF);
    /* NULL arguments change nothing */
    rx_auto_pass(NULL, &g_l, &g_set, true, 0u, 0u, 0u);
    rx_auto_pass(&g_a, NULL, &g_set, true, 0u, 0u, 0u);
    rx_auto_pass(&g_a, &g_l, NULL, true, 0u, 0u, 0u);
    CHECK_EQ(rx_auto_state(NULL), RXBUS_AUTO_OFF);
    CHECK(!rx_link_parked(NULL));
    rxbus_auto_hold(NULL);
    rx_auto_init(NULL);
}

TEST_CASE(a_line_the_iomcu_refuses_waits_and_does_not_count_the_dwell)
{
    begin(RXBUS_SUMD);
    h.take_ok = false;
    auto_ms(3000u);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_TRYING);
    CHECK_EQ(rxbus_auto_bus(&g_a.m), RXBUS_SBUS);
    CHECK_EQ(g_a.m.tried, 0u);
    h.take_ok = true;
    auto_ms(2500u);
    /* refused opens are tried again after 1000ms; S.BUS then runs its dwell
     * and the search goes on to SUMD, which is found */
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
    CHECK_EQ(feed().bus, RXBUS_SUMD);
}

int main(void)
{
    RUN(each_bus_is_found_from_its_own_stream_and_none_before_it);
    RUN(each_bus_is_found_in_one_turn_when_the_iomcu_decodes_the_frames);
    RUN(noise_with_every_buss_lead_bytes_finds_no_bus_and_the_search_goes_round);
    RUN(a_stream_of_one_bus_gives_no_frame_on_the_decoder_of_another);
    RUN(a_found_bus_that_goes_quiet_is_dropped_after_its_timeout_plus_2000ms);
    RUN(a_silent_sbus_receiver_does_not_keep_the_search_on_sbus);
    RUN(a_stop_on_the_pass_the_dwell_ends_parks_the_line_and_the_search);
    RUN(a_stop_while_the_line_is_closed_between_two_buses_parks_it_too);
    RUN(a_stop_parks_and_only_an_ask_of_the_user_ends_the_park);
    RUN(a_stop_lost_before_it_runs_then_an_ask_then_a_park_of_the_iomcu_stays_stopped);
    RUN(a_page_that_gives_the_line_up_without_a_close_parks_the_screen);
    RUN(auto_changes_the_bus_without_the_port_getting_its_pin_or_its_pwm_back);
    RUN(an_on_after_a_stop_on_the_same_port_and_bus_runs_the_line_again_with_the_pin_kept);
    RUN(an_iomcu_before_4_54_has_no_receiver_page_for_the_panel_and_opens_nothing);
    RUN(a_stop_whose_answer_and_reads_are_lost_leaves_a_line_the_next_ask_opens);
    RUN(a_refused_or_failed_reformat_is_not_sent_again_and_the_next_ask_tries);
    RUN(a_stop_after_a_restart_is_never_undone_by_what_the_page_reports_next);
    RUN(a_choice_of_auto_or_of_the_same_bus_while_parked_resumes_the_line);
    RUN(a_bus_chosen_by_hand_while_parked_opens_the_line_as_the_documented_retry);
    RUN(no_open_or_reformat_goes_without_a_token_newer_than_the_last_stop);
    RUN(a_reformat_that_gets_no_answer_four_times_parks_the_search_and_a_tap_goes_on);
    RUN(a_receiver_that_comes_back_as_another_bus_is_found_again);
    RUN(the_pass_through_keeps_what_auto_found);
    RUN(a_pass_through_on_another_bus_or_port_ends_the_search);
    RUN(a_change_of_port_or_a_chosen_bus_stops_the_search);
    RUN(a_line_the_iomcu_refuses_waits_and_does_not_count_the_dwell);
    return test_summary("rx_link_auto");
}
