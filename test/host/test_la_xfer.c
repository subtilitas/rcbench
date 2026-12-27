/**
 * @file
 * @brief A logic analyser capture fetched over the link: the panel's side
 *         (la_xfer.c) against the IOmcu's pages (la_page.c), through link_host,
 *         link_port, the CAN (Controller Area Network) frames and link_dev, on
 *         a bus that loses chosen requests, chosen replies or frames at random.
 *
 * Under test: a fetch ends whole and matching its CRC (cyclic redundancy
 * check) wherever one transaction is lost; a link that stays lost stops the
 * fetch, which carries on from the last good block; a capture that does
 * not match its CRC is fetched once more and then refused; a capture
 * replaced or cleared mid-way is refused; ARM over the link is taken once
 * when its acknowledgement is lost and repeated, and refused while the bank
 * is not SAFE.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "base_crc32.h"
#include "la_page.h"
#include "la_xfer.h"
#include "link_can.h"
#include "link_crc.h"
#include "link_dev.h"
#include "link_host.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_la.h"
#include "link_port.h"

/* ------------------------------------------------------------ the source */

/* 1,000 bytes: 16 blocks of 62 and one of 8. */
#define BYTES  1000u
#define BLOCKS 17u

typedef struct {
    la_src_status_t st;
    uint8_t         data[BYTES];
    int             arms;
    bool            bad_crc;  /* the CRC declared is not the bytes' */
} fake_t;

static fake_t g_src;

/* The member of la_src_t is a non-const void *ctx; this one only reads
 * through it. */
// cppcheck-suppress constParameterCallback
static void src_status(void *ctx, la_src_status_t *out)
{
    *out = ((const fake_t *)ctx)->st;
}

/* The member of la_src_t is a non-const void *ctx; this one only reads
 * through it. */
// cppcheck-suppress constParameterCallback
static uint32_t src_read(void *ctx, uint32_t off, uint8_t *dst, uint32_t n)
{
    const fake_t *s = (const fake_t *)ctx;
    if (off >= s->st.bytes) {
        return 0u;
    }
    if (n > s->st.bytes - off) {
        n = s->st.bytes - off;
    }
    memcpy(dst, &s->data[off], n);
    return n;
}

static link_la_ref_t src_arm(void *ctx, const la_req_t *req, la_err_t *err,
                             uint8_t *gpio)
{
    fake_t *s = (fake_t *)ctx;
    (void)req;
    (void)err;
    (void)gpio;
    ++s->arms;
    s->st.state = LINK_LA_WAIT;
    s->st.bytes = 0u;
    ++s->st.gen;
    return LINK_LA_REF_NONE;
}

static void src_stop(void *ctx, link_la_end_t why)
{
    fake_t *s = (fake_t *)ctx;
    s->st.state = LINK_LA_DONE;
    s->st.end = why;
}

static void src_clear(void *ctx)
{
    fake_t *s = (fake_t *)ctx;
    s->st.state = LINK_LA_IDLE;
    s->st.bytes = 0u;
}

static const la_src_t k_src = { src_status, src_read, src_arm, src_stop,
                                src_clear, &g_src };

/* A capture held: generation @p gen, bytes seeded by @p seed. */
static void hold(uint16_t gen, uint8_t seed)
{
    for (uint32_t i = 0; i < BYTES; ++i) {
        g_src.data[i] = (uint8_t)(i * 13u + seed);
    }
    g_src.st.state = LINK_LA_DONE;
    g_src.st.format = LINK_LA_FMT_EDGE;
    g_src.st.end = LINK_LA_END_FULL;
    g_src.st.count = BYTES / 5u;
    g_src.st.bytes = BYTES;
    g_src.st.crc = base_crc32_small(0u, g_src.data, BYTES)
                   ^ (g_src.bad_crc ? 1u : 0u);
    g_src.st.gen = gen;
}

/* ------------------------------------------------------------ the IOmcu */

static la_page_t  g_page;
static la_gate_t  g_gate;
static link_dev_t g_dev;

static void ctl_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    la_page_ctl_read(&g_page, off, n, out);
}

