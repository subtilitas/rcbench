/**
 * @file
 * @brief An OFF the servo node does not take (srv_node.h, SRV_OFF_LATE_MS),
 *         over the scripted node of srv_rig.h.
 *
 * The failures this is about: an OFF repeated without end while nothing
 * says that the node's output is still on; an error before its 1000ms, a
 * second one for the same OFF, or none for the next; the OFF given up once
 * it is an error; an ARM or an ON that passes the late OFF, or stays owed
 * and goes minutes later; a late OFF that outlives its link; an error for
 * OFFs that wait their turn on a slow link whose every write the node takes,
 * or for the outputs behind one that fails; a STOP or a SAFE that fails for
 * ever and lets no OFF go; OFFs in a row that age the KEEPALIVE past the
 * node's 300ms, which takes the panel as lost.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

#include "bench_pair.h"
#include "link_pages_control.h"
#include "node_srv_policy.h"
#include "srv_accept.h"
#include "srv_pair.h"
#include "ui_text.h"
#include "../../shared/ui/node_link/srv_accept_test.h"
#include "../../shared/ui/node_link/srv_node_test.h"
#include "../../shared/ui/node_link/srv_pair_test.h"

/* The time to the error of the last OFF at 100ms a write, ms. */
#define LAST_MS      2801u
#define LAST_STOP_MS 4401u

/* The host stack's and the node's passing answers: a full buffer. */
static const uint16_t k_passing[] = { 6u, 0x109u, 0x10Eu, 0x111u };

/* A SAFE node, linked, streaming, its rail on, its clock at @p at. */
static void up_at(rig_t *g, uint32_t at)
{
    rig_init(g);
    g->now = at;
    srv_node_init(&g->c);
    config(g, true, AR_ADDR);
    srv_node_radio(&g->c, IMU_RADIO_READY, g->now);
    g->old_node = false;
    g->stream_ms = 50u;
    srv_node_win_rate(&g->c, 1u);
    run(g, 300u);
    frame(g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
}

static void up(rig_t *g)
{
    up_at(g, 1000u);
}

/* @p ms with a frame every 100ms, the rail still on. */
static void rail_on(rig_t *g, uint32_t ms)
{
    for (uint32_t t = 0; t < ms; ++t) {
        if (g->now % 100u == 0u) {
            frame(g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
        }
        run(g, 1u);
    }
}

/* The rail's OFF asked and sent now, answered with @p st from here on. */
static void rail_off(rig_t *g, uint16_t st)
{
    g->off_st = st;
    CHECK(srv_node_rail(&g->c, false));
    step(g);
}

/* The panel acts on the error: every output off, its STOP latched. */
static void panel_stops(rig_t *g)
{
    g->stopped = true;
    ++g->stop_seq;
}

TEST_CASE(an_off_that_never_passes_is_one_error_at_1000ms)
{
    for (size_t i = 0; i < sizeof k_passing / sizeof k_passing[0]; ++i) {
        static rig_t g;
        up(&g);
        rail_off(&g, k_passing[i]);
        rail_on(&g, 999u);
        CHECK_EQ(srv_node_errors(&g.c), 0u);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
        rail_on(&g, 1u);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        CHECK_EQ(g.c.offs_late, 1u);
        CHECK_EQ(g.c.off_err, RCNODE_SPT_RAIL);
        CHECK_EQ(srv_node_off_late(&g.c), RCNODE_SPT_RAIL);
        CHECK_EQ(g.c.safes, 1u);            /* the controller's own SAFE */
        srv_view_t v;
        srv_node_view(&g.c, g.now, &v);
        CHECK_EQ(v.off_late, RCNODE_SPT_RAIL);
        /* It goes on every 20ms, and counts no more. */
        panel_stops(&g);
        const unsigned tries = g.off_tries;
        rail_on(&g, 5000u);
        CHECK(g.off_tries - tries >= 200u);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        CHECK_EQ(g.c.offs_no, 0u);
    }
}

TEST_CASE(an_off_taken_at_900ms_is_none)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 880u);
    clear_writes(&g);
    g.off_st = 0u;
    rail_on(&g, 20u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);
    rail_on(&g, 3000u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
}

TEST_CASE(an_off_taken_at_1500ms_is_one_that_clears_and_the_next_counts_again)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 1000u);
    panel_stops(&g);
    rail_on(&g, 480u);
    CHECK_EQ(srv_node_off_late(&g.c), RCNODE_SPT_RAIL);
    clear_writes(&g);
    g.off_st = 0u;
    rail_on(&g, 20u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    g.stopped = false;                      /* the operator's reset */
    rail_on(&g, 2000u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_safe(&g.c));
    rail_on(&g, 50u);
    /* A new OFF has its own 1000ms and its own error. */
    rail_off(&g, 0x10Eu);
    rail_on(&g, 999u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 2u);
    CHECK_EQ(g.c.offs_late, 2u);
}

/* The node answers no write at all: the write's own 1000ms are the OFF's. */
TEST_CASE(an_off_without_an_answer_is_one_error_too)
{
    static rig_t g;
    up(&g);
    run(&g, 5u);
    g.wr_delay = 100000u;
    CHECK(srv_node_port(&g.c, 3u, false));
    step(&g);
    CHECK(g.wr_held);
    rail_on(&g, 999u);
    CHECK_EQ(g.c.offs_late, 0u);
    rail_on(&g, 1u);
    CHECK_EQ(g.c.offs_late, 1u);
    CHECK_EQ(g.c.off_err, 0x0008u);
}

