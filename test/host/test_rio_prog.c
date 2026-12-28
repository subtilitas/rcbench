/**
 * @file
 * @brief The KST programmer on a servo node port
 *         (shared/ui/node_link/rio_prog.c) end to end: the node half over the
 *         remote IOmcu context and its tunnel model (rio_prog_rig.h), the node
 *         IOmcu's KST page (shared/outputs/kst_port.c) and the simulated servo
 *         of kst_sim.h.
 *
 * Which node programming port serves S<k>, when a session starts, an ENTER, a
 * READ ALL and a WRITE through the tunnel, the tunnel held while a session
 * holds the port, and how a stop, a tunnel failure and the link's loss end it.
 *
 *
 * A WRITE's link traffic is the panel's 6 staged windows, the command and
 * 2 VIEW writes, 4 registers a frame at most (kst_link.h); the servo's
 * bytes go between the node's IOmcu and the servo, not through the
 * tunnel.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "kst_link.h"
#include "kst_port.h"
#include "kst_reg.h"
#include "kst_sim.h"
#include "link_dev.h"
#include "fw_c6.h"
#include "kst_prog.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "../../shared/ui/node_link/rio_prog_test.h"

#define MV 5000u
#define MA 1000u

static uint32_t   g_ms;
static sim_t      g_sim;
static kst_port_t g_port;
static bool       g_safe, g_stop;
static supply_port_view_t g_supply;
static unsigned   g_pin_asks;   /* the pins the port asked, any port */

#include "rio_prog_rig.h"

/* ------------------------------------------------------- the node's IOmcu */

static uint8_t hw_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    ++g_pin_asks;
    const uint16_t pin = g_rprog[LINK_PG_REG(port, LINK_PG_PIN)];
    return pin >= 0xFFu ? 0xFFu : (uint8_t)pin;
}

static bool hw_take(void *ctx, uint8_t port, uint8_t pin)
{
    (void)ctx;
    (void)port;
    (void)pin;
    return true;
}

static void hw_give(void *ctx)
{
    (void)ctx;
}

static void hw_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    *out = g_supply;
}

static bool hw_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    if (on && !g_supply.online) {
        return false;
    }
    g_supply.asked_on = on;
    g_supply.on = on;
    g_supply.off = !on;
    if (on) {
        g_supply.set_mv = mv;
        g_supply.set_ma = ma;
    }
    return true;
}

static void kpage_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    kst_port_read(&g_port, off, n, out);
}

static uint8_t kpage_write(void *ctx, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    (void)ctx;
    return kst_port_write(&g_port, off, n, in, g_ms);
}

static void rig_far_ms(void)
{
    for (unsigned i = 0u; i < 10u; ++i) {
        kst_port_step(&g_port, g_safe, g_stop, g_ms);
        g_sim.now_us += 100u;
    }
    ++g_ms;
}

/* The node's all-off writes for @p ms ms: its IOmcu SAFE with the stop,
 * the session's supply off; then SAFE again without it. */
static void node_all_off(uint32_t ms)
{
    g_safe = false;
    g_stop = true;
    g_supply.asked_on = false;
    g_supply.on = false;
    g_supply.off = true;
    rig_far(ms);
    g_safe = true;
    g_stop = false;
}

/* A fresh bench at @p t0: the node IOmcu's KST page with 4 ports, a PD
 * mini that answers, the tunnel down. */
static void fresh_at(uint32_t t0)
{
    sim_init(&g_sim);
    memset(&g_supply, 0, sizeof(g_supply));
    g_supply.online = true;
    g_supply.off = true;
    kst_port_hw_t hw;
    memset(&hw, 0, sizeof(hw));
    hw.ports = LINK_PG_PORTS_MAX;
    hw.pin = hw_pin;
    hw.take = hw_take;
    hw.give = hw_give;
    hw.supply = hw_supply;
    hw.supply_set = hw_supply_set;
    hw.driver = sim_driver(&g_sim);
    g_safe = true;
    g_stop = false;
    g_pin_asks = 0u;
    g_rpages[2] = (link_page_t){ LINK_PAGE_KST, LINK_KS_COUNT, kpage_read,
                                 kpage_write };
    rig_fresh(t0);
    CHECK(kst_port_init(&g_port, &hw));
}

static void fresh(void)
{
    fresh_at(100000u);
}

static kst_prog_cmd_t start_cmd(link_kst_op_t op, uint8_t port, uint32_t id)
{
    kst_prog_cmd_t c;
    memset(&c, 0, sizeof(c));
    c.kind = KST_PROG_CMD_START;
    c.id = id;
    c.req.op = op;
    c.req.port = port;
    c.req.supply_mv = MV;
    c.req.supply_ma = MA;
    c.req.id = id;
    return c;
}

