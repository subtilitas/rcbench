/**
 * @file
 * @brief YGE programming on a servo node port (shared/ui/node_link/rio_esc.c)
 *         end to end: the node half over the remote IOmcu context and its
 *         tunnel model (rio_esc_rig.h), the node IOmcu's YGE_PROG and YGE_DATA
 *         pages (shared/outputs/yge_port.c) and the simulated ESC of oy_sim.h.
 *
 * The port on S<k>, an OPEN, ENTER and READ through the tunnel, the gates, a
 * tunnel failure and a stop in a session, the link's loss, and one session on
 * the node at a time.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_yge.h"
#include "yge_port_rig.h"

#include "rio_esc_rig.h"
#include "../../shared/ui/node_link/rio_esc_test.h"

/* ------------------------------------------------------- the node's IOmcu */

static void yp_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    yge_port_read(&g_p, off, n, out);
}

static uint8_t yp_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return yge_port_write(&g_p, off, n, in, now_ms());
}

static void yd_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    yge_port_data_read(&g_p, off, n, out);
}

static uint8_t yd_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return yge_port_data_write(&g_p, off, n, in);
}

static void tr_far_ms(void)
{
    pass();
    ++tr_ms;
}

/* S3's GPIO on board 4. */
static uint8_t s3(void)
{
    return port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, 3u);
}

/* A fresh bench: a YGE ESC behind the node's YGE_PROG page, programming
 * port 0 on S3, the tunnel down. */
static void fresh_yge(void)
{
    rig_up();
    memset(g.pin, YGE_PORT_NO_PIN, sizeof(g.pin));
    g.pin[0] = s3();
    tr_pages[6] = (link_page_t){ LINK_PAGE_YGE_PROG, LINK_YP_COUNT, yp_read,
                                 yp_write };
    tr_pages[7] = (link_page_t){ LINK_PAGE_YGE_DATA, LINK_YD_COUNT, yd_read,
                                 yd_write };
    tr_fresh(100000u);
    tr_pin(0u, 3u, false);
    tr_in.esc_k = 0u;
}

static yge_prog_cmd_t g_cmd;
static uint32_t g_id;

/* A command through the module, answered at once. */
static page_req_start_t command(prog_cmd_kind_t kind)
{
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = (uint8_t)kind;
    g_cmd.h.id = ++g_id;
    g_cmd.port = (uint8_t)(YGE_PROG_PORT_NODE + tr_in.yge_k);
    g_cmd.power.power = LINK_YGE_SWITCHED;
    g_cmd.power.mv = 7400u;
    g_cmd.power.ma = 1000u;
    g_cmd.power.boot_ms = (uint16_t)OY_BOOT_MS_MIN;
    rio_esc_yge_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.yge_answer_id, g_id);
    return (page_req_start_t)tr_p.yge_answer;
}

/* Passes until a YGE outcome is published; 60s of passes at most. */
static page_req_outcome_t outcome(void)
{
    const uint32_t had = tr_pub.yge_outcomes;
    for (unsigned i = 0u; i < 6000u && tr_pub.yge_outcomes == had; ++i) {
        tr_pass();
    }
    CHECK(tr_pub.yge_outcomes != had);
    return tr_pub.yge_outcome;
}

/* Up, S3 opened and entered: the ESC answers. */
static void entered(void)
{
    tr_link_up();
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_OK);
    page_req_outcome_t o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.state, LINK_YGE_OPEN);
    /* An OFF of the node is late: ENTER, which powers the port, is not
     * taken in the open session; once the node takes it, it is. */
    tr_in.off_late = true;
    CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_BUSY);
    tr_in.off_late = false;
    CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_OK);
    o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.state, LINK_YGE_READY);
    CHECK(tr_pub.yge_held);
}

/* ------------------------------------------------------------- the cases */

TEST_CASE(a_yge_session_reads_through_the_tunnel)
{
    fresh_yge();
    entered();
    CHECK_EQ(g.takes, 1);
    CHECK_EQ(g.last_port, 0u);
    CHECK_EQ(g.last_pin, s3());
    CHECK(tr_r.held);
    CHECK_EQ(command(PROG_CMD_READ), PAGE_REQ_START_OK);
    const page_req_outcome_t o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.result, LINK_YGE_RESULT_DONE);
    for (unsigned i = 0u; i < 300u && tr_pub.yge_image.gen == 0u; ++i) {
        tr_pass();
    }
    CHECK(tr_pub.yge_image.gen != 0u);
    CHECK(tr_pub.yge_image.entries > 0u);
    CHECK_EQ(rio_esc_errors(&tr_p), 0u);
    /* LEAVE and CLOSE give the pin back; the tunnel goes. */
    CHECK_EQ(command(PROG_CMD_LEAVE), PAGE_REQ_START_OK);
    (void)outcome();
    CHECK_EQ(command(PROG_CMD_CLOSE), PAGE_REQ_START_OK);
    (void)outcome();
    tr_passes(5u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    CHECK(!tr_pub.yge_held);
    CHECK(!tr_r.held);
}