TEST_CASE(a_refusal_for_good_keeps_its_own_error_and_ends_the_off)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x113u);
    CHECK_EQ(g.off_tries, 1u);
    rail_on(&g, 3000u);
    CHECK_EQ(g.off_tries, 1u);              /* goes no more */
    CHECK_EQ(g.c.offs_no, 1u);
    CHECK_EQ(g.c.offs_late, 0u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
}

/* Refused once it is late: the same OFF, so no second error, and it goes on
 * until the node takes it. */
TEST_CASE(a_late_off_the_node_then_refuses_goes_on_without_a_second_error)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 1100u);
    g.off_st = 0x113u;
    const unsigned tries = g.off_tries;
    rail_on(&g, 1000u);
    CHECK(g.off_tries - tries >= 40u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(srv_node_off_late(&g.c), RCNODE_SPT_RAIL);
    g.off_st = 0u;
    rail_on(&g, 25u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
}

TEST_CASE(a_stop_during_the_retry_goes_first_and_leaves_the_off_its_time)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 500u);
    clear_writes(&g);
    panel_stops(&g);
    rail_on(&g, 5u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
    const unsigned tries = g.off_tries;
    rail_on(&g, 494u);
    CHECK(g.off_tries - tries >= 20u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(g.c.offs_late, 1u);
}

TEST_CASE(the_1000ms_run_across_the_clocks_wrap)
{
    static rig_t g;
    up_at(&g, UINT32_MAX - 700u);           /* the OFF 400ms before it */
    rail_off(&g, 0x10Eu);
    CHECK(g.now > UINT32_MAX - 500u);
    rail_on(&g, 999u);
    CHECK(g.now < 1000u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    /* Asked at the clock's 0. */
    static rig_t z;
    up_at(&z, UINT32_MAX - 299u);
    CHECK_EQ(z.now, 0u);
    rail_off(&z, 6u);
    rail_on(&z, 999u);
    CHECK_EQ(srv_node_errors(&z.c), 0u);
    rail_on(&z, 1u);
    CHECK_EQ(srv_node_errors(&z.c), 1u);
}

/* Each OFF has its own time; one that turns late while another is late adds
 * no error, and the refusals stand until both are taken. */
TEST_CASE(each_off_has_its_own_1000ms_and_late_ones_share_an_error)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 900u);
    g.off_st = 0u;
    rail_on(&g, 25u);                       /* the rail's is taken */
    g.off_st = 0x10Eu;
    CHECK(srv_node_port(&g.c, 2u, false));
    step(&g);
    rail_on(&g, 500u);
    CHECK(srv_node_source(&g.c, 0x0030u, RCNODE_SSRC_OFF));
    step(&g);
    rail_on(&g, 499u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(g.c.off_err, 0x0004u);
    rail_on(&g, 499u);
    CHECK_EQ(srv_node_off_late(&g.c), 0x0004u);
    rail_on(&g, 1u);
    CHECK_EQ(srv_node_off_late(&g.c), 0x0034u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    g.off_st = 0u;
    rail_on(&g, 50u);
    CHECK_EQ(srv_node_off_late(&g.c), 0u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
}

/* An OFF asked again while the first is in flight: the node's answer ends
 * the first, late or not, and the second counts from then. */
TEST_CASE(an_off_asked_again_in_flight_counts_from_the_answer)
{
    for (unsigned late = 0; late < 2u; ++late) {
        static rig_t g;
        up(&g);
        rail_off(&g, 0x10Eu);
        rail_on(&g, late != 0u ? 1100u : 500u);
        /* The next OFF stays without an answer for now. */
        for (unsigned i = 0; i < 100u && g.c.wr_op != RCNODE_OP_SRV_POWER;
             ++i) {
            g.wr_delay = !g.c.off_wait || g.now - g.c.off_ms == SRV_OFF_RETRY_MS - 1u
                             ? 100000u : 0u;
            rail_on(&g, 1u);
        }
        CHECK(g.wr_held);
        rail_on(&g, 300u);
        CHECK(srv_node_rail(&g.c, false));
        CHECK_EQ(srv_node_errors(&g.c), late);
        bleu_evt_t e = ev(BLEU_EV_WRITE_DONE, g.wr_act.token);
        feed(&g, &e);                       /* taken */
        g.wr_held = false;
        g.wr_delay = 0u;                    /* the second fails from here */
        step(&g);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
        rail_on(&g, 999u);
        CHECK_EQ(srv_node_errors(&g.c), late);
        rail_on(&g, 1u);
        CHECK_EQ(srv_node_errors(&g.c), late + 1u);
    }
}

TEST_CASE(nothing_drives_while_an_off_is_late)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 990u);
    /* Asked in time, they wait behind the OFF: the error drops them. */
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_port(&g.c, 1u, true));
    rail_on(&g, 10u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK(!g.c.arm_due);
    CHECK_EQ(g.c.port_on_due, 0u);
    /* The STOP reset or not, none is taken now, and the panel's own ACCEPT
     * is not asked. */
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OFF_LATE);
    CHECK_EQ(g.c.arm_why, SRV_ARM_OFF_LATE);
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_OFF_LATE);
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_ARM, SRV_ARM_ALL, g.now),
             SRV_ARM_OFF_LATE);
    CHECK(!srv_node_rail(&g.c, true));
    CHECK(!srv_node_port(&g.c, 1u, true));
    CHECK(srv_node_port(&g.c, 1u, false));  /* an OFF always */
    CHECK(srv_node_source(&g.c, 0x0001u, RCNODE_SSRC_PASS));
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.up && n.off_late);
    n.accepted = false;
    n.bonded = true;
    const pair_local_t safe = { false, false, false, 0u, false };
    CHECK(!srv_accept_due(&n, &safe, true));
    n.off_late = false;
    CHECK(srv_accept_due(&n, &safe, true));
    /* Taken: the ONs dropped do not come back. */
    clear_writes(&g);
    g.off_st = 0u;
    rail_on(&g, 200u);
    for (unsigned i = 0; i < g.nw; ++i) {
        CHECK(g.w[i].op != RCNODE_OP_SRV_ARM);
        CHECK(g.w[i].op != RCNODE_OP_SRV_POWER || g.w[i].pw_on == 0u);
    }
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_rail(&g.c, true));
}

