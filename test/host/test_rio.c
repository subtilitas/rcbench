/**
 * @file
 * @brief The remote IOmcu context (shared/ui/node_link/rio.c): the snapshot of
 *         the servo node's IOmcu through the page tunnel, requests in session
 *         and snapshot mode, which ends count as errors, and the link's end.
 *
 * The tunnel is a model that runs each frame on a link_dev as the node runs it
 * on its UART, stops at a NACK, and can end a job with any srv_tun status.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_can.h"
#include "link_dev.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "link_pages_prog.h"
#include "rio.h"
#include "../../shared/ui/node_link/rio_test.h"

#include <stdint.h>
#include <string.h>

static rio_t      g_r;
static link_dev_t g_dev;
static uint32_t   g_now;
static uint16_t   g_id[LINK_ID_COUNT];
static uint16_t   g_regs[LINK_MAX_REGS];
static uint16_t   g_out[LINK_MAX_REGS];
static unsigned   g_runs;        /* jobs the tunnel took */
static unsigned   g_frames;      /* frames it ran */
static uint8_t    g_pages[64];   /* the page of each job's first frame */
static int        g_end;         /* a status to end the next job with, -1 none */
static int        g_end_after;   /* frames answered before it */
static bool       g_end_all;     /* every job, not only the next */
static uint32_t   g_cost;        /* ms a job takes */

static void id_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_id[off], (size_t)n * sizeof(out[0]));
}

static void regs_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_regs[off], (size_t)n * sizeof(out[0]));
}

static void out_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_out[off], (size_t)n * sizeof(out[0]));
}

static uint8_t out_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    if (in[0] == 0xDEADu) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    memcpy(&g_out[off], in, (size_t)n * sizeof(in[0]));
    return 0u;
}

static const link_page_t k_pages[] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, id_read, NULL },
    { LINK_PAGE_CATALOGUE, LINK_CAT_COUNT, regs_read, NULL },
    { LINK_PAGE_OUTPUTS, LINK_OS_COUNT, out_read, out_write },
    { LINK_PAGE_CHAN_CFG, LINK_CC_COUNT, regs_read, NULL },
    { LINK_PAGE_OUTPUTS_HI, LINK_OS_COUNT, regs_read, NULL },
    { LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT, regs_read, NULL },
    { LINK_PAGE_PROG, LINK_PG_REGS, regs_read, NULL },
};

/* The node: each frame on the IOmcu in order, to the first NACK. */
static uint8_t tun_run(void *ctx, const rcnode_tun_frame_t *f, uint16_t n,
                       rcnode_tun_frame_t *ans, uint16_t *got)
{
    (void)ctx;
    *got = 0u;
    link_can_frame_t cf;
    link_msg_t req;
    memset(&cf, 0, sizeof cf);
    cf.id = f[0].id;
    cf.dlc = f[0].dlc;
    memcpy(cf.data, f[0].data, sizeof cf.data);
    if (g_runs < sizeof g_pages && link_can_decode(&cf, &req)) {
        g_pages[g_runs] = req.page;
    }
    ++g_runs;
    g_now += g_cost;
    for (uint16_t i = 0u; i < n; ++i) {
        if (g_end >= 0 && (int)i >= g_end_after) {
            const uint8_t st = (uint8_t)g_end;
            if (!g_end_all) {
                g_end = -1;
            }
            return st;
        }
        memset(&cf, 0, sizeof cf);
        cf.id = f[i].id;
        cf.dlc = f[i].dlc;
        memcpy(cf.data, f[i].data, sizeof cf.data);
        link_msg_t a;
        link_can_frame_t out;
        if (!link_can_decode(&cf, &req)
            || !link_dev_dispatch(&g_dev, &req, &a, g_now)
            || link_can_encode(&a, &out, 1u) != 1u) {
            return SRV_TUN_NO_ANSWER;
        }
        ++g_frames;
        memset(&ans[i], 0, sizeof ans[i]);
        ans[i].id = out.id;
        ans[i].dlc = out.dlc;
        memcpy(ans[i].data, out.data, sizeof ans[i].data);
        ++*got;
        if (a.op == LINK_OP_NACK) {
            break;
        }
    }
    return SRV_TUN_DONE;
}

static uint32_t tun_now(void *ctx)
{
    (void)ctx;
    return g_now;
}