TEST_CASE(a_yge_open_needs_a_programming_port_on_the_pin)
{
    fresh_yge();
    tr_link_up();
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, true), RIO_ESC_OK);
    tr_in.yge_k = 4u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, true), RIO_ESC_NO_PIN);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    tr_in.yge_k = 3u;
    tr_in.bec = (uint16_t)(1u << 2);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    tr_in.bec = 0u;
    /* A local port's OPEN, or another node port's, is MOVED. */
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_OPEN;
    g_cmd.h.id = ++g_id;
    g_cmd.port = 0u;
    rio_esc_yge_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.yge_answer, PAGE_REQ_START_MOVED);
    g_cmd.port = (uint8_t)(YGE_PROG_PORT_NODE + 4u);
    rio_esc_yge_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.yge_answer, PAGE_REQ_START_MOVED);
    tr_passes(20u);
    CHECK_EQ(g.takes, 0);
    CHECK_EQ(tr_pub.yge_pins, (uint16_t)(1u << 2));
}

TEST_CASE(a_yge_tunnel_timeout_is_an_error_and_the_stop_cuts_it)
{
    fresh_yge();
    entered();
    const uint32_t errs = rio_errors(&tr_r);
    tr_end = SRV_TUN_TIMEOUT;
    tr_passes(20u);
    CHECK_EQ(rio_errors(&tr_r), errs + 1u);
    tr_in.stopped = true;
    ++tr_in.stops;
    tr_passes(20u);
    CHECK(!g.listen);
    CHECK_EQ(line_word(), LINK_YGE_LINE_PARK);
    CHECK(!g.v.asked_on);
    CHECK(!flag(LINK_YP_F_SUPPLY));
    CHECK(flag(LINK_YP_F_STOPPED));
}

TEST_CASE(the_link_lost_in_a_yge_session_is_one_error)
{
    fresh_yge();
    entered();
    tr_up = false;
    tr_passes(30u);
    CHECK_EQ(rio_esc_errors(&tr_p), 1u);
}

TEST_CASE(esc_wire_waits_while_yge_holds_a_node_port)
{
    fresh_yge();
    tr_slot(2u, 3u, 2u, (uint16_t)LINK_CC_ROLE_THROTTLE);
    tr_in.esc_k = 3u;
    entered();
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_OTHER_HELD);
    CHECK_EQ(tr_pub.esc_why, RIO_ESC_OTHER_HELD);
}

TEST_CASE(the_yge_feed_and_the_rest_of_its_commands)
{
    static yge_prog_feed_t f;

    fresh_yge();
    entered();
    CHECK_EQ(command(PROG_CMD_HAND_DONE), PAGE_REQ_START_OK);
    (void)outcome();
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_WRITE;
    g_cmd.h.id = ++g_id;
    rio_esc_yge_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.yge_answer, PAGE_REQ_START_ARG);
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_ABORT;
    rio_esc_yge_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    tr_passes(20u);
    CHECK(!g.v.asked_on);
    CHECK_EQ(command(PROG_CMD_CLEAR), PAGE_REQ_START_OK);
    (void)outcome();
    rio_esc_yge_feed(&tr_pub, &f);
    CHECK_EQ(f.answer_id, tr_pub.yge_answer_id);
    CHECK_EQ(f.outcomes, tr_pub.yge_outcomes);
    CHECK_EQ(f.rd.gpio, s3());
    rio_esc_yge_feed(NULL, &f);
    rio_esc_yge_feed(&tr_pub, NULL);
    CHECK_EQ(rio_esc_yge_port_of(NULL, 4u, 3u), RIO_ESC_NO_PORT);
}

/* An OPEN and an ENTER asked before an error of the panel, or an OFF of a
 * supply asked there, are answered ERROR, and an OPEN on its way to the
 * node's page when it comes is dropped; a CLOSE goes. */
TEST_CASE(a_yge_start_asked_before_an_error_or_an_off_is_refused)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        fresh_yge();
        tr_in.errors = 0u;
        tr_in.offs = 0u;
        tr_link_up();
        CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_OK);
        ++*(k == 0u ? &tr_in.errors : &tr_in.offs);
        CHECK_EQ(outcome().kind, PAGE_REQ_OUT_DROPPED);
        CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_ERROR);
        CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_ERROR);
        tr_passes(100u);
        CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
        CHECK_EQ(command(PROG_CMD_CLOSE), PAGE_REQ_START_OK);
    }
}

int main(void)
{
    RUN(a_yge_start_asked_before_an_error_or_an_off_is_refused);
    RUN(a_yge_session_reads_through_the_tunnel);
    RUN(a_yge_open_needs_a_programming_port_on_the_pin);
    RUN(a_yge_tunnel_timeout_is_an_error_and_the_stop_cuts_it);
    RUN(the_link_lost_in_a_yge_session_is_one_error);
    RUN(esc_wire_waits_while_yge_holds_a_node_port);
    RUN(the_yge_feed_and_the_rest_of_its_commands);
    return test_summary("rio_esc_yge");
}
