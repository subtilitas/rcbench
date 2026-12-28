/**
 * @file
 * @brief ESC wire programming on a servo node port
 *         (shared/ui/node_link/rio_esc.c) end to end: the node half over the
 *         remote IOmcu context and its tunnel model (rio_esc_rig.h), the node
 *         IOmcu's ESC_WIRE and ESC_DATA pages (shared/outputs/esc_port.c) and
 *         the simulated ESC of ew_sim.h.
 *
 * Which target serves S<k>, when an OPEN goes, a read and a write of the
 * settings' blocks through the tunnel, the tunnel held while a session holds
 * the pin, and how a tunnel failure, a stop and the link's loss end it: an
 * error, the page's STOP, the line parked and the supply off.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "esc_port_rig.h"
#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_esc.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"

#include "rio_esc_rig.h"
#include "rio_prog.h"
#include "../../shared/ui/node_link/rio_esc_test.h"

/* ------------------------------------------------------- the node's IOmcu */

static void ew_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    esc_port_read(&g_p, off, n, out);
}

static uint8_t ew_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return esc_port_write(&g_p, off, n, in, esc.now / 1000u);
}

static void ed_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    esc_port_data_read(&g_p, off, n, out);
}

static uint8_t ed_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return esc_port_data_write(&g_p, off, n, in);
}

/* The node's IOmcu SAFE and no stop, unless a case says otherwise. */
static bool g_node_stop;

static void tr_far_ms(void)
{
    pass_as(true, g_node_stop);
    pass_as(true, g_node_stop);
    ++tr_ms;
}

/* S3's GPIO on board 4. */
static uint8_t s3(void)
{
    return port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, 3u);
}

/* A fresh bench at @p t0: an AM32 (or an EFM8 with @p efm8) behind the
 * node's ESC_WIRE page, slot 2 a throttle on S3, the tunnel down. */
static void fresh_esc_at(uint32_t t0, bool efm8)
{
    if (efm8) {
        up_s_rig();
    } else {
        up_am_rig();
    }
    memset(g.pin, ESC_PORT_NO_PIN, sizeof(g.pin));
    g.pin[0][2] = s3();
    g_node_stop = false;
    tr_pages[6] = (link_page_t){ LINK_PAGE_ESC_WIRE, LINK_EW_COUNT, ew_read,
                                 ew_write };
    tr_pages[7] = (link_page_t){ LINK_PAGE_ESC_DATA, LINK_ED_COUNT, ed_read,
                                 ed_write };
    tr_fresh(t0);
    tr_in.yge_k = 0u;
    tr_slot(2u, 3u, 2u, (uint16_t)LINK_CC_ROLE_THROTTLE);
}

/* Passes until the module is ready for a request: a read copy fetched. */
static void settle(void)
{
    for (unsigned i = 0u; i < 500u && tr_pub.esc_rd.phase != PAGE_REQ_READY;
         ++i) {
        tr_pass();
    }
    CHECK_EQ(tr_pub.esc_rd.phase, PAGE_REQ_READY);
}

static void fresh_esc(void)
{
    fresh_esc_at(100000u, false);
}

static esc_prog_cmd_t g_cmd;
static uint32_t g_id;

/* A command through the module, answered at once. */
static page_req_start_t command(prog_cmd_kind_t kind)
{
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = (uint8_t)kind;
    g_cmd.h.id = ++g_id;
    g_cmd.target = (uint16_t)(ESC_PROG_TARGET_NODE | tr_in.esc_k);
    g_cmd.power.power = LINK_ESC_SWITCHED;
    g_cmd.power.mv = 7400u;
    g_cmd.power.ma = 1000u;
    g_cmd.power.hold_ms = 3000u;
    g_cmd.power.off_ms = 1000u;
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.esc_answer_id, g_id);
    return (page_req_start_t)tr_p.esc_answer;
}

/* Passes until an ESC wire outcome is published; 60s of passes at most. */
static page_req_outcome_t outcome(void)
{
    const uint32_t had = tr_pub.esc_outcomes;
    for (unsigned i = 0u; i < 6000u && tr_pub.esc_outcomes == had; ++i) {
        tr_pass();
    }
    CHECK(tr_pub.esc_outcomes != had);
    return tr_pub.esc_outcome;
}

