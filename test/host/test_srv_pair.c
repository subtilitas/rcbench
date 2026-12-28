/**
 * @file
 * @brief The servo node's controller as the bench's one state sees it
 *         (shared/ui/node_link/srv_pair.c with srv_node.c on the scripted node
 *         of srv_rig.h): an ARM asked of the controller by another caller is
 *         dropped before it goes and handed to the pair, the pair's own ARM
 *         goes once with its roles, SRV_ACCEPT goes once and is dropped by a
 *         stop or a SAFE, the frame's events reach the pair once, and a local
 *         stop (the link to the local IOmcu lost while ARMED) owes the node its
 *         SRV_STOP first.
 *
 * A stop row of a list (SAFE NODE) acts on the press of a second and a third
 * contact.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "frame_watch.h"
#include "srv_rig.h"
#include "srv_pair.h"
#include "ui_band.h"
#include "ui_setlist.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "wireless_srv.h"
#include "link_pages_control.h"
#include "../../shared/ui/frame/ui_band_test.h"
#include "../../shared/ui/node_link/srv_node_test.h"
#include "../../shared/ui/node_link/srv_pair_test.h"

/* The rig with the link up and a fresh frame, SAFE. */
static void up(rig_t *g)
{
    rig_up(g);
    frame(g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    run(g, 5u);
    frame(g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
}

TEST_CASE(another_caller_s_arm_goes_to_the_pair_and_not_to_the_node)
{
    static rig_t g;
    up(&g);
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);      /* takes the counts */
    CHECK(!asks.arm && !asks.safe && !asks.accept);
    clear_writes(&g);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(asks.arm && !asks.safe && !asks.accept);
    for (int i = 0; i < 4; ++i) {
        run(&g, 50u);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    /* The pair's own ARM: one write, the run's roles. */
    pair_act_t pa;
    memset(&pa, 0, sizeof pa);
    pa.srv_arm = true;
    pa.arm_roles = LINK_ARM_SURFACE;
    srv_pair_own(&g.c, &seen, &pa, false, g.now);
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(!asks.arm);
    for (int i = 0; i < 6; ++i) {
        run(&g, 50u);
        frame(&g, RCNODE_SRV_ARM_ASK, RCNODE_SF_ACCEPTED, 0u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_ARM) {
            CHECK_EQ(g.w[i].arm, LINK_ARM_SURFACE);
        }
    }
    /* Another caller's SAFE goes as asked, and is reported. */
    (void)srv_node_safe(&g.c);
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(asks.safe && !asks.arm);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
}

TEST_CASE(the_pair_s_card_survives_another_caller_s_ask)
{
    static rig_t g;
    up(&g);
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);
    clear_writes(&g);
    g.wr_delay = 30u;   /* a write in flight: the card waits behind it */
    run(&g, 1u);
    pair_act_t pa;
    memset(&pa, 0, sizeof pa);
    pa.srv_arm = true;
    pa.arm_roles = LINK_ARM_THROTTLE;
    srv_pair_own(&g.c, &seen, &pa, false, g.now);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_ARM);
    /* A user's ARM, then ACCEPT, dropped by the take: the pair's stays. */
    (void)srv_node_arm(&g.c, g.now);
    (void)srv_node_accept(&g.c, g.now);
    CHECK(g.c.accept_due && !g.c.arm_due);   /* the later replaces */
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(asks.arm && asks.accept);
    CHECK(!g.c.arm_due && !g.c.accept_due);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_ARM);
    g.wr_delay = 0u;
    for (int i = 0; i < 6; ++i) {
        run(&g, 50u);
        frame(&g, RCNODE_SRV_ARM_ASK, RCNODE_SF_ACCEPTED, 0u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_ARM) {
            CHECK_EQ(g.w[i].arm, LINK_ARM_THROTTLE);
        }
    }
    /* The pair's ACCEPT replaces its ARM owed: never both. */
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_ARM, LINK_ARM_ALL, g.now),
             SRV_ARM_OK);
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_ACCEPT, 0u, g.now),
             SRV_ARM_OK);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_ACCEPT);
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_ARM, 0u, g.now),
             SRV_ARM_NO_NODE);
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_NONE, 0u, g.now),
             SRV_ARM_NO_NODE);
}