/* A start through the module, answered at once. */
static kst_link_start_t start(link_kst_op_t op, uint8_t port, uint32_t id)
{
    const kst_prog_cmd_t c = start_cmd(op, port, id);
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.kst_answer_id, id);
    return (kst_link_start_t)g_rp.kst_answer;
}

/* Passes until a KST outcome is published; 30s of passes at most. */
static kst_link_outcome_t outcome(void)
{
    const uint32_t had = g_pub.kst_outcomes;
    for (unsigned i = 0u; i < 3000u && g_pub.kst_outcomes == had; ++i) {
        rig_pass();
    }
    CHECK(g_pub.kst_outcomes != had);
    return g_pub.kst_outcome;
}

/* Up, on S3 (node port 0), entered and read. */
static void entered(void)
{
    fresh();
    rig_up();
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 1u), KST_LINK_START_OK);
    kst_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, KST_LINK_OUT_DONE);
    CHECK_EQ(o.result, KST_SES_OK);
    CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 2u), KST_LINK_START_OK);
    o = outcome();
    CHECK_EQ(o.kind, KST_LINK_OUT_DONE);
    CHECK_EQ(o.result, KST_SES_OK);
    CHECK(g_pub.held);
    CHECK(rio_prog_held(&g_rp));
}

/* ------------------------------------------------------------------ cases */

/* S1 and S9 by their GPIO on board 4; 0 and 10 are no node port. */
TEST_CASE(the_node_port_maps_to_the_programming_port_on_its_pin)
{
    fresh();
    rig_up();
    rig_pin(1u, 1u);
    rig_pin(3u, 9u);
    rig_pin(2u, 0u);
    rig_passes(120u);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 1u), 1u);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 9u), 3u);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 3u), 0u);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 2u), RIO_PROG_NO_PORT);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 0u), RIO_PROG_NO_PORT);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 10u), RIO_PROG_NO_PORT);
    /* Board 3's S1 is GPIO 16, which no port holds here. */
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 3u, 1u), RIO_PROG_NO_PORT);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 0u, 3u), RIO_PROG_NO_PORT);
    CHECK_EQ(rio_prog_port_of(NULL, 4u, 3u), RIO_PROG_NO_PORT);
    /* A port the IOmcu refused its pin, and one past the build's count. */
    g_rprog[LINK_PG_FLAGS] = LINK_PG_F_REFUSED(1u);
    g_rprog[LINK_PG_COUNT] = 3u;
    rig_passes(120u);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 1u), RIO_PROG_NO_PORT);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 9u), RIO_PROG_NO_PORT);
    CHECK_EQ(rio_prog_port_of(&g_r.snap, 4u, 3u), 0u);
    /* A snapshot without PROG. */
    rio_snap_t s = g_r.snap;
    s.have_prog = false;
    CHECK_EQ(rio_prog_port_of(&s, 4u, 3u), RIO_PROG_NO_PORT);
}

/* Each reason a session does not start, in the order they are judged. */
TEST_CASE(a_start_is_judged_reason_by_reason)
{
    fresh();
    CHECK_EQ(rio_prog_why(NULL, &g_r, &g_in), RIO_PROG_NO_TARGET);
    CHECK_EQ(rio_prog_why(&g_rp, NULL, &g_in), RIO_PROG_NO_TARGET);
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, NULL), RIO_PROG_NO_TARGET);
    g_in.k = 0u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_TARGET);
    g_in.k = 10u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_TARGET);
    g_in.k = 3u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_TUNNEL);
    rig_up();
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OK);
    g_in.board = 3u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NOT_BOARD);
    g_in.board = 4u;
    g_in.k = 5u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_PORT_PIN);
    g_in.k = 9u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OK);
    g_rprog[LINK_PG_FUNC(2u)] = LINK_PG_FN_DSHOT300;
    rig_passes(120u);
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_PORT_DSHOT);
    g_in.k = 3u;
    g_in.stopped = true;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_STOPPED);
    g_in.off_late = true;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OFF_LATE);
    g_in.stopped = false;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OFF_LATE);
    g_in.off_late = false;
    g_in.local_armed = true;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_LOCAL_ARMED);
    g_in.local_armed = false;
    g_in.node_armed = true;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NODE_ARMED);
    g_in.node_armed = false;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OK);
}

