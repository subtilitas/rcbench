/**
 * @file
 * @brief The panel's own ACCEPT ask and its rail packet ask (srv_accept.h)
 *        over the scripted node of srv_rig.h and the bench's one state
 *        (bench_pair.h, srv_pair.h).
 *
 * The failures this is about: a screen that needs the node's page tunnel
 * reads CLOSED for want of an ACCEPT nobody asks; an ACCEPT sent while
 * something is ARMED or a card waits; an ACCEPT sent again and again while
 * its card waits or after the card was given up; the programmers' voltage
 * ask and a run that switches node power finding no set point because the
 * rail packets go only while SERVO NODE is open.
 *
 * Cases:
 * - the_screens_that_need_the_tunnel_and_the_rail_packets
 * - the_accept_waits_for_every_gate
 * - one_accept_a_need_and_none_while_its_card_waits
 * - a_card_given_up_at_11000ms_is_not_asked_again_until_the_need_comes_again
 * - a_need_found_armed_asks_once_the_bench_is_safe
 * - a_link_end_forgets_the_ask
 * - the_rail_packets_go_with_servo_node_closed
 * - a_fresh_link_asks_accept_for_each_page_before_a_port_is_known
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "srv_rig.h"

#include "bench_pair.h"
#include "srv_accept.h"
#include "srv_pair.h"
#include "srvn_screen.h"
#include "../../shared/ui/servo_node/srv_accept_test.h"

/** @brief The rig, the pair and the ask, one test at a time. */
static rig_t          g;
static bench_pair_t   s_pair;
static srv_accept_t   s_acc;
static srv_pair_seen_t seen;
static uint16_t       s_flags;  /**< the frames' flags */
static uint8_t        s_arm;    /**< the frames' arm */
static uint32_t       s_accepts_sent; /**< SRV_ACCEPT writes since up() */
static uint32_t       s_base;   /**< the controller's count at up() */

/**
 * @brief A node up and SAFE on a link holding no card, the link bonded
 *        or, with @p checking, its stored key still being checked.
 * @param checking The bond has not stood yet.
 */
static void up_bond(bool checking)
{
    memset(&g, 0, sizeof g);
    rig_init(&g);
    g.unbonded = checking;   /* rig_init() clears it */
    run(&g, 50u);
    s_flags = 0u;
    s_arm = RCNODE_SRV_SAFE;
    frame(&g, s_arm, s_flags, 0u);
    run(&g, 5u);
    frame(&g, s_arm, s_flags, 0u);
    bench_pair_init(&s_pair);
    srv_accept_init(&s_acc);
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);
    clear_writes(&g);
    s_base = g.c.accepts;
}

/** @brief A node up and SAFE on a bonded link holding no card. */
static void up(void)
{
    up_bond(false);
}

/**
 * @brief One control task pass and @p ms of the rig: the ask, the pair's
 *        step and its writes, as panel_pair_service() and panel_pair_blec()
 *        run them.
 * @param need  A screen needs the tunnel.
 * @param local The local bench.
 * @param ms    The rig's time, a frame every 100ms.
 */
static void pass(bool need, const pair_local_t *local, uint32_t ms)
{
    for (uint32_t t = 0; t < ms; ++t) {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, s_flags, 0u);
        }
        pair_node_t n;
        srv_pair_node(&g.c, g.now, &n);
        pair_act_t pa;
        memset(&pa, 0, sizeof pa);
        if (srv_accept_step(&s_acc, need, &n, local, s_pair.st == PAIR_IDLE)) {
            (void)bench_pair_accept(&s_pair, local, &n, g.now, &pa);
            srv_pair_own(&g.c, &seen, &pa, false, g.now);
        }
        bench_pair_step(&s_pair, local, &n, g.now, &pa);
        srv_pair_own(&g.c, &seen, &pa, false, g.now);
        run(&g, 1u);
    }
    /* The controller's count: the rig's write log holds the first
     * AR_WRITES writes only. */
    s_accepts_sent = g.c.accepts - s_base;
}