/* The trip's frame: the node's rail is down, every port still on. */
static void rail_trips(rig_t *g)
{
    g->c.frame.tripped = 0u;
    rcnode_srv_t p = g->c.frame;
    p.hdr.seq = g->seq++;
    p.tripped = RCNODE_SPT_RAIL;
    p.port_on = RCNODE_SPT_PORTS;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_srv(&p, e.data, sizeof e.data);
    feed(g, &e);
    CHECK_EQ(g->c.trips, 1u);
}

/* Every OFF taken, one write each @p ms: no error, and none open. */
static void all_taken(rig_t *g, unsigned powers)
{
    rail_on(g, 9000u);
    CHECK_EQ(srv_node_errors(&g->c), 0u);
    CHECK_EQ(writes_of(g, RCNODE_OP_SRV_POWER, 0u), powers);
    CHECK_EQ(g->c.off_seen, 0u);
    CHECK_EQ(srv_node_off_late(&g->c), 0u);
}

/* The rail's OFF and every port's, asked at once. */
static void all_off(rig_t *g)
{
    CHECK(srv_node_rail(&g->c, false));
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        CHECK(srv_node_port(&g->c, k, false));
    }
}

/* Writes of 100ms: the last of 10 OFFs goes 1000ms and more after it was
 * asked, and the node takes each of them. */
TEST_CASE(offs_in_turn_on_a_slow_link_are_no_error)
{
    static rig_t g;
    for (uint32_t ms = 90u; ms <= 100u; ms += 10u) {
        for (unsigned way = 0; way < 3u; ++way) {
            up(&g);
            clear_writes(&g);
            g.wr_delay = ms;
            if (way == 2u) {                /* the rail trips */
                rail_trips(&g);
            } else {
                if (way == 1u) {
                    panel_stops(&g);
                }
                CHECK(srv_node_safe(&g.c)); /* a TEST's end */
                all_off(&g);
            }
            all_taken(&g, 10u);
        }
    }
}

/* The most writes that can go before an OFF, each as slow as one may be:
 * STOP, SAFE and 10 OFFs of 490ms, with a KEEPALIVE after each. */
TEST_CASE(the_last_of_the_most_offs_waits_for_its_turn)
{
    static rig_t g;
    up(&g);
    /* Twice: each lot of OFFs has its own STOP and SAFE. */
    for (unsigned lot = 0; lot < 2u; ++lot) {
        rail_on(&g, 1000u);
        clear_writes(&g);
        g.wr_delay = 490u;
        panel_stops(&g);
        CHECK(srv_node_safe(&g.c));
        all_off(&g);
        CHECK(srv_node_source(&g.c, RCNODE_SPT_PORTS, RCNODE_SSRC_OFF));
        rail_on(&g, 25u * 490u);
        CHECK_EQ(g.c.offs_late, 0u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 10u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 1u);
        CHECK_EQ(g.c.off_seen, 0u);
        CHECK_EQ(g.c.off_stops, 0u);
        g.wr_delay = 0u;
    }
}

/* Failed OFFs take turns: one that passes at its second try is taken beside
 * one that never does, and a new one goes before both. */
TEST_CASE(failed_offs_take_turns_and_a_new_one_goes_first)
{
    static rig_t g;
    up(&g);
    run(&g, 60u);
    g.off_st = 0x10Eu;
    g.off_only = 0x0111u;
    CHECK(srv_node_port(&g.c, 0u, false));
    CHECK(srv_node_port(&g.c, 4u, false));
    CHECK(srv_node_port(&g.c, 8u, false));
    for (unsigned i = 0; i < 200u && g.off_tries < 3u; ++i) {
        rail_on(&g, 1u);                    /* S1, S5, S9 */
    }
    CHECK_EQ(g.off_tries, 3u);
    clear_writes(&g);
    CHECK(srv_node_port(&g.c, 6u, false));
    for (unsigned i = 0; i < 100u && writes_of(&g, RCNODE_OP_SRV_POWER, 0u) == 0u;
         ++i) {
        rail_on(&g, 1u);
    }
    /* S7 before the failed ones; the first of them goes in the same step. */
    CHECK_EQ(g.off_tries, 4u);
    g.off_only = 0x0001u;
    rail_on(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 3u);
    CHECK_EQ(g.c.off_seen, 0x0001u);
}

