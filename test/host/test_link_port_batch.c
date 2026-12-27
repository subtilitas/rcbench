/**
 * @file
 * @brief The batch port (link_batch_port(), shared/link/link_port.c): every
 *         frame of one write or read in one call of the transport, the answers
 *         through link_host_accept().
 *
 * The far end is a link_dev with one 32-register page; the same writes and
 * reads go once over a frame-by-frame port and once over the batch port, and
 * the replies are compared.  The CAN path's own suites (test_link_read_split,
 * test_bind_link, ...) run unchanged.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_can.h"
#include "link_dev.h"
#include "link_host.h"
#include "link_pages.h"
#include "link_port.h"

#define PAGE 0x33u

static link_dev_t  g_dev;
static link_host_t g_host;
static uint32_t    g_now;
static uint16_t    g_page[LINK_MAX_REGS];
static int         g_refuse_from;  /* a write at or past this offset: NACK */
static int         g_carries;      /* calls of carry */
static int         g_frames;       /* frames carried */
static int         g_answer_max;   /* answers carry gives at most, -1 all */
static int         g_max_count;    /* the widest frame carried */

static void page_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &g_page[off], (size_t)n * sizeof(out[0]));
}

static uint8_t page_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    (void)ctx;
    if (g_refuse_from >= 0 && off + n > g_refuse_from) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    memcpy(&g_page[off], in, (size_t)n * sizeof(in[0]));
    return 0u;
}

#define SHORT 0x34u   /* a page of 28 registers, as PROG's */

static const link_page_t k_pages[] = {
    { PAGE, LINK_MAX_REGS, page_read, page_write },
    { SHORT, 28u, page_read, NULL },
};

/* One frame at the far end, its answer as one frame. */
static bool far_frame(const link_can_frame_t *in, link_can_frame_t *out)
{
    link_msg_t req, ans;
    if (!link_can_decode(in, &req)
        || !link_dev_dispatch(&g_dev, &req, &ans, g_now)) {
        return false;
    }
    return link_can_encode(&ans, out, 1u) == 1u;
}

/* The frame-by-frame port: the request's frames, each answered. */
static bool plain_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                           link_msg_t *reply)
{
    (void)ctx;
    link_can_frame_t q[LINK_CAN_MAX_FRAMES];
    const size_t m = link_can_encode(req, q, LINK_CAN_MAX_FRAMES);
    for (size_t i = 0u; i < m; ++i) {
        link_msg_t got, ans;
        link_can_frame_t f[LINK_CAN_MAX_FRAMES];
        if (!link_can_decode(&q[i], &got)
            || !link_dev_dispatch(&g_dev, &got, &ans, g_now)) {
            break;
        }
        const size_t k = link_can_encode(&ans, f, LINK_CAN_MAX_FRAMES);
        for (size_t j = 0u; j < k; ++j) {
            link_msg_t part;
            if (link_can_decode(&f[j], &part)
                && link_host_accept(h, &part, g_now, reply)) {
                return true;
            }
        }
    }
    link_host_abandon(h);
    return false;
}

static uint32_t now_fn(void *ctx)
{
    (void)ctx;
    return g_now;
}

static const link_port_t k_plain = { plain_exchange, now_fn, NULL, NULL };

/* The batch transport: the frames in order, stopping at a NACK, as the
 * servo node runs them. */
static uint8_t carry(void *ctx, const link_can_frame_t *req, uint8_t n,
                     link_can_frame_t *reply)
{
    (void)ctx;
    ++g_carries;
    uint8_t got = 0u;
    for (uint8_t i = 0u; i < n; ++i) {
        ++g_frames;
        link_msg_t m;
        if (link_can_decode(&req[i], &m) && m.count > g_max_count) {
            g_max_count = m.count;
        }
        if (g_answer_max >= 0 && got >= g_answer_max) {
            break;
        }
        if (!far_frame(&req[i], &reply[i])) {
            break;
        }
        ++got;
        link_msg_t a;
        if (link_can_decode(&reply[i], &a) && a.op == LINK_OP_NACK) {
            break;
        }
    }
    return got;
}

static link_batch_t g_batch = { carry, now_fn, NULL };
static link_port_t  g_bport;

static void fresh(void)
{
    g_now = 1000u;
    link_dev_init(&g_dev, k_pages, 2u, NULL, g_now);
    link_host_init(&g_host, g_now);
    for (unsigned i = 0u; i < LINK_MAX_REGS; ++i) {
        g_page[i] = (uint16_t)(100u + i);
    }
    g_refuse_from = -1;
    g_carries = 0;
    g_frames = 0;
    g_answer_max = -1;
    g_max_count = 0;
    link_batch_port(&g_bport, &g_batch);
}

