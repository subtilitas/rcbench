/*
 * The PD mini over a session of programming over the ESC signal wire:
 * esc_port.c (ESC_WIRE), esc_link.c and esc_prog.c on the supply of
 * supply_cycle_rig.h.  CONNECT switches the output off and on again; the
 * session's end, whatever it is, switches it off.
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
#include "settings.h"
#include "supply_cycle_rig.h"

#include "esc_link_rig.h"

#include "esc_prog.h"

/* The rigs' helpers this suite does not call. */
#pragma GCC diagnostic ignored "-Wunused-function"

static uint32_t now_ms(void)
{
    return esc.now / 1000u;
}

static esc_prog_t g_m;
static esc_prog_gate_t g_gate;
static esc_prog_feed_t g_f;
static uint32_t g_answer_id;
static uint8_t g_answer;
static uint32_t g_outcomes;
static page_req_outcome_t g_out;

static void carry_out(const esc_prog_cmd_t *c)
{
    page_req_start_t a = PAGE_REQ_START_ARG;

    if (!esc_prog_gate_claim(&g_gate, c->id)) {
        return;
    }
    if (esc_prog_cmd_late(c, 0u, sup.offs)) {
        g_answer = (uint8_t)PAGE_REQ_START_ERROR;
        g_answer_id = c->id;
        return;
    }
    switch (c->kind) {
    case ESC_PROG_CMD_OPEN:
        a = esc_link_open(&g_l, c->target, c->id);
        break;
    case ESC_PROG_CMD_ENTER:
        a = esc_link_enter(&g_l, &c->power, c->id);
        break;
    case ESC_PROG_CMD_READ:
        a = page_req_plain(&g_l.req, LINK_ESC_OP_READ, c->id);
        break;
    case ESC_PROG_CMD_LEAVE:
        a = page_req_plain(&g_l.req, LINK_ESC_OP_LEAVE, c->id);
        break;
    case ESC_PROG_CMD_CLEAR:
        a = page_req_plain(&g_l.req, LINK_ESC_OP_CLEAR, c->id);
        break;
    case ESC_PROG_CMD_CLOSE:
        a = page_req_plain(&g_l.req, LINK_ESC_OP_CLOSE, c->id);
        break;
    default:
        page_req_abort(&g_l.req);
        return;
    }
    g_answer = (uint8_t)a;
    g_answer_id = c->id;
}

/* The feed as the control task publishes it. */
static void feed_now(void)
{
    page_req_outcome_t o;

    if (page_req_outcome(&g_l.req, &o)) {
        g_out = o;
        ++g_outcomes;
    }
    g_f.now_ms = now_ms();
    esc_link_readout(&g_l, &g_f.rd);
    g_f.image = *esc_link_image(&g_l);
    g_f.answer_id = g_answer_id;
    g_f.answer = g_answer;
    g_f.outcomes = g_outcomes;
    g_f.offs = sup.offs;
    g_f.outcome = g_out;
    esc_prog_feed(&g_m, &g_f);
}

static void model_up(void)
{
    link_up();
    esc_prog_init(&g_m);
    esc_prog_gate_init(&g_gate);
    esc_prog_gate_set(&g_m, &g_gate);
    memset(&g_f, 0, sizeof(g_f));
    g_answer_id = 0u;
    g_answer = 0u;
    g_outcomes = 0u;
    link_run(10u);
    feed_now();
}

static const esc_prog_connect_t k_conn = {
    2u, { LINK_ESC_SWITCHED, 7400u, 1000u, 3000u, 1000u }
};


static bool port_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    const bool was = sup.pg.regs[LINK_SP_OUTPUT] != 0u;
    const bool taken = sup_set(on, mv, ma);

    (void)ctx;
    if (!on && was) {
        sim_power_cycle(&esc);
    }
    return taken;
}

/* esc n ms of the bench: the IOmcu each ms, the control task every 5ms, the
 * frame every 15ms. */
static void cyc_ms(uint32_t n)
{
    static esc_prog_cmd_t c;

    for (uint32_t i = 0u; i < n; ++i) {
        run_ms(1u);
        sup_iomcu_ms(now_ms(), esc_port_state(&g_p) != LINK_ESC_FREE, false);
        supply_page_port_view(&sup.pg, &g.v);
        if (now_ms() % 5u == 0u) {
            if (esc_prog_next_cmd(&g_m, &c)) {
                carry_out(&c);
            }
            if (sup_off_seen()) {
                page_req_error(&g_l.req);
            }
            (void)esc_link_service(&g_l, now_ms(), link_xchg, NULL);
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
    up_am_rig();
    model_up();
    settings_init();
    supply_screen()->reset();
    supply_screen_settings_loaded();
    g_p.hw.supply = sup_view;
    g_p.hw.supply_set = port_set;
    sup_start(now_ms(), by, 7400u, 1000u, read_at, sample_at);
    supply_page_port_view(&sup.pg, &g.v);
    feed_now();
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), ESC_PROG_MSG_NONE);
}

/* LEAVE until the port is free, 20s at most. */
static void leave_now(void)
{
    for (unsigned i = 0u; i < 400u
                          && esc_port_state(&g_p) != LINK_ESC_FREE; ++i) {
        if (!esc_prog_busy(&g_m)) {
            (void)esc_prog_leave(&g_m);
        }
        cyc_ms(50u);
    }
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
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
            read = esc_prog_message(&g_m, NULL) == ESC_PROG_MSG_READ_DONE;
            if (!read) {
                esc_prog_abort(&g_m);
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
            read = esc_prog_message(&g_m, NULL) == ESC_PROG_MSG_READ_DONE;
            sup_person_off(&t, cyc_ms);
            /* One in the ms the read ended in is the session's. */
            if (!read && !g_m.was_read && esc_prog_message(&g_m, NULL)
                             != ESC_PROG_MSG_OFF_ASKED) {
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
    return test_summary("supply_cycle_esc");
}