/* The snapshot is fresh for 2499ms after its pass and stale at 2500ms. */
TEST_CASE(a_start_needs_a_snapshot_younger_than_2500ms)
{
    fresh();
    rig_up();
    const uint32_t at = g_r.snap.at_ms;
    g_in.now = at + RIO_SNAP_STALE_MS - 1u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OK);
    g_in.now = at + RIO_SNAP_STALE_MS;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_SNAP);
}

/* CONNECT, READ ALL and a WRITE run through the tunnel; the session holds
 * it: no snapshot read while the port is held. */
TEST_CASE(a_session_runs_through_the_tunnel_and_holds_it)
{
    entered();
    CHECK(g_r.held);
    CHECK_EQ(g_supply.set_mv, MV);
    CHECK(g_supply.on);
    /* No frame of a session's job ran more than the link's 8 frames. */
    CHECK(g_most <= LINK_CAN_MAX_FRAMES);
    const uint32_t pass_at = g_r.pass_ms;
    kst_image_t img;
    CHECK(g_pub.have_image);
    img = g_pub.image;
    CHECK(kst_field_edit(&img, KST_F_DEAD_BAND, 50));
    kst_prog_cmd_t c = start_cmd(LINK_KST_OP_WRITE, 0u, 3u);
    c.req.write_enabled = true;
    c.req.image = img;
    const unsigned jobs = g_wire_jobs;
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.kst_answer, KST_LINK_START_OK);
    const kst_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, KST_LINK_OUT_DONE);
    CHECK_EQ(o.op, LINK_KST_OP_WRITE);
    CHECK_EQ(o.result, KST_SES_OK);
    CHECK_EQ(memcmp(g_sim.reg, img.r, sizeof img.r), 0);
    /* 6 staged windows, the command, 2 VIEW writes, then the reads. */
    CHECK(g_wire_jobs - jobs >= 9u);
    /* The snapshot waited the whole session. */
    CHECK_EQ(g_r.pass_ms, pass_at);
    CHECK_EQ(rio_errors(&g_r), 0u);
    CHECK_EQ(rio_prog_errors(&g_rp), 0u);
}

/* LEAVE puts the port back in PWM: the tunnel is let go and the snapshot
 * runs again. */
TEST_CASE(leave_lets_the_tunnel_go)
{
    entered();
    const uint32_t pass_at = g_r.pass_ms;
    CHECK_EQ(start(LINK_KST_OP_LEAVE, 0u, 4u), KST_LINK_START_OK);
    const kst_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, KST_LINK_OUT_DONE);
    rig_passes(300u);
    CHECK(!g_pub.held);
    CHECK(!g_r.held);
    CHECK(g_r.pass_ms != pass_at);
    CHECK_EQ(g_pub.kst_rd.port, LINK_KST_PWM);
}

/* ENTER while the node is ARMED, its card waits or the panel is stopped:
 * BUSY, and nothing goes to the node's KST page. */
TEST_CASE(connect_is_refused_while_the_node_is_armed_or_stopped)
{
    fresh();
    rig_up();
    rig_passes(10u);
    const unsigned wire = g_wire_jobs;
    const uint16_t seq = g_port.seq;
    g_in.node_armed = true;
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 1u), KST_LINK_START_BUSY);
    CHECK_EQ(start(LINK_KST_OP_REBOOT, 0u, 2u), KST_LINK_START_BUSY);
    g_in.node_armed = false;
    g_in.stopped = true;
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 3u), KST_LINK_START_BUSY);
    g_in.stopped = false;
    /* Another port than the target's. */
    CHECK_EQ(start(LINK_KST_OP_ENTER, 2u, 4u), KST_LINK_START_ARG);
    rig_passes(20u);
    CHECK_EQ(g_port.seq, seq);
    CHECK(!g_supply.on);
    /* Status reads only. */
    CHECK(g_wire_jobs >= wire);
    CHECK(!g_pub.held);
    /* Taken now. */
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 5u), KST_LINK_START_OK);
    CHECK_EQ(outcome().kind, KST_LINK_OUT_DONE);
}

/* A tunnel job that times out while the session holds the port is an
 * error of the context; the same while nothing is held is none. */
TEST_CASE(a_tunnel_timeout_in_a_session_is_an_error_and_idle_is_none)
{
    fresh();
    rig_up();
    rig_passes(20u);
    /* Idle with the target on the node: status reads only. */
    g_end = SRV_TUN_TIMEOUT;
    g_end_all = true;
    rig_passes(100u);
    CHECK_EQ(rio_errors(&g_r), 0u);
    g_end = -1;
    g_end_all = false;
    rig_passes(100u);
    entered();
    const uint32_t errs = rio_errors(&g_r);
    g_end = SRV_TUN_TIMEOUT;
    rig_passes(20u);
    CHECK_EQ(rio_errors(&g_r), errs + 1u);
    g_end = SRV_TUN_NO_ANSWER;
    rig_passes(20u);
    CHECK_EQ(rio_errors(&g_r), errs + 2u);
    g_end = SRV_TUN_BUSY;
    rig_passes(20u);
    CHECK_EQ(rio_errors(&g_r), errs + 3u);
    /* A DROPPED job, a stop's own, is none. */
    g_end = SRV_TUN_DROPPED;
    rig_passes(20u);
    CHECK_EQ(rio_errors(&g_r), errs + 3u);
}

