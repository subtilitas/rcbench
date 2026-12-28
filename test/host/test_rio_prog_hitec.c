/**
 * @file
 * @brief The HITEC programmer on a servo node port
 *         (shared/ui/node_link/rio_prog.c) end to end: the node half over the
 *         remote IOmcu context and its tunnel model (rio_prog_rig.h), the node
 *         IOmcu's HITEC page (shared/outputs/hitec_port.c) and the servo model
 *         of hitec_sim.h.
 *
 * An OPEN and a CLOSE through the tunnel, the tunnel held while the page holds
 * the node port, the gates of an OPEN, and how a stop, a tunnel timeout and
 * the link's loss end the session.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "hitec_sim.h"

#include "hitec_link.h"
#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "../../shared/ui/node_link/rio_prog_test.h"

static bool g_safe, g_stop;

#include "rio_prog_rig.h"

static void hpage_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    hitec_port_read(&g_port, off, n, out);
}

static uint8_t hpage_write(void *ctx, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    (void)ctx;
    return hitec_port_write(&g_port, off, n, in, g_ms);
}

static void rig_far_ms(void)
{
    tick_as(g_safe, g_stop);
}

/* A fresh bench: the node IOmcu's HITEC page with its PD mini on. */
static void bench(void)
{
    fresh_at(200000u, SUPPLY_ON);
    g_safe = true;
    g_stop = false;
    g_rpages[2] = (link_page_t){ LINK_PAGE_HITEC, LINK_HT_COUNT, hpage_read,
                                 hpage_write };
    rig_fresh(g_ms);
}

static hitec_prog_cmd_t cmd(uint8_t kind, uint8_t port, uint32_t id)
{
    hitec_prog_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = kind;
    c.port = port;
    c.at = order_target(g_in.k, 0u);    /* pressed for the target */
    c.family = HITEC_D;
    c.drive = HITEC_DRIVE_PUSH_PULL;
    c.id = id;
    return c;
}

/* A command through the module, answered at once. */
static hitec_link_start_t send(uint8_t kind, uint8_t port, uint32_t id)
{
    const hitec_prog_cmd_t c = cmd(kind, port, id);
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.ht_answer_id, id);
    return (hitec_link_start_t)g_rp.ht_answer;
}

/* Passes until a HITEC outcome is published; 40s of passes at most. */
static hitec_link_outcome_t outcome(void)
{
    const uint32_t had = g_pub.ht_outcomes;
    for (unsigned i = 0u; i < 4000u && g_pub.ht_outcomes == had; ++i) {
        rig_pass();
    }
    CHECK(g_pub.ht_outcomes != had);
    return g_pub.ht_outcome;
}

/* Up, and node port 0 (S3) opened. */
static void opened(void)
{
    bench();
    rig_up();
    rig_passes(10u);
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 1u), HITEC_LINK_START_OK);
    const hitec_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, HITEC_LINK_OUT_DONE);
    CHECK_EQ(o.result, LINK_HITEC_RESULT_DONE);
    rig_passes(5u);
    CHECK(g_pub.held);
    CHECK(g_pub.ht_rd.held);
    CHECK(g_r.held);
}

/* ------------------------------------------------------------------ cases */

/* OPEN and CLOSE through the tunnel; the snapshot waits while the page
 * holds the port and runs again after. */
TEST_CASE(open_and_close_run_through_the_tunnel)
{
    opened();
    CHECK_EQ(g_hw.take_family, HITEC_D);
    const uint32_t pass_at = g_r.pass_ms;
    rig_passes(200u);
    CHECK_EQ(g_r.pass_ms, pass_at);
    CHECK_EQ(send(HITEC_PROG_CMD_CLOSE, 0u, 2u), HITEC_LINK_START_OK);
    const hitec_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, HITEC_LINK_OUT_DONE);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    rig_passes(300u);
    CHECK(!g_pub.held);
    CHECK(!g_r.held);
    CHECK(g_r.pass_ms != pass_at);
    CHECK_EQ(rio_errors(&g_r), 0u);
    CHECK_EQ(rio_prog_errors(&g_rp), 0u);
}