/* Asked again while in flight, the second waits its turn as a new one. */
TEST_CASE(an_off_asked_again_in_flight_waits_as_a_new_one)
{
    static rig_t g;
    up(&g);
    run(&g, 60u);
    g.wr_delay = 490u;
    CHECK(srv_node_rail(&g.c, false));
    CHECK(srv_node_port(&g.c, 0u, false));
    step(&g);
    CHECK_EQ(g.c.wr_op, RCNODE_OP_SRV_POWER);
    CHECK(srv_node_rail(&g.c, false));
    rail_on(&g, 8u * 490u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    CHECK_EQ(g.c.off_seen, 0u);
}

/* SAFE after SAFE renews no OFF for ever: two count. */
TEST_CASE(stops_and_safes_renew_the_time_twice)
{
    static rig_t g;
    up(&g);
    g.wr_delay = 400u;
    CHECK(srv_node_safe(&g.c));
    CHECK(srv_node_rail(&g.c, false));
    for (unsigned i = 0; i < 1799u; ++i) {
        g.c.safe_due = true;                /* the next, always first */
        rail_on(&g, 1u);
    }
    CHECK_EQ(g.c.offs_late, 0u);
    for (unsigned i = 0; i < 10u; ++i) {
        g.c.safe_due = true;
        rail_on(&g, 1u);
    }
    CHECK_EQ(g.c.offs_late, 1u);
}

/* One output fails for ever among those that pass: its own error alone,
 * 1000ms after the node took the last write that renews its time before its
 * first one went, and the others all go off. */
TEST_CASE(one_off_that_fails_holds_no_other_back_and_is_named_alone)
{
    static const uint16_t k_bad[] = { 0x0010u, 0x0001u, RCNODE_SPT_RAIL };
    for (size_t i = 0; i < sizeof k_bad / sizeof k_bad[0]; ++i) {
        static rig_t g;
        up(&g);
        run(&g, 60u);
        clear_writes(&g);
        g.off_st = 0x10Eu;
        g.off_only = k_bad[i];
        g.wr_delay = 100u;
        CHECK(srv_node_safe(&g.c));
        all_off(&g);
        for (unsigned t = 0; t < 5000u
                             && !(g.c.wr_op == RCNODE_OP_SRV_POWER
                                  && g.c.wr_what == k_bad[i]); ++t) {
            rail_on(&g, 1u);
        }
        uint32_t taken = 0u;
        for (unsigned k = 0; k < g.nw; ++k) {
            taken = g.w[k].op == RCNODE_OP_SRV_POWER
                    || g.w[k].op == RCNODE_OP_SRV_SAFE ? g.w_ms[k] : taken;
        }
        CHECK(g.now - taken <= 101u);       /* a KEEPALIVE between at most */
        rail_on(&g, taken + 999u - g.now);
        CHECK_EQ(srv_node_errors(&g.c), 0u);
        rail_on(&g, 1u);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        CHECK_EQ(g.c.off_err, k_bad[i]);
        CHECK_EQ(srv_node_off_late(&g.c), k_bad[i]);
        rail_on(&g, 3000u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 9u);
        CHECK_EQ(srv_node_off_late(&g.c), k_bad[i]);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
    }
}

/* STOP and SAFE themselves get the passing answer: each goes again every
 * 20ms, STOP first, the OFF in between, and the KEEPALIVE with the flag. */
TEST_CASE(a_stop_that_fails_lets_the_off_and_the_stop_flag_go)
{
    static rig_t g;
    up(&g);
    g.stop_st = 0x10Eu;
    g.safe_st = 0x10Eu;
    rail_off(&g, 0x10Eu);
    panel_stops(&g);
    CHECK(srv_node_safe(&g.c));
    clear_writes(&g);
    g.off_tries = 0u;
    rail_on(&g, 1000u);
    CHECK_EQ(g.c.offs_late, 1u);
    CHECK(g.stop_tries >= 45u && g.stop_tries <= 51u);
    CHECK(g.off_tries >= 40u);
    CHECK_EQ(g.safe_tries, 0u);             /* the STOP holds it */
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 15u);
    for (unsigned i = 0; i < g.nw; ++i) {
        CHECK(g.w[i].op != RCNODE_OP_SRV_KAT
              || (g.w[i].ka & RCNODE_KA_STOP) != 0u);
    }
    /* The panel's STOP reset meanwhile: the one owed still flags them. */
    g.stopped = false;
    clear_writes(&g);
    rail_on(&g, 200u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 2u);
    for (unsigned i = 0; i < g.nw; ++i) {
        CHECK(g.w[i].op != RCNODE_OP_SRV_KAT
              || (g.w[i].ka & RCNODE_KA_STOP) != 0u);
    }
    /* A new STOP goes at once, not after the wait of the last. */
    for (unsigned i = 0; i < 100u && !g.c.stop_wait; ++i) {
        rail_on(&g, 1u);
    }
    CHECK(g.c.stop_wait);
    const unsigned tries = g.stop_tries;
    panel_stops(&g);
    step(&g);
    CHECK_EQ(g.stop_tries, tries + 1u);
    /* On a slow link too: STOP, OFF, STOP, KEEPALIVE. */
    g.wr_delay = 100u;
    g.off_tries = 0u;
    g.stop_tries = 0u;
    rail_on(&g, 2000u);
    CHECK(g.off_tries >= 4u && g.stop_tries >= 8u);
    /* The STOP is taken: the SAFE owed goes. */
    g.wr_delay = 0u;
    g.stop_st = 0u;
    rail_on(&g, 130u);
    CHECK(!g.c.stop_due);
    CHECK(g.safe_tries >= 1u);
}

/* A SAFE that fails: no KEEPALIVE keeps the node ARMED behind it, no ARM
 * and no ON passes it, the OFF does; a new SAFE goes at once. */