/* A stop aborts the session: the ABORT goes through the tunnel, and the
 * node's stop puts the port back in PWM. */
TEST_CASE(a_stop_aborts_the_session)
{
    entered();
    CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 7u), KST_LINK_START_OK);
    rig_pass();
    /* The stop: the abort owed, the panel sends nothing while it is
     * latched, and the node's all-off writes cut the supply. */
    ++g_in.stops;
    g_in.stopped = true;
    g_end = SRV_TUN_NOT_SENT;
    g_end_all = true;
    const kst_link_outcome_t o = outcome();
    CHECK(o.kind == KST_LINK_OUT_DROPPED || o.kind == KST_LINK_OUT_NO_ANSWER);
    node_all_off(1500u);
    CHECK_EQ(rio_errors(&g_r), 0u);
    CHECK_EQ(rio_prog_errors(&g_rp), 0u);
    /* The STOP reset: the port reads PWM, the tunnel goes free. */
    g_in.stopped = false;
    g_end = -1;
    g_end_all = false;
    rig_passes(300u);
    CHECK_EQ(g_pub.kst_rd.port, LINK_KST_PWM);
    CHECK(!g_pub.held);
    CHECK(!g_r.held);
}

/* The tunnel lost while the session holds the port: one error, the
 * operation on its way ends NO ANSWER; a loss while nothing is held, or
 * with the panel's STOP latched, is none. */
TEST_CASE(the_link_lost_in_a_session_is_one_error)
{
    entered();
    CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 8u), KST_LINK_START_OK);
    rig_pass();
    g_up = false;
    rig_pass();
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
    CHECK_EQ(g_pub.errors, 1u);
    rig_passes(5u);
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
    CHECK_EQ(g_pub.kst_outcome.kind, KST_LINK_OUT_NO_ANSWER);
    CHECK(!g_r.held);
    /* The node's PANEL LOST ends its session; up again on a new link,
     * nothing held: a loss counts nothing. */
    node_all_off(1500u);
    rig_up();
    rig_passes(50u);
    CHECK(!g_pub.held);
    g_up = false;
    rig_passes(3u);
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
    /* Held, with the STOP latched: none either. */
    entered();
    g_in.stopped = true;
    g_up = false;
    rig_passes(3u);
    CHECK_EQ(rio_prog_errors(&g_rp), 0u);
}

/* A new link (another generation) while held counts as a loss. */
TEST_CASE(a_new_link_while_held_is_a_loss)
{
    entered();
    ++g_gen;
    rig_pass();
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
}

/* With no node target and nothing held the node's pages get no traffic. */
TEST_CASE(no_target_no_traffic)
{
    fresh();
    g_in.k = 0u;
    rig_up();
    const unsigned wire = g_wire_jobs;
    rig_passes(200u);
    CHECK_EQ(g_wire_jobs, wire);
    CHECK_EQ(g_wire_jobs, 0u);
    CHECK_EQ(g_pub.why, RIO_PROG_NO_TARGET);
    CHECK_EQ(g_pub.pport, RIO_PROG_NO_PORT);
}

/* One session on the node at a time: the HITEC page takes no OPEN while
 * the KST page holds a node port. */
TEST_CASE(one_session_on_the_node_at_a_time)
{
    entered();
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OTHER_HELD);
    hitec_prog_cmd_t h;
    memset(&h, 0, sizeof h);
    h.kind = HITEC_PROG_CMD_OPEN;
    h.port = 0u;
    h.at = order_target(g_in.k, 0u);
    h.id = 40u;
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &h);
    CHECK_EQ(g_rp.ht_answer, HITEC_LINK_START_BUSY);
    CHECK_EQ(g_rp.ht_answer_id, 40u);
    /* A second ENTER on the held port is the module's own BUSY. */
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 41u), KST_LINK_START_BUSY);
}