static uint8_t ctl_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return la_page_ctl_write(&g_page, off, n, in, &g_gate);
}

static void data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    la_page_data_read(&g_page, off, n, out);
}

static uint8_t data_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    (void)ctx;
    return la_page_data_write(&g_page, off, n, in);
}

static const link_page_t k_pages[] = {
    { LINK_PAGE_LA_CTL,  LINK_LC_COUNT, ctl_read,  ctl_write },
    { LINK_PAGE_LA_DATA, LINK_LD_COUNT, data_read, data_write },
};

/* -------------------------------------------------------------- the bus */

static link_host_t g_host;
static uint32_t    g_now;
static int         g_exchanges;
static int         g_lose_req_at;  /* this exchange's request is lost  */
static int         g_lose_rep_at;  /* this exchange's reply is lost    */
static int         g_lose_from;    /* every exchange from this on      */
static unsigned    g_drop_one_in;  /* a frame in n lost, at random; 0 none */
static unsigned    g_frames;
static uint32_t    g_rand;         /* the bus's noise: a linear congruential
                                      generator, the same run every time */
static int         g_flip_at;      /* a data bit of this reply flips   */
static void      (*g_after)(int at);

/* A frame crosses: false when the bus drops it. */
static bool crosses(void)
{
    ++g_frames;
    g_rand = g_rand * 1103515245u + 12345u;
    return g_drop_one_in == 0u || (g_rand >> 16) % g_drop_one_in != 0u;
}

static bool port_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    link_can_frame_t q[LINK_CAN_MAX_FRAMES];
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    link_msg_t ans;
    bool have = false;
    const int at = g_exchanges++;

    (void)ctx;
    g_now += 2u;
    const bool gone = at == g_lose_req_at
                      || (g_lose_from >= 0 && at >= g_lose_from);
    const size_t n = link_can_encode(req, q, LINK_CAN_MAX_FRAMES);
    for (size_t i = 0; i < n && !gone; ++i) {
        link_msg_t part;
        if (crosses() && link_can_decode(&q[i], &part)) {
            have = link_dev_dispatch(&g_dev, &part, &ans, g_now);
        }
    }
    if (!have || at == g_lose_rep_at) {
        link_host_abandon(h);
        if (g_after != NULL) {
            g_after(at);
        }
        return false;
    }
    if (at == g_flip_at && ans.op == LINK_OP_DATA && ans.count > 1u) {
        ans.regs[1] ^= 0x0100u;
    }
    const size_t m = link_can_encode(&ans, f, LINK_CAN_MAX_FRAMES);
    bool whole = false;
    for (size_t i = 0; i < m && !whole; ++i) {
        link_msg_t part;
        if (crosses() && link_can_decode(&f[i], &part)) {
            whole = link_host_accept(h, &part, g_now, reply);
        }
    }
    if (!whole) {
        link_host_abandon(h);
    }
    if (g_after != NULL) {
        g_after(at);
    }
    return whole;
}

static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return g_now;
}

static const link_port_t k_port = { port_exchange, port_now, NULL, NULL };

/* ------------------------------------------------- the panel's transport */

static la_link_t t_read(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                        uint16_t *regs)
{
    link_msg_t r;
    (void)ctx;
    if (!link_read_split(&g_host, &k_port, page, off, count, &r)) {
        return LA_LINK_LOST;
    }
    if (r.op != LINK_OP_DATA || r.count != count) {
        return LA_LINK_REFUSED;
    }
    memcpy(regs, r.regs, (size_t)count * sizeof(regs[0]));
    return LA_LINK_OK;
}

static la_link_t t_write(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                         const uint16_t *regs)
{
    link_msg_t r;
    (void)ctx;
    if (!link_write_acked(&g_host, &k_port, page, off, count, regs, &r)) {
        return LA_LINK_LOST;
    }
    return r.op == LINK_OP_ACK ? LA_LINK_OK : LA_LINK_REFUSED;
}

static const la_transport_t k_t = { t_read, t_write, NULL };