TEST_CASE(a_safe_that_fails_holds_the_keepalive_and_not_the_off)
{
    static rig_t g;
    up(&g);
    run(&g, 60u);
    g.safe_st = 6u;
    clear_writes(&g);
    CHECK(srv_node_safe(&g.c));
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK(srv_node_rail(&g.c, false));
    CHECK(srv_node_port(&g.c, 1u, true));
    rail_on(&g, 200u);
    CHECK(g.safe_tries >= 9u && g.safe_tries <= 11u);
    CHECK_EQ(g.nw, 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_POWER);
    CHECK_EQ(g.w[0].pw_what, RCNODE_SPT_RAIL);
    for (unsigned i = 0; i < 100u && !g.c.safe_wait; ++i) {
        rail_on(&g, 1u);
    }
    CHECK(g.c.safe_wait);
    const unsigned tries = g.safe_tries;
    CHECK(srv_node_safe(&g.c));
    step(&g);
    CHECK_EQ(g.safe_tries, tries + 1u);
    g.safe_st = 0u;
    rail_on(&g, 100u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 1u);
}

/* The node's answer in the very step the 1000ms end in counts. */
TEST_CASE(an_off_taken_in_the_last_step_is_no_error)
{
    static rig_t g;
    up(&g);
    rail_off(&g, 0x10Eu);
    rail_on(&g, 19u);
    g.off_st = 0u;
    g.wr_delay = 980u;
    rail_on(&g, 1u);
    CHECK_EQ(g.c.wr_op, RCNODE_OP_SRV_POWER);
    rail_on(&g, 979u);
    CHECK(g.wr_held);
    rail_on(&g, 1u);
    CHECK_EQ(g.c.off_seen, 0u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
}

/* The late OFF is the reason also while the node's frames are stale. */
TEST_CASE(a_late_off_is_named_before_a_quiet_node)
{
    static rig_t g;
    up(&g);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    rail_off(&g, 0x10Eu);
    run(&g, 1100u);                         /* no frame meanwhile */
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    CHECK(!n.up && n.off_late);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OFF_LATE);
}

/* One ms of the panel and of the node's own rules (node_srv_policy.h): the
 * writes the node took in it are handed to them. */
static void node_ms(rig_t *g, node_srv_pol_t *p)
{
    clear_writes(g);
    rail_on(g, 1u);
    for (unsigned i = 0; i < g->nw; ++i) {
        switch (g->w[i].op) {
        case RCNODE_OP_SRV_KA:
        case RCNODE_OP_SRV_KAT:
            node_srv_pol_keepalive(p, g->now, (g->w[i].ka & RCNODE_KA_STOP) != 0u);
            break;
        case RCNODE_OP_SRV_STOP: node_srv_pol_stop(p, g->now); break;
        case RCNODE_OP_SRV_SAFE: node_srv_pol_safe(p); break;
        default: break;
        }
    }
    node_srv_pol_answer(p, g->now);
    node_srv_out_t o;
    node_srv_pol_step(p, g->now, &o);
}

/* The three ways to a row of OFFs, @p ms a write, @p phase of the KEEPALIVE:
 * 0 ALL PORTS OFF, 1 the end of a 9-channel TEST, 2 a rail trip. */
static void offs_begin(rig_t *g, node_srv_pol_t *p, uint32_t ms, unsigned way,
                       uint32_t phase)
{
    up(g);
    node_srv_pol_init(p, g->now);
    node_srv_pol_ble(p, g->now, true);
    node_srv_pol_keepalive(p, g->now, false);
    g->wr_delay = ms;
    for (uint32_t t = 0; t < 1000u + phase; ++t) {
        node_ms(g, p);
    }
    CHECK_EQ(p->panel, NODE_SRV_LINKED);
    (void)node_srv_pol_events(p);
    if (way == 2u) {
        rail_trips(g);
    } else {
        if (way == 1u) {
            CHECK(srv_node_safe(&g->c));
            CHECK(srv_node_rail(&g->c, false));
        }
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            CHECK(srv_node_port(&g->c, k, false));
        }
    }
    step(g);
}

/* ALL PORTS OFF, the end of a 9-channel TEST and a rail trip at every phase
 * of the KEEPALIVE before them: the node's own 300ms never end, the rail's
 * OFF is the first OFF, and none waits behind two KEEPALIVEs. */
TEST_CASE(a_keepalive_goes_between_the_offs_and_the_node_keeps_the_panel)
{
    static const uint32_t k_ms[] = { 30u, 60u, 90u, 100u, 140u };
    for (size_t m = 0; m < sizeof k_ms / sizeof k_ms[0]; ++m) {
        for (unsigned way = 0; way < 3u; ++way) {
            for (uint32_t phase = 0; phase < 2u * k_ms[m]; phase += 7u) {
                static rig_t g;
                node_srv_pol_t p;
                offs_begin(&g, &p, k_ms[m], way, phase);
                unsigned offs = 0u, kas = 0u;
                for (uint32_t t = 0; t < 4000u && g.c.off_seen != 0u; ++t) {
                    node_ms(&g, &p);
                    for (unsigned i = 0; i < g.nw; ++i) {
                        const bool off = g.w[i].op == RCNODE_OP_SRV_POWER;
                        if (off && offs == 0u && way != 0u) {
                            CHECK_EQ(g.w[i].pw_what, RCNODE_SPT_RAIL);
                        }
                        offs += off ? 1u : 0u;
                        kas = off ? 0u : kas + 1u;
                        CHECK(offs == 0u || kas < 2u);
                    }
                }
                CHECK_EQ(offs, way == 0u ? 9u : 10u);
                CHECK_EQ(node_srv_pol_events(&p) & NODE_SRV_EV_KA_LOST, 0u);
                CHECK_EQ(p.panel, NODE_SRV_LINKED);
                CHECK_EQ(srv_node_errors(&g.c), 0u);
            }
        }
    }
}

/* The worst age of the KEEPALIVE on the node after a SAFE or a STOP. */
typedef struct {
    uint32_t in_ka;   /* asked with a KEEPALIVE in flight */
    uint32_t rest;    /* asked with another write in flight */
} worst_t;