/* Up, S3 opened and entered: the ESC answers in its mode. */
static void entered(void)
{
    if (!tr_up) {
        tr_link_up();
    }
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_OK);
    page_req_outcome_t o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_OK);
    o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.state, LINK_ESC_READY);
    CHECK(tr_pub.esc_held);
}

/* The snapshot of the rig's pages, as a complete pass reads them. */
static void snap_of_rig(rio_snap_t *s)
{
    memset(s, 0, sizeof(*s));
    s->have_id = s->have_out = s->have_cfg = s->have_prog = true;
    memcpy(s->id, tr_id, sizeof(tr_id));
    memcpy(s->out, tr_out, sizeof(tr_out));
    memcpy(s->cfg, tr_cfg, sizeof(tr_cfg));
    memcpy(s->prog, tr_prog, sizeof(tr_prog));
}

/* ------------------------------------------------------------- the cases */

TEST_CASE(the_target_is_the_throttle_slot_or_the_dshot_port)
{
    static rio_snap_t s;
    const uint8_t b4 = (uint8_t)OUTBIND_BOARD_RSN9;

    fresh_esc();
    tr_slot(10u, 9u, 9u, (uint16_t)LINK_CC_ROLE_THROTTLE); /* OUTPUTS_HI */
    tr_slot(4u, 5u, 4u, (uint16_t)LINK_CC_ROLE_SURFACE);   /* a servo */
    tr_pin(1u, 5u, true);                                    /* DShot on S5 */
    tr_pin(2u, 6u, false);                                   /* a servo port */
    snap_of_rig(&s);
    CHECK_EQ(rio_esc_target_of(&s, b4, 3u), 2u);
    CHECK_EQ(rio_esc_target_of(&s, b4, 9u), 10u);
    CHECK_EQ(rio_esc_target_of(&s, b4, 5u), LINK_EW_TARGET_PORT | 1u);
    CHECK_EQ(rio_esc_target_of(&s, b4, 6u), RIO_ESC_NO_TARGET);
    CHECK_EQ(rio_esc_target_of(&s, b4, 1u), RIO_ESC_NO_TARGET);
    CHECK_EQ(rio_esc_target_of(&s, b4, 0u), RIO_ESC_NO_TARGET);
    CHECK_EQ(rio_esc_target_of(&s, b4, 10u), RIO_ESC_NO_TARGET);
    CHECK_EQ(rio_esc_target_of(NULL, b4, 3u), RIO_ESC_NO_TARGET);
    /* YGE takes any programming port on the pin. */
    CHECK_EQ(rio_esc_yge_port_of(&s, b4, 5u), 1u);
    CHECK_EQ(rio_esc_yge_port_of(&s, b4, 6u), 2u);
    CHECK_EQ(rio_esc_yge_port_of(&s, b4, 3u), RIO_ESC_NO_PORT);
    /* An IOmcu below the port functions has no DShot port to offer. */
    s.id[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_PROG_FUNC - 1u;
    CHECK_EQ(rio_esc_target_of(&s, b4, 5u), RIO_ESC_NO_TARGET);
    /* A page not read names nothing. */
    snap_of_rig(&s);
    s.have_cfg = false;
    CHECK_EQ(rio_esc_target_of(&s, b4, 3u), RIO_ESC_NO_TARGET);
    snap_of_rig(&s);
    s.have_out = false;
    CHECK_EQ(rio_esc_target_of(&s, b4, 3u), RIO_ESC_NO_TARGET);
}

TEST_CASE(an_open_is_judged_reason_by_reason_and_sends_nothing)
{
    fresh_esc();
    tr_in.esc_k = 0u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_NO_NODE);
    tr_in.esc_k = 3u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_NO_TUNNEL);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    tr_link_up();
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_OK);
    tr_in.board = 3u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_NOT_BOARD);
    tr_in.board = (uint8_t)OUTBIND_BOARD_RSN9;
    tr_in.esc_k = 4u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_NO_PIN);
    tr_in.esc_k = 3u;
    /* A BEC on S3, not on its neighbours. */
    tr_in.bec = (uint16_t)((1u << 1) | (1u << 3));
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_OK);
    tr_in.bec = (uint16_t)(1u << 2);
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_BEC);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    tr_in.stopped = true;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_BEC);
    tr_in.bec = 0u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_STOPPED);
    tr_in.local_armed = true;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_STOPPED);
    tr_in.stopped = false;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_LOCAL_ARMED);
    tr_in.local_armed = false;
    tr_in.off_late = true;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_OFF_LATE);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    /* ENTER switches the port's supply on: not in an open session either. */
    CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_BUSY);
    tr_in.off_late = false;
    /* The node ARMED for a run that drives its throttle. */
    tr_in.node_armed = true;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_NODE_ARMED);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    tr_in.node_armed = false;
    tr_in.ext_held = true;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_OTHER_HELD);
    CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_BUSY);
    tr_in.ext_held = false;
    tr_passes(20u);
    /* Nothing went: the page never took a pin. */
    CHECK_EQ(g.takes, 0);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    /* Another target than the screen's node port is MOVED. */
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_OPEN;
    g_cmd.h.id = ++g_id;
    g_cmd.target = 2u;
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.esc_answer, PAGE_REQ_START_MOVED);
    g_cmd.target = (uint16_t)(ESC_PROG_TARGET_NODE | 4u);
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.esc_answer, PAGE_REQ_START_MOVED);
    CHECK_EQ(g.takes, 0);
}