TEST_CASE(a_safe_asked_in_the_same_poll_drops_the_batch_s_arm_and_on)
{
    static rig_t g;
    up(&g);
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);
    clear_writes(&g);
    /* SAFE NODE in this poll, and the pair's batch with an ARM and an ON
     * made before it. */
    (void)srv_node_safe(&g.c);
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(asks.safe);
    pair_act_t pa;
    memset(&pa, 0, sizeof pa);
    pa.srv_arm = true;
    pa.arm_roles = LINK_ARM_ALL;
    pa.power_on = true;
    pa.pw_on = PAIR_PW_RAIL | 0x0001u;
    srv_pair_own(&g.c, &seen, &pa, asks.safe, g.now);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_NONE);
    CHECK(!g.c.rail_on_due);
    CHECK_EQ(g.c.port_on_due, 0u);
    run(&g, 300u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
    /* SAFE drops the ONs owed. */
    CHECK(srv_node_rail(&g.c, true));
    CHECK(srv_node_port(&g.c, 2u, true));
    (void)srv_node_safe(&g.c);
    CHECK(!g.c.rail_on_due);
    CHECK_EQ(g.c.port_on_due, 0u);
}

TEST_CASE(accept_goes_once_and_a_stop_or_safe_drops_it)
{
    static rig_t g;
    up(&g);
    const uint32_t before = g.c.accepts;
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_OK);
    CHECK(g.c.accept_due);
    run(&g, 100u);
    CHECK_EQ(g.c.accepts, before + 1u);
    CHECK(!g.c.accept_due);
    run(&g, 200u);
    CHECK_EQ(g.c.accepts, before + 1u);
    /* Dropped by a SAFE before it goes. */
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_OK);
    (void)srv_node_safe(&g.c);
    CHECK(!g.c.accept_due);
    /* Dropped by a stop; refused while stopped. */
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_OK);
    g.stop_seq = 1u;
    run(&g, 1u);
    CHECK(!g.c.accept_due);
    g.stopped = true;
    run(&g, 1u);
    CHECK_EQ(srv_node_accept(&g.c, g.now), SRV_ARM_STOPPED);
    CHECK_EQ(srv_node_accept(NULL, g.now), SRV_ARM_NO_NODE);
    CHECK_EQ(srv_node_arm_roles(&g.c, 0u, g.now), SRV_ARM_NO_NODE);
}

TEST_CASE(the_frame_reaches_the_pair_with_each_event_once)
{
    static rig_t g;
    up(&g);
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    /* Two frames between two looks: both events. */
    g.c.ev_new |= RCNODE_SEV_STOP;
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_ACCEPTED | RCNODE_SF_RAIL, 0x0004u);
    g.c.ev_new |= RCNODE_SEV_ASK_END;
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.up);
    CHECK_EQ(n.events, (uint8_t)(RCNODE_SEV_STOP | RCNODE_SEV_ASK_END));
    CHECK_EQ(n.arm, PAIR_NARM_ARMED);
    CHECK_EQ(n.panel, PAIR_NPANEL_LINKED);
    CHECK(n.iomcu && n.accepted && n.rail);
    CHECK_EQ(n.board, 4u);
    CHECK_EQ(n.port_on, 0x0004u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.events, 0u);
    CHECK_EQ(srv_node_take_events(NULL), 0u);
    /* Stale: not up. */
    run(&g, SRV_STALE_MS);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(!n.up);
    srv_pair_node(NULL, 0u, &n);
    CHECK(!n.up);
    CHECK_EQ(n.win_age_ms, UINT32_MAX);
}