static void fresh(uint16_t minor)
{
    g_now = 10000u;
    memset(g_id, 0, sizeof g_id);
    g_id[LINK_ID_PROTOCOL_MAJOR] = 4u;
    g_id[LINK_ID_PROTOCOL_MINOR] = minor;
    g_id[LINK_ID_HARDWARE] = 4u;
    for (unsigned i = 0u; i < LINK_MAX_REGS; ++i) {
        g_regs[i] = (uint16_t)(300u + i);
        g_out[i] = (uint16_t)(600u + i);
    }
    link_dev_init(&g_dev, k_pages, (uint8_t)(sizeof k_pages / sizeof k_pages[0]),
                  NULL, g_now);
    g_runs = 0u;
    g_frames = 0u;
    g_end = -1;
    g_end_after = 0;
    g_end_all = false;
    g_cost = 60u;
    const rio_tunnel_t t = { tun_run, tun_now, NULL };
    rio_init(&g_r, &t);
    rio_link(&g_r, true, 1u);
}

/* Steps until nothing is left to do now. */
static void settle(void)
{
    for (int i = 0; i < 32 && rio_step(&g_r, g_now); ++i) {
    }
}

static rio_res_t g_res;
static unsigned  g_dones;
static void *    g_ctx_seen;

static void on_done(void *ctx, const rio_req_t *req, const rio_res_t *res)
{
    (void)req;
    g_res = *res;
    ++g_dones;
    g_ctx_seen = ctx;
}

static rio_req_t write_req(uint8_t mode, uint16_t first)
{
    rio_req_t q;
    memset(&q, 0, sizeof q);
    q.n = 1u;
    q.mode = mode;
    q.done = on_done;
    q.ctx = &g_res;
    q.op[0].write = true;
    q.op[0].page = LINK_PAGE_OUTPUTS;
    q.op[0].count = 9u;
    for (unsigned i = 0u; i < 9u; ++i) {
        q.op[0].regs[i] = (uint16_t)(first + i);
    }
    return q;
}

TEST_CASE(a_snapshot_pass_reads_every_page_once_a_second)
{
    fresh(46u);
    settle();
    const rio_snap_t *s = &g_r.snap;
    CHECK(s->complete);
    CHECK(s->have_id && s->have_cat && s->have_out && s->have_cfg
          && s->have_prog);
    CHECK_EQ(s->status, SRV_TUN_DONE);
    /* The pass started at the clock of its first read. */
    CHECK_EQ(s->from_ms, 10000u);
    CHECK(s->at_ms > s->from_ms);
    CHECK_EQ(s->id[LINK_ID_PROTOCOL_MINOR], 46u);
    CHECK_EQ(s->out[8], 608u);
    CHECK_EQ(s->out[LINK_OS_COUNT + 1u], 301u);     /* OUTPUTS_HI from 4.41 */
    CHECK_EQ(s->prog[LINK_PG_REGS - 1u], 300u + LINK_PG_REGS - 1u);
    CHECK_EQ(g_runs, 7u);   /* ID, CAT, OUT, CFG, OUT_HI, CFG_HI, PROG */
    CHECK_EQ(g_pages[1], LINK_PAGE_CATALOGUE);
    CHECK(rio_snap_fresh(s, g_now));
    CHECK_EQ(rio_errors(&g_r), 0u);
    /* The next pass at 1000ms, without CATALOGUE. */
    const uint32_t start = g_r.pass_ms;
    g_now = start + 999u;
    CHECK(!rio_step(&g_r, g_now));
    g_now = start + 1000u;
    settle();
    CHECK_EQ(g_runs, 13u);
    for (unsigned i = 7u; i < 13u; ++i) {
        CHECK(g_pages[i] != LINK_PAGE_CATALOGUE);
    }
    /* Stale 2500ms after the last pass that completed. */
    const uint32_t at = s->at_ms;
    CHECK(rio_snap_fresh(s, at + 2499u));
    CHECK(!rio_snap_fresh(s, at + 2500u));
    CHECK(!rio_snap_fresh(NULL, at));
}

TEST_CASE(an_older_iomcu_has_no_hi_pages_and_a_new_identity_reads_its_pins)
{
    fresh(40u);
    settle();
    CHECK_EQ(g_runs, 5u);   /* ID, CAT, OUT, CFG, PROG */
    CHECK_EQ(g_r.snap.id_gen, 0u);
    /* Another IOmcu: IDENTITY changes, CATALOGUE again. */
    g_id[LINK_ID_HARDWARE] = 3u;
    g_now = g_r.pass_ms + RIO_SNAP_MS;
    settle();
    CHECK_EQ(g_r.snap.id_gen, 1u);
    CHECK_EQ(g_pages[6], LINK_PAGE_CATALOGUE);
    CHECK(g_r.snap.have_cat);
}

