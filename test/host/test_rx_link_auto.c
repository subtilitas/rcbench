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

/* One ms of both ends, with the control task's pass before the service. */
static void auto_ms(unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        feed_stream();
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rig_pwm_tick();
        if (now_ms % 5u == 0u) {
            /* The control task's pass (panel_rx.c): the user's asks, the
             * search, then the stop, then the service: a stop that arrives
             * with a choice in the same pass wins. */
            if (g_inject_restart) {
                rx_link_restart(&g_l);
                g_inject_restart = false;
            }
            if (g_inject_choice) {
                rx_auto_choice(&g_a, &g_l);
                g_inject_choice = false;
            }
            rx_auto_pass(&g_a, &g_l, &g_set, g_open, g_port, g_ask, now_ms);
            if (g_inject_stop) {
                rx_link_stop(&g_l);
                g_inject_stop = false;
            }
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
        }
    }
}

static void begin(rxbus_id_t stream)
{
    rig_fresh(RXBUS_SBUS);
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
    /* 7000ms is 11 dwells: the buses were opened in the order and the order
     * began again after the fifth. */
    CHECK(h.n_take >= 10u);
    for (unsigned i = 0; i < h.n_take && i < 10u; ++i) {
        const rxbus_id_t want[5] = { RXBUS_SBUS, RXBUS_SUMD, RXBUS_CRSF,
                                     RXBUS_EXBUS_FAST, RXBUS_EXBUS };

        CHECK_EQ(h.take_log[i], want[i % 5u]);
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

TEST_CASE(the_stop_and_ask_numbers_order_across_the_32_bit_wrap)
{
    begin(RXBUS_COUNT);
    g_ask = RXBUS_SBUS;
    auto_ms(100u);
    g_l.seq = g_l.stop_seq = g_l.req_seq = 0xFFFFFFFEu;
    rx_link_stop(&g_l);                 /* 0xFFFFFFFF */
    CHECK(rx_link_parked(&g_l));
    rx_link_resume(&g_l);               /* 0: newer than the STOP */
    CHECK(!rx_link_parked(&g_l));
    rx_link_stop(&g_l);                 /* 1 */
    CHECK(rx_link_parked(&g_l));
    rx_link_restart(&g_l);              /* 2 */
    CHECK(!rx_link_parked(&g_l));
    /* a link that drops starts the numbers again */
    rx_link_stop(&g_l);
    rx_link_lost(&g_l);
    CHECK(!rx_link_parked(&g_l));
    CHECK_EQ(g_l.seq, 0u);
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
        g_stream = rxbus_auto_at(1u + k);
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

TEST_CASE(an_iomcu_before_4_54_runs_no_search_and_changes_no_bus_on_a_held_port)
{
    rx_link_feed_t f;

    /* AUTO asked of an IOmcu of 4.51 to 4.53: no search, nothing opened, no
     * pin given back; the screen is told why. */
    begin(RXBUS_COUNT);
    rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    h.pwm_armed = true;
    auto_ms(3000u);
    f = feed();
    CHECK(f.old_iomcu);
    CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_REFUSED);
    CHECK_EQ(h.n_take, 0u);
    CHECK_EQ(h.takes, 0);
    CHECK_EQ(h.gives, 0u);
    CHECK_EQ(h.pwm_pulses, 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK(rx_link_keeps_pin(&g_l) == false);
    /* A bus chosen by hand is opened, and a change of bus on that held port
     * is refused: no CLOSE, no OPEN, the pin stays the page's. */
    g_ask = RXBUS_SBUS;
    g_inject_choice = true;
    auto_ms(200u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(feed().bus, RXBUS_SBUS);
    CHECK_EQ(feed().held_refused, RX_LINK_HELD_NONE);
    g_ask = RXBUS_CRSF;
    g_inject_choice = true;
    auto_ms(500u);
    f = feed();
    CHECK_EQ(f.held_refused, RX_LINK_HELD_BUS);
    CHECK_EQ(f.bus, RXBUS_SBUS);            /* the bus held */
    CHECK_EQ(f.open_bus, RXBUS_SBUS);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(h.gives, 0u);
    CHECK_EQ(h.reforms, 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    /* A port other than the held one is another matter: it leaves the port. */
    /* Leaving the screen and entering it again chooses the bus. */
    g_open = false;
    auto_ms(100u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.gives, 1u);
    g_open = true;
    g_inject_choice = true;
    auto_ms(200u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(feed().bus, RXBUS_CRSF);
    CHECK_EQ(feed().held_refused, RX_LINK_HELD_NONE);
    /* An IOmcu of 4.54 changes the same bus with no refusal. */
    rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    CHECK(rx_link_keeps_pin(&g_l));
    CHECK(rx_link_keeps_pin(NULL));
    g_ask = RXBUS_SUMD;
    g_inject_choice = true;
    auto_ms(300u);
    CHECK_EQ(feed().bus, RXBUS_SUMD);
    CHECK_EQ(feed().held_refused, RX_LINK_HELD_NONE);
    CHECK(h.reforms >= 1u);
}

TEST_CASE(an_iomcu_before_4_54_gives_no_pin_back_while_the_screen_asks_for_the_port)
{
    /* The OPEN, then lost replies, then a pick of another bus at each pass
     * from the OPEN's: the line is never closed to change the bus. */
    for (unsigned drop = 0u; drop <= 6u; ++drop) {
        for (unsigned after = 0u; after <= 40u; after += 1u) {
            begin(RXBUS_COUNT);
            rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
            h.pwm_armed = true;
            g_ask = RXBUS_SBUS;
            g_inject_choice = true;
            auto_ms(1u);
            g_drop = drop;
            auto_ms(after);
            g_ask = RXBUS_SUMD;
            g_inject_choice = true;
            auto_ms(400u);
            CHECK_EQ(h.gives, 0u);
            CHECK_EQ(h.pwm_windows, 0u);
            CHECK_EQ(h.pwm_pulses, 0u);
            CHECK(h.takes <= 1);
            CHECK_EQ(h.reforms, 0u);
        }
    }
}

TEST_CASE(on_an_iomcu_before_4_54_random_asks_and_lost_replies_never_give_the_pin_back)
{
    for (uint32_t seed = 1u; seed <= 30u; ++seed) {
        uint32_t r = seed * 2654435761u | 1u;
        uint32_t deaf_until = 0u;
        bool opened = false;

        begin(RXBUS_COUNT);
        rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
        h.pwm_armed = true;
        for (uint32_t t = 0u; t < 20000u; ++t) {
            r ^= r << 13;
            r ^= r >> 17;
            r ^= r << 5;
            switch (r % 400u) {
            case 0:                       /* a pick: a bus or AUTO */
                g_ask = (r >> 12) % 3u == 0u
                            ? (uint8_t)RXBUS_AUTO_ASK
                            : (uint8_t)rxbus_auto_at((r >> 14) % rxbus_auto_count());
                g_inject_choice = true;
                break;
            case 1:                       /* the tap on the state block */
                g_inject_restart = true;
                break;
            case 2:                       /* a STOP of the screen */
                g_inject_stop = true;
                break;
            case 3:                       /* replies lost */
                g_drop = (r >> 9) % 6u;
                deaf_until = t + 5u + (r >> 11) % 120u;
                break;
            case 4:                       /* the page parks itself */
                g_safe = false;
                break;
            default:
                break;
            }
            if (r % 400u > 4u && (r >> 10) % 60u == 0u) {
                g_safe = true;
            }
            g_deaf = t < deaf_until;
            auto_ms(1u);
            if (h.takes > 0) {
                opened = true;
            }
            /* The screen asks for the port the whole time: once the page
             * holds the pin, nothing gives it back. */
            if (opened) {
                CHECK_EQ(h.gives, 0u);
                CHECK_EQ(h.pwm_windows, 0u);
                CHECK_EQ(h.pwm_pulses, 0u);
                CHECK(h.takes <= 1);
            }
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

TEST_CASE(random_stops_aborts_and_silences_never_let_an_open_follow_until_the_user_asks)
{
    for (uint32_t seed = 1u; seed <= 40u; ++seed) {
        uint32_t r = seed * 2654435761u | 1u;
        bool armed = false;
        bool await_unstop = false;   /* a restart asked, STOPPED still read */
        unsigned takes_at = 0u;
        uint32_t seg_end = 0u;
        uint32_t deaf_until = 0u;     /* the IOmcu answers nothing until then */
        uint32_t resume_by = 0u;      /* a user ask must have resumed the line */
        bool stop_since_ask = false;

        begin(RXBUS_SBUS);
        for (uint32_t t = 0u; t < 40000u; ++t) {
            r ^= r << 13;
            r ^= r >> 17;
            r ^= r << 5;
            if (t >= seg_end) {
                /* the receiver changes protocol, goes silent or noisy */
                const unsigned k = (r >> 8) % 7u;

                g_sending = k != 5u;
                g_stream = k == 6u ? RXBUS_COUNT
                                   : rxbus_auto_at((r >> 12) % rxbus_auto_count());
                g_period_us = g_stream == RXBUS_SBUS ? 14000u : 10000u;
                seg_end = t + 300u + (r >> 16) % 4000u;
            }
            switch (r % 1500u) {
            case 5:                       /* the carrier loses exchanges */
                g_drop = (r >> 9) % 6u;
                break;
            case 4:                       /* the user picks a bus or AUTO */
                g_ask = (r >> 11) % 3u == 0u
                            ? (uint8_t)rxbus_auto_at((r >> 14) % rxbus_auto_count())
                            : (uint8_t)RXBUS_AUTO_ASK;
                g_inject_choice = true;
                if (!g_inject_stop) {       /* a stop in the same pass wins */
                    armed = false;
                    await_unstop = true;
                }
                deaf_until = t + 10u + (r >> 8) % 150u;
                resume_by = t + 2500u;
                stop_since_ask = g_inject_stop;
                break;
            case 0:                       /* a STOP of the screen */
                stop_since_ask = true;
                g_inject_stop = true;
                armed = true;
                takes_at = h.n_take;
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
                if (!g_inject_stop) {
                    armed = false;
                    await_unstop = true;
                }
                deaf_until = t + 10u + (r >> 8) % 150u;
                resume_by = t + 2500u;
                stop_since_ask = g_inject_stop;
                break;
            default:
                break;
            }
            if (r % 1500u > 5u && (r >> 10) % 40u == 0u) {
                g_stop = false;
                g_safe = true;
            }
            g_deaf = t < deaf_until;
            auto_ms(1u);
            if (resume_by != 0u && t == resume_by) {
                /* No stop since the user's ask: the line is not parked. */
                if (!stop_since_ask && g_safe && !g_stop) {
                    CHECK(feed().status != RX_LINK_S_STOPPED);
                    CHECK(!rx_link_parked(&g_l));
                }
                resume_by = 0u;
            }
            /* An edge the page took is seen by the module a pass later:
             * the check starts when the status reads STOPPED. */
            if (feed().status != RX_LINK_S_STOPPED && !g_inject_restart
                && !g_inject_choice && !g_inject_stop) {
                await_unstop = false;
            }
            /* The module judges whether a user ask came after the stop it read;
             * a read of the same parked page after a blackout is no new stop. */
            if (!armed && !await_unstop && rx_link_parked(&g_l)
                && feed().status == RX_LINK_S_STOPPED) {
                armed = true;
                takes_at = h.n_take;
            }

            if (armed) {
                CHECK_EQ(h.n_take, takes_at);
            }
        }
    }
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
    RUN(noise_with_every_buss_lead_bytes_finds_no_bus_and_the_search_goes_round);
    RUN(a_stream_of_one_bus_gives_no_frame_on_the_decoder_of_another);
    RUN(a_found_bus_that_goes_quiet_is_dropped_after_its_timeout_plus_2000ms);
    RUN(a_silent_sbus_receiver_does_not_keep_the_search_on_sbus);
    RUN(a_stop_on_the_pass_the_dwell_ends_parks_the_line_and_the_search);
    RUN(a_stop_while_the_line_is_closed_between_two_buses_parks_it_too);
    RUN(the_stop_and_ask_numbers_order_across_the_32_bit_wrap);
    RUN(auto_changes_the_bus_without_the_port_getting_its_pin_or_its_pwm_back);
    RUN(an_iomcu_before_4_54_runs_no_search_and_changes_no_bus_on_a_held_port);
    RUN(an_iomcu_before_4_54_gives_no_pin_back_while_the_screen_asks_for_the_port);
    RUN(on_an_iomcu_before_4_54_random_asks_and_lost_replies_never_give_the_pin_back);
    RUN(a_refused_or_failed_reformat_is_not_sent_again_and_the_next_ask_tries);
    RUN(a_stop_after_a_restart_is_never_undone_by_what_the_page_reports_next);
    RUN(a_choice_of_auto_or_of_the_same_bus_while_parked_resumes_the_line);
    RUN(a_bus_chosen_by_hand_while_parked_opens_the_line_as_the_documented_retry);
    RUN(random_stops_aborts_and_silences_never_let_an_open_follow_until_the_user_asks);
    RUN(a_receiver_that_comes_back_as_another_bus_is_found_again);
    RUN(a_change_of_port_or_a_chosen_bus_stops_the_search);
    RUN(a_line_the_iomcu_refuses_waits_and_does_not_count_the_dwell);
    return test_summary("rx_link_auto");
}