TEST_CASE(an_open_needs_a_snapshot_younger_than_2500ms)
{
    fresh_esc();
    tr_link_up();
    const uint32_t at = tr_r.snap.at_ms;
    tr_in.now = at + 2499u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_OK);
    tr_in.now = at + 2500u;
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, false), RIO_ESC_NO_SNAP);
}

TEST_CASE(a_session_reads_and_writes_through_the_tunnel)
{
    static uint8_t page[ESC_LINK_PAGE_MAX];

    fresh_esc();
    entered();
    CHECK_EQ(g.takes, 1);
    CHECK_EQ(g.last_pin, s3());
    CHECK(tr_r.held);
    CHECK(rio_esc_held(&tr_p));
    CHECK_EQ(command(PROG_CMD_READ), PAGE_REQ_START_OK);
    page_req_outcome_t o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.result, LINK_ESC_RESULT_DONE);
    for (unsigned i = 0u; i < 200u && tr_pub.esc_image.gen == 0u; ++i) {
        tr_pass();
    }
    CHECK(tr_pub.esc_image.gen != 0u);
    CHECK_EQ(tr_pub.esc_image.len, EW_MAP_LEN_AM);
    CHECK(memcmp(tr_pub.esc_image.page, esc.am, EW_MAP_LEN_AM) == 0);
    /* A changed byte goes in its blocks and reads back. */
    memcpy(page, tr_pub.esc_image.page, tr_pub.esc_image.len);
    page[0x18] = 48u;
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_WRITE;
    g_cmd.h.id = ++g_id;
    g_cmd.len = tr_pub.esc_image.len;
    g_cmd.reads = tr_pub.esc_image.reads;
    g_cmd.read_crc = tr_pub.esc_image.read_crc;
    memcpy(g_cmd.draft, page, sizeof(g_cmd.draft));
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.esc_answer, PAGE_REQ_START_OK);
    o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.op, LINK_ESC_OP_WRITE);
    CHECK_EQ(o.result, LINK_ESC_RESULT_DONE);
    CHECK_EQ(esc.am[0x18], 48u);
    CHECK_EQ(rio_esc_errors(&tr_p), 0u);
    /* LEAVE and CLOSE give the pin back, and the tunnel goes. */
    settle();
    CHECK_EQ(command(PROG_CMD_LEAVE), PAGE_REQ_START_OK);
    (void)outcome();
    settle();
    CHECK_EQ(command(PROG_CMD_CLOSE), PAGE_REQ_START_OK);
    o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    tr_passes(5u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK(!tr_pub.esc_held);
    CHECK(!tr_r.held);
    CHECK_EQ(rio_esc_errors(&tr_p), 0u);
}