/* One SAFE (or STOP) asked at every third of a write in a row of OFFs, one ask a run.  It
 * reaches the node behind the write in flight alone, and every OFF is taken
 * also when the node has latched PANEL LOST. */
static worst_t worst_ka(uint32_t ms, unsigned way, bool stop, uint32_t phase)
{
    static rig_t g;
    node_srv_pol_t p;
    worst_t w = { 0u, 0u };
    offs_begin(&g, &p, ms, way, phase);
    while (g.c.off_seen != 0u) {
        static rig_t at;
        at = g;
        const node_srv_pol_t p_at = p;
        const uint8_t op = stop ? RCNODE_OP_SRV_STOP : RCNODE_OP_SRV_SAFE;
        const bool in_ka = g.wr_held && (g.c.wr_op == RCNODE_OP_SRV_KA
                                         || g.c.wr_op == RCNODE_OP_SRV_KAT);
        const uint32_t lands = (g.wr_held ? g.wr_due - g.now : 1u) + ms;
        if (stop) {
            panel_stops(&g);
        } else {
            CHECK(srv_node_safe(&g.c));
        }
        bool came = false;
        uint32_t worst = 0u;
        for (uint32_t t = 1; t <= 30u * ms && (t < 6u * ms || g.c.off_seen != 0u);
             ++t) {
            node_ms(&g, &p);
            for (unsigned i = 0; i < g.nw; ++i) {
                came = came || (g.w[i].op == op && t == lands);
            }
            const uint32_t age = g.now - p.ka_ms;
            worst = age > worst ? age : worst;
        }
        CHECK(came);
        CHECK_EQ(g.c.off_seen, 0u);
        CHECK_EQ(srv_node_errors(&g.c), 0u);
        CHECK(stop || (p.panel == NODE_SRV_PANEL_LOST) == (worst >= NODE_SRV_KA_MS));
        uint32_t *const to = in_ka ? &w.in_ka : &w.rest;
        *to = worst > *to ? worst : *to;
        g = at;                             /* the same storage: its pointers hold */
        p = p_at;
        for (unsigned i = 0; i < ms / 3u; ++i) {
            node_ms(&g, &p);
        }
    }
    return w;
}

/* A SAFE or a STOP the node took lets the KEEPALIVE go next: with one in
 * flight at the ask the next lands 2 writes behind it, not 3.  The other
 * asks have the limits Nodes-servo.md states: 100ms a write, and 75ms for a
 * SAFE behind the rail's first OFF. */
TEST_CASE(a_safe_or_stop_among_the_offs_lets_the_keepalive_go_next)
{
    static const uint32_t k_ms[] = { 60u, 75u, 76u, 100u, 101u, 140u };
    for (size_t m = 0; m < sizeof k_ms / sizeof k_ms[0]; ++m) {
        const uint32_t ms = k_ms[m];
        for (unsigned way = 0; way < 3u; ++way) {
            for (unsigned stop = 0; stop < 2u; ++stop) {
                for (uint32_t phase = 0; phase < ms; phase += ms / 2u) {
                    const worst_t w = worst_ka(ms, way, stop != 0u, phase);
                    /* STOP and the SAFE of the TEST's end or the trip: two
                     * writes before it, the node stopped by the first. */
                    const bool two = stop != 0u && way != 0u && ms > 100u;
                    CHECK_EQ(w.in_ka >= NODE_SRV_KA_MS, two);
                    const bool lost = ms > 100u || (ms == 76u && way != 0u);
                    CHECK_EQ(w.rest >= NODE_SRV_KA_MS, lost);
                }
            }
        }
    }
}

/* RAIL OFF alone goes before any KEEPALIVE that is due. */
TEST_CASE(a_rail_off_goes_before_the_keepalive)
{
    static rig_t g;
    up(&g);
    run(&g, 60u);
    g.wr_delay = 100u;
    run(&g, 500u);
    for (unsigned i = 0; i < 200u && !g.wr_held; ++i) {
        rail_on(&g, 1u);
    }
    clear_writes(&g);
    CHECK(srv_node_rail(&g.c, false));      /* a KEEPALIVE is in flight */
    rail_on(&g, 201u);
    CHECK(g.nw >= 2u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_KAT);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_POWER);
    /* Behind a SAFE as well, with the last KEEPALIVE 160ms old. */
    up(&g);
    run(&g, 60u);
    g.wr_delay = 80u;
    run(&g, 500u);
    for (unsigned i = 0; i < 200u && g.wr_held; ++i) {
        rail_on(&g, 1u);
    }
    for (unsigned i = 0; i < 200u && !g.wr_held; ++i) {
        rail_on(&g, 1u);
    }
    clear_writes(&g);
    CHECK(srv_node_safe(&g.c));
    CHECK(srv_node_rail(&g.c, false));
    rail_on(&g, 241u);
    CHECK(g.nw >= 3u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_KAT);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_SAFE);
    CHECK_EQ(g.w[2].op, RCNODE_OP_SRV_POWER);
}

/* The time the last OFF's error takes at 100ms a write: S9 fails for ever,
 * with every write before it taken, and with the STOP failing as well. */