/* An abort and a fetch go to the node's module as they are. */
TEST_CASE(abort_and_fetch_are_carried)
{
    entered();
    kst_prog_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = KST_PROG_CMD_FETCH;
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK(kst_link_phase(&g_rp.kst) != KST_LINK_READY);
    rig_passes(50u);
    CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 9u), KST_LINK_START_OK);
    c.kind = KST_PROG_CMD_ABORT;
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(outcome().kind, KST_LINK_OUT_DROPPED);
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, NULL);
    rio_prog_kst_cmd(NULL, &g_r, &g_in, &c);
}

/* The feed: the target is 1 + the node's port, the pins as the snapshot
 * read them; no port, target 0. */
TEST_CASE(the_feed_names_the_node_port)
{
    entered();
    kst_prog_feed_t f;
    memset(&f, 0, sizeof f);
    rio_prog_kst_feed(&g_pub, &f);
    CHECK_EQ(f.target, 1u);
    CHECK_EQ(f.port_pin[0], port_ref_node_gpio(4u, 3u));
    CHECK_EQ(f.port_pin[2], port_ref_node_gpio(4u, 9u));
    CHECK_EQ(f.port_pin_known, 0x05u);
    CHECK_EQ(f.node, 3u);
    CHECK(f.have_image);
    CHECK_EQ(f.rd.port, LINK_KST_PROGRAMMING);
    CHECK_EQ(f.answer_id, 2u);
    rio_prog_pub_t pub = g_pub;
    pub.pport = RIO_PROG_NO_PORT;
    rio_prog_kst_feed(&pub, &f);
    CHECK_EQ(f.target, 0u);
    rio_prog_kst_feed(NULL, &f);
    rio_prog_kst_feed(&pub, NULL);
}

/* The feed lives on in the panel's snapshot.  S3 first and the bench's P1
 * after: nothing of the node's stays, its number least of all, and a record
 * of P1's write is the bench's. */
TEST_CASE(the_benchs_feed_after_a_nodes_has_nothing_of_it)
{
    entered();
    kst_prog_feed_t f, none;
    memset(&none, 0, sizeof none);
    memset(&f, 0xA5, sizeof f);
    rio_prog_kst_begin(&g_pub, &f);
    CHECK_EQ(f.node, 3u);
    CHECK_EQ(f.target, 1u);
    CHECK_EQ(f.errors, 0u);
    CHECK(!f.supply_read && f.out_mv == 0u);
    rio_prog_kst_begin(NULL, &f);
    CHECK_EQ(memcmp(&f, &none, sizeof f), 0);
    rio_prog_kst_begin(&g_pub, NULL);
}

/* The ms clock wraps under a session: the snapshot's age and the polls
 * run across it. */
TEST_CASE(a_session_runs_across_the_clock_wrap)
{
    fresh_at(0xFFFFFC00u);
    rig_up();
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OK);
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 1u), KST_LINK_START_OK);
    CHECK_EQ(outcome().kind, KST_LINK_OUT_DONE);
    CHECK(g_ms < 0x10000000u);
    CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 2u), KST_LINK_START_OK);
    CHECK_EQ(outcome().result, KST_SES_OK);
}

/* A fault outcome of the node's KST page counts in the module's errors. */
TEST_CASE(a_kst_fault_counts)
{
    entered();
    sim_add_fault(&g_sim, SIM_ANY, -1, 0, 1000u, SIM_F_DEAF, 0u);
    CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 11u), KST_LINK_START_OK);
    const kst_link_outcome_t o = outcome();
    CHECK(kst_link_outcome_fault(&o));
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
}

/* A start the caller refused is answered BUSY with its id, for either
 * model, and nothing is sent. */
TEST_CASE(a_start_refused_by_the_caller_is_busy)
{
    fresh();
    rig_up();
    rio_prog_busy(&g_rp, false, 21u);
    CHECK_EQ(g_rp.kst_answer, KST_LINK_START_BUSY);
    CHECK_EQ(g_rp.kst_answer_id, 21u);
    rio_prog_busy(&g_rp, true, 22u);
    CHECK_EQ(g_rp.ht_answer, HITEC_LINK_START_BUSY);
    CHECK_EQ(g_rp.ht_answer_id, 22u);
    rio_prog_busy(NULL, true, 23u);
    rig_pass();
    CHECK_EQ(g_pub.kst_answer_id, 21u);
    CHECK_EQ(g_pub.ht_answer_id, 22u);
    CHECK(!g_pub.held);
}

/* The node port's power reaches the models as fixed_on: on, CONNECT and
 * a LEAVE after a write cycle the supply (pd_on() of kst_prog.c); off,
 * or no node target, they do not. */