/* OPEN while the node is ARMED or the panel stopped, on a board 3 node,
 * on a node port without a programming port, or on another port: refused,
 * and the page takes no port. */
TEST_CASE(open_is_refused_by_the_gates)
{
    bench();
    rig_up();
    rig_passes(10u);
    g_in.node_armed = true;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 1u), HITEC_LINK_START_BUSY);
    g_in.node_armed = false;
    g_in.stopped = true;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 2u), HITEC_LINK_START_BUSY);
    g_in.stopped = false;
    g_in.off_late = true;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 8u), HITEC_LINK_START_BUSY);
    /* A POWER step ends with the supply on. */
    hitec_prog_cmd_t pw;
    memset(&pw, 0, sizeof pw);
    pw.kind = HITEC_PROG_CMD_STEP;
    pw.step.kind = HITEC_SES_STEP_POWER;
    pw.id = 9u;
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &pw);
    CHECK_EQ(g_rp.ht_answer_id, 9u);
    CHECK_EQ(g_rp.ht_answer, HITEC_LINK_START_BUSY);
    g_in.off_late = false;
    g_in.board = 3u;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 3u), HITEC_LINK_START_BUSY);
    g_in.board = 4u;
    g_in.k = 4u;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 4u), HITEC_LINK_START_BUSY);
    g_in.k = 3u;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 2u, 5u), HITEC_LINK_START_MOVED);
    CHECK_EQ(send(HITEC_PROG_CMD_STEP, 2u, 6u), HITEC_LINK_START_ARG);
    CHECK_EQ(send(99u, 0u, 7u), HITEC_LINK_START_ARG);
    rig_passes(50u);
    CHECK_EQ(g_hw.takes, 0u);
    CHECK(!g_pub.held);
}

/* While the HITEC page holds a node port the KST page takes no ENTER. */
TEST_CASE(kst_waits_while_hitec_holds_a_node_port)
{
    opened();
    CHECK_EQ(g_pub.why, RIO_PROG_OTHER_HELD);
    kst_prog_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = KST_PROG_CMD_START;
    c.id = 9u;
    c.req.op = LINK_KST_OP_ENTER;
    c.req.port = 0u;
    rio_prog_kst_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.kst_answer, KST_LINK_START_BUSY);
}

/* A stop aborts the HITEC module's request; CLEAR and CLOSE afterwards are
 * carried, a CLOSE of any port the page holds. */
TEST_CASE(a_stop_aborts_and_clear_and_close_follow)
{
    opened();
    ++g_in.stops;
    g_stop = true;
    rig_passes(5u);
    g_stop = false;
    rig_passes(50u);
    CHECK_EQ(send(HITEC_PROG_CMD_CLEAR, 0u, 3u), HITEC_LINK_START_OK);
    (void)outcome();
    hitec_prog_cmd_t c = cmd(HITEC_PROG_CMD_ABORT, 0u, 0u);
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
    rig_passes(20u);
    /* A CLOSE is not held to the target's port by this module. */
    CHECK(send(HITEC_PROG_CMD_CLOSE, 1u, 4u) != HITEC_LINK_START_ARG);
    rig_passes(100u);
    CHECK_EQ(send(HITEC_PROG_CMD_CLOSE, 0u, 5u), HITEC_LINK_START_OK);
    (void)outcome();
    rig_passes(100u);
    CHECK(!g_pub.held);
}

/* A tunnel timeout while the page holds the node port is an error of the
 * context; the tunnel lost then is one of the module. */
TEST_CASE(a_timeout_and_a_loss_while_held_are_errors)
{
    opened();
    g_end = SRV_TUN_TIMEOUT;
    rig_passes(50u);
    CHECK_EQ(rio_errors(&g_r), 1u);
    g_up = false;
    rig_pass();
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
    rig_passes(5u);
    CHECK_EQ(rio_prog_errors(&g_rp), 1u);
}