static const pair_local_t k_safe = { false, false, false, 0u, false };

TEST_CASE(the_screens_that_need_the_tunnel_and_the_rail_packets)
{
    static const struct {
        ui_screen_id_t screen;
        bool           on;
        unsigned       servo_k, esc_k, yge_k;
        bool           esc_open, yge_open;
        uint8_t        tab;
        bool           srvn_open;
        bool           accept, pwrep;
    } k[] = {
        { SCREEN_OUTPUTS, true, 0u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_OUTPUTS, false, 0u, 0u, 0u, false, false, 0u, true, false, false },
        { SCREEN_SERVO_KST, true, 0u, 0u, 0u, false, false, 0u, false, false, false },
        { SCREEN_SERVO_KST, true, 3u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_HITEC, true, 9u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_HITEC, true, 0u, 0u, 0u, false, false, 0u, false, false, false },
        /* A fresh link: the programmers open, no node port picked yet, as
         * the ports they offer are read through the tunnel. */
        { SCREEN_MOTOR, true, 0u, 0u, 0u, true, false, 0u, false, true, true },
        { SCREEN_MOTOR, true, 0u, 0u, 0u, false, true, 0u, false, true, true },
        { SCREEN_MOTOR, false, 0u, 0u, 0u, true, true, 0u, false, false, false },
        { SCREEN_MOTOR, true, 0u, 1u, 0u, false, false, 0u, false, true, true },
        { SCREEN_MOTOR, true, 0u, 0u, 2u, false, false, 0u, false, true, true },
        { SCREEN_MOTOR, true, 0u, 0u, 0u, false, false, 0u, false, false, false },
        /* Every SERVO function screen on a node port: their ARM and START
         * check the node's pages. */
        { SCREEN_SERVO_LIVE, true, 4u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_LIVE, true, 0u, 0u, 0u, false, false, 0u, false, false, false },
        { SCREEN_SERVO_SWEEP, true, 1u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_RUDDER, true, 2u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_TEST, true, 5u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_LIMRUN, true, 6u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_RAUTO, true, 7u, 0u, 0u, false, false, 0u, false, true, true },
        { SCREEN_SERVO_RAUTO, false, 7u, 0u, 0u, false, false, 0u, false, false, false },
        { SCREEN_SERVO, true, 7u, 0u, 0u, false, false, 0u, false, false, true },
        /* SERVO NODE: TEST and BUS read the node's pages. */
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, SRVN_TAB_TEST, false, true, true },
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, SRVN_TAB_BUS, false, true, true },
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, SRVN_TAB_POWER, true, false, true },
        { SCREEN_SERVO_NODE, false, 0u, 0u, 0u, false, false, SRVN_TAB_BUS, true, false, false },
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, 0u, true, false, true },
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, 0u, false, false, false },
        { SCREEN_SETUP, true, 0u, 3u, 0u, true, true, 0u, false, false, false },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        const srv_need_in_t in = {
            .screen = k[i].screen, .node_on = k[i].on, .servo_k = k[i].servo_k,
            .esc_k = k[i].esc_k, .yge_k = k[i].yge_k,
            .esc_open = k[i].esc_open, .yge_open = k[i].yge_open,
            .srvn_tab = k[i].tab,
        };
        CHECK_EQ(srv_accept_need(&in), k[i].accept);
        CHECK_EQ(srv_pwrep_need(&in, k[i].srvn_open), k[i].pwrep);
    }
    /* PLANE: a batch on a node, or a port that is not back yet. */
    srv_need_in_t p = { .screen = SCREEN_PLANE, .node_on = true };
    CHECK(!srv_accept_need(&p));
    p.servo_k = 9u;
    CHECK(srv_accept_need(&p));
    CHECK(srv_pwrep_need(&p, false));
    p.node_on = false;
    CHECK(!srv_accept_need(&p));
    CHECK(!srv_accept_need(NULL));
    CHECK(!srv_pwrep_need(NULL, true));
}