TEST_CASE(the_node_ports_power_reaches_the_models)
{
    entered();
    g_in.port_on = true;
    rig_pass();
    CHECK(g_pub.port_on);
    kst_prog_feed_t f;
    memset(&f, 0, sizeof f);
    rio_prog_kst_feed(&g_pub, &f);
    CHECK(f.fixed_on);
    CHECK(!f.supply_read);
    f.rd.flags |= LINK_KS_F_RAIL;
    static kst_prog_t m;
    kst_prog_init(&m);
    kst_prog_feed(&m, &f);
    CHECK(kst_prog_connect_cycles(&m));
    hitec_prog_feed_t h;
    memset(&h, 0, sizeof h);
    rio_prog_hitec_feed(&g_pub, &h);
    CHECK(h.fixed_on);
    g_in.port_on = false;
    rig_pass();
    rio_prog_kst_feed(&g_pub, &f);
    CHECK(!f.fixed_on);
    f.rd.flags |= LINK_KS_F_RAIL;
    kst_prog_feed(&m, &f);
    CHECK(!kst_prog_connect_cycles(&m));
    /* On, but no node target: not the session's port. */
    g_in.port_on = true;
    g_in.k = 0u;
    rig_pass();
    CHECK(!g_pub.port_on);
}

/* The update exclusion (fw_c6.h) as the control task keeps it, the local
 * hold or the node session's: open through a node session far past the
 * start's FW_C6_PROG_CLAIM_MS, closed once LEAVE lets the port go. */
TEST_CASE(a_node_session_holds_the_update_exclusion_throughout)
{
    entered();
    fw_c6_prog_t c;
    memset(&c, 0, sizeof c);
    fw_c6_prog_claim(&c, g_ms);
    const uint32_t t0 = g_ms;
    while ((uint32_t)(g_ms - t0) < 3u * FW_C6_PROG_CLAIM_MS) {
        rig_pass();
        CHECK(fw_c6_prog_open(&c, rio_prog_held(&g_rp), g_ms));
    }
    CHECK_EQ(start(LINK_KST_OP_LEAVE, 0u, 30u), KST_LINK_START_OK);
    (void)outcome();
    rig_passes(300u);
    CHECK(!fw_c6_prog_open(&c, rio_prog_held(&g_rp), g_ms));
}

/* REBOOT inside the session that holds the port, LEAVE's power cycle
 * after a write (kst_prog_leave()): carried out, not judged as a new
 * start against the session's own hold.  A stop still refuses it. */
TEST_CASE(reboot_finishes_the_held_session)
{
    entered();
    g_in.stopped = true;
    CHECK_EQ(start(LINK_KST_OP_REBOOT, 0u, 3u), KST_LINK_START_BUSY);
    g_in.stopped = false;
    CHECK_EQ(start(LINK_KST_OP_REBOOT, 0u, 4u), KST_LINK_START_OK);
    const kst_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, KST_LINK_OUT_DONE);
    /* ENTER in the held session is still judged with the hold. */
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 5u), KST_LINK_START_BUSY);
}

/* A session longer than RIO_SNAP_STALE_MS: the snapshot it paused ages
 * past 2500ms: a new start is refused at 2499ms by the session's hold and
 * from 2500ms on as NO_SNAP; the session's own REBOOT 20s on goes. */
TEST_CASE(reboot_in_a_long_session_takes_the_paused_snapshot)
{
    entered();
    const uint32_t at = g_r.snap.at_ms;
    g_in.now = at + RIO_SNAP_STALE_MS - 1u;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_OTHER_HELD);
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 3u), KST_LINK_START_BUSY);
    g_in.now = at + RIO_SNAP_STALE_MS;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_SNAP);
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 4u), KST_LINK_START_BUSY);
    while ((uint32_t)(g_ms - at) < 20000u) {
        rig_pass();
    }
    CHECK(rio_prog_held(&g_rp));
    CHECK_EQ(g_r.snap.at_ms, at);
    g_in.now = g_ms;
    CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_SNAP);
    CHECK_EQ(start(LINK_KST_OP_REBOOT, 0u, 5u), KST_LINK_START_OK);
    CHECK_EQ(outcome().kind, KST_LINK_OUT_DONE);
}

/* CONNECT is a REBOOT and an ENTER: at a slow link the REBOOT, which pauses
 * the snapshot, takes longer than the snapshot's 2500ms.  The ENTER goes on
 * what the REBOOT was judged on: once, on its port, for 10000ms, never over
 * a STOP or an ARM. */