TEST_CASE(the_local_link_lost_while_armed_owes_the_node_its_stop)
{
    static rig_t g;
    up(&g);
    arming_t a;
    arming_init(&a, g.now, 100u);
    arming_request_arm(&a, g.now);
    g.stop_seq = arming_stop_count(&a);
    run(&g, 10u);
    clear_writes(&g);
    /* The local link goes while the bench is ARMED: a stop of arming.c. */
    (void)arming_link_lost(&a, true);
    CHECK(arming_stop_count(&a) != g.stop_seq);
    g.stop_seq = arming_stop_count(&a);
    run(&g, 1u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
}

/* The watches' armed node: its frame ARMED, ARM ASK or switching, or the
 * pair holding or waiting for an ARM, whoever started it; SAFE with the
 * pair idle or on an ACCEPT card is not. */
TEST_CASE(any_node_armed_or_asked_counts_for_the_watches)
{
    pair_node_t n;
    memset(&n, 0, sizeof n);
    n.up = true;
    static const struct { uint8_t arm, st; bool live; } k[] = {
        { PAIR_NARM_SAFE, PAIR_IDLE, false },
        { PAIR_NARM_SAFE, PAIR_ACCEPT, false },
        { PAIR_NARM_ARMED, PAIR_IDLE, true },      /* ARM NODE, or none */
        { PAIR_NARM_ASK, PAIR_IDLE, true },
        { PAIR_NARM_SWITCHING, PAIR_IDLE, true },
        { PAIR_NARM_SAFE, PAIR_CARD, true },       /* the SRV_ARM sent */
        { PAIR_NARM_SAFE, PAIR_LOCAL, true },
        { PAIR_NARM_SAFE, PAIR_POWER, true },
        { PAIR_NARM_SAFE, PAIR_ARMED, true },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        n.arm = k[i].arm;
        CHECK_EQ(srv_pair_node_live(&n, k[i].st), k[i].live);
    }
    n.up = false;
    n.arm = PAIR_NARM_ARMED;                       /* a frame from no link */
    CHECK(!srv_pair_node_live(&n, PAIR_IDLE));
    CHECK(!srv_pair_node_live(NULL, PAIR_ARMED));
}

/* Only the node ARMED (ARM NODE), the local bench SAFE: a render loop
 * still for 999ms does not trip, at 1000ms it does, and its STOP goes to
 * the node first.  With the node SAFE the same stall trips nothing. */
TEST_CASE(a_render_stall_with_only_the_node_armed_stops_the_node)
{
    for (int armed = 1; armed >= 0; --armed) {
        static rig_t g;
        up(&g);
        frame(&g, armed ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE,
              RCNODE_SF_ACCEPTED, 0u);
        arming_t a;
        arming_init(&a, g.now, 100u);
        g.stop_seq = arming_stop_count(&a);
        run(&g, 10u);
        pair_node_t n;
        srv_pair_node(&g.c, g.now, &n);
        const bool live = srv_pair_node_live(&n, PAIR_IDLE);
        CHECK_EQ(live, armed != 0);
        frame_watch_t w;
        const uint32_t t0 = g.now;
        frame_watch_init(&w, 7u, t0);
        CHECK(!frame_watch_step(&w, 7u, false || live, false,
                                t0 + FRAME_WATCH_MS - 1u));
        const bool trip = frame_watch_step(&w, 7u, false || live, false,
                                           t0 + FRAME_WATCH_MS);
        CHECK_EQ(trip, armed != 0);
        clear_writes(&g);
        if (trip) {
            arming_stop(&a);                    /* render_watch()'s act */
        }
        g.stop_seq = arming_stop_count(&a);
        run(&g, 1u);
        if (armed) {
            CHECK(g.nw >= 1u);
            CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
        } else {
            CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 0u);
        }
    }
}

TEST_CASE(the_band_s_texts_name_every_refusal_and_error)
{
    for (int w = PAIR_BUSY; w <= PAIR_OFF_LATE; ++w) {
        if (w == PAIR_CARD_STOP) {
            CHECK_EQ(srv_pair_why_text((pair_why_t)w), TX_COUNT);
        } else {
            CHECK(srv_pair_why_text((pair_why_t)w) != TX_COUNT);
        }
    }
    CHECK_EQ(srv_pair_why_text(PAIR_OK), TX_COUNT);
    CHECK_EQ(srv_pair_why_text(PAIR_WAITING), TX_COUNT);
    for (int e = PAIR_ERR_NODE_STOP; e <= PAIR_ERR_THR_AGED; ++e) {
        CHECK(srv_pair_err_text((pair_err_t)e) != TX_ALERT_SRV_LOST);
    }
    CHECK_EQ(srv_pair_err_text(PAIR_ERR_NONE), TX_ALERT_SRV_LOST);
}

