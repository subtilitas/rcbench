/**
 * @file
 * @brief OUTPUTS' binding written to the servo node's IOmcu through the remote
 *         IOmcu context (shared/ui/node_link/rio_bind.c): the staged pages and
 *         their commit without a SERVO write, the cause read after a refusal,
 *         the tunnel ending mid-write as an error with nothing assumed, and
 *         every gate that sends nothing.
 *
 * The tunnel runs each frame on a link_dev as the node runs it on its UART and
 * refuses a SERVO write as the node's allow-list does.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "bind_link.h"
#include "link_can.h"
#include "link_dev.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "link_pages_prog.h"
#include "out_stage.h"
#include "outputs_pages.h"
#include "outputs_screen.h"
#include "rio_bind.h"

#include <stdint.h>
#include <string.h>

static rio_t      g_r;
static link_dev_t g_dev;
static uint32_t   g_now;
static uint16_t   g_id[LINK_ID_COUNT];
static uint16_t   g_zero[LINK_MAX_REGS];
static uint16_t   g_bcfg[LINK_MAX_REGS];
static uint16_t   g_bout[LINK_MAX_REGS];
static uint16_t   g_bcfg_hi[LINK_MAX_REGS];
static uint16_t   g_bout_hi[LINK_MAX_REGS];
static uint16_t   g_commit[LINK_BD_COUNT];
static unsigned   g_commits;     /* commits taken */
static bool       g_refuse;      /* the commit is refused */
static uint8_t    g_why;         /* BIND's WHY */
static unsigned   g_servo;       /* SERVO frames that reached the tunnel */
static unsigned   g_frames;      /* frames run on the IOmcu */
static int        g_end;         /* a status to end a job with, -1 none */
static unsigned   g_end_at;      /* the frame it ends at, counted from 0 */

static void id_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_id[off], (size_t)n * sizeof(out[0]));
}

static void zero_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_zero[off], (size_t)n * sizeof(out[0]));
}

/* One staged page: read and write over its array. */
#define STAGE(name, arr)                                                    \
    static void name##_read(void *ctx, uint8_t off, uint8_t n,              \
                            uint16_t *out)                                  \
    {                                                                       \
        (void)ctx;                                                          \
        memcpy(out, &(arr)[off], (size_t)n * sizeof(out[0]));               \
    }                                                                       \
    static uint8_t name##_write(void *ctx, uint8_t off, uint8_t n,          \
                                const uint16_t *in)                         \
    {                                                                       \
        (void)ctx;                                                          \
        memcpy(&(arr)[off], in, (size_t)n * sizeof(in[0]));                 \
        return 0u;                                                          \
    }
STAGE(bcfg, g_bcfg)
STAGE(bout, g_bout)
STAGE(bcfg_hi, g_bcfg_hi)
STAGE(bout_hi, g_bout_hi)

static void bind_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    g_commit[LINK_BD_WHY] = g_why;
    memcpy(out, &g_commit[off], (size_t)n * sizeof(out[0]));
}

static uint8_t bind_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    (void)ctx;
    (void)n;
    if (g_refuse || off == LINK_BD_WHY) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    g_commit[off] = in[0];
    ++g_commits;
    return 0u;
}

static const link_page_t k_pages[] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, id_read, NULL },
    { LINK_PAGE_CATALOGUE, LINK_CAT_COUNT, zero_read, NULL },
    { LINK_PAGE_OUTPUTS, LINK_OS_COUNT, zero_read, NULL },
    { LINK_PAGE_CHAN_CFG, LINK_CC_COUNT, zero_read, NULL },
    { LINK_PAGE_OUTPUTS_HI, LINK_OS_COUNT, zero_read, NULL },
    { LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT, zero_read, NULL },
    { LINK_PAGE_PROG, LINK_PG_REGS, zero_read, NULL },
    { LINK_PAGE_BIND_CFG, LINK_CC_COUNT, bcfg_read, bcfg_write },
    { LINK_PAGE_BIND_OUT, LINK_OS_COUNT, bout_read, bout_write },
    { LINK_PAGE_BIND_CFG_HI, LINK_CC_COUNT, bcfg_hi_read, bcfg_hi_write },
    { LINK_PAGE_BIND_OUT_HI, LINK_OS_COUNT, bout_hi_read, bout_hi_write },
    { LINK_PAGE_BIND, LINK_BD_COUNT, bind_read, bind_write },
};