TEST_CASE(a_snapshot_timeout_counts_no_error)
{
    static const uint8_t ends[] = { SRV_TUN_TIMEOUT, SRV_TUN_NO_ANSWER,
                                    SRV_TUN_LINK_END, SRV_TUN_BUSY,
                                    SRV_TUN_CLOSED, SRV_TUN_DROPPED };
    for (size_t k = 0u; k < sizeof ends; ++k) {
        fresh(46u);
        settle();
        CHECK(g_r.snap.complete);
        g_end = ends[k];
        g_now = g_r.pass_ms + RIO_SNAP_MS;
        settle();
        CHECK_EQ(rio_errors(&g_r), 0u);
        CHECK_EQ(g_r.snap.status, ends[k]);
        CHECK(g_r.snap.have_out);          /* what it read stays */
        /* Every pass failing: stale at 2500ms, still no error. */
        g_end = ends[k];
        g_end_all = true;
        for (int i = 0; i < 3; ++i) {
            g_now = g_r.pass_ms + RIO_SNAP_MS;
            settle();
        }
        CHECK(!rio_snap_fresh(&g_r.snap, g_now));
        CHECK_EQ(rio_errors(&g_r), 0u);
    }
}

TEST_CASE(a_session_timeout_is_an_error_and_dropped_is_not_sent_again)
{
    static const struct { uint8_t st; bool err; } k[] = {
        { SRV_TUN_TIMEOUT, true },  { SRV_TUN_NO_ANSWER, true },
        { SRV_TUN_LINK_END, true }, { SRV_TUN_BUSY, true },
        { SRV_TUN_DROPPED, false }, { SRV_TUN_CLOSED, false },
        { SRV_TUN_REFUSED, false }, { SRV_TUN_NOT_SENT, false },
        { SRV_TUN_NONE, false },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        fresh(46u);
        settle();
        const unsigned runs = g_runs;
        g_dones = 0u;
        g_end = k[i].st;
        rio_req_t q = write_req(RIO_SESSION, 50u);
        CHECK(rio_submit(&g_r, &q));
        CHECK(rio_step(&g_r, g_now));
        CHECK_EQ(g_dones, 1u);
        CHECK_EQ(g_res.status, k[i].st);
        CHECK_EQ(g_res.done, 0u);
        CHECK_EQ(g_res.error, k[i].err);
        CHECK_EQ(rio_errors(&g_r), k[i].err ? 1u : 0u);
        CHECK_EQ(g_runs, runs + 1u);       /* one job: nothing sent again */
        CHECK(g_ctx_seen == &g_res);
        /* The same end in snapshot mode: no error. */
        g_end = k[i].st;
        q.mode = RIO_SNAPSHOT;
        CHECK(rio_submit(&g_r, &q));
        CHECK(rio_step(&g_r, g_now));
        CHECK(!g_res.error);
        CHECK_EQ(rio_errors(&g_r), k[i].err ? 1u : 0u);
        CHECK_EQ(rio_is_error(RIO_SESSION, k[i].st), k[i].err);
        CHECK(!rio_is_error(RIO_SNAPSHOT, k[i].st));
    }
}