TEST_CASE(the_nodes_arm_why_reaches_the_pair_and_the_band_names_it)
{
    static rig_t g;
    up(&g);
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    g.c.frame.arm_why = RCNODE_ARMWHY_WAIT;     /* a node of this release */
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.arm_why, RCNODE_ARMWHY_WAIT);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.arm_why, 0u);                    /* an older node: byte 25 is 0 */
    /* A card the node ended with ARM failed names each code's reason by a
     * text of its own. */
    ui_text_id_t seen[RCNODE_ARMWHY_MAX + 1u];
    for (uint8_t w = RCNODE_ARMWHY_NO_PANEL; w <= RCNODE_ARMWHY_MAX; ++w) {
        const ui_text_id_t t = srv_pair_why_text_arm(PAIR_CARD_END, w);
        CHECK(t != srv_pair_why_text(PAIR_CARD_END));
        for (uint8_t k = RCNODE_ARMWHY_NO_PANEL; k < w; ++k) {
            CHECK(t != seen[k]);
        }
        seen[w] = t;
    }
    /* An error latched the panel's STOP: a reason whose text asks for the
     * next ARM gives way to the generic one. */
    for (uint8_t w = RCNODE_ARMWHY_NO_PANEL; w <= RCNODE_ARMWHY_MAX; ++w) {
        const bool own = w == RCNODE_ARMWHY_STOP || w == RCNODE_ARMWHY_NO_IOMCU
                         || w == RCNODE_ARMWHY_ROLES
                         || w == RCNODE_ARMWHY_NACK;
        CHECK_EQ(srv_pair_err_text_why(PAIR_ERR_ARM_FAILED, w),
                 own ? seen[w] : srv_pair_err_text(PAIR_ERR_ARM_FAILED));
    }
    CHECK_EQ(srv_pair_err_text_why(PAIR_ERR_ARM_FAILED, 0u),
             srv_pair_err_text(PAIR_ERR_ARM_FAILED));
    CHECK_EQ(srv_pair_err_text_why(PAIR_ERR_ARM_FAILED, RCNODE_ARMWHY_MAX + 1u),
             srv_pair_err_text(PAIR_ERR_ARM_FAILED));
    CHECK_EQ(srv_pair_why_text_arm(PAIR_CARD_END, 0u),
             srv_pair_why_text(PAIR_CARD_END));
    CHECK_EQ(srv_pair_why_text_arm(PAIR_CARD_END, RCNODE_ARMWHY_MAX + 1u),
             srv_pair_why_text(PAIR_CARD_END));
    CHECK_EQ(srv_pair_why_text_arm(PAIR_BUSY, RCNODE_ARMWHY_WAIT),
             srv_pair_why_text(PAIR_BUSY));
    /* Another error ignores it. */
    CHECK_EQ(srv_pair_err_text_why(PAIR_ERR_NODE_STOP, RCNODE_ARMWHY_NACK),
             srv_pair_err_text(PAIR_ERR_NODE_STOP));
}

/* An RCNODE_T_SRV_PW from the node: set point @p mv, STATE @p state. */
static void send_pw(rig_t *g, uint16_t mv, uint8_t state)
{
    rcnode_srv_pw_t w;
    memset(&w, 0, sizeof w);
    w.hdr.seq = g->seq++;
    w.set_mv = mv;
    w.state = state;
    uint8_t b[RCNODE_SRV_PW_LEN];
    const size_t n = rcnode_enc_srv_pw(&w, b, sizeof b);
    notify_cut(g, b, n);
}