TEST_CASE(the_accept_waits_for_every_gate)
{
    pair_node_t n;
    memset(&n, 0, sizeof n);
    n.up = true;
    n.bonded = true;
    n.iomcu = true;
    n.arm = PAIR_NARM_SAFE;
    n.panel = PAIR_NPANEL_LINKED;
    pair_local_t l = k_safe;
    CHECK(srv_accept_due(&n, &l, true));
    n.bonded = false;                               /* the key not yet taken */
    CHECK(!srv_accept_due(&n, &l, true));
    n.bonded = true;
    CHECK(!srv_accept_due(&n, &l, false));         /* the pair busy */
    n.accepted = true;                              /* a card held */
    CHECK(!srv_accept_due(&n, &l, true));
    n.panel = PAIR_NPANEL_LOST;                     /* not this link's */
    CHECK(srv_accept_due(&n, &l, true));
    n.accepted = false;
    n.panel = PAIR_NPANEL_LINKED;
    static const uint8_t k_arm[] = { PAIR_NARM_ASK, PAIR_NARM_ARMED,
                                     PAIR_NARM_SWITCHING };
    for (size_t i = 0; i < sizeof k_arm; ++i) {
        n.arm = k_arm[i];
        CHECK(!srv_accept_due(&n, &l, true));
    }
    n.arm = PAIR_NARM_SAFE;
    l.armed = true;
    CHECK(!srv_accept_due(&n, &l, true));
    l.armed = false;
    l.arming = true;
    CHECK(!srv_accept_due(&n, &l, true));
    l.arming = false;
    l.stopped = true;
    CHECK(!srv_accept_due(&n, &l, true));
    l.stopped = false;
    n.iomcu = false;
    CHECK(!srv_accept_due(&n, &l, true));
    n.iomcu = true;
    n.up = false;
    CHECK(!srv_accept_due(&n, &l, true));
    CHECK(!srv_accept_due(NULL, &l, true));
    CHECK(!srv_accept_due(&n, NULL, true));
    CHECK(!srv_accept_step(NULL, true, &n, &l, true));
    CHECK(!srv_accept_step(&s_acc, true, NULL, &l, true));
    srv_accept_init(NULL);
}

/* A need asks one ACCEPT; while its card waits the pair is not idle and
 * nothing more goes, however long, up to the card's 11000ms. */
TEST_CASE(one_accept_a_need_and_none_while_its_card_waits)
{
    up();
    pass(false, &k_safe, 300u);
    CHECK_EQ(s_accepts_sent, 0u);                   /* no need, no ask */
    pass(true, &k_safe, 200u);
    CHECK_EQ(s_accepts_sent, 1u);
    CHECK_EQ(s_pair.st, PAIR_ACCEPT);
    CHECK_EQ(s_pair.accepts, 1u);
    s_flags = RCNODE_SF_ACCEPT_ASK;                 /* the card shows */
    pass(true, &k_safe, PAIR_CARD_MS - 1000u);
    CHECK_EQ(s_accepts_sent, 1u);
    CHECK_EQ(s_pair.accepts, 1u);
    /* The hold on the node's card: the link accepted, the pair idle, no
     * ACCEPT more while the need stands. */
    s_flags = RCNODE_SF_ACCEPTED;
    pass(true, &k_safe, 300u);
    CHECK_EQ(s_pair.st, PAIR_IDLE);
    pass(true, &k_safe, 2000u);
    CHECK_EQ(s_accepts_sent, 1u);
    /* A held card: leaving and coming back asks nothing. */
    pass(false, &k_safe, 100u);
    pass(true, &k_safe, 500u);
    CHECK_EQ(s_accepts_sent, 1u);
}

/* No hold: the pair gives the card up at 11000ms, not at 10999ms.  The
 * need still standing asks nothing more; leaving and coming back asks
 * one ACCEPT again. */