static void fresh(void)
{
    memset(&g_src, 0, sizeof(g_src));
    la_page_init(&g_page, &k_src);
    g_gate.armed = false;
    g_gate.update = false;
    g_now = 1000u;
    link_dev_init(&g_dev, k_pages, 2u, NULL, g_now);
    link_host_init(&g_host, g_now);
    g_host.held_reads = true;
    g_exchanges = 0;
    g_lose_req_at = -1;
    g_lose_rep_at = -1;
    g_lose_from = -1;
    g_drop_one_in = 0u;
    g_frames = 0u;
    g_rand = 7u;
    g_flip_at = -1;
    g_after = NULL;
    hold(1u, 0u);
}

static uint8_t g_buf[BYTES + 64u];

/* LA_CTL read and a fetch begun into g_buf. */
static bool begin(la_fetch_t *f)
{
    la_ctl_t c;
    memset(g_buf, 0xEE, sizeof(g_buf));
    for (int i = 0; i < 50; ++i) {
        if (la_xfer_status(&k_t, &c) == LA_LINK_OK) {
            return la_fetch_begin(f, &c, g_buf, sizeof(g_buf));
        }
    }
    return false;
}

/* Step until the fetch ends, @p per blocks a step. */
static la_fetch_state_t run(la_fetch_t *f, unsigned per)
{
    la_fetch_state_t st = LA_FETCH_RUNNING;
    for (int i = 0; i < 1000 && st == LA_FETCH_RUNNING; ++i) {
        st = la_fetch_step(f, &k_t, per);
    }
    return st;
}

/* ---------------------------------------------------------------- cases */

