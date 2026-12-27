/**
 * @file
 * @brief The bench the rio_esc suites run on: the ESC programmers' node half
 *         (shared/ui/node_link/rio_esc.c) over the remote IOmcu context
 *         (shared/ui/node_link/rio.c), whose tunnel is a model that runs each
 *         frame on the node IOmcu's link dispatch (shared/link/link_dev.c) as
 *         the node runs it on its UART: in order, to the first NACK, each job
 *         costing tr_cost ms of the far end's clock.
 *
 * A job can be ended with any srv_tun status, once or for every job, after a
 * number of frames answered.
 *
 *
 * The node's IOmcu: IDENTITY (board 4, this build's minor), PROG with four
 * ports, OUTPUTS(_HI) and CHAN_CFG(_HI) as the case sets them, and the
 * suite's two wire pages (ESC_WIRE and ESC_DATA, or YGE_PROG and
 * YGE_DATA).  The suite defines tr_far_ms(), one ms of its pages and ESC
 * model that moves tr_ms.
 *
 * One pass of the `rio` task (tr_pass()): the link's state, the module's
 * pass, one step of the context, the publication; then RIO's 10ms poll on
 * the far end.
 *
 * For test_rio_esc.c and test_rio_esc_yge.c.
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
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "out_bind.h"
#include "port_ref.h"
#include "rio.h"
#include "rio_esc.h"

/** One ms of the far end; moves tr_ms.  The suite's. */
static void tr_far_ms(void);

static uint32_t       tr_ms;
static link_dev_t     tr_dev;
static rio_t          tr_r;
static rio_esc_t      tr_p;
static rio_esc_in_t   tr_in;
static rio_esc_pub_t  tr_pub;
static bool           tr_up;         /* the tunnel stands */
static uint32_t       tr_gen;        /* its link's generation */
static uint16_t       tr_id[LINK_ID_COUNT];
static uint16_t       tr_prog[LINK_PG_REGS];
static uint16_t       tr_out[LINK_OS_ALL];
static uint16_t       tr_cfg[LINK_CC_ALL];
static unsigned       tr_jobs;       /* jobs the tunnel took */
static unsigned       tr_wire_jobs;  /* jobs whose first frame is a wire page */
static int            tr_end;        /* a status to end the next job with, -1 none */
static int            tr_end_after;  /* frames answered before it */
static bool           tr_end_all;    /* every job, not only the next */
static uint32_t       tr_cost;       /* ms a job takes */
static bool           tr_claim;      /* the last claim the pass published */
static bool           tr_watch;      /* note the claim at the next job */
static int            tr_claim_at_job; /* it then: 1 held, 0 not, -1 none */

/* The pass's claim (rio_prog_claim_fn). */
static inline void tr_on_claim(void *ctx, bool held)
{
    (void)ctx;
    tr_claim = held;
}

static void tr_rd(const uint16_t *src, uint8_t off, uint8_t n, uint16_t *out)
{
    memcpy(out, &src[off], (size_t)n * sizeof(out[0]));
}

static void tr_id_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    tr_rd(tr_id, off, n, out);
}

static void tr_prog_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    tr_rd(tr_prog, off, n, out);
}

static void tr_out_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    tr_rd(tr_out, off, n, out);
}

static void tr_out_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    tr_rd(&tr_out[LINK_OS_COUNT], off, n, out);
}

static void tr_cfg_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    tr_rd(tr_cfg, off, n, out);
}

static void tr_cfg_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    tr_rd(&tr_cfg[LINK_CC_COUNT], off, n, out);
}

/* The wire pages [6] and [7], set by the suite before tr_fresh(). */
static link_page_t tr_pages[8] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, tr_id_read, NULL },
    { LINK_PAGE_PROG, LINK_PG_REGS, tr_prog_read, NULL },
    { LINK_PAGE_OUTPUTS, LINK_OS_COUNT, tr_out_read, NULL },
    { LINK_PAGE_OUTPUTS_HI, LINK_OS_COUNT, tr_out_hi_read, NULL },
    { LINK_PAGE_CHAN_CFG, LINK_CC_COUNT, tr_cfg_read, NULL },
    { LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT, tr_cfg_hi_read, NULL },
    { 0u, 0u, NULL, NULL },
    { 0u, 0u, NULL, NULL },
};

/* The far end for @p ms ms. */
static void tr_far(uint32_t ms)
{
    for (uint32_t i = 0u; i < ms; ++i) {
        tr_far_ms();
    }
}