TEST_CASE(a_card_given_up_at_11000ms_is_not_asked_again_until_the_need_comes_again)
{
    up();
    pass(true, &k_safe, 1u);
    CHECK_EQ(s_accepts_sent, 1u);
    CHECK_EQ(s_pair.st, PAIR_ACCEPT);
    const uint32_t t0 = g.now - 1u;
    s_flags = RCNODE_SF_ACCEPT_ASK;
    while (g.now - t0 < PAIR_CARD_MS) {
        pass(true, &k_safe, 1u);
    }
    CHECK_EQ(s_pair.st, PAIR_ACCEPT);                    /* at 10999ms */
    pass(true, &k_safe, 1u);
    CHECK_EQ(s_pair.st, PAIR_IDLE);                      /* at 11000ms */
    s_flags = 0u;
    pass(true, &k_safe, 3000u);
    CHECK_EQ(s_accepts_sent, 1u);
    pass(false, &k_safe, 100u);
    pass(true, &k_safe, 100u);
    CHECK_EQ(s_accepts_sent, 2u);
}

/* Opened while the local bench is ARMED, or the node ARMED: no ACCEPT.
 * The need still standing when both are SAFE asks it then. */
TEST_CASE(a_need_found_armed_asks_once_the_bench_is_safe)
{
    up();
    const pair_local_t armed = { true, false, false, 0u, false };
    pass(true, &armed, 500u);
    CHECK_EQ(s_accepts_sent, 0u);
    const pair_local_t arming = { false, true, false, 0u, false };
    pass(true, &arming, 500u);
    CHECK_EQ(s_accepts_sent, 0u);
    s_arm = RCNODE_SRV_ARMED;
    frame(&g, s_arm, s_flags, 0u);
    pass(true, &k_safe, 500u);
    CHECK_EQ(s_accepts_sent, 0u);
    const pair_local_t stopped = { false, false, true, 0u, true };
    s_arm = RCNODE_SRV_SAFE;
    pass(true, &stopped, 500u);
    CHECK_EQ(s_accepts_sent, 0u);
    pass(true, &k_safe, 200u);
    CHECK_EQ(s_accepts_sent, 1u);
}

/* The link ends while the need stands: the next link asks again. */
TEST_CASE(a_link_end_forgets_the_ask)
{
    up();
    pass(true, &k_safe, 100u);
    CHECK(s_acc.asked);
    pair_node_t n;
    memset(&n, 0, sizeof n);                        /* no link */
    CHECK(!srv_accept_step(&s_acc, true, &n, &k_safe, true));
    CHECK(!s_acc.asked);
    n.up = true;
    n.bonded = true;
    n.iomcu = true;
    n.arm = PAIR_NARM_SAFE;
    CHECK(srv_accept_step(&s_acc, true, &n, &k_safe, true));
    CHECK(!srv_accept_step(&s_acc, true, &n, &k_safe, true));
}

/* A screen that needs the tunnel stays open across a reconnect: frames
 * come while the stored key is still being checked; the ACCEPT waits for
 * the bond and goes once, and a bond that fails asks none. */
TEST_CASE(a_reconnect_asks_accept_once_the_link_is_bonded)
{
    up_bond(true);       /* CHECKING: the encryption has not ended */
    pass(true, &k_safe, 1000u);
    CHECK_EQ(s_accepts_sent, 0u);
    CHECK(!s_acc.asked);
    g.unbonded = false;  /* BONDED */
    pass(true, &k_safe, 300u);
    CHECK_EQ(s_accepts_sent, 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ACCEPT, 0u), 1u);
    pass(true, &k_safe, 2000u);
    CHECK_EQ(s_accepts_sent, 1u);                    /* once */
    /* The bond fails: no ACCEPT however long the screen stays open. */
    up_bond(true);
    pass(true, &k_safe, 3000u);
    CHECK_EQ(s_accepts_sent, 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ACCEPT, 0u), 0u);
}

/* With SERVO NODE closed, KST on NODE S3 asks the rail packets: the
 * SRV_PWREP write goes and the set point reaches the pair. */