TEST_CASE(the_rail_packet_s_set_point_and_state_reach_the_pair)
{
    static rig_t g;
    up(&g);
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.set_mv, 0u);                     /* no rail packet yet */
    CHECK_EQ(n.pw_state, PAIR_PW_STATE_NONE);
    /* A run switching the rail on at 5000mV: refused while unread. */
    const pair_need_t need = { .node_roles = LINK_ARM_ALL, .rail_mv = 5000u,
                               .ports = 0x0001u };
    const pair_local_t loc = { .armed = false };
    n.win_on = true;
    n.win_age_ms = 10u;
    CHECK_EQ(bench_pair_ready(&need, &loc, &n), PAIR_RAIL_MV);
    send_pw(&g, 5000u, PAIR_PW_STATE_RUN);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.set_mv, 5000u);
    CHECK_EQ(n.pw_state, PAIR_PW_STATE_RUN);
    n.win_on = true;
    n.win_age_ms = 10u;
    CHECK_EQ(bench_pair_ready(&need, &loc, &n), PAIR_OK);
    /* Another set point than the run's, or one over 6000mV: refused. */
    send_pw(&g, 7200u, PAIR_PW_STATE_FAULT);
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.set_mv, 7200u);
    CHECK_EQ(n.pw_state, PAIR_PW_STATE_FAULT);
    n.win_on = true;
    n.win_age_ms = 10u;
    CHECK_EQ(bench_pair_ready(&need, &loc, &n), PAIR_RAIL_MV);
    /* The packet at 499ms counts; at 500ms it is unread again, while the
     * frames stay fresh. */
    send_pw(&g, 5000u, PAIR_PW_STATE_RUN);
    for (int i = 0; i < 4; ++i) {
        run(&g, 100u);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    }
    run(&g, SRV_STALE_MS - 401u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.set_mv, 5000u);
    run(&g, 1u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.up);
    CHECK_EQ(n.set_mv, 0u);
    CHECK_EQ(n.pw_state, PAIR_PW_STATE_NONE);
    /* The throttle age-out flag. */
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_ACCEPTED | RCNODE_SF_THR_AGED, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.thr_aged);
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_ACCEPTED, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(!n.thr_aged);
    /* The IOmcu's heartbeat verdict: unknown, NOT SEEN, SEEN. */
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(!n.hb_known && !n.hb_seen);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED | RCNODE_SF_HB_KNOWN, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.hb_known && !n.hb_seen);
    frame(&g, RCNODE_SRV_SAFE,
          RCNODE_SF_ACCEPTED | RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(n.hb_known && n.hb_seen);
    /* SEEN without KNOWN is not a verdict. */
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED | RCNODE_SF_HB_SEEN, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(!n.hb_known && !n.hb_seen);
    /* The stall event reaches the pair. */
    g.c.ev_new |= RCNODE_SEV_STALL;
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK_EQ(n.events & PAIR_EV_STALL, PAIR_EV_STALL);
}

/* A list of two rows: an ARM row and a stop row counting its taps. */
static int s_safe;
static void safe_tap(void) { ++s_safe; }
static const ui_setlist_custom_t k_other = {
    .label = TX_SNODE_ROW_ARM, .help = TX_COUNT,
};
static const ui_setlist_custom_t k_stop = {
    .label = TX_SNODE_ROW_SAFE, .help = TX_COUNT, .tap = safe_tap,
    .stop = true,
};
static int host_count(void) { return 2; }
static ui_setlist_row_t host_row(int i)
{
    ui_setlist_row_t r;
    memset(&r, 0, sizeof r);
    r.kind = UI_SL_CUSTOM;
    r.custom = i == 0 ? &k_other : &k_stop;
    return r;
}
static const ui_setlist_host_t k_host = {
    .count = host_count, .row = host_row,
};

static void touch(ui_setlist_t *sl, touch_event_type_t t, uint8_t id,
                  gfx_rect_t r)
{
    touch_event_t e;
    memset(&e, 0, sizeof e);
    e.type = t;
    e.point.id = id;
    e.point.x = (int16_t)(r.x + 10);
    e.point.y = (int16_t)(r.y + r.h / 2);
    ui_setlist_event(sl, &e);
}

/* A hold row whose 2s hold is counted. */
static int s_held;
static void arm_held(void) { ++s_held; }
static const ui_setlist_custom_t k_hold = {
    .label = TX_SNODE_ROW_ARM, .help = TX_COUNT, .held = arm_held,
    .hold_hint = TX_HOLD_HINT_ARM,
};
static int hold_count(void) { return 2; }
static ui_setlist_row_t hold_row(int i)
{
    ui_setlist_row_t r;
    memset(&r, 0, sizeof r);
    r.kind = UI_SL_CUSTOM;
    r.custom = i == 0 ? &k_hold : &k_stop;
    return r;
}
static const ui_setlist_host_t k_hold_host = {
    .count = hold_count, .row = hold_row,
};