TEST_CASE(a_tunnel_timeout_in_a_session_is_an_error_and_the_stop_cuts_the_wire)
{
    fresh_esc();
    tr_link_up();
    /* Idle on a node port: status reads only, a failure no error. */
    tr_end = SRV_TUN_TIMEOUT;
    tr_end_all = true;
    tr_passes(100u);
    CHECK_EQ(rio_errors(&tr_r), 0u);
    tr_end = -1;
    tr_end_all = false;
    tr_passes(300u);
    entered();
    CHECK(flag(LINK_EW_F_SUPPLY));
    const uint32_t errs = rio_errors(&tr_r);
    tr_end = SRV_TUN_TIMEOUT;
    tr_passes(20u);
    CHECK_EQ(rio_errors(&tr_r), errs + 1u);
    tr_end = SRV_TUN_NO_ANSWER;
    tr_passes(20u);
    CHECK_EQ(rio_errors(&tr_r), errs + 2u);
    tr_end = SRV_TUN_BUSY;
    tr_passes(20u);
    CHECK_EQ(rio_errors(&tr_r), errs + 3u);
    tr_end = SRV_TUN_DROPPED;
    tr_passes(20u);
    CHECK_EQ(rio_errors(&tr_r), errs + 3u);
    /* The panel takes the error: its STOP latches, the stop count moves,
     * and the page's STOP goes through the tunnel at once. */
    tr_in.stopped = true;
    ++tr_in.stops;
    tr_passes(20u);
    CHECK_EQ(esc.line, EW_LINE_PARK);
    CHECK_EQ(line_word(), LINK_ESC_LINE_PARK);
    CHECK(!g.v.asked_on);
    CHECK(!flag(LINK_EW_F_SUPPLY));
    CHECK(flag(LINK_EW_F_STOPPED));
    CHECK((tr_pub.esc_rd.flags & LINK_EW_F_STOPPED) != 0u);
}

TEST_CASE(the_nodes_own_all_off_cuts_the_wire_when_the_tunnel_is_gone)
{
    fresh_esc();
    entered();
    /* The radio goes: the node's PANEL LOST stops its IOmcu. */
    tr_up = false;
    g_node_stop = true;
    tr_passes(10u);
    CHECK_EQ(rio_esc_errors(&tr_p), 1u);
    CHECK(!g.v.asked_on);
    CHECK_EQ(esc.line, EW_LINE_PARK);
    tr_passes(50u);
    CHECK_EQ(rio_esc_errors(&tr_p), 1u);
}

TEST_CASE(the_link_lost_in_a_session_is_one_error_unless_stopped)
{
    fresh_esc();
    entered();
    tr_up = false;
    tr_passes(30u);
    CHECK_EQ(rio_esc_errors(&tr_p), 1u);
    CHECK(!tr_p.came);
    /* A new link while held is a loss as well. */
    fresh_esc();
    entered();
    ++tr_gen;
    tr_pass();
    CHECK_EQ(rio_esc_errors(&tr_p), 1u);
    /* With the STOP latched the loss is the stop's own. */
    fresh_esc();
    entered();
    tr_in.stopped = true;
    tr_up = false;
    tr_passes(10u);
    CHECK_EQ(rio_esc_errors(&tr_p), 0u);
    /* Idle, no error. */
    fresh_esc();
    tr_link_up();
    tr_up = false;
    tr_passes(10u);
    CHECK_EQ(rio_esc_errors(&tr_p), 0u);
}

TEST_CASE(torn_is_reported_as_locally)
{
    static uint8_t page[ESC_LINK_PAGE_MAX];

    fresh_esc_at(100000u, true);
    entered();
    CHECK_EQ(command(PROG_CMD_READ), PAGE_REQ_START_OK);
    CHECK_EQ(outcome().result, LINK_ESC_RESULT_DONE);
    for (unsigned i = 0u; i < 200u && tr_pub.esc_image.gen == 0u; ++i) {
        tr_pass();
    }
    memcpy(page, g_p.ses.orig, sizeof(page));
    page[0x15] = 2u;
    sim_script(&esc, F_NO_TAKE, 0, 999, 0u);
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_WRITE;
    g_cmd.h.id = ++g_id;
    g_cmd.len = tr_pub.esc_image.len;
    g_cmd.reads = tr_pub.esc_image.reads;
    g_cmd.read_crc = tr_pub.esc_image.read_crc;
    memcpy(g_cmd.draft, page, sizeof(g_cmd.draft));
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.esc_answer, PAGE_REQ_START_OK);
    const page_req_outcome_t o = outcome();
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.result, LINK_ESC_RESULT_SESSION);
    CHECK_EQ(o.ses, EW_SES_ERR_TORN);
    tr_passes(20u);
    /* The page's word as the local readout gives it, and its FAULT an
     * error of the panel; the IOmcu left nothing on. */
    CHECK_EQ(tr_pub.esc_rd.ses, EW_SES_ERR_TORN);
    CHECK((tr_pub.esc_rd.flags & LINK_EW_F_FAULT) != 0u);
    CHECK((tr_pub.esc_rd.flags & LINK_EW_F_DIRTY) != 0u);
    CHECK_EQ(rio_esc_errors(&tr_p), 1u);
    CHECK_EQ(tr_pub.errors, 1u);
    CHECK(!g.v.asked_on);
    CHECK_EQ(esc.line, EW_LINE_PARK);
}