TEST_CASE(a_capture_arrives_whole_over_the_link)
{
    fresh();
    la_fetch_t f;
    CHECK(begin(&f));
    CHECK_EQ(f.ctl.blocks, BLOCKS);
    CHECK_EQ(f.ctl.bytes, BYTES);
    const int before = g_exchanges;
    CHECK_EQ(run(&f, 1u), LA_FETCH_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    /* Nothing past the capture is written. */
    CHECK_EQ(g_buf[BYTES], 0xEE);
    CHECK_EQ(f.blocks_read, BLOCKS);
    CHECK_EQ(f.lost, 0u);
    /* A block: its number written, then READ and READ_HELD; the end: LA_CTL
     * in two. */
    CHECK_EQ(g_exchanges - before, (int)(BLOCKS * 3u + 2u));
    CHECK(la_fetch_why(&f)[0] == '\0');
    /* Done stays done. */
    CHECK_EQ(la_fetch_step(&f, &k_t, 1u), LA_FETCH_DONE);
}

TEST_CASE(a_step_asks_for_the_blocks_it_is_given_and_no_more)
{
    fresh();
    la_fetch_t f;
    CHECK(begin(&f));
    CHECK_EQ(la_fetch_step(&f, &k_t, 5u), LA_FETCH_RUNNING);
    CHECK_EQ(f.next, 5);
    CHECK_EQ(la_fetch_step(&f, &k_t, 0u), LA_FETCH_RUNNING);
    CHECK_EQ(f.next, 5);
    CHECK_EQ(la_fetch_step(&f, &k_t, 12u), LA_FETCH_RUNNING);
    CHECK_EQ(f.next, BLOCKS);
    /* The check at the end is one more. */
    CHECK_EQ(la_fetch_step(&f, &k_t, 1u), LA_FETCH_DONE);
}

TEST_CASE(a_link_lost_at_any_one_transaction_still_ends_whole)
{
    /* Every exchange of a fetch, its request lost and then its reply. */
    fresh();
    la_fetch_t f;
    CHECK(begin(&f));
    const int first = g_exchanges;
    CHECK_EQ(run(&f, 1u), LA_FETCH_DONE);
    const int total = g_exchanges - first;

    for (int kind = 0; kind < 2; ++kind) {
        for (int k = 0; k < total; ++k) {
            fresh();
            CHECK(begin(&f));
            if (kind == 0) {
                g_lose_req_at = g_exchanges + k;
            } else {
                g_lose_rep_at = g_exchanges + k;
            }
            CHECK_EQ(run(&f, 3u), LA_FETCH_DONE);
            CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
            CHECK_EQ(f.lost, 1u);
            /* Asked again, not skipped and not fetched twice. */
            CHECK_EQ(f.blocks_read, BLOCKS);
        }
    }
}

TEST_CASE(a_fetch_over_a_lossy_bus_ends_whole)
{
    /* A frame in 30 lost: a block's 12 frames get through 2 times in 3. */
    fresh();
    g_drop_one_in = 30u;
    la_fetch_t f;
    CHECK(begin(&f));
    CHECK_EQ(run(&f, 4u), LA_FETCH_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    CHECK(f.lost > 0u);
    CHECK_EQ(f.blocks_read, BLOCKS);

    /* A frame in 8: runs of losses stop the fetch, which carries on from
     * the last good block. */
    fresh();
    g_drop_one_in = 8u;
    CHECK(begin(&f));
    int resumes = 0;
    la_fetch_state_t st = run(&f, 4u);
    while (st == LA_FETCH_FAILED && resumes < 1000) {
        CHECK_STR_EQ(la_fetch_why(&f), "the link was lost");
        CHECK(la_fetch_resume(&f));
        ++resumes;
        st = run(&f, 4u);
    }
    CHECK_EQ(st, LA_FETCH_DONE);
    CHECK(resumes > 0);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    CHECK_EQ(f.blocks_read, BLOCKS);
}

TEST_CASE(a_link_that_stays_lost_stops_and_resumes_from_the_last_good_block)
{
    fresh();
    la_fetch_t f;
    CHECK(begin(&f));
    CHECK_EQ(la_fetch_step(&f, &k_t, 6u), LA_FETCH_RUNNING);
    CHECK_EQ(f.next, 6);
    g_lose_from = g_exchanges;
    CHECK_EQ(run(&f, 2u), LA_FETCH_FAILED);
    CHECK_STR_EQ(la_fetch_why(&f), "the link was lost");
    CHECK_EQ(f.lost, LA_FETCH_TRIES);
    CHECK_EQ(f.next, 6);
    /* Failed stays failed until resumed. */
    CHECK_EQ(la_fetch_step(&f, &k_t, 1u), LA_FETCH_FAILED);

    g_lose_from = -1;
    CHECK(la_fetch_resume(&f));
    CHECK(la_fetch_why(&f)[0] == '\0');
    CHECK_EQ(run(&f, 2u), LA_FETCH_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    /* From block 6 on: no block fetched twice. */
    CHECK_EQ(f.blocks_read, BLOCKS);
    CHECK(!la_fetch_resume(&f));
}

TEST_CASE(a_bad_crc_fetches_once_more_and_then_refuses)
{
    /* One block's bytes changed on the way: the whole again, then whole. */
    fresh();
    la_fetch_t f;
    CHECK(begin(&f));
    g_flip_at = g_exchanges + 3 * 4 + 1;   /* block 4's READ */
    CHECK_EQ(run(&f, 1u), LA_FETCH_DONE);
    CHECK_EQ(memcmp(g_buf, g_src.data, BYTES), 0);
    CHECK_EQ(f.passes, 1);
    CHECK_EQ(f.blocks_read, 2u * BLOCKS);

    /* A capture whose CRC is not its bytes': two fetches, then refused. */
    fresh();
    g_src.bad_crc = true;
    hold(1u, 0u);
    CHECK(begin(&f));
    CHECK_EQ(run(&f, 1u), LA_FETCH_FAILED);
    CHECK_STR_EQ(la_fetch_why(&f), "it did not match its CRC");
    CHECK_EQ(f.blocks_read, LA_FETCH_PASSES * BLOCKS);
    CHECK(!la_fetch_resume(&f));
}

static void replace_after(int at)
{
    if (at == 20) {
        hold(2u, 0u);   /* the same bytes, another capture */
    }
}

static void clear_after(int at)
{
    if (at == 20) {
        g_src.st.state = LINK_LA_IDLE;
        g_src.st.bytes = 0u;
    }
}

TEST_CASE(a_capture_replaced_or_dropped_mid_way_is_refused)
{
    fresh();
    la_fetch_t f;
    CHECK(begin(&f));
    g_exchanges = 0;
    g_after = replace_after;
    CHECK_EQ(run(&f, 1u), LA_FETCH_FAILED);
    CHECK_STR_EQ(la_fetch_why(&f), "the capture changed during the fetch");
    CHECK(!la_fetch_resume(&f));

    fresh();
    CHECK(begin(&f));
    g_exchanges = 0;
    g_after = clear_after;
    CHECK_EQ(run(&f, 1u), LA_FETCH_FAILED);
    CHECK_STR_EQ(la_fetch_why(&f),
                 "the IOmcu refused the block: the capture is gone");
}

TEST_CASE(a_fetch_begins_only_on_a_capture_held_that_fits)
{
    fresh();
    la_ctl_t c;
    la_fetch_t f;
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK(!la_fetch_begin(&f, &c, g_buf, BYTES - 1u));
    CHECK_STR_EQ(la_fetch_why(&f), "the capture does not fit");
    CHECK(la_fetch_begin(&f, &c, g_buf, BYTES));
    la_ctl_t odd = c;
    odd.blocks = BLOCKS + 1u;
    CHECK(!la_fetch_begin(&f, &odd, g_buf, sizeof(g_buf)));
    CHECK(!la_fetch_begin(&f, &c, NULL, sizeof(g_buf)));
    CHECK(!la_fetch_begin(NULL, &c, g_buf, sizeof(g_buf)));
    CHECK_EQ(la_fetch_step(NULL, &k_t, 1u), LA_FETCH_FAILED);
    CHECK(!la_fetch_resume(NULL));
    CHECK(la_fetch_why(NULL)[0] == '\0');

    g_src.st.state = LINK_LA_RUN;
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK(!la_fetch_begin(&f, &c, g_buf, sizeof(g_buf)));
    CHECK_STR_EQ(la_fetch_why(&f), "no capture is held");

    /* An empty capture: nothing to read, and it is done after the check. */
    g_src.st.state = LINK_LA_DONE;
    g_src.st.bytes = 0u;
    g_src.st.crc = 0u;
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK(la_fetch_begin(&f, &c, g_buf, sizeof(g_buf)));
    CHECK_EQ(la_fetch_step(&f, &k_t, 1u), LA_FETCH_DONE);

    /* No link at all. */
    hold(3u, 0u);
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK(la_fetch_begin(&f, &c, g_buf, sizeof(g_buf)));
    const la_transport_t none = { NULL, NULL, NULL };
    CHECK_EQ(la_fetch_step(&f, &none, 1u), LA_FETCH_FAILED);
    CHECK_EQ(la_xfer_status(NULL, &c), LA_LINK_LOST);
    CHECK_EQ(la_xfer_command(NULL, LINK_LA_OP_STOP, 1u, NULL), LA_LINK_LOST);
}

TEST_CASE(arm_over_the_link_is_taken_once_and_only_when_safe)
{
    fresh();
    g_src.st.state = LINK_LA_IDLE;
    la_req_t r;
    la_req_default(&r);
    r.pins[0] = 13u;
    r.pin_count = 1u;
    la_ctl_t c;

    /* Not SAFE: refused, and REF says why. */
    g_gate.armed = true;
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_ARM, 1u, &r), LA_LINK_OK);
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK_EQ(c.seq, 1);
    CHECK_EQ(c.ref, LINK_LA_REF_ARMED);
    CHECK_EQ(g_src.arms, 0);

    /* SAFE, the command frame's acknowledgement lost: sent again with the
     * same SEQ, taken once. */
    g_gate.armed = false;
    g_lose_rep_at = g_exchanges + 4;   /* 4 staged frames, then the command */
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_ARM, 2u, &r), LA_LINK_LOST);
    CHECK_EQ(g_src.arms, 1);
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_ARM, 2u, &r), LA_LINK_OK);
    CHECK_EQ(g_src.arms, 1);
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK_EQ(c.seq, 2);
    CHECK_EQ(c.ref, LINK_LA_REF_NONE);
    CHECK_EQ(c.state, LINK_LA_WAIT);
    CHECK_EQ(c.gen, 2);   /* one more than the capture held before */
    CHECK(c.flags & LINK_LC_F_SOURCE);

    /* The bank arms: the capture ends with END ARMED and is held. */
    g_gate.armed = true;
    la_page_service(&g_page, &g_gate);
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK_EQ(c.state, LINK_LA_DONE);
    CHECK_EQ(c.end, LINK_LA_END_ARMED);

    /* A stale SEQ is refused outright. */
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_CLEAR, 7u, NULL),
             LA_LINK_REFUSED);
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_CLEAR, 3u, NULL), LA_LINK_OK);
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_OK);
    CHECK_EQ(c.state, LINK_LA_IDLE);
    CHECK_EQ(c.ref, LINK_LA_REF_NONE);
}