TEST_CASE(requests_run_in_order_to_a_nack_and_sessions_go_first)
{
    fresh(46u);
    settle();
    g_dones = 0u;
    rio_req_t snap = write_req(RIO_SNAPSHOT, 10u);
    snap.op[0].write = false;
    snap.op[0].count = 32u;
    rio_req_t s1 = write_req(RIO_SESSION, 100u);
    rio_req_t s2 = write_req(RIO_SESSION, 200u);
    s2.n = 3u;
    s2.op[1] = s2.op[0];
    s2.op[1].regs[0] = 0xDEADu;   /* refused */
    s2.op[2] = s2.op[0];
    CHECK(rio_submit(&g_r, &snap));
    CHECK(rio_submit(&g_r, &s1));
    CHECK(rio_submit(&g_r, &s2));
    CHECK_EQ(g_r.q[0].op[0].regs[0], 100u);
    CHECK_EQ(g_r.q[1].op[0].regs[0], 200u);
    CHECK_EQ(g_r.q[2].mode, RIO_SNAPSHOT);
    CHECK(rio_step(&g_r, g_now));
    CHECK_EQ(g_res.status, SRV_TUN_DONE);
    CHECK_EQ(g_res.done, 1u);
    CHECK_EQ(g_res.reply[0].op, LINK_OP_ACK);
    CHECK_EQ(g_out[8], 108u);
    CHECK(rio_step(&g_r, g_now));
    CHECK_EQ(g_res.done, 2u);              /* the second op refused */
    CHECK_EQ(g_res.reply[1].op, LINK_OP_NACK);
    CHECK_EQ(g_res.status, SRV_TUN_DONE);
    CHECK(rio_step(&g_r, g_now));
    CHECK_EQ(g_res.reply[0].op, LINK_OP_DATA);
    CHECK_EQ(g_res.reply[0].count, 32u);
    CHECK_EQ(g_res.reply[0].regs[8], 208u);
    CHECK_EQ(g_dones, 3u);
    CHECK_EQ(rio_errors(&g_r), 0u);
    /* A full queue and bad requests are refused. */
    for (unsigned i = 0u; i < RIO_Q_MAX; ++i) {
        CHECK(rio_submit(&g_r, &s1));
    }
    CHECK(!rio_submit(&g_r, &s1));
    fresh(46u);
    rio_req_t bad = write_req(RIO_SESSION, 1u);
    bad.n = 0u;
    CHECK(!rio_submit(&g_r, &bad));
    bad.n = RIO_OPS_MAX + 1u;
    CHECK(!rio_submit(&g_r, &bad));
    bad = write_req(RIO_SESSION, 1u);
    bad.op[0].offset = 30u;
    CHECK(!rio_submit(&g_r, &bad));
    bad = write_req(2u, 1u);
    CHECK(!rio_submit(&g_r, &bad));
    CHECK(!rio_submit(NULL, &bad));
    /* rio_req_ok() at the edges, the check a panel submission makes. */
    CHECK(!rio_req_ok(&bad));                 /* mode 2 */
    CHECK(!rio_req_ok(NULL));
    rio_req_t edge = write_req(RIO_SESSION, 1u);
    CHECK(rio_req_ok(&edge));
    edge.op[0].offset = 23u;                  /* 23 + 9 = 32: the last */
    CHECK(rio_req_ok(&edge));
    edge.op[0].offset = 24u;
    CHECK(!rio_req_ok(&edge));
    edge = write_req(RIO_SESSION, 1u);
    edge.op[0].count = 0u;
    CHECK(!rio_req_ok(&edge));
    edge.op[0].count = LINK_MAX_REGS;
    CHECK(rio_req_ok(&edge));
    edge.n = 2u;                              /* the second op empty */
    CHECK(!rio_req_ok(&edge));
    edge.n = RIO_OPS_MAX;
    for (unsigned i = 0u; i < RIO_OPS_MAX; ++i) {
        edge.op[i] = edge.op[0];
    }
    CHECK(rio_req_ok(&edge));
}

TEST_CASE(the_link_end_fails_what_waits_and_clears_the_snapshot)
{
    fresh(46u);
    settle();
    CHECK(g_r.snap.complete);
    g_dones = 0u;
    rio_req_t q = write_req(RIO_SESSION, 1u);
    CHECK(rio_submit(&g_r, &q));
    CHECK(rio_submit(&g_r, &q));
    rio_link(&g_r, false, 1u);
    CHECK_EQ(g_dones, 2u);
    CHECK_EQ(g_res.status, SRV_TUN_NOT_SENT);
    CHECK(!g_r.snap.complete);
    CHECK(!g_r.snap.have_id);
    CHECK_EQ(rio_errors(&g_r), 0u);
    CHECK(!rio_step(&g_r, g_now));
    /* A request while down: not sent. */
    CHECK(rio_submit(&g_r, &q));
    rio_link(&g_r, false, 1u);
    CHECK_EQ(g_dones, 3u);
    /* A new link: a new snapshot of its own generation. */
    rio_link(&g_r, true, 2u);
    settle();
    CHECK(g_r.snap.complete);
    CHECK_EQ(g_r.snap.gen, 2u);
    /* The link lost in the middle of a session job: an error. */
    g_end = SRV_TUN_LINK_END;
    g_end_after = 1;
    CHECK(rio_submit(&g_r, &q));
    CHECK(rio_step(&g_r, g_now));
    CHECK_EQ(g_res.status, SRV_TUN_LINK_END);
    CHECK_EQ(rio_errors(&g_r), 1u);
    /* A generation change while up clears it too. */
    rio_link(&g_r, true, 3u);
    CHECK(!g_r.snap.complete);
    CHECK_EQ(g_r.snap.gen, 3u);
}