TEST_CASE(safe_node_ends_an_arm_hold_of_another_contact)
{
    ui_theme_set(UI_THEME_DARK);
    static ui_setlist_t sl;
    ui_setlist_init(&sl, &k_hold_host);
    ui_setlist_open(&sl);
    const gfx_rect_t arm = ui_setlist_row_part(&sl, 0, UI_SL_PART_HOLD);
    const gfx_rect_t stop = ui_setlist_row_rect(&sl, 1);
    s_held = 0;
    s_safe = 0;
    /* Without SAFE the hold reaches ARM. */
    touch(&sl, TOUCH_EVENT_DOWN, 0u, arm);
    for (int i = 0; i < 30; ++i) {
        ui_setlist_tick(&sl, 0.1f);
    }
    CHECK_EQ(s_held, 1);
    touch(&sl, TOUCH_EVENT_UP, 0u, arm);
    /* SAFE by a second contact during the hold: no ARM after it. */
    touch(&sl, TOUCH_EVENT_DOWN, 0u, arm);
    ui_setlist_tick(&sl, 1.0f);
    touch(&sl, TOUCH_EVENT_DOWN, 1u, stop);
    CHECK_EQ(s_safe, 1);
    for (int i = 0; i < 30; ++i) {
        ui_setlist_tick(&sl, 0.1f);
    }
    CHECK_EQ(s_held, 1);
}

TEST_CASE(safe_node_acts_on_the_press_of_a_second_and_third_contact)
{
    CHECK(wireless_srv_safe_row.stop);
    ui_theme_set(UI_THEME_DARK);
    static ui_setlist_t sl;
    ui_setlist_init(&sl, &k_host);
    ui_setlist_open(&sl);
    const gfx_rect_t held = ui_setlist_row_rect(&sl, 0);
    const gfx_rect_t stop = ui_setlist_row_rect(&sl, 1);
    s_safe = 0;
    /* One contact on SAFE NODE: on its press. */
    touch(&sl, TOUCH_EVENT_DOWN, 0u, stop);
    CHECK_EQ(s_safe, 1);
    touch(&sl, TOUCH_EVENT_UP, 0u, stop);
    CHECK_EQ(s_safe, 1);
    /* Contact 0 holds the other row; contacts 1 and 2 on SAFE NODE each
     * act on their DOWN. */
    touch(&sl, TOUCH_EVENT_DOWN, 0u, held);
    touch(&sl, TOUCH_EVENT_DOWN, 1u, stop);
    CHECK_EQ(s_safe, 2);
    touch(&sl, TOUCH_EVENT_DOWN, 2u, stop);
    CHECK_EQ(s_safe, 3);
    touch(&sl, TOUCH_EVENT_UP, 2u, stop);
    touch(&sl, TOUCH_EVENT_UP, 1u, stop);
    CHECK_EQ(s_safe, 3);
}

/* The leftmost chip's x for @p st. */
static int chips_left(const ui_bench_status_t *st)
{
    int left = 10000;
    for (int chip = UI_BAND_CHIP_NONE + 1; chip < UI_BAND_CHIP_COUNT; ++chip) {
        gfx_rect_t r;
        if (ui_band_chip_rect(st, (ui_band_chip_t)chip, &r) && r.x < left) {
            left = r.x;
        }
    }
    return left;
}