/* The node: each frame on the IOmcu in order, to the first NACK; a SERVO
 * write refused as its allow-list refuses it. */
static uint8_t tun_run(void *ctx, const rcnode_tun_frame_t *f, uint16_t n,
                       rcnode_tun_frame_t *ans, uint16_t *got)
{
    (void)ctx;
    *got = 0u;
    g_now += 40u;
    for (uint16_t i = 0u; i < n; ++i) {
        if (g_end >= 0 && g_frames >= g_end_at) {
            const uint8_t st = (uint8_t)g_end;
            g_end = -1;
            return st;
        }
        link_can_frame_t cf;
        link_msg_t req;
        memset(&cf, 0, sizeof cf);
        cf.id = f[i].id;
        cf.dlc = f[i].dlc;
        memcpy(cf.data, f[i].data, sizeof cf.data);
        if (!link_can_decode(&cf, &req)) {
            return SRV_TUN_REFUSED;
        }
        if (req.op == LINK_OP_WRITE && req.page == LINK_PAGE_SERVO) {
            ++g_servo;
            return SRV_TUN_REFUSED;
        }
        link_msg_t a;
        link_can_frame_t out;
        if (!link_dev_dispatch(&g_dev, &req, &a, g_now)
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

/* A node IOmcu of board @p board at protocol 4.@p minor, linked, its
 * snapshot read whole. */
static void fresh(uint16_t board, uint16_t minor)
{
    g_now = 20000u;
    memset(g_id, 0, sizeof g_id);
    memset(g_bcfg, 0, sizeof g_bcfg);
    memset(g_bout, 0, sizeof g_bout);
    memset(g_bcfg_hi, 0, sizeof g_bcfg_hi);
    memset(g_bout_hi, 0, sizeof g_bout_hi);
    memset(g_commit, 0, sizeof g_commit);
    g_id[LINK_ID_PROTOCOL_MAJOR] = 4u;
    g_id[LINK_ID_PROTOCOL_MINOR] = minor;
    g_id[LINK_ID_HARDWARE] = board;
    g_commits = 0u;
    g_refuse = false;
    g_why = (uint8_t)LINK_BW_NONE;
    g_servo = 0u;
    g_end = -1;
    g_end_at = 0u;
    link_dev_init(&g_dev, k_pages,
                  (uint8_t)(sizeof k_pages / sizeof k_pages[0]), NULL, g_now);
    const rio_tunnel_t t = { tun_run, tun_now, NULL };
    rio_init(&g_r, &t);
    rio_link(&g_r, true, 1u);
    for (int i = 0; i < 16 && rio_step(&g_r, g_now); ++i) {
    }
    g_frames = 0u;
}

/* S1 and S2 as SERVO PWM on board @p board. */
static rio_bind_job_t job_of(uint16_t board, uint32_t seq)
{
    rio_bind_job_t j;
    memset(&j, 0, sizeof j);
    j.seq = seq;
    outbind_init(&j.bind);
    outbind_set_board(&j.bind, board);
    outbind_set_proto(&j.bind, 1u);
    (void)outbind_toggle(&j.bind, outbind_cell_index(board, 0u));
    (void)outbind_toggle(&j.bind, outbind_cell_index(board, 1u));
    return j;
}

TEST_CASE(the_binding_goes_as_staged_pages_and_their_commit_without_servo)
{
    fresh(OUTBIND_BOARD_RSN9, 46u);
    CHECK(g_r.snap.complete);
    const rio_bind_job_t j = job_of(OUTBIND_BOARD_RSN9, 7u);
    rio_bind_res_t res;
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.seq, 7u);
    CHECK_EQ(res.result, OUTPUTS_OK);
    CHECK_EQ(res.gate, RIO_BIND_SENT);
    CHECK_EQ(res.why, LINK_BW_NONE);
    CHECK_EQ(res.status, SRV_TUN_DONE);
    CHECK_EQ(res.end_ms, g_now);
    CHECK_EQ(g_servo, 0u);
    CHECK_EQ(g_commits, 1u);
    /* The staged OUTPUTS hold what the model renders, and the commit the
     * CRC of the four. */
    uint16_t cfg[LINK_CC_ALL], slots[LINK_OS_ALL];
    outbind_to_chan_cfg(&j.bind, cfg, 1000u, 2000u);
    outputs_chan_cfg_defaults(&cfg[LINK_CC_COUNT]);
    (void)outbind_to_slots(&j.bind, slots);
    outputs_slots_defaults(&slots[LINK_OS_COUNT]);
    CHECK_EQ(memcmp(g_bout, slots, sizeof(uint16_t) * LINK_OS_COUNT), 0);
    CHECK_EQ(memcmp(g_bcfg, cfg, sizeof(uint16_t) * LINK_CC_COUNT), 0);
    CHECK_EQ(g_commit[LINK_BD_COMMIT_ALL], out_stage_crc_all(cfg, slots));
    /* A session's exchanges, let go after; no error. */
    CHECK(!rio_held(&g_r));
    CHECK_EQ(rio_errors(&g_r), 0u);
}

TEST_CASE(an_iomcu_before_4_41_takes_two_pages_and_their_commit)
{
    fresh(OUTBIND_BOARD_RSN9, 40u);
    const rio_bind_job_t j = job_of(OUTBIND_BOARD_RSN9, 1u);
    rio_bind_res_t res;
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.result, OUTPUTS_OK);
    CHECK_EQ(g_commits, 1u);
    CHECK(g_commit[LINK_BD_COMMIT] != 0u);
    CHECK_EQ(g_commit[LINK_BD_COMMIT_ALL], 0u);
}

TEST_CASE(a_refused_commit_reads_its_cause)
{
    fresh(OUTBIND_BOARD_RSN9, 46u);
    g_refuse = true;
    g_why = (uint8_t)LINK_BW_SILICON;
    const rio_bind_job_t j = job_of(OUTBIND_BOARD_RSN9, 2u);
    rio_bind_res_t res;
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.result, OUTPUTS_REFUSED);
    CHECK_EQ(res.gate, RIO_BIND_SENT);
    CHECK_EQ(res.why, LINK_BW_SILICON);
    CHECK_EQ(rio_errors(&g_r), 0u);
    CHECK(!rio_held(&g_r));
}