static void values(uint16_t *v, unsigned n, uint16_t base)
{
    for (unsigned i = 0u; i < n; ++i) {
        v[i] = (uint16_t)(base + i);
    }
}

/* A write of @p count registers at @p off: the same reply both ways, and
 * one carry of ceil(count / 4) frames on the batch port. */
static void same_write(uint8_t off, uint8_t count)
{
    uint16_t v[LINK_MAX_REGS];
    link_msg_t a, b;
    values(v, count, 7000u);
    fresh();
    const bool ok_a = link_write_acked(&g_host, &k_plain, PAGE, off, count, v, &a);
    uint16_t after_a[LINK_MAX_REGS];
    memcpy(after_a, g_page, sizeof(after_a));
    fresh();
    const bool ok_b = link_write_acked(&g_host, &g_bport, PAGE, off, count, v, &b);
    CHECK_EQ(ok_a, ok_b);
    CHECK(ok_b);
    CHECK_EQ(a.op, b.op);
    CHECK_EQ(a.offset, b.offset);
    CHECK_EQ(a.count, b.count);
    CHECK(memcmp(a.regs, b.regs, (size_t)a.count * sizeof(a.regs[0])) == 0);
    CHECK(memcmp(after_a, g_page, sizeof(after_a)) == 0);
    CHECK_EQ(1, g_carries);
    CHECK_EQ((count + 3) / 4, g_frames);
    CHECK(g_max_count <= LINK_CAN_REGS_PER_FRAME);
}

TEST_CASE(write_widths_match_frame_by_frame)
{
    static const uint8_t widths[] = { 1u, 4u, 5u, 8u, 9u, 31u, 32u };
    for (size_t i = 0u; i < sizeof(widths); ++i) {
        same_write(0u, widths[i]);
    }
    same_write(3u, 9u);
    same_write(31u, 1u);
}

static void same_read(uint8_t off, uint8_t count)
{
    link_msg_t a, b;
    fresh();
    CHECK(link_read_split(&g_host, &k_plain, PAGE, off, count, &a));
    fresh();
    CHECK(link_read_split(&g_host, &g_bport, PAGE, off, count, &b));
    CHECK_EQ(LINK_OP_DATA, b.op);
    CHECK_EQ(a.offset, b.offset);
    CHECK_EQ(a.count, b.count);
    CHECK(memcmp(a.regs, b.regs, (size_t)a.count * sizeof(a.regs[0])) == 0);
    CHECK_EQ(1, g_carries);
    CHECK_EQ((count + 3) / 4, g_frames);
    CHECK(g_max_count <= LINK_CAN_REGS_PER_FRAME);
}

TEST_CASE(read_widths_match_frame_by_frame)
{
    static const uint8_t widths[] = { 1u, 4u, 5u, 8u, 9u, 16u, 17u, 32u };
    for (size_t i = 0u; i < sizeof(widths); ++i) {
        same_read(0u, widths[i]);
    }
    same_read(7u, 9u);
    /* link_read_window() on the batch port: one carry as well. */
    link_msg_t m;
    fresh();
    CHECK(link_read_window(&g_host, &g_bport, PAGE, 0u, 32u, &m));
    CHECK_EQ(1, g_carries);
    CHECK_EQ(32u, m.count);
    CHECK_EQ(131u, m.regs[31]);
}

TEST_CASE(over_a_page_refused_both_ways)
{
    uint16_t v[64];
    link_msg_t m;
    values(v, 64u, 1u);
    fresh();
    CHECK(!(link_write_acked(&g_host, &k_plain, PAGE, 0u, 64u, v, &m)));
    CHECK(!(link_write_acked(&g_host, &g_bport, PAGE, 0u, 64u, v, &m)));
    CHECK(!(link_write_acked(&g_host, &g_bport, PAGE, 30u, 3u, v, &m)));
    CHECK_EQ(0, g_carries);
}

/* A NACK at a middle frame: the same refusal as frame by frame, the frames
 * before it applied, none after it sent. */