TEST_CASE(the_arm_chip_names_the_node_and_its_row_clears_the_home_tag)
{
    ui_theme_set(UI_THEME_DARK);
    const uint8_t nodes[] = { UI_NODE_NONE, UI_NODE_CONFIRM, UI_NODE_ARMED,
                              UI_NODE_LOST, UI_NODE_RAIL, UI_NODE_PORT };
    const uint32_t runs[] = { 0u, 3600u, 99u * 3600u + 59u * 60u + 59u };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t nd = 0; nd < 6u; ++nd) {
            for (int armed = 0; armed < 2; ++armed) {
                for (int lu = 0; lu < 2; ++lu) {
                    for (size_t k = 0; k < 3u; ++k) {
                        ui_bench_status_t st;
                        memset(&st, 0, sizeof st);
                        st.link_up = lu != 0;
                        st.mode = ui_band_mode(lu != 0);
                        st.armed = armed != 0;
                        st.armed_roles = armed ? UI_ARMED_MOTOR : 0u;
                        st.faults = lu ? 0x7Fu : 0u;
                        st.run_seconds = runs[k];
                        st.node = nodes[nd];
                        st.stop_latched = nodes[nd] == UI_NODE_LOST;
                        /* MOTOR & ESC's home tag ends at x 268; a chip is
                         * hit 2px beside it. */
                        CHECK(chips_left(&st) >= 270);
                    }
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    ui_bench_status_t st;
    memset(&st, 0, sizeof st);
    gfx_color_t fill, ink;
    st.node = UI_NODE_CONFIRM;
    CHECK(ui_band_safe_drives(&st));
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_ARMED, &fill, &ink));
    CHECK_EQ(fill, ui_theme_color(UI_C_WARN));
    st.node = UI_NODE_RAIL;
    CHECK(ui_band_safe_drives(&st));
    st.node = UI_NODE_PORT;
    CHECK(ui_band_safe_drives(&st));
    st.node = UI_NODE_ARMED;
    CHECK(!ui_band_safe_drives(&st));
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_ARMED, &fill, &ink));
    CHECK_EQ(fill, ui_theme_color(UI_C_DANGER_FILL));
    /* The chip is as wide as its words: ARMED MOTOR + NODE is 7 cells
     * wider than ARMED MOTOR. */
    gfx_rect_t a, b;
    st.armed = true;
    st.armed_roles = UI_ARMED_MOTOR;
    st.node = UI_NODE_NONE;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_ARMED, &a));
    st.node = UI_NODE_ARMED;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_ARMED, &b));
    CHECK_EQ(b.w - a.w, 7 * 10);
}

TEST_CASE(the_pair_s_own_writes_go_in_their_order_and_the_frame_maps_whole)
{
    static rig_t g;
    up(&g);
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);
    /* ON of the rail and S1 and S9, then OFF of S9 with a SAFE and an
     * ACCEPT: the SAFE, the OFF, the ACCEPT, the rail and S1 ON owed. */
    pair_act_t pa;
    memset(&pa, 0, sizeof pa);
    pa.power_on = true;
    pa.pw_on = PAIR_PW_RAIL | 0x0001u | 0x0100u;
    srv_pair_own(&g.c, &seen, &pa, false, g.now);
    CHECK(g.c.rail_on_due);
    CHECK_EQ(g.c.port_on_due, (uint16_t)0x0101u);
    memset(&pa, 0, sizeof pa);
    pa.power_off = true;
    pa.pw_off = PAIR_PW_RAIL | 0x0100u;
    pa.srv_accept = true;
    srv_pair_own(&g.c, &seen, &pa, false, g.now);
    CHECK(g.c.rail_off_due);
    CHECK_EQ(g.c.port_off_due & 0x0100u, 0x0100u);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_ACCEPT);
    memset(&pa, 0, sizeof pa);
    pa.srv_safe = true;
    srv_pair_own(&g.c, &seen, &pa, false, g.now);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_NONE);
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(!asks.safe);               /* the pair's own SAFE */
    srv_pair_own(NULL, &seen, &pa, false, g.now);
    srv_pair_own(&g.c, NULL, &pa, false, g.now);
    srv_pair_own(&g.c, &seen, NULL, false, g.now);
    srv_pair_take(NULL, &seen, &asks);
    CHECK(!asks.arm && !asks.safe && !asks.accept);
    srv_pair_take(&g.c, NULL, &asks);
    srv_pair_take(&g.c, &seen, NULL);
    srv_pair_node(&g.c, g.now, NULL);

    /* Every arm and panel value of the frame. */
    pair_node_t n;
    const struct { uint8_t arm; uint8_t want; } arms[] = {
        { RCNODE_SRV_SAFE, PAIR_NARM_SAFE },
        { RCNODE_SRV_ARM_ASK, PAIR_NARM_ASK },
        { RCNODE_SRV_ARM_WAIT, PAIR_NARM_SWITCHING },
        { RCNODE_SRV_ARM_WRITE, PAIR_NARM_SWITCHING },
        { RCNODE_SRV_ARMED, PAIR_NARM_ARMED },
    };
    for (size_t i = 0; i < sizeof arms / sizeof arms[0]; ++i) {
        frame(&g, arms[i].arm, RCNODE_SF_ACCEPTED, 0u);
        srv_pair_node(&g.c, g.now, &n);
        CHECK_EQ(n.arm, arms[i].want);
    }
    const struct { uint8_t panel; uint8_t want; } panels[] = {
        { RCNODE_SRV_STANDALONE, PAIR_NPANEL_NONE },
        { RCNODE_SRV_LINKED, PAIR_NPANEL_LINKED },
        { RCNODE_SRV_LOST, PAIR_NPANEL_LOST },
        { RCNODE_SRV_STOPPED, PAIR_NPANEL_STOPPED },
    };
    for (size_t i = 0; i < sizeof panels / sizeof panels[0]; ++i) {
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u);
        g.c.frame.panel = panels[i].panel;
        srv_pair_node(&g.c, g.now, &n);
        CHECK_EQ(n.panel, panels[i].want);
    }
    /* The IOmcu lost, the accept card, the STOP flag. */
    frame(&g, RCNODE_SRV_SAFE,
          RCNODE_SF_IOMCU_LOST | RCNODE_SF_ACCEPT_ASK | RCNODE_SF_KA_STOP,
          0u);
    srv_pair_node(&g.c, g.now, &n);
    CHECK(!n.iomcu && n.accept_ask && n.ka_stop && !n.accepted);
}