TEST_CASE(the_longest_time_to_an_error_at_100ms_a_write)
{
    static const uint32_t k_most[] = { LAST_MS, LAST_STOP_MS };
    for (unsigned stop = 0; stop < 2u; ++stop) {
        static rig_t g;
        up(&g);
        run(&g, 60u);
        g.off_st = 0x10Eu;
        g.off_only = 0x0100u;
        g.wr_delay = 100u;
        if (stop != 0u) {
            g.stop_st = 0x10Eu;
            panel_stops(&g);
        } else {
            CHECK(srv_node_safe(&g.c));
        }
        all_off(&g);
        const uint32_t t0 = g.now;
        for (unsigned t = 0; t < 9000u && srv_node_errors(&g.c) == 0u; ++t) {
            rail_on(&g, 1u);
        }
        CHECK_EQ(g.c.off_err, 0x0100u);
        CHECK_EQ(g.now - t0, k_most[stop]);
    }
}

/* A press while its own write is in flight goes at once when that fails, and
 * a SAFE that timed out goes at once as well. */
TEST_CASE(a_press_during_a_failing_stop_or_safe_does_not_wait)
{
    for (unsigned stop = 0; stop < 2u; ++stop) {
        static rig_t g;
        up(&g);
        run(&g, 60u);
        g.stop_st = 0x10Eu;
        g.safe_st = 0x10Eu;
        g.wr_delay = 50u;
        for (unsigned again = 0; again < 2u; ++again) {
            if (stop != 0u) {
                panel_stops(&g);
            } else {
                CHECK(srv_node_safe(&g.c));
            }
            step(&g);
            if (again == 0u) {
                for (unsigned i = 0; i < 200u && g.stop_tries + g.safe_tries == 0u
                                     && g.c.wr_op != RCNODE_OP_SRV_STOP
                                     && g.c.wr_op != RCNODE_OP_SRV_SAFE; ++i) {
                    run(&g, 1u);
                }
            }
        }
        /* In flight, and asked again: it fails, and the next is sent. */
        for (unsigned i = 0; i < 200u && g.stop_tries + g.safe_tries == 0u; ++i) {
            run(&g, 1u);
        }
        CHECK_EQ(g.stop_tries + g.safe_tries, 1u);
        CHECK_EQ(g.c.wr_op, stop != 0u ? RCNODE_OP_SRV_STOP : RCNODE_OP_SRV_SAFE);
    }
    static rig_t t;
    up(&t);
    run(&t, 60u);
    t.safe_st = BLEU_STATUS_TIMEOUT;
    CHECK(srv_node_safe(&t.c));
    for (unsigned i = 0; i < 100u && t.safe_tries == 0u; ++i) {
        srv_node_panel(&t.c, t.alive, t.stopped, t.stop_seq);
        bleu_act_t a;
        ++t.now;
        if (srv_node_step(&t.c, t.now, false, &a)) {
            act(&t, &a);
        }
    }
    CHECK_EQ(t.safe_tries, 1u);
    bleu_act_t a;
    CHECK(srv_node_step(&t.c, t.now, false, &a));
    CHECK_EQ(t.c.wr_op, RCNODE_OP_SRV_SAFE);
    CHECK(!t.c.safe_wait);
}

/* An OFF refused for good leaves nothing behind: asked again, it waits its
 * turn as a new one. */
TEST_CASE(an_off_refused_and_asked_again_is_a_new_one)
{
    static rig_t g;
    up(&g);
    run(&g, 60u);
    g.off_st = 0x113u;
    CHECK(srv_node_port(&g.c, 8u, false));
    run(&g, 30u);
    CHECK_EQ(g.off_tries, 1u);
    CHECK_EQ(g.c.off_tried, 0u);
    g.off_st = 0u;
    clear_writes(&g);
    g.wr_delay = 100u;
    all_off(&g);
    all_taken(&g, 10u);
}

/* A source tap drops the OFF owed to its channel: not a late one. */
TEST_CASE(a_late_source_off_is_not_replaced)
{
    static rig_t g;
    up(&g);
    g.off_st = 0x10Eu;
    CHECK(srv_node_source(&g.c, 0x0003u, RCNODE_SSRC_OFF));
    step(&g);
    rail_on(&g, 1000u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(g.c.off_err, 0x0003u);
    CHECK(!srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_BENCH));
    CHECK(srv_node_source(&g.c, 0x0004u, RCNODE_SSRC_BENCH));
    CHECK(srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_OFF));
    CHECK_EQ(srv_node_off_late(&g.c), 0x0003u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.src_late, 0x0003u);
}

/* The link's end in the 1000ms: the lost node's own error, not this one, and
 * nothing of the OFF on the next link. */
TEST_CASE(a_link_lost_meanwhile_is_the_lost_nodes_error_alone)
{
    for (int late = 0; late < 2; ++late) {
        static rig_t g;
        up(&g);
        rail_off(&g, 0x10Eu);
        rail_on(&g, late != 0 ? 1200u : 600u);
        CHECK_EQ(srv_node_errors(&g.c), late != 0 ? 1u : 0u);
        bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
        e.status = 0x208u;                  /* the supervision timeout */
        feed(&g, &e);
        step(&g);
        CHECK_EQ(srv_node_errors(&g.c), late != 0 ? 2u : 1u);
        CHECK_EQ(g.c.offs_late, late != 0 ? 1u : 0u);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
        run(&g, 5000u);
        CHECK(g.c.linked);
        CHECK_EQ(srv_node_errors(&g.c), late != 0 ? 2u : 1u);
        CHECK_EQ(srv_node_off_late(&g.c), 0u);
    }
}