TEST_CASE(a_pin_not_given_back_is_counted_with_its_node_port)
{
    fresh_esc();
    entered();
    g.give_refused = true;
    CHECK_EQ(command(PROG_CMD_CLOSE), PAGE_REQ_START_OK);
    (void)outcome();
    tr_passes(20u);
    CHECK_EQ(tr_pub.esc_not_back, 1u);
    CHECK_EQ(tr_pub.esc_nb_k, 3u);
    CHECK(rio_esc_errors(&tr_p) >= 1u);
}

TEST_CASE(no_node_port_no_traffic)
{
    fresh_esc();
    tr_in.esc_k = 0u;
    tr_in.yge_k = 0u;
    tr_link_up();
    const unsigned wire = tr_wire_jobs;
    tr_passes(200u);
    CHECK_EQ(tr_wire_jobs, wire);
    CHECK_EQ(tr_pub.esc_why, RIO_ESC_NO_NODE);
    /* The node port named: the page is read. */
    tr_in.esc_k = 3u;
    tr_passes(100u);
    CHECK(tr_wire_jobs > wire);
    CHECK_EQ(tr_pub.esc_pins, (uint16_t)(1u << 2));
}

TEST_CASE(one_session_on_the_node_at_a_time)
{
    fresh_esc();
    tr_pin(0u, 3u, false);
    tr_in.yge_k = 3u;
    entered();
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, true), RIO_ESC_OTHER_HELD);
    /* The session pauses the snapshot; the reason stays the session. */
    tr_passes(300u);
    CHECK_EQ(rio_esc_why(&tr_p, &tr_r, &tr_in, true), RIO_ESC_OTHER_HELD);
    CHECK_EQ(tr_pub.yge_why, RIO_ESC_OTHER_HELD);
    /* A KST or HITEC session on the node, the same. */
    fresh_esc();
    tr_link_up();
    tr_in.ext_held = true;
    tr_passes(5u);
    CHECK_EQ(tr_pub.esc_why, RIO_ESC_OTHER_HELD);
    CHECK(tr_r.held);
}

TEST_CASE(a_session_runs_across_the_clock_wrap)
{
    fresh_esc_at(0xFFFFF000u, false);
    entered();
    CHECK_EQ(command(PROG_CMD_READ), PAGE_REQ_START_OK);
    CHECK_EQ(outcome().result, LINK_ESC_RESULT_DONE);
    CHECK(tr_ms < 0x80000000u);
    CHECK_EQ(rio_esc_errors(&tr_p), 0u);
}

