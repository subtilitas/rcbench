/**
 * @file
 * @brief The bench the rio_prog suites run on: the servo programmers' node half
 *         (shared/ui/node_link/rio_prog.c) over the remote IOmcu context
 *         (shared/ui/node_link/rio.c), whose tunnel is a model that runs each
 *         frame on the node IOmcu's link dispatch (shared/link/link_dev.c) as
 *         the node runs it on its UART: in order, to the first NACK, each job
 *         costing g_cost ms of the far end's clock.
 *
 * A job can be ended with any srv_tun status, once or for every job, after a
 * number of frames answered.
 *
 *
 * The node's IOmcu: IDENTITY (board 4, this build's minor), PROG with four
 * ports whose PINs the case sets, and the suite's wire page (KST or
 * HITEC).  The suite defines rig_far_ms(), one ms of its wire page and
 * servo model that moves g_ms, and rig_wire_page, the page's entry.
 *
 * One pass of the `rio` task (rig_pass()): the link's state, the module's
 * pass, one step of the context, the publication; then RIO's 10ms poll on
 * the far end.
 *
 * For test_rio_prog.c and test_rio_prog_hitec.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "link_can.h"
#include "link_dev.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "out_bind.h"
#include "port_ref.h"
#include "rio.h"
#include "rio_prog.h"

/** One ms of the far end; moves g_ms.  The suite's. */
static void rig_far_ms(void);

static link_dev_t     g_rdev;
static rio_t          g_r;
static rio_prog_t     g_rp;
static rio_prog_in_t  g_in;
static rio_prog_pub_t g_pub;
static bool           g_up;          /* the tunnel stands */
static uint32_t       g_gen;         /* its link's generation */
static uint16_t       g_rid[LINK_ID_COUNT];
static uint16_t       g_rprog[LINK_PG_REGS];
static unsigned       g_jobs;        /* jobs the tunnel took */
static unsigned       g_jframes;     /* frames it ran */
static unsigned       g_wire_jobs;   /* jobs whose first frame is the wire page */
static unsigned       g_most;        /* most frames of one job */
static int            g_end;         /* a status to end the next job with, -1 none */
static int            g_end_after;   /* frames answered before it */
static bool           g_end_all;     /* every job, not only the next */
static uint32_t       g_cost;        /* ms a job takes */
static bool           g_claim;       /* the last claim the pass published */
static bool           g_watch;       /* note the claim at the next job */
static int            g_claim_at_job; /* it then: 1 held, 0 not, -1 none */

/* The pass's claim (rio_prog_claim_fn). */
static inline void rig_claim(void *ctx, bool held)
{
    (void)ctx;
    g_claim = held;
}

static void rid_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_rid[off], (size_t)n * sizeof(out[0]));
}

static void rprog_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_rprog[off], (size_t)n * sizeof(out[0]));
}

/* The wire page, set by the suite before rig_fresh(). */
static link_page_t g_rpages[3] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, rid_read, NULL },
    { LINK_PAGE_PROG, LINK_PG_REGS, rprog_read, NULL },
    { 0u, 0u, NULL, NULL },
};

/* The far end for @p ms ms. */
static void rig_far(uint32_t ms)
{
    for (uint32_t i = 0u; i < ms; ++i) {
        rig_far_ms();
    }
}