TEST_CASE(connects_enter_takes_the_snapshot_of_its_reboot)
{
    static const struct { uint32_t ms; bool stop, armed, other; bool ok; bool link; }
        k[] = {
            { RIO_SNAP_STALE_MS + 500u, false, false, false, true, false },
            { RIO_SNAP_STALE_MS + 500u, false, false, false, false, true },
            { RIO_PROG_CYCLE_MS - 1u, false, false, false, true, false },
            { RIO_PROG_CYCLE_MS, false, false, false, false, false },
            { RIO_SNAP_STALE_MS + 500u, true, false, false, false, false },
            { RIO_SNAP_STALE_MS + 500u, false, true, false, false, false },
            { RIO_SNAP_STALE_MS + 500u, false, false, true, false, false },
        };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        fresh();
        rig_up();
        rig_passes(5u);
        const uint32_t at = g_in.now;
        CHECK_EQ(start(LINK_KST_OP_REBOOT, 0u, 1u), KST_LINK_START_OK);
        (void)outcome();
        CHECK(!rio_prog_held(&g_rp));
        g_r.snap.at_ms = at;                /* no pass in between */
        g_in.now = at + k[i].ms;
        CHECK_EQ(rio_prog_why(&g_rp, &g_r, &g_in), RIO_PROG_NO_SNAP);
        g_in.stopped = k[i].stop;
        g_in.node_armed = k[i].armed;
        if (k[i].other) {
            g_rp.cycle_port ^= 1u;
        }
        g_r.gen += k[i].link ? 1u : 0u;     /* the REBOOT was on another link */
        if ((start(LINK_KST_OP_ENTER, 0u, 2u) == KST_LINK_START_OK)
            != k[i].ok) {
            T_FAIL("case %u", (unsigned)i);
        }
        CHECK(!g_rp.cycle);
        g_in.stopped = g_in.node_armed = false;
    }
}

/* The claim is out before the ENTER's first exchange blocks the pass:
 * an ARM judged on the control task during that exchange sees the hold.
 * Idle, the claim reads no hold. */
TEST_CASE(the_claim_is_published_before_the_first_exchange)
{
    fresh();
    rio_prog_on_claim(&g_rp, rig_claim, NULL);
    rig_up();
    rig_passes(5u);
    CHECK(!g_claim);
    CHECK_EQ(start(LINK_KST_OP_ENTER, 0u, 1u), KST_LINK_START_OK);
    g_claim_at_job = -1;
    g_watch = true;
    rig_pass();
    CHECK_EQ(g_claim_at_job, 1);
    CHECK(g_claim);
    rio_prog_on_claim(NULL, rig_claim, NULL);
}

/* NULL everywhere does nothing. */
TEST_CASE(null_arguments)
{
    fresh();
    rio_prog_init(NULL);
    rio_prog_pass(NULL, &g_r, &g_in);
    rio_prog_pass(&g_rp, NULL, &g_in);
    rio_prog_pass(&g_rp, &g_r, NULL);
    rio_prog_publish(&g_rp, &g_r, &g_in, NULL);
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, NULL);
    CHECK(!rio_prog_held(NULL));
    CHECK_EQ(rio_prog_errors(NULL), 0u);
    rio_prog_hitec_feed(NULL, NULL);
}

/* An ESC wire or YGE session on a node port: the idle KST and HITEC status
 * reads run with the tunnel held, so their failure is a session error; the
 * same reads without it are none. */
TEST_CASE(the_esc_halfs_hold_stays_through_the_servo_halfs_reads)
{
    fresh();
    rig_up();
    rig_passes(20u);
    g_end = SRV_TUN_TIMEOUT;
    g_end_all = true;
    rig_passes(20u);
    CHECK_EQ(rio_errors(&g_r), 0u);
    CHECK(!g_r.held);
    g_end = -1;
    g_end_all = false;
    rig_passes(300u);
    const uint32_t errs = rio_errors(&g_r);
    g_in.ext_held = true;
    rig_pass();
    CHECK(g_r.held);
    const unsigned jobs = g_jobs;
    g_end = SRV_TUN_TIMEOUT;
    rig_passes(100u);
    CHECK(g_jobs > jobs);
    CHECK_EQ(rio_errors(&g_r), errs + 1u);
    CHECK(g_r.held);
    /* The ESC session ends: the hold goes with it. */
    g_end = -1;
    g_in.ext_held = false;
    rig_pass();
    CHECK(!g_r.held);
}

/* CONNECT asked before an error of the panel, or an OFF of a supply asked
 * there: answered ERROR, the node's supply stays off.  One on its way to the
 * node's page is dropped by it, and a READ ALL is not. */
