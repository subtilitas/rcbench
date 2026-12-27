/**
 * @file
 * @brief The PD mini over a session of programming for YGE ESCs: yge_port.c
 *         (YGE_PROG), yge_link.c and yge_prog.c on the supply of
 *         supply_cycle_rig.h.
 *
 * CONNECT switches the output off and on again; the session's end, whatever it
 * is, switches it off.
 *
 *
 * Under test, with the panel's read of the SUPPLY page every 100ms and its
 * sample every 50ms at every phase against the cycle, the output off or ESC
 * STICK's before CONNECT: an ABORT and a LEAVE at any time of the CONNECT,
 * and a LEAVE of an ESC connected, with ESC STICK left or shown, end with the
 * output off, at the panel too, nobody's, and it does not come on again.  A
 * CONNECT cut ahead of its cycle leaves the output ESC STICK's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_yge.h"
#include "settings.h"
#include "supply_cycle_rig.h"

#include "yge_prog_rig.h"


static bool port_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    const bool taken = sup_set(on, mv, ma);

    (void)ctx;
    return taken;
}

/* yge n ms of the bench: the IOmcu each ms, the control task every 5ms, the
 * frame every 15ms. */
static void cyc_ms(uint32_t n)
{
    static yge_prog_cmd_t c;

    for (uint32_t i = 0u; i < n; ++i) {
        run_ms(1u);
        sup_iomcu_ms(now_ms(), yge_port_state(&g_p) != LINK_YGE_FREE, false);
        supply_page_port_view(&sup.pg, &g.v);
        esc_follow_power();
        g_offs = sup.offs;
        if (now_ms() % 5u == 0u) {
            if (yge_prog_next_cmd(&g_m, &c)) {
                carry_out(&c);
            }
            if (sup_off_seen()) {
                page_req_error(&g_l.req);
            }
            (void)yge_link_service(&g_l, now_ms(), link_xchg, NULL);
            feed_now();
            sup_control_pass(now_ms());
        }
        if (now_ms() % 15u == 0u) {
            supply_screen_set_held(SUPPLY_HOLD_PAGE,
                                   supply_link_port_held(&sup.l));
            sup_frame();
        }
    }
}

/* CONNECT asked on a bench with the output off or ESC STICK's. */
static void connect_from(supply_by_t by, uint32_t read_at, uint32_t sample_at)
{
    rig_up();
    model_up();
    settings_init();
    supply_screen()->reset();
    supply_screen_settings_loaded();
    g_p.hw.supply = sup_view;
    g_p.hw.supply_set = port_set;
    sup_start(now_ms(), by, 7400u, 1000u, read_at, sample_at);
    supply_page_port_view(&sup.pg, &g.v);
    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
}

/* LEAVE until the port is free, 20s at most. */
static void leave_now(void)
{
    for (unsigned i = 0u; i < 400u
                          && yge_port_state(&g_p) != LINK_YGE_FREE; ++i) {
        if (!prog_slot_busy(&g_m.s)) {
            (void)yge_prog_leave(&g_m);
        }
        cyc_ms(50u);
    }
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
}

/* The port free: an output on is ESC STICK's, on since before a CONNECT cut
 * ahead of its cycle, and goes off as ESC STICK is left; no ON comes after
 * the session's end. */
static void ends_off(void)
{
    const unsigned ons = sup.ons;

    cyc_ms(500u);
    if (sup_out_on()) {
        CHECK_EQ(ons, 0u);
        CHECK_EQ(supply_screen_owner(), SUPPLY_BY_STICK);
        supply_screen_left(SUPPLY_BY_STICK);
        cyc_ms(500u);
    }
    for (unsigned i = 0u; i < 1000u; ++i) {
        cyc_ms(1u);
        CHECK(!sup_out_on());
    }
    CHECK_EQ(sup.ons, ons);
    CHECK(!sup.on);
    CHECK(!supply_screen_output_live());
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
    CHECK(!supply_screen_off_owed());
}

/* Cut every 173ms of the CONNECT until the ESC was read, from another ms at
 * each phase. */
static unsigned cuts_from(supply_by_t by, bool left)
{
    unsigned n = 0u;

    for (uint32_t r = 0u; r < 20u; ++r) {
        bool read = false;

        for (uint32_t at = 1u + r * 7u; !read; at += 173u) {
            connect_from(by, r * 5u, (r % 5u) * 10u);
            cyc_ms(at);
            if (left) {
                supply_screen_left(SUPPLY_BY_STICK);
            }
            read = prog_slot_message(&g_m.s, NULL) == PROG_MSG_READ_DONE;
            if (!read) {
                yge_prog_abort(&g_m);
                cyc_ms(20u);
            }
            leave_now();
            ends_off();
            ++n;
            CHECK(at < 60000u);
        }
    }
    return n;
}

TEST_CASE(a_connect_cut_at_any_time_ends_with_the_output_off)
{
    CHECK(cuts_from(SUPPLY_BY_NONE, false) >= 100u);
    CHECK(cuts_from(SUPPLY_BY_STICK, false) >= 100u);
}

TEST_CASE(esc_stick_left_before_the_cut_ends_with_the_output_off)
{
    CHECK(cuts_from(SUPPLY_BY_STICK, true) >= 100u);
}

/* OUTPUT OFF tapped every 7ms of a CONNECT's first 100ms, where it may pass
 * the start on its way, and every 173ms until the ESC was read, from another
 * ms at each phase. */
static sup_off_tally_t off_during(supply_by_t by)
{
    sup_off_tally_t t = { 0u, 0u, 0u, 0u, 0u };

    for (uint32_t r = 0u; r < 20u; ++r) {
        bool read = false;

        for (uint32_t at = 1u + r * 7u; !read; at += at < 100u ? 7u : 173u) {
            connect_from(by, r * 5u, (r % 5u) * 10u);
            cyc_ms(at);
            read = prog_slot_message(&g_m.s, NULL) == PROG_MSG_READ_DONE;
            sup_person_off(&t, cyc_ms);
            /* One in the ms the read ended in is the session's. */
            if (!read && !g_m.s.was_read && prog_slot_message(&g_m.s, NULL)
                             != PROG_MSG_OFF_ASKED) {
                ++t.unsaid;
            }
            CHECK(at < 60000u);
        }
    }
    return t;
}

/* After a person's OFF no ON without a new press, and the page of a CONNECT
 * it cut says so. */
TEST_CASE(an_output_off_tapped_at_any_time_lasts)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        const sup_off_tally_t t = off_during(k != 0u ? SUPPLY_BY_STICK
                                                     : SUPPLY_BY_NONE);

        CHECK(t.n >= 100u);
        CHECK(t.off >= 20u);
        CHECK_EQ(t.again, 0u);
        CHECK_EQ(t.on, 0u);
        CHECK_EQ(t.unsaid, 0u);
    }
}

int main(void)
{
    RUN(a_connect_cut_at_any_time_ends_with_the_output_off);
    RUN(esc_stick_left_before_the_cut_ends_with_the_output_off);
    RUN(an_output_off_tapped_at_any_time_lasts);
    return test_summary("supply_cycle_yge");
}