TEST_CASE(the_bench_refuses_every_arm_and_names_the_off)
{
    static bench_pair_t p;
    static const pair_local_t local = { false, false, false, 0u, false };
    static const pair_need_t node_run = { .node_roles = LINK_ARM_ALL };
    static const pair_need_t local_run = { .local_roles = 1u };
    pair_node_t n;
    memset(&n, 0, sizeof n);
    n.off_late = true;                      /* linked or its frames stale */
    pair_act_t pa;
    bench_pair_init(&p);
    CHECK_EQ(bench_pair_ready(&node_run, &local, &n), PAIR_OFF_LATE);
    CHECK_EQ(bench_pair_arm(&p, &node_run, &local, &n, 0u, &pa), PAIR_OFF_LATE);
    CHECK(pa.refused && !pa.srv_arm && !pa.local_arm);
    CHECK_EQ(bench_pair_arm(&p, &local_run, &local, &n, 0u, &pa), PAIR_OFF_LATE);
    CHECK(pa.refused && !pa.local_arm);
    CHECK_EQ(bench_pair_accept(&p, &local, &n, 0u, &pa), PAIR_OFF_LATE);
    CHECK(pa.refused && !pa.srv_accept);
    CHECK_EQ(srv_pair_why_text(PAIR_OFF_LATE), TX_SNODE_ARM_OFF_LATE);
    n.off_late = false;
    CHECK_EQ(bench_pair_arm(&p, &local_run, &local, &n, 0u, &pa), PAIR_OK);
}

/* The band's cells of a UTF-8 line. */
static size_t cells(const char *s)
{
    size_t n = 0u;
    for (; *s != '\0'; ++s) {
        n += ((unsigned char)*s & 0xC0u) != 0x80u ? 1u : 0u;
    }
    return n;
}

TEST_CASE(the_alert_names_the_output_and_what_to_do)
{
    static const struct { uint16_t what; const char *name; } k[] = {
        { 0x0001u, " S1 " }, { 0x0100u, " S9 " }, { 0x0003u, " S1 S2 " },
        { 0x0007u, " S1-S3 " }, { 0x01FFu, " S1-S9 " }, { 0x0039u, " S1 S4-S6 " },
        { 0x01DBu, " S1 S2 S4 S5 S7-S9 " },
    };
    const ui_lang_t was = ui_text_language();
    char line[SRV_OFF_LATE_LINE];
    for (int de = 0; de < 2; ++de) {
        ui_text_set_language(de != 0 ? UI_LANG_DE : UI_LANG_EN);
        const char *pull = de != 0 ? "MODUL STROMLOS MACHEN"
                                   : "PULL THE NODE'S SUPPLY";
        for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
            srv_off_late_line(line, sizeof line, k[i].what);
            CHECK(strstr(line, k[i].name) != NULL);
            CHECK(strstr(line, pull) != NULL);
        }
        for (uint32_t m = 1u; m <= RCNODE_SPT_PORTS; ++m) {
            srv_off_late_line(line, sizeof line, (uint16_t)m);
            CHECK(cells(line) <= 94u);
        }
        srv_off_late_line(line, sizeof line, RCNODE_SPT_RAIL | 0x0003u);
        CHECK_STR_EQ(line, ui_tr(TX_ALERT_SRV_OFF_LATE_RAIL));
        CHECK(strstr(line, pull) != NULL);
    }
    ui_text_set_language(was);
    srv_off_late_line(NULL, 5u, 1u);
    line[0] = 'x';
    srv_off_late_line(line, 0u, 1u);
    CHECK_EQ(line[0], 'x');
    CHECK_EQ(srv_node_off_late(NULL), 0u);
}

int main(void)
{
    RUN(an_off_that_never_passes_is_one_error_at_1000ms);
    RUN(an_off_taken_at_900ms_is_none);
    RUN(an_off_taken_at_1500ms_is_one_that_clears_and_the_next_counts_again);
    RUN(an_off_without_an_answer_is_one_error_too);
    RUN(a_refusal_for_good_keeps_its_own_error_and_ends_the_off);
    RUN(a_late_off_the_node_then_refuses_goes_on_without_a_second_error);
    RUN(a_stop_during_the_retry_goes_first_and_leaves_the_off_its_time);
    RUN(the_1000ms_run_across_the_clocks_wrap);
    RUN(each_off_has_its_own_1000ms_and_late_ones_share_an_error);
    RUN(an_off_asked_again_in_flight_counts_from_the_answer);
    RUN(nothing_drives_while_an_off_is_late);
    RUN(offs_in_turn_on_a_slow_link_are_no_error);
    RUN(the_last_of_the_most_offs_waits_for_its_turn);
    RUN(failed_offs_take_turns_and_a_new_one_goes_first);
    RUN(an_off_asked_again_in_flight_waits_as_a_new_one);
    RUN(stops_and_safes_renew_the_time_twice);
    RUN(one_off_that_fails_holds_no_other_back_and_is_named_alone);
    RUN(a_stop_that_fails_lets_the_off_and_the_stop_flag_go);
    RUN(a_safe_that_fails_holds_the_keepalive_and_not_the_off);
    RUN(an_off_taken_in_the_last_step_is_no_error);
    RUN(a_late_off_is_named_before_a_quiet_node);
    RUN(a_keepalive_goes_between_the_offs_and_the_node_keeps_the_panel);
    RUN(a_safe_or_stop_among_the_offs_lets_the_keepalive_go_next);
    RUN(a_rail_off_goes_before_the_keepalive);
    RUN(the_longest_time_to_an_error_at_100ms_a_write);
    RUN(a_press_during_a_failing_stop_or_safe_does_not_wait);
    RUN(an_off_refused_and_asked_again_is_a_new_one);
    RUN(a_late_source_off_is_not_replaced);
    RUN(a_link_lost_meanwhile_is_the_lost_nodes_error_alone);
    RUN(the_bench_refuses_every_arm_and_names_the_off);
    RUN(the_alert_names_the_output_and_what_to_do);
    return test_summary("srv_node_off");
}