TEST_CASE(the_rail_packets_go_with_servo_node_closed)
{
    up();
    const srv_need_in_t off = { SCREEN_SERVO_KST, true, 0u, 0u, 0u, false, false, 0u };
    srv_node_pw_want(&g.c, srv_pwrep_need(&off, false));
    pass(false, &k_safe, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 0u);
    const srv_need_in_t kst = { SCREEN_SERVO_KST, true, 3u, 0u, 0u, false, false, 0u };
    srv_node_pw_want(&g.c, srv_pwrep_need(&kst, false));
    pass(false, &k_safe, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 1u);
}

/* A fresh link, no card held: each page that reads the node through the
 * tunnel asks one ACCEPT as it opens, before any node port is picked or
 * offered.  KST's and HITEC's node ports come from the node's frame (its
 * board), not the tunnel, so their target is known on a fresh link.  On a
 * reconnect whose stored key is still being checked each page asks its
 * ACCEPT once the bond stands, not before. */
TEST_CASE(a_fresh_link_asks_accept_for_each_page_before_a_port_is_known)
{
    static const srv_need_in_t k_pages[] = {
        { SCREEN_OUTPUTS, true, 0u, 0u, 0u, false, false, 0u },
        { SCREEN_MOTOR, true, 0u, 0u, 0u, true, false, 0u },
        { SCREEN_MOTOR, true, 0u, 0u, 0u, false, true, 0u },
        { SCREEN_SERVO_KST, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_HITEC, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_LIVE, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_SWEEP, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_RUDDER, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_TEST, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_LIMRUN, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_RAUTO, true, 3u, 0u, 0u, false, false, 0u },
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, SRVN_TAB_TEST },
        { SCREEN_SERVO_NODE, true, 0u, 0u, 0u, false, false, SRVN_TAB_BUS },
    };
    for (size_t i = 0; i < sizeof k_pages / sizeof k_pages[0]; ++i) {
        up();
        pass(false, &k_safe, 200u);
        CHECK_EQ(s_accepts_sent, 0u);
        pass(srv_accept_need(&k_pages[i]), &k_safe, 200u);
        CHECK_EQ(s_accepts_sent, 1u);
        CHECK_EQ(s_pair.st, PAIR_ACCEPT);
        /* The same page across a reconnect whose stored key is still
         * being checked: no ACCEPT until the bond stands, then one. */
        up_bond(true);
        pass(srv_accept_need(&k_pages[i]), &k_safe, 1000u);
        CHECK_EQ(s_accepts_sent, 0u);
        g.unbonded = false;
        pass(srv_accept_need(&k_pages[i]), &k_safe, 300u);
        CHECK_EQ(s_accepts_sent, 1u);
        pass(srv_accept_need(&k_pages[i]), &k_safe, 1000u);
        CHECK_EQ(s_accepts_sent, 1u);
    }
}

/* PLANE's ASK AGAIN while the need never rests, as while a port waits to go
 * back: one card more a tap, by the same gate. */
TEST_CASE(a_person_asks_again_while_the_need_stands)
{
    up();
    pass(true, &k_safe, 300u);
    CHECK_EQ(s_accepts_sent, 1u);
    srv_accept_again(&s_acc);           /* the card still waits */
    pass(true, &k_safe, 300u);
    CHECK_EQ(s_accepts_sent, 1u);
    up();
    pass(true, &k_safe, 14000u);        /* given up at 11000ms */
    CHECK_EQ(s_accepts_sent, 1u);
    for (unsigned n = 2u; n < 4u; ++n) {
        srv_accept_again(&s_acc);
        pass(true, &k_safe, 14000u);
        CHECK_EQ(s_accepts_sent, n);
    }
    srv_accept_again(NULL);
}

/* A node that accepts a paired panel without its card: asked by itself on
 * the link, after a STOP once the panel's is reset, and no person's tap.  An
 * older one keeps one ask a need. */