TEST_CASE(busy_abort_feed_and_null)
{
    static esc_prog_feed_t f;

    fresh_esc();
    entered();
    rio_esc_busy(&tr_p, false, 77u);
    CHECK_EQ(tr_p.esc_answer_id, 77u);
    CHECK_EQ(tr_p.esc_answer, PAGE_REQ_START_BUSY);
    rio_esc_busy(&tr_p, true, 78u);
    CHECK_EQ(tr_p.yge_answer_id, 78u);
    CHECK_EQ(tr_p.yge_answer, PAGE_REQ_START_BUSY);
    /* ABORT goes ahead of everything: the session is cut. */
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = PROG_CMD_ABORT;
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    tr_passes(20u);
    CHECK(!g.v.asked_on);
    CHECK_EQ(esc.line, EW_LINE_PARK);
    /* Every other command reaches the page. */
    CHECK_EQ(command(PROG_CMD_CLEAR), PAGE_REQ_START_OK);
    (void)outcome();
    CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_OK);
    (void)outcome();
    CHECK_EQ(command(PROG_CMD_HAND_DONE), PAGE_REQ_START_OK);
    (void)outcome();
    CHECK(command(PROG_CMD_RESTORE) != PAGE_REQ_START_OK);
    rio_esc_esc_feed(&tr_pub, &f);
    CHECK_EQ(f.answer_id, tr_pub.esc_answer_id);
    CHECK_EQ(f.outcomes, tr_pub.esc_outcomes);
    CHECK_EQ(f.rd.gpio, s3());
    CHECK(f.rd.held);
    rio_esc_esc_feed(NULL, &f);
    rio_esc_esc_feed(&tr_pub, NULL);
    rio_esc_init(NULL);
    rio_esc_pass(NULL, &tr_r, &tr_in);
    rio_esc_esc_cmd(NULL, &tr_r, &tr_in, &g_cmd);
    rio_esc_yge_cmd(&tr_p, &tr_r, &tr_in, NULL);
    rio_esc_busy(NULL, false, 1u);
    rio_esc_publish(&tr_p, &tr_r, &tr_in, NULL);
    CHECK(!rio_esc_held(NULL));
    CHECK_EQ(rio_esc_errors(NULL), 0u);
    CHECK_EQ(rio_esc_why(NULL, &tr_r, &tr_in, false), RIO_ESC_NO_NODE);
}

/* An ESC wire session on a node port beside a local KST or HITEC session:
 * the servo programmers keep their own IOmcu.  Only SERVO's node target or
 * a KST or HITEC session on the node routes them. */
TEST_CASE(an_esc_session_on_the_node_does_not_route_the_servo_programmers)
{
    static rio_prog_t servo;

    fresh_esc();
    entered();
    CHECK(tr_pub.esc_held);
    rio_prog_init(&servo);
    CHECK(!rio_prog_held(&servo));
    CHECK(!rio_prog_routes(0u, rio_prog_held(&servo), false));
    CHECK(rio_prog_routes(3u, false, false));
    CHECK(rio_prog_routes(0u, true, false));
    CHECK(rio_prog_routes(9u, true, false));
}

/* A command the control task's full queue lost is answered BUSY in the
 * feed once, newer than the node's last answer, and only then; ESC wire
 * and YGE alike. */
TEST_CASE(a_command_the_queue_lost_is_answered_busy)
{
    static esc_prog_feed_t f;
    static yge_prog_feed_t y;

    fresh_esc();
    entered();
    memset(&f, 0, sizeof f);
    rio_esc_esc_feed(&tr_pub, &f);
    const uint32_t last = f.answer_id;
    CHECK(last != 0u);
    rio_esc_esc_refusal(&f, 0u);
    CHECK_EQ(f.answer_id, last);
    rio_esc_esc_refusal(&f, last);
    CHECK_EQ(f.answer, (uint8_t)PAGE_REQ_START_OK);
    rio_esc_esc_refusal(&f, last + 1u);
    CHECK_EQ(f.answer_id, last + 1u);
    CHECK_EQ(f.answer, (uint8_t)PAGE_REQ_START_BUSY);
    /* A later answer of the node's wins over the older refusal. */
    CHECK_EQ(command(PROG_CMD_READ), PAGE_REQ_START_OK);
    rio_esc_publish(&tr_p, &tr_r, &tr_in, &tr_pub);
    rio_esc_esc_feed(&tr_pub, &f);
    rio_esc_esc_refusal(&f, last + 1u);
    CHECK_EQ(f.answer_id, g_id);
    CHECK_EQ(f.answer, (uint8_t)PAGE_REQ_START_OK);
    /* Across the id wrap. */
    f.answer_id = 0xFFFFFFFFu;
    rio_esc_esc_refusal(&f, 1u);
    CHECK_EQ(f.answer_id, 1u);
    rio_esc_esc_refusal(NULL, 5u);
    /* YGE the same. */
    memset(&y, 0, sizeof y);
    y.answer_id = 7u;
    rio_esc_yge_refusal(&y, 7u);
    CHECK_EQ(y.answer, 0u);
    rio_esc_yge_refusal(&y, 8u);
    CHECK_EQ(y.answer_id, 8u);
    CHECK_EQ(y.answer, (uint8_t)PAGE_REQ_START_BUSY);
    rio_esc_yge_refusal(&y, 0u);
    CHECK_EQ(y.answer_id, 8u);
    rio_esc_yge_refusal(NULL, 9u);
}