TEST_CASE(a_held_session_pauses_the_snapshot_and_its_link_code_counts)
{
    fresh(46u);
    settle();
    CHECK(!rio_held(&g_r));
    rio_hold(&g_r, true);
    CHECK(rio_held(&g_r));
    CHECK(!rio_held(NULL));
    const unsigned runs = g_runs;
    g_now += 5000u;
    CHECK(!rio_step(&g_r, g_now));
    CHECK_EQ(g_runs, runs);
    /* Link code on rio's host and port: one job a call. */
    uint16_t v[32];
    for (unsigned i = 0u; i < 32u; ++i) {
        v[i] = (uint16_t)(900u + i);
    }
    link_msg_t m;
    CHECK(link_write_acked(rio_host(&g_r), rio_port(&g_r), LINK_PAGE_OUTPUTS,
                           0u, 32u, v, &m));
    CHECK_EQ(m.op, LINK_OP_ACK);
    CHECK_EQ(g_runs, runs + 1u);
    CHECK_EQ(g_out[31], 931u);
    CHECK_EQ(rio_last(&g_r), SRV_TUN_DONE);
    /* A timeout under the session: false, an error. */
    g_end = SRV_TUN_TIMEOUT;
    CHECK(!link_read_split(rio_host(&g_r), rio_port(&g_r), LINK_PAGE_OUTPUTS,
                           0u, 32u, &m));
    CHECK_EQ(rio_last(&g_r), SRV_TUN_TIMEOUT);
    CHECK_EQ(rio_errors(&g_r), 1u);
    CHECK(!link_host_pending(rio_host(&g_r)));
    /* Let go: the snapshot comes again. */
    rio_hold(&g_r, false);
    CHECK(rio_step(&g_r, g_now));
}

TEST_CASE(frames_packed_by_a_session_go_as_one_job)
{
    fresh(46u);
    rcnode_tun_frame_t f[20];
    rcnode_tun_frame_t a[20];
    memset(f, 0, sizeof f);
    for (unsigned i = 0u; i < 20u; ++i) {
        link_msg_t q;
        memset(&q, 0, sizeof q);
        q.op = LINK_OP_READ;
        q.page = LINK_PAGE_CHAN_CFG;
        q.offset = (uint8_t)(i % 8u * 4u);
        q.count = 4u;
        link_can_frame_t cf;
        CHECK_EQ(link_can_encode(&q, &cf, 1u), 1u);
        f[i].id = cf.id;
        f[i].dlc = cf.dlc;
    }
    uint16_t got = 0u;
    rio_hold(&g_r, true);
    CHECK_EQ(rio_frames(&g_r, f, 20u, a, &got), SRV_TUN_DONE);
    CHECK_EQ(got, 20u);
    CHECK_EQ(g_runs, 1u);
    CHECK_EQ(rio_frames(&g_r, f, 0u, a, &got), SRV_TUN_NOT_SENT);
    CHECK_EQ(rio_frames(NULL, f, 1u, a, &got), SRV_TUN_NOT_SENT);
    CHECK_EQ(got, 0u);
    g_end = SRV_TUN_TIMEOUT;
    CHECK_EQ(rio_frames(&g_r, f, 2u, a, &got), SRV_TUN_TIMEOUT);
    CHECK_EQ(rio_errors(&g_r), 1u);
    rio_link(&g_r, false, 1u);
    CHECK_EQ(rio_frames(&g_r, f, 1u, a, &got), SRV_TUN_NOT_SENT);
    CHECK_EQ(rio_errors(&g_r), 1u);
    /* NULL safety. */
    rio_init(NULL, NULL);
    rio_link(NULL, true, 1u);
    rio_hold(NULL, true);
    CHECK(!rio_step(NULL, 0u));
    CHECK(rio_host(NULL) == NULL);
    CHECK(rio_port(NULL) == NULL);
    CHECK_EQ(rio_last(NULL), SRV_TUN_NOT_SENT);
    CHECK_EQ(rio_errors(NULL), 0u);
    /* No tunnel: every job NOT SENT. */
    rio_t r;
    rio_init(&r, NULL);
    rio_link(&r, true, 1u);
    CHECK(rio_step(&r, 0u));
    CHECK_EQ(r.snap.status, SRV_TUN_NOT_SENT);
}

int main(void)
{
    RUN(a_snapshot_pass_reads_every_page_once_a_second);
    RUN(an_older_iomcu_has_no_hi_pages_and_a_new_identity_reads_its_pins);
    RUN(a_snapshot_timeout_counts_no_error);
    RUN(a_session_timeout_is_an_error_and_dropped_is_not_sent_again);
    RUN(requests_run_in_order_to_a_nack_and_sessions_go_first);
    RUN(the_link_end_fails_what_waits_and_clears_the_snapshot);
    RUN(a_held_session_pauses_the_snapshot_and_its_link_code_counts);
    RUN(frames_packed_by_a_session_go_as_one_job);
    return test_summary("rio");
}