/* The feed: the HITEC model's target and pins from the node. */
TEST_CASE(the_hitec_feed_names_the_node_port)
{
    opened();
    hitec_prog_feed_t f;
    memset(&f, 0, sizeof f);
    rio_prog_hitec_feed(&g_pub, &f);
    CHECK_EQ(f.target, 1u);
    CHECK_EQ(f.port_pin[0], port_ref_node_gpio(4u, 3u));
    CHECK_EQ(f.node, 3u);
    CHECK(f.rd.held);
    CHECK_EQ(f.answer_id, 1u);
    CHECK_EQ(f.outcomes, g_pub.ht_outcomes);
    rio_prog_hitec_feed(&g_pub, NULL);
}

/* SET_HITEC_RX reaches the node's register 23 before an OPEN: written
 * once the link is up, an OPEN BUSY while a changed mode is not
 * acknowledged, taken after the next pass with the mode in force. */
TEST_CASE(the_receive_mode_reaches_the_node_before_open)
{
    bench();
    g_in.rx_mode = (uint8_t)LINK_HITEC_RX_PRECHARGE;
    rig_up();
    rig_passes(10u);
    CHECK_EQ(g_port.rx_mode, (uint8_t)LINK_HITEC_RX_PRECHARGE);
    g_in.rx_mode = (uint8_t)LINK_HITEC_RX_PULL_UP;
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 1u), HITEC_LINK_START_BUSY);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    rig_pass();
    CHECK_EQ(g_port.rx_mode, (uint8_t)LINK_HITEC_RX_PULL_UP);
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 2u), HITEC_LINK_START_OK);
    CHECK_EQ(outcome().kind, HITEC_LINK_OUT_DONE);
}

/* A command the control task's full queue lost is answered BUSY in the
 * feed once, newer than the node's last answer, and only then. */
TEST_CASE(a_command_the_queue_lost_is_answered_busy)
{
    opened();
    rig_pass();
    hitec_prog_feed_t f;
    memset(&f, 0, sizeof f);
    rio_prog_hitec_feed(&g_pub, &f);
    CHECK_EQ(f.answer_id, 1u);
    rio_prog_hitec_refusal(&f, 0u);
    CHECK_EQ(f.answer_id, 1u);
    rio_prog_hitec_refusal(&f, 1u);
    CHECK_EQ(f.answer, (uint8_t)HITEC_LINK_START_OK);
    rio_prog_hitec_refusal(&f, 2u);
    CHECK_EQ(f.answer_id, 2u);
    CHECK_EQ(f.answer, (uint8_t)HITEC_LINK_START_BUSY);
    /* A later answer of the node's wins over the older refusal. */
    CHECK_EQ(send(HITEC_PROG_CMD_CLOSE, 0u, 3u), HITEC_LINK_START_OK);
    rio_prog_publish(&g_rp, &g_r, &g_in, &g_pub);
    rio_prog_hitec_feed(&g_pub, &f);
    rio_prog_hitec_refusal(&f, 2u);
    CHECK_EQ(f.answer_id, 3u);
    CHECK_EQ(f.answer, (uint8_t)HITEC_LINK_START_OK);
    /* Across the id wrap. */
    f.answer_id = 0xFFFFFFFFu;
    rio_prog_hitec_refusal(&f, 1u);
    CHECK_EQ(f.answer_id, 1u);
    rio_prog_hitec_refusal(NULL, 5u);
}

/* A classic OPEN on a node IOmcu below 4.47 is ARG: the page takes no
 * port.  From 4.47 the page takes it. */