/* Two counts that move together name the first, and the other is seen by
 * it: the next error of another kind keeps its own name. */
TEST_CASE(an_error_seen_beside_another_is_not_named_later)
{
    srv_errs_t seen = { 0 };
    srv_errs_t is = { .tunnel = 1u, .cmd_gaps = 1u, .runs = 1u };
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_TUNNEL);
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_LOST);
    ++is.motor;
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_MOTOR);
    ++is.runs;
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_RUN);
    ++is.cmd_gaps;
    ++is.motor;
    ++is.runs;
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_CMD);
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_LOST);
    ++is.offs;
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_OFF);
    /* A late OFF goes before every other: the operator has to act on it. */
    ++is.offs_late;
    ++is.tunnel;
    ++is.cmd_gaps;
    ++is.motor;
    ++is.runs;
    ++is.offs;
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_OFF_LATE);
    CHECK_EQ(srv_err_pick(&seen, &is), SRV_ERR_LOST);
    CHECK_EQ(srv_err_pick(NULL, &is), SRV_ERR_LOST);
    CHECK_EQ(srv_err_pick(&seen, NULL), SRV_ERR_LOST);
}

int main(void)
{
    RUN(the_pair_s_own_writes_go_in_their_order_and_the_frame_maps_whole);
    RUN(the_arm_chip_names_the_node_and_its_row_clears_the_home_tag);
    RUN(another_caller_s_arm_goes_to_the_pair_and_not_to_the_node);
    RUN(accept_goes_once_and_a_stop_or_safe_drops_it);
    RUN(the_frame_reaches_the_pair_with_each_event_once);
    RUN(the_rail_packet_s_set_point_and_state_reach_the_pair);
    RUN(the_local_link_lost_while_armed_owes_the_node_its_stop);
    RUN(any_node_armed_or_asked_counts_for_the_watches);
    RUN(a_render_stall_with_only_the_node_armed_stops_the_node);
    RUN(the_band_s_texts_name_every_refusal_and_error);
    RUN(the_nodes_arm_why_reaches_the_pair_and_the_band_names_it);
    RUN(safe_node_acts_on_the_press_of_a_second_and_third_contact);
    RUN(safe_node_ends_an_arm_hold_of_another_contact);
    RUN(the_pair_s_card_survives_another_caller_s_ask);
    RUN(a_safe_asked_in_the_same_poll_drops_the_batch_s_arm_and_on);
    RUN(an_error_seen_beside_another_is_not_named_later);
    return test_summary("srv_pair");
}