TEST_CASE(lactl_decodes_every_field)
{
    uint16_t r[LINK_LC_COUNT];
    for (unsigned i = 0; i < LINK_LC_COUNT; ++i) {
        r[i] = (uint16_t)(0x0101u * (i + 1u));
    }
    la_ctl_t c;
    la_ctl_decode(r, &c);
    CHECK_EQ(c.state, (link_la_state_t)0x0101u);
    CHECK_EQ(c.seq, 0x0202u);
    CHECK_EQ(c.cfg_err, (la_err_t)0x04u);
    CHECK_EQ(c.cfg_gpio, 0x04u);
    CHECK_EQ(c.span_base, 0x07u);
    CHECK_EQ(c.span_width, 0x07u);
    CHECK_EQ(c.mask, 0x09090808u);
    CHECK_EQ(c.rate_hz, 0x0B0B0A0Au);
    CHECK_EQ(c.count, 0x0D0D0C0Cu);
    CHECK_EQ(c.trig, 0x0F0F0E0Eu);
    CHECK_EQ(c.bytes, 0x11111010u);
    CHECK_EQ(c.crc, 0x13131212u);
    CHECK_EQ(c.blocks, 0x1414u);
    CHECK_EQ(c.gen, 0x1515u);
    CHECK_EQ(c.flags, 0x1616u);
}