/* The node: each frame on the IOmcu in order, to the first NACK. */
static uint8_t rig_tun(void *ctx, const rcnode_tun_frame_t *f, uint16_t n,
                       rcnode_tun_frame_t *ans, uint16_t *got)
{
    (void)ctx;
    *got = 0u;
    if (g_watch) {
        g_claim_at_job = g_claim ? 1 : 0;
        g_watch = false;
    }
    ++g_jobs;
    if (n > g_most) {
        g_most = n;
    }
    rig_far(g_cost);
    for (uint16_t i = 0u; i < n; ++i) {
        if (g_end >= 0 && (int)i >= g_end_after) {
            const uint8_t st = (uint8_t)g_end;
            if (!g_end_all) {
                g_end = -1;
            }
            return st;
        }
        link_can_frame_t cf;
        link_msg_t req;
        memset(&cf, 0, sizeof cf);
        cf.id = f[i].id;
        cf.dlc = f[i].dlc;
        memcpy(cf.data, f[i].data, sizeof cf.data);
        if (!link_can_decode(&cf, &req)) {
            return SRV_TUN_NO_ANSWER;
        }
        if (i == 0u && req.page == g_rpages[2].page) {
            ++g_wire_jobs;
        }
        link_msg_t a;
        link_can_frame_t out;
        if (!link_dev_dispatch(&g_rdev, &req, &a, g_ms)
            || link_can_encode(&a, &out, 1u) != 1u) {
            return SRV_TUN_NO_ANSWER;
        }
        ++g_jframes;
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

static uint32_t rig_now(void *ctx)
{
    (void)ctx;
    return g_ms;
}

/* PROG port @p port on node port S @p k (board 4), 0 none. */
static void rig_pin(uint8_t port, unsigned k)
{
    g_rprog[LINK_PG_REG(port, LINK_PG_PIN)] =
        k == 0u ? (uint16_t)LINK_PG_PIN_NONE
                : (uint16_t)port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
}

/* A fresh rig at @p t0: the tunnel down, PROG port 0 on S3, port 2 on S9,
 * the target S3, the node SAFE, no stop. */
static void rig_fresh(uint32_t t0)
{
    g_ms = t0;
    memset(g_rid, 0, sizeof g_rid);
    g_rid[LINK_ID_PROTOCOL_MAJOR] = 4u;
    g_rid[LINK_ID_PROTOCOL_MINOR] = LINK_PROTOCOL_MINOR;
    g_rid[LINK_ID_HARDWARE] = 4u;
    memset(g_rprog, 0, sizeof g_rprog);
    g_rprog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (uint8_t port = 0u; port < LINK_PG_PORTS_MAX; ++port) {
        rig_pin(port, 0u);
        g_rprog[LINK_PG_FUNC(port)] = LINK_PG_FN_NONE;
    }
    rig_pin(0u, 3u);
    rig_pin(2u, 9u);
    link_dev_init(&g_rdev, g_rpages, 3u, NULL, g_ms);
    const rio_tunnel_t t = { rig_tun, rig_now, NULL };
    rio_init(&g_r, &t);
    rio_prog_init(&g_rp);
    memset(&g_in, 0, sizeof g_in);
    g_in.k = 3u;
    g_in.board = (uint8_t)OUTBIND_BOARD_RSN9;
    memset(&g_pub, 0, sizeof g_pub);
    g_up = false;
    g_gen = 0u;
    g_jobs = 0u;
    g_jframes = 0u;
    g_wire_jobs = 0u;
    g_most = 0u;
    g_end = -1;
    g_end_after = 0;
    g_end_all = false;
    g_cost = 40u;
}

/* One pass of the `rio` task, then its 10ms poll. */
static void rig_pass(void)
{
    rio_link(&g_r, g_up, g_gen);
    g_in.now = g_ms;
    rio_prog_pass(&g_rp, &g_r, &g_in);
    (void)rio_step(&g_r, g_ms);
    g_in.now = g_ms;
    rio_prog_publish(&g_rp, &g_r, &g_in, &g_pub);
    rig_far(10u);
}

static void rig_passes(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        rig_pass();
    }
}

/* The tunnel up on a new link, and passes until a snapshot completed and
 * both modules came up. */
static void rig_up(void)
{
    g_up = true;
    ++g_gen;
    for (unsigned i = 0u; i < 200u
         && !(rio_snap_fresh(&g_r.snap, g_ms) && g_rp.came); ++i) {
        rig_pass();
    }
    CHECK(rio_snap_fresh(&g_r.snap, g_ms));
    CHECK(g_rp.came);
}