TEST_CASE(the_link_ending_mid_write_is_an_error_and_no_link)
{
    /* At the first frame, in the middle and at the commit. */
    static const unsigned k_at[] = { 0u, 9u, 32u };
    static const uint8_t k_end[] = { SRV_TUN_LINK_END, SRV_TUN_TIMEOUT,
                                     SRV_TUN_NO_ANSWER };
    for (unsigned i = 0u; i < 3u; ++i) {
        fresh(OUTBIND_BOARD_RSN9, 46u);
        g_end = k_end[i];
        g_end_at = k_at[i];
        const rio_bind_job_t j = job_of(OUTBIND_BOARD_RSN9, 3u);
        rio_bind_res_t res;
        rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
        CHECK_EQ(res.result, OUTPUTS_NO_LINK);
        CHECK_EQ(res.status, k_end[i]);
        CHECK_EQ(res.why, LINK_BW_NONE);
        CHECK_EQ(rio_errors(&g_r), 1u);
        CHECK_EQ(g_commits, 0u);
        CHECK(!rio_held(&g_r));
    }
}

TEST_CASE(the_gates_send_nothing)
{
    rio_bind_res_t res;
    /* A session holds the tunnel. */
    fresh(OUTBIND_BOARD_RSN9, 46u);
    rio_bind_job_t j = job_of(OUTBIND_BOARD_RSN9, 4u);
    rio_hold(&g_r, true);
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.result, OUTPUTS_REFUSED);
    CHECK_EQ(res.gate, RIO_BIND_SESSION);
    CHECK_EQ(res.status, SRV_TUN_NOT_SENT);
    CHECK_EQ(g_frames, 0u);
    rio_hold(&g_r, false);

    /* The snapshot at 2499ms is current, at 2500ms stale. */
    fresh(OUTBIND_BOARD_RSN9, 46u);
    const uint32_t at = g_r.snap.at_ms;
    g_refuse = true;    /* nothing reaches a commit below */
    rio_bind_run(&g_r, &j, 1000u, 2000u, at + 2499u, &res);
    CHECK_EQ(res.gate, RIO_BIND_SENT);
    g_frames = 0u;
    rio_bind_run(&g_r, &j, 1000u, 2000u, at + 2500u, &res);
    CHECK_EQ(res.result, OUTPUTS_NO_LINK);
    CHECK_EQ(res.gate, RIO_BIND_NO_SNAP);
    CHECK_EQ(res.end_ms, at + 2500u);
    CHECK_EQ(g_frames, 0u);

    /* No tunnel. */
    rio_link(&g_r, false, 1u);
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.gate, RIO_BIND_NO_SNAP);

    /* A board 3 node, and a job of another board than the node's. */
    fresh(OUTBIND_BOARD_RSN, 46u);
    j = job_of(OUTBIND_BOARD_RSN, 5u);
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.result, OUTPUTS_REFUSED);
    CHECK_EQ(res.gate, RIO_BIND_BOARD);
    fresh(OUTBIND_BOARD_RSN9, 46u);
    j = job_of(OUTBIND_BOARD_RSN, 6u);
    rio_bind_run(&g_r, &j, 1000u, 2000u, g_now, &res);
    CHECK_EQ(res.gate, RIO_BIND_BOARD);
    CHECK_EQ(g_frames, 0u);

    /* NULL. */
    rio_bind_run(NULL, &j, 1000u, 2000u, 9u, &res);
    CHECK_EQ(res.result, OUTPUTS_NO_LINK);
    CHECK_EQ(res.end_ms, 9u);
    rio_bind_run(&g_r, NULL, 1000u, 2000u, 9u, &res);
    CHECK_EQ(res.gate, RIO_BIND_NO_SNAP);
    rio_bind_run(&g_r, &j, 1000u, 2000u, 9u, NULL);
}