TEST_CASE(a_connect_asked_before_an_error_or_an_off_starts_nothing)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        uint32_t *const count = k == 0u ? &g_in.errors : &g_in.offs;

        fresh();
        rig_up();
        rig_passes(10u);
        kst_prog_cmd_t c = start_cmd(LINK_KST_OP_ENTER, 0u, 1u);
        c.req.session = true;
        c.at = order_target(g_in.k, 0u);
        c.errors = g_in.errors;
        c.offs = g_in.offs;
        ++*count;
        rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
        CHECK_EQ(g_rp.kst_answer, KST_LINK_START_ERROR);
        CHECK_EQ(g_rp.kst_answer_id, 1u);
        rig_passes(100u);
        CHECK(!g_supply.on);
        CHECK(!g_pub.held);
        c.errors = g_in.errors;
        c.offs = g_in.offs;
        c.id = 2u;
        rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
        CHECK_EQ(g_rp.kst_answer, KST_LINK_START_OK);
        ++*count;
        CHECK_EQ(outcome().kind, KST_LINK_OUT_DROPPED);
        rig_passes(100u);
        CHECK(!g_supply.on);
        entered();
        CHECK_EQ(start(LINK_KST_OP_READ_ALL, 0u, 7u), KST_LINK_START_OK);
        ++*count;
        CHECK_EQ(outcome().kind, KST_LINK_OUT_DONE);
    }
}

/* S3 and S4 are both port 0 of the programmers' modules: only the port the
 * CONNECT was pressed for tells them apart. */
TEST_CASE(a_session_pressed_for_another_node_port_powers_nothing)
{
    fresh();
    rig_up();
    rig_passes(10u);
    kst_prog_cmd_t c = start_cmd(LINK_KST_OP_ENTER, 0u, 1u);
    c.req.session = true;
    static const uint8_t k_other[] = { 0u, 4u };    /* the bench, S4 */
    for (unsigned i = 0u; i < 2u; ++i) {
        c.id = 1u + i;
        c.at = order_target(k_other[i], 1u);
        rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
        CHECK_EQ(g_rp.kst_answer, KST_LINK_START_MOVED);
        CHECK_EQ(g_rp.kst_answer_id, c.id);
        rig_passes(100u);
        CHECK(!g_supply.on);
        CHECK(!g_pub.held);
    }
    /* S3 now on another programming port of the node. */
    c.id = 3u;
    c.at = order_target(g_in.k, 0u);
    c.req.port = 2u;
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.kst_answer, KST_LINK_START_MOVED);
    c.req.port = 0u;
    c.id = 4u;
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.kst_answer, KST_LINK_START_OK);
    CHECK_EQ(outcome().kind, KST_LINK_OUT_DONE);
    /* The session's commands go to the node with the target moved off it,
     * and to the bench while its session holds a port. */
    CHECK(rio_prog_routes(0u, rio_prog_held(&g_rp), false));
    CHECK(!rio_prog_routes(3u, false, true));
}

int main(void)
{
    RUN(a_connect_asked_before_an_error_or_an_off_starts_nothing);
    RUN(the_node_port_maps_to_the_programming_port_on_its_pin);
    RUN(a_start_is_judged_reason_by_reason);
    RUN(a_start_needs_a_snapshot_younger_than_2500ms);
    RUN(a_session_runs_through_the_tunnel_and_holds_it);
    RUN(leave_lets_the_tunnel_go);
    RUN(connect_is_refused_while_the_node_is_armed_or_stopped);
    RUN(a_tunnel_timeout_in_a_session_is_an_error_and_idle_is_none);
    RUN(a_stop_aborts_the_session);
    RUN(the_link_lost_in_a_session_is_one_error);
    RUN(a_new_link_while_held_is_a_loss);
    RUN(no_target_no_traffic);
    RUN(one_session_on_the_node_at_a_time);
    RUN(abort_and_fetch_are_carried);
    RUN(the_feed_names_the_node_port);
    RUN(the_benchs_feed_after_a_nodes_has_nothing_of_it);
    RUN(a_session_runs_across_the_clock_wrap);
    RUN(a_kst_fault_counts);
    RUN(the_node_ports_power_reaches_the_models);
    RUN(a_node_session_holds_the_update_exclusion_throughout);
    RUN(a_start_refused_by_the_caller_is_busy);
    RUN(reboot_finishes_the_held_session);
    RUN(reboot_in_a_long_session_takes_the_paused_snapshot);
    RUN(connects_enter_takes_the_snapshot_of_its_reboot);
    RUN(the_claim_is_published_before_the_first_exchange);
    RUN(null_arguments);
    RUN(the_esc_halfs_hold_stays_through_the_servo_halfs_reads);
    RUN(a_session_pressed_for_another_node_port_powers_nothing);
    return test_summary("rio_prog");
}