TEST_CASE(a_classic_open_is_refused_below_4_47)
{
    bench();
    rig_up();
    rig_passes(10u);
    hitec_link_came_up(&g_rp.hitec, LINK_MINOR_HITEC_ENTRY - 1u);
    CHECK(!rio_prog_classic_ok(&g_rp));
    CHECK(!rio_prog_classic_ok(NULL));
    rig_passes(10u);
    hitec_prog_cmd_t c = cmd(HITEC_PROG_CMD_OPEN, 0u, 1u);
    c.family = HITEC_CLASSIC;
    c.drive = HITEC_DRIVE_OPEN_DRAIN;
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.ht_answer_id, 1u);
    CHECK_EQ(g_rp.ht_answer, (uint8_t)HITEC_LINK_START_ARG);
    rig_passes(10u);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 2u), HITEC_LINK_START_OK);
    CHECK_EQ(outcome().kind, HITEC_LINK_OUT_DONE);
    CHECK_EQ(send(HITEC_PROG_CMD_CLOSE, 0u, 3u), HITEC_LINK_START_OK);
    CHECK_EQ(outcome().kind, HITEC_LINK_OUT_DONE);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    /* The node's IOmcu at 4.47: the classic OPEN takes the port. */
    hitec_link_came_up(&g_rp.hitec, LINK_MINOR_HITEC_ENTRY);
    CHECK(rio_prog_classic_ok(&g_rp));
    rig_passes(10u);
    c.id = 4u;
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.ht_answer_id, 4u);
    CHECK_EQ(g_rp.ht_answer, (uint8_t)HITEC_LINK_START_OK);
    const hitec_link_outcome_t o = outcome();
    CHECK_EQ(o.kind, HITEC_LINK_OUT_DONE);
    CHECK_EQ(o.result, LINK_HITEC_RESULT_DONE);
    CHECK(hitec_port_state(&g_port) != LINK_HITEC_FREE);
    CHECK_EQ(g_hw.take_family, HITEC_CLASSIC);
}

/* An OPEN asked before an error of the panel or an OFF of a supply asked
 * there, or on its way to the node's page when it comes, takes no port. */
TEST_CASE(an_open_asked_before_an_error_or_an_off_takes_no_port)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        uint32_t *const count = k == 0u ? &g_in.errors : &g_in.offs;

        bench();
        rig_up();
        rig_passes(10u);
        hitec_prog_cmd_t c = cmd(HITEC_PROG_CMD_OPEN, 0u, 1u);
        c.errors = g_in.errors;
        c.offs = g_in.offs;
        ++*count;
        rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
        CHECK_EQ(g_rp.ht_answer, HITEC_LINK_START_ERROR);
        c.id = 2u;
        c.errors = g_in.errors;
        c.offs = g_in.offs;
        rig_passes(10u);
        rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
        CHECK_EQ(g_rp.ht_answer, HITEC_LINK_START_OK);
        ++*count;
        CHECK_EQ(outcome().kind, HITEC_LINK_OUT_DROPPED);
        rig_passes(50u);
        CHECK_EQ(g_hw.takes, 0u);
        CHECK(!g_pub.held);
    }
}

/* S3 and S4 are both port 0 of the module: the port of the press tells them
 * apart. */
TEST_CASE(an_open_pressed_for_another_node_port_powers_nothing)
{
    bench();
    rig_up();
    rig_passes(10u);
    hitec_prog_cmd_t c = cmd(HITEC_PROG_CMD_OPEN, 0u, 1u);
    c.at = order_target(4u, 0u);
    rio_prog_hitec_cmd(&g_rp, &g_r, &g_in, &c);
    CHECK_EQ(g_rp.ht_answer, HITEC_LINK_START_MOVED);
    CHECK_EQ(g_rp.ht_answer_id, 1u);
    rig_passes(50u);
    CHECK_EQ(g_hw.takes, 0u);
    CHECK(!g_pub.held);
    CHECK_EQ(send(HITEC_PROG_CMD_OPEN, 0u, 2u), HITEC_LINK_START_OK);
}

int main(void)
{
    RUN(an_open_asked_before_an_error_or_an_off_takes_no_port);
    RUN(open_and_close_run_through_the_tunnel);
    RUN(open_is_refused_by_the_gates);
    RUN(kst_waits_while_hitec_holds_a_node_port);
    RUN(a_stop_aborts_and_clear_and_close_follow);
    RUN(a_timeout_and_a_loss_while_held_are_errors);
    RUN(the_hitec_feed_names_the_node_port);
    RUN(the_receive_mode_reaches_the_node_before_open);
    RUN(a_command_the_queue_lost_is_answered_busy);
    RUN(a_classic_open_is_refused_below_4_47);
    RUN(an_open_pressed_for_another_node_port_powers_nothing);
    return test_summary("rio_prog_hitec");
}