TEST_CASE(nack_at_a_middle_frame)
{
    uint16_t v[LINK_MAX_REGS];
    link_msg_t a, b;
    values(v, 32u, 500u);
    fresh();
    g_refuse_from = 13;           /* the frame at 12 (12 to 15) is refused */
    CHECK(link_write_acked(&g_host, &k_plain, PAGE, 0u, 32u, v, &a));
    uint16_t after_a[LINK_MAX_REGS];
    memcpy(after_a, g_page, sizeof(after_a));
    fresh();
    g_refuse_from = 13;
    CHECK(link_write_acked(&g_host, &g_bport, PAGE, 0u, 32u, v, &b));
    CHECK_EQ(LINK_OP_NACK, a.op);
    CHECK_EQ(LINK_OP_NACK, b.op);
    CHECK_EQ(a.offset, b.offset);
    CHECK_EQ(12u, b.offset);
    CHECK_EQ(a.regs[0], b.regs[0]);
    CHECK(memcmp(after_a, g_page, sizeof(after_a)) == 0);
    CHECK_EQ(511u, g_page[11]);
    CHECK_EQ(112u, g_page[12]);
    CHECK_EQ(4, g_frames);       /* the refused fourth frame ends it */
    CHECK_EQ(1u, g_host.nacks);
    CHECK(!(link_host_pending(&g_host)));
}

/* A read refused at a later frame refuses the read, at its offset. */
TEST_CASE(read_refused_at_a_later_frame)
{
    link_msg_t m;
    fresh();
    /* Registers 28 to 31 are past the short page: its eighth frame. */
    CHECK(link_read_window(&g_host, &g_bport, SHORT, 0u, 32u, &m));
    CHECK_EQ(LINK_OP_NACK, m.op);
    CHECK_EQ(0u, m.offset);
    CHECK_EQ(8, g_frames);
    CHECK(!(link_host_pending(&g_host)));
    CHECK(link_read_window(&g_host, &g_bport, SHORT, 0u, 28u, &m));
    CHECK_EQ(LINK_OP_DATA, m.op);
    CHECK_EQ(127u, m.regs[27]);
}

/* Answers that run out: false, nothing left outstanding, the frames
 * answered applied. */
TEST_CASE(answers_run_out)
{
    uint16_t v[LINK_MAX_REGS];
    link_msg_t m;
    values(v, 32u, 900u);
    fresh();
    g_answer_max = 3;
    CHECK(!(link_write_acked(&g_host, &g_bport, PAGE, 0u, 32u, v, &m)));
    CHECK(!(link_host_pending(&g_host)));
    CHECK_EQ(911u, g_page[11]);
    CHECK_EQ(112u, g_page[12]);
    fresh();
    g_answer_max = 0;
    CHECK(!(link_read_split(&g_host, &g_bport, PAGE, 0u, 32u, &m)));
    CHECK(!(link_host_pending(&g_host)));
    /* The next request goes: the host was not left outstanding. */
    g_answer_max = -1;
    CHECK(link_read_split(&g_host, &g_bport, PAGE, 0u, 4u, &m));
}

/* A numbered host: the frames carry its exchange number and the answers
 * match it. */
TEST_CASE(numbered_host)
{
    link_msg_t m;
    fresh();
    g_host.numbered = true;
    for (int i = 0; i < 9; ++i) {
        CHECK(link_read_split(&g_host, &g_bport, PAGE, 0u, 9u, &m));
        CHECK_EQ(LINK_OP_DATA, m.op);
    }
    CHECK_EQ(0u, g_host.mismatches);
}

TEST_CASE(setup_edges)
{
    link_port_t p;
    link_batch_port(NULL, &g_batch);
    link_batch_port(&p, &g_batch);
    CHECK(p.exchange == link_batch_exchange);
    CHECK_EQ(NULL, p.between);
    CHECK_EQ(0u, link_batch_now(NULL));
    link_batch_t none = { NULL, NULL, NULL };
    CHECK_EQ(0u, link_batch_now(&none));
    link_msg_t req, rep;
    fresh();
    CHECK(link_host_read(&g_host, PAGE, 0u, 4u, g_now, &req));
    CHECK(!(link_batch_exchange(&none, &g_host, &req, &rep)));
    CHECK(!(link_host_pending(&g_host)));
    CHECK(!(link_batch_exchange(NULL, NULL, &req, &rep)));
}

int main(void)
{
    RUN(write_widths_match_frame_by_frame);
    RUN(read_widths_match_frame_by_frame);
    RUN(over_a_page_refused_both_ways);
    RUN(nack_at_a_middle_frame);
    RUN(read_refused_at_a_later_frame);
    RUN(answers_run_out);
    RUN(numbered_host);
    RUN(setup_edges);
    return test_summary("link_port_batch");
}