TEST_CASE(an_image_without_the_pages_refuses_them_as_not_present)
{
    /* A normal image's table has neither page: link_dev's unknown-page
     * path answers BAD_PAGE, and the panel's side reads a refusal. */
    static const link_page_t none[] = {
        { LINK_PAGE_IDENTITY, LINK_ID_COUNT, ctl_read, NULL },
    };
    fresh();
    link_dev_init(&g_dev, none, 1u, NULL, g_now);
    la_ctl_t c;
    CHECK_EQ(la_xfer_status(&k_t, &c), LA_LINK_REFUSED);
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_STOP, 1u, NULL),
             LA_LINK_REFUSED);
    link_msg_t r;
    CHECK(link_read_split(&g_host, &k_port, (uint8_t)LINK_PAGE_LA_DATA, 0u,
                          (uint8_t)LINK_LD_COUNT, &r));
    CHECK_EQ(r.op, LINK_OP_NACK);
    CHECK_EQ(r.regs[0], LINK_NACK_BAD_PAGE);
}

int main(void)
{
    RUN(a_capture_arrives_whole_over_the_link);
    RUN(a_step_asks_for_the_blocks_it_is_given_and_no_more);
    RUN(a_link_lost_at_any_one_transaction_still_ends_whole);
    RUN(a_fetch_over_a_lossy_bus_ends_whole);
    RUN(a_link_that_stays_lost_stops_and_resumes_from_the_last_good_block);
    RUN(a_bad_crc_fetches_once_more_and_then_refuses);
    RUN(a_capture_replaced_or_dropped_mid_way_is_refused);
    RUN(a_fetch_begins_only_on_a_capture_held_that_fits);
    RUN(arm_over_the_link_is_taken_once_and_only_when_safe);
    RUN(lactl_decodes_every_field);
    RUN(an_image_without_the_pages_refuses_them_as_not_present);
    return test_summary("la_xfer");
}