TEST_CASE(the_pages_alone_refuse_what_does_not_fit_and_null)
{
    /* bind_link_write_pages(): a slot past 8 to a 4.40 IOmcu, nothing
     * sent; NULL arguments no link. */
    fresh(OUTBIND_BOARD_RSN9, 40u);
    uint16_t cfg[LINK_CC_ALL], slots[LINK_OS_ALL];
    outputs_chan_cfg_defaults(cfg);
    outputs_chan_cfg_defaults(&cfg[LINK_CC_COUNT]);
    outputs_slots_defaults(slots);
    outputs_slots_defaults(&slots[LINK_OS_COUNT]);
    slots[LINK_OS_COUNT + LINK_OS_DRIVER] = (uint16_t)LINK_DRIVER_PWM;
    CHECK_EQ(bind_link_write_pages(rio_host(&g_r), rio_port(&g_r), 40u, cfg,
                                   slots),
             BIND_REFUSED);
    CHECK_EQ(g_frames, 0u);
    CHECK_EQ(bind_link_write_pages(NULL, rio_port(&g_r), 40u, cfg, slots),
             BIND_NO_LINK);
    CHECK_EQ(bind_link_write_pages(rio_host(&g_r), NULL, 40u, cfg, slots),
             BIND_NO_LINK);
    CHECK_EQ(bind_link_write_pages(rio_host(&g_r), rio_port(&g_r), 40u,
                                   NULL, slots),
             BIND_NO_LINK);
    CHECK_EQ(bind_link_write_pages(rio_host(&g_r), rio_port(&g_r), 40u, cfg,
                                   NULL),
             BIND_NO_LINK);
}

int main(void)
{
    RUN(the_binding_goes_as_staged_pages_and_their_commit_without_servo);
    RUN(an_iomcu_before_4_41_takes_two_pages_and_their_commit);
    RUN(a_refused_commit_reads_its_cause);
    RUN(the_link_ending_mid_write_is_an_error_and_no_link);
    RUN(the_gates_send_nothing);
    RUN(the_pages_alone_refuse_what_does_not_fit_and_null);
    return test_summary("rio_bind");
}