/* The claim is out before the OPEN's first exchange blocks the pass: an
 * ARM judged on the control task during that exchange sees the hold.
 * Idle, the claim reads no hold; after CLOSE none again. */
TEST_CASE(the_claim_is_published_before_the_first_exchange)
{
    fresh_esc();
    rio_esc_on_claim(&tr_p, tr_on_claim, NULL);
    tr_link_up();
    settle();
    CHECK(!tr_claim);
    memset(&g_cmd, 0, sizeof g_cmd);
    g_cmd.h.kind = (uint8_t)PROG_CMD_OPEN;
    g_cmd.h.id = ++g_id;
    g_cmd.target = (uint16_t)(ESC_PROG_TARGET_NODE | tr_in.esc_k);
    rio_esc_esc_cmd(&tr_p, &tr_r, &tr_in, &g_cmd);
    CHECK_EQ(tr_p.esc_answer, PAGE_REQ_START_OK);
    tr_claim_at_job = -1;
    tr_watch = true;
    tr_pass();
    CHECK_EQ(tr_claim_at_job, 1);
    CHECK(tr_claim);
    CHECK_EQ(outcome().kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(command(PROG_CMD_CLOSE), PAGE_REQ_START_OK);
    CHECK_EQ(outcome().kind, PAGE_REQ_OUT_DONE);
    tr_pass();
    tr_pass();
    CHECK(!tr_claim);
    rio_esc_on_claim(NULL, tr_on_claim, NULL);
}

/* An OPEN and an ENTER asked before an error of the panel, or an OFF of a
 * supply asked there, are answered ERROR, and an OPEN on its way to the
 * node's page when it comes is dropped; a CLOSE goes. */
TEST_CASE(a_esc_start_asked_before_an_error_or_an_off_is_refused)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        fresh_esc();
        tr_in.errors = 0u;
        tr_in.offs = 0u;
        tr_link_up();
        CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_OK);
        ++*(k == 0u ? &tr_in.errors : &tr_in.offs);
        CHECK_EQ(outcome().kind, PAGE_REQ_OUT_DROPPED);
        CHECK_EQ(command(PROG_CMD_OPEN), PAGE_REQ_START_ERROR);
        CHECK_EQ(command(PROG_CMD_ENTER), PAGE_REQ_START_ERROR);
        tr_passes(100u);
        CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
        CHECK_EQ(command(PROG_CMD_CLOSE), PAGE_REQ_START_OK);
    }
}

int main(void)
{
    RUN(a_esc_start_asked_before_an_error_or_an_off_is_refused);
    RUN(the_target_is_the_throttle_slot_or_the_dshot_port);
    RUN(an_open_is_judged_reason_by_reason_and_sends_nothing);
    RUN(an_open_needs_a_snapshot_younger_than_2500ms);
    RUN(a_session_reads_and_writes_through_the_tunnel);
    RUN(a_tunnel_timeout_in_a_session_is_an_error_and_the_stop_cuts_the_wire);
    RUN(the_nodes_own_all_off_cuts_the_wire_when_the_tunnel_is_gone);
    RUN(the_link_lost_in_a_session_is_one_error_unless_stopped);
    RUN(torn_is_reported_as_locally);
    RUN(a_pin_not_given_back_is_counted_with_its_node_port);
    RUN(no_node_port_no_traffic);
    RUN(one_session_on_the_node_at_a_time);
    RUN(a_session_runs_across_the_clock_wrap);
    RUN(busy_abort_feed_and_null);
    RUN(an_esc_session_on_the_node_does_not_route_the_servo_programmers);
    RUN(a_command_the_queue_lost_is_answered_busy);
    RUN(the_claim_is_published_before_the_first_exchange);
    return test_summary("rio_esc");
}