TEST_CASE(a_node_without_the_card_is_asked_again_after_a_stop)
{
    static const pair_local_t stopped = { .stopped = true, .latched = true };
    for (unsigned old = 0u; old < 2u; ++old) {
        up();
        s_flags |= old == 0u ? RCNODE_SF_RUN_FREE : 0u;
        pass(true, &k_safe, 300u);
        CHECK_EQ(s_accepts_sent, 1u);
        s_flags |= RCNODE_SF_ACCEPTED;
        pass(true, &k_safe, 15000u);            /* accepted: none */
        CHECK_EQ(s_accepts_sent, 1u);
        s_flags &= (uint16_t)~RCNODE_SF_ACCEPTED;
        g.panel = RCNODE_SRV_STOPPED;
        pass(true, &stopped, 2000u);            /* while it stands: none */
        CHECK_EQ(s_accepts_sent, 1u);
        pass(true, &k_safe, 300u);
        CHECK_EQ(s_accepts_sent, old == 0u ? 2u : 1u);
    }
}

/* The node reads STOPPED and the panel's own STOP has not latched yet, or
 * never did (a dead touch): no ACCEPT, however long, on this link or on a new
 * one.  Latched and reset by a person: one, and one alone; not under the STOP
 * flag that the node's frame still shows. */
TEST_CASE(no_accept_answers_a_stop_but_a_persons_reset)
{
    static const pair_local_t dead = { .stopped = true };
    static const pair_local_t stopped = { .stopped = true, .latched = true };
    for (unsigned fresh = 0u; fresh < 2u; ++fresh) {
        up();
        s_flags |= RCNODE_SF_RUN_FREE;
        g.panel = fresh != 0u ? RCNODE_SRV_STOPPED : RCNODE_SRV_LINKED;
        frame(&g, s_arm, s_flags, 0u);
        if (fresh == 0u) {
            pass(true, &k_safe, 300u);
            s_flags |= RCNODE_SF_ACCEPTED;
            pass(true, &k_safe, 300u);
            g.panel = RCNODE_SRV_STOPPED;
        }
        const uint32_t was = fresh == 0u ? 1u : 0u;
        pass(true, &k_safe, 200u);
        CHECK_EQ(s_accepts_sent, was);
        pass(true, &dead, 500u);
        pass(true, &k_safe, 15000u);
        srv_accept_again(&s_acc);               /* a tap is no hold */
        pass(true, &k_safe, 300u);
        CHECK_EQ(s_accepts_sent, was);
        s_flags |= RCNODE_SF_KA_STOP;
        pass(true, &stopped, 500u);
        pass(true, &k_safe, 90u);               /* the frame is older */
        CHECK_EQ(s_accepts_sent, was);
        s_flags &= (uint16_t)~RCNODE_SF_KA_STOP;
        pass(true, &k_safe, 15000u);
        CHECK_EQ(s_accepts_sent, was + 1u);
        g.panel = RCNODE_SRV_LINKED;            /* taken */
        s_flags |= RCNODE_SF_ACCEPTED;
        pass(true, &k_safe, 300u);
        g.panel = RCNODE_SRV_STOPPED;           /* the next STOP */
        pass(true, &k_safe, 300u);
        CHECK_EQ(s_accepts_sent, was + 1u);
    }
}

int main(void)
{
    RUN(no_accept_answers_a_stop_but_a_persons_reset);
    RUN(a_node_without_the_card_is_asked_again_after_a_stop);
    RUN(the_screens_that_need_the_tunnel_and_the_rail_packets);
    RUN(the_accept_waits_for_every_gate);
    RUN(one_accept_a_need_and_none_while_its_card_waits);
    RUN(a_card_given_up_at_11000ms_is_not_asked_again_until_the_need_comes_again);
    RUN(a_need_found_armed_asks_once_the_bench_is_safe);
    RUN(a_link_end_forgets_the_ask);
    RUN(a_reconnect_asks_accept_once_the_link_is_bonded);
    RUN(the_rail_packets_go_with_servo_node_closed);
    RUN(a_fresh_link_asks_accept_for_each_page_before_a_port_is_known);
    RUN(a_person_asks_again_while_the_need_stands);
    return test_summary("srv_accept");
}