/* The node: each frame on the IOmcu in order, to the first NACK. */
static uint8_t tr_tun(void *ctx, const rcnode_tun_frame_t *f, uint16_t n,
                      rcnode_tun_frame_t *ans, uint16_t *got)
{
    (void)ctx;
    *got = 0u;
    if (tr_watch) {
        tr_claim_at_job = tr_claim ? 1 : 0;
        tr_watch = false;
    }
    ++tr_jobs;
    tr_far(tr_cost);
    for (uint16_t i = 0u; i < n; ++i) {
        if (tr_end >= 0 && (int)i >= tr_end_after) {
            const uint8_t st = (uint8_t)tr_end;
            if (!tr_end_all) {
                tr_end = -1;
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
        if (i == 0u && (req.page == tr_pages[6].page
                        || req.page == tr_pages[7].page)) {
            ++tr_wire_jobs;
        }
        link_msg_t a;
        link_can_frame_t out;
        if (!link_dev_dispatch(&tr_dev, &req, &a, tr_ms)
            || link_can_encode(&a, &out, 1u) != 1u) {
            return SRV_TUN_NO_ANSWER;
        }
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

static uint32_t tr_now(void *ctx)
{
    (void)ctx;
    return tr_ms;
}

/* PROG port @p port on node port S @p k (board 4), 0 none; @p dshot gives
 * it a DShot function. */
static void tr_pin(uint8_t port, unsigned k, bool dshot)
{
    tr_prog[LINK_PG_REG(port, LINK_PG_PIN)] =
        k == 0u ? (uint16_t)LINK_PG_PIN_NONE
                : (uint16_t)port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    tr_prog[LINK_PG_FUNC(port)] = dshot ? (uint16_t)LINK_PG_FN_DSHOT600
                                        : (uint16_t)LINK_PG_FN_NONE;
}

/* OUTPUTS slot @p sl on node port S @p k, its one channel @p ch with the
 * role @p role (LINK_CC_ROLE_THROTTLE or _SURFACE). */
static void tr_slot(unsigned sl, unsigned k, unsigned ch, uint16_t role)
{
    uint16_t *o = &tr_out[(size_t)sl * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = (uint16_t)LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    o[LINK_OS_RANGE] = (uint16_t)LINK_OS_RANGE_OF(ch, 1u);
    tr_cfg[(size_t)ch * LINK_CC_STRIDE + LINK_CC_ROLE] = role;
}

/* A fresh rig at @p t0: the tunnel down, no slot, no programming port's
 * pin, both pages on S3, the node SAFE, no stop. */
static void tr_fresh(uint32_t t0)
{
    tr_ms = t0;
    memset(tr_id, 0, sizeof tr_id);
    tr_id[LINK_ID_PROTOCOL_MAJOR] = 4u;
    tr_id[LINK_ID_PROTOCOL_MINOR] = LINK_PROTOCOL_MINOR;
    tr_id[LINK_ID_HARDWARE] = 4u;
    memset(tr_prog, 0, sizeof tr_prog);
    tr_prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (uint8_t port = 0u; port < LINK_PG_PORTS_MAX; ++port) {
        tr_pin(port, 0u, false);
    }
    memset(tr_out, 0, sizeof tr_out);
    for (unsigned sl = 0u; sl < LINK_OUT_SLOTS_ALL; ++sl) {
        tr_out[(size_t)sl * LINK_OS_STRIDE + LINK_OS_DRIVER] =
            (uint16_t)LINK_DRIVER_NONE;
    }
    for (unsigned c = 0u; c < LINK_OUT_CHANNELS_ALL; ++c) {
        tr_cfg[(size_t)c * LINK_CC_STRIDE + LINK_CC_ROLE] =
            (uint16_t)LINK_CC_ROLE_SURFACE;
    }
    link_dev_init(&tr_dev, tr_pages, 8u, NULL, tr_ms);
    const rio_tunnel_t t = { tr_tun, tr_now, NULL };
    rio_init(&tr_r, &t);
    rio_esc_init(&tr_p);
    memset(&tr_in, 0, sizeof tr_in);
    tr_in.esc_k = 3u;
    tr_in.yge_k = 3u;
    tr_in.board = (uint8_t)OUTBIND_BOARD_RSN9;
    memset(&tr_pub, 0, sizeof tr_pub);
    tr_up = false;
    tr_gen = 0u;
    tr_jobs = 0u;
    tr_wire_jobs = 0u;
    tr_end = -1;
    tr_end_after = 0;
    tr_end_all = false;
    tr_cost = 40u;
}

/* One pass of the `rio` task, then its 10ms poll. */
static void tr_pass(void)
{
    rio_link(&tr_r, tr_up, tr_gen);
    tr_in.now = tr_ms;
    rio_esc_pass(&tr_p, &tr_r, &tr_in);
    (void)rio_step(&tr_r, tr_ms);
    tr_in.now = tr_ms;
    rio_esc_publish(&tr_p, &tr_r, &tr_in, &tr_pub);
    tr_far(10u);
}

static void tr_passes(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        tr_pass();
    }
}

/* The tunnel up on a new link, and passes until a snapshot completed and
 * both modules came up. */
static void tr_link_up(void)
{
    tr_up = true;
    ++tr_gen;
    for (unsigned i = 0u; i < 300u
         && !(rio_snap_fresh(&tr_r.snap, tr_ms) && tr_p.came); ++i) {
        tr_pass();
    }
    CHECK(rio_snap_fresh(&tr_r.snap, tr_ms));
    CHECK(tr_p.came);
}
