/**
 * @file
 * @brief The LA_CTL and LA_DATA pages on the logic analyser's session
 *         (la_page_run.c over protocols/la/la_run.c), as the LA image serves
 *         them, against a model of the pins, the bank and the capture engine.
 *
 * Under test: a raw capture armed through LA_CTL, run to its end and
 * fetched whole through la_xfer.c, its CRC-32 the session's; DONE only
 * once that CRC covers the stream; WAIT until the trigger fires, then RUN;
 * an edge capture's layout; GEN counting every capture started, the
 * console's and ones never seen by a read included;
 * each refusal of la_run_arm() as LA_CTL's REF, the configuration check's
 * with its reason and pin; STOP keeping the data, CLEAR dropping it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "base_crc32.h"
#include "link_window.h"
#include "la_cfg.h"
#include "la_page.h"
#include "la_page_run.h"
#include "la_run.h"
#include "la_xfer.h"
#include "link_crc.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_la.h"

/* ------------------------------------------------------------- the model */

#define RING 64u
#define BUF  200u

static la_bank_t  g_bank;
static la_start_t g_start;
static uint32_t   g_now;
static uint8_t   *g_raw;          /* where the engine writes raw samples */
static uint32_t   g_raw_head;     /* samples written */
static uint32_t   g_ring_states[RING];
static uint32_t   g_ring_stamps[RING];
static uint32_t   g_ring_head;

static la_bank_t m_bank(void *ctx)
{
    (void)ctx;
    return g_bank;
}

static void m_pins(void *ctx, la_pinstate_t *s)
{
    (void)ctx;
    memset(s, 0, sizeof(*s));
}

static void m_hold(void *ctx, uint64_t m)
{
    (void)ctx;
    (void)m;
}

static void m_save(void *ctx, uint8_t g, la_pad_t *p)
{
    (void)ctx;
    (void)g;
    memset(p, 0, sizeof(*p));
}

static void m_take(void *ctx, uint8_t g, la_pull_t pull)
{
    (void)ctx;
    (void)g;
    (void)pull;
}

static bool m_driven(void *ctx, uint8_t g)
{
    (void)ctx;
    (void)g;
    return false;
}

static void m_restore(void *ctx, uint8_t g, const la_pad_t *p)
{
    (void)ctx;
    (void)g;
    (void)p;
}

static la_start_t m_start(void *ctx, const la_plan_t *p, const la_req_t *r,
                          void *b, la_ring_t *ring)
{
    (void)ctx;
    (void)p;
    if (g_start != LA_START_OK) {
        return g_start;
    }
    g_raw = b;
    g_raw_head = 0u;
    if (r->mode == LA_MODE_EDGE) {
        memset(g_ring_states, 0, sizeof(g_ring_states));
        memset(g_ring_stamps, 0, sizeof(g_ring_stamps));
        g_ring_head = 0u;
        ring->states = g_ring_states;
        ring->stamps = g_ring_stamps;
        ring->size = RING;
        ring->live = false;
    }
    return LA_START_OK;
}

static uint32_t m_head(void *ctx)
{
    const la_run_t *r = ctx;
    return r->req.mode == LA_MODE_RAW ? g_raw_head : g_ring_head % RING;
}

static bool m_stalled(void *ctx)
{
    (void)ctx;
    return false;
}

static void m_halt(void *ctx)
{
    (void)ctx;
}

static void m_release(void *ctx)
{
    (void)ctx;
}

static uint32_t m_now(void *ctx)
{
    (void)ctx;
    return g_now;
}

static const la_ops_t k_ops = {
    m_bank, m_pins, m_hold, m_save, m_take, m_driven, m_restore,
    m_start, m_head, m_stalled, m_halt, m_release, m_now,
};

static uint8_t       g_buf[BUF] __attribute__((aligned(4)));
static la_run_t      g_run;
static la_page_run_t g_ad;
static la_page_t     g_page;
static const la_gate_t k_safe = { false, false };

static void fresh(void)
{
    g_bank = LA_BANK_SAFE;
    g_start = LA_START_OK;
    g_now = 1000u;
    la_run_init(&g_run, &la_board_module, &k_ops, &g_run, g_buf, BUF);
    la_page_init(&g_page, la_page_run_init(&g_ad, &g_run));
}

/* ------------------------------------------- the pages, called directly */

static la_link_t t_read(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                        uint16_t *regs)
{
    (void)ctx;
    if (!link_window_ok(off, count)) {
        return LA_LINK_LOST;
    }
    if (page == LINK_PAGE_LA_CTL) {
        la_page_ctl_read(&g_page, off, count, regs);
    } else {
        la_page_data_read(&g_page, off, count, regs);
    }
    return LA_LINK_OK;
}

static la_link_t t_write(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                         const uint16_t *regs)
{
    (void)ctx;
    if (!link_window_ok(off, count)) {
        return LA_LINK_LOST;
    }
    const uint8_t nack = page == LINK_PAGE_LA_CTL
        ? la_page_ctl_write(&g_page, off, count, regs, &k_safe)
        : la_page_data_write(&g_page, off, count, regs);
    return nack == 0u ? LA_LINK_OK : LA_LINK_REFUSED;
}

static const la_transport_t k_t = { t_read, t_write, NULL };

static la_ctl_t status(void)
{
    la_ctl_t c;
    memset(&c, 0, sizeof(c));
    (void)la_xfer_status(&k_t, &c);
    return c;
}

/* ARM through LA_CTL with the next SEQ; the REF it got. */
static link_la_ref_t arm(const la_req_t *q)
{
    const la_ctl_t c = status();
    CHECK_EQ(la_xfer_command(&k_t, LINK_LA_OP_ARM, (uint16_t)(c.seq + 1u), q),
             LA_LINK_OK);
    return status().ref;
}

static link_la_ref_t command(link_la_op_t op)
{
    const la_ctl_t c = status();
    CHECK_EQ(la_xfer_command(&k_t, op, (uint16_t)(c.seq + 1u), NULL),
             LA_LINK_OK);
    return status().ref;
}

static la_req_t raw_request(void)
{
    la_req_t q;
    la_req_default(&q);
    q.pins[0] = 13u;
    q.pin_count = 1u;
    q.mode = LA_MODE_RAW;
    q.rate_hz = 1000000u;
    q.trig.kind = LA_TRIG_NONE;
    q.pre_pct = 0u;
    return q;
}

/* ---------------------------------------------------------------- cases */

TEST_CASE(a_raw_capture_is_armed_run_and_fetched_through_the_pages)
{
    fresh();
    const la_req_t q = raw_request();
    CHECK_EQ(status().state, LINK_LA_IDLE);
    CHECK_EQ(status().gen, 0);
    CHECK(status().flags & LINK_LC_F_SOURCE);
    CHECK_EQ(arm(&q), LINK_LA_REF_NONE);
    la_ctl_t c = status();
    CHECK_EQ(c.state, LINK_LA_RUN);   /* no trigger: it fired at arming */
    CHECK_EQ(c.gen, 1);
    CHECK_EQ(c.format, LINK_LA_FMT_RAW4);
    CHECK_EQ(c.span_base, 13);
    CHECK_EQ(c.span_width, 1);
    CHECK_EQ(c.rate_hz, 1000000u);
    CHECK_EQ(c.bytes, 0u);

    /* The engine fills the buffer: 400 samples of 4 bits. */
    for (uint32_t i = 0; i < BUF; ++i) {
        g_raw[i] = (uint8_t)(i * 37u + 5u);
    }
    g_raw_head = 2u * BUF;
    la_run_pass(&g_run, false);
    /* Ended, its CRC not yet known: not offered for a fetch. */
    c = status();
    if (!g_run.crc_ok) {
        CHECK_EQ(c.state, LINK_LA_RUN);
        la_fetch_t f;
        CHECK(!la_fetch_begin(&f, &c, g_buf, BUF));
    }
    for (int i = 0; i < 4 && !g_run.crc_ok; ++i) {
        la_run_pass(&g_run, false);
    }
    c = status();
    CHECK_EQ(c.state, LINK_LA_DONE);
    CHECK_EQ(c.end, LINK_LA_END_FULL);
    CHECK_EQ(c.count, 2u * BUF);
    CHECK_EQ(c.bytes, BUF);
    CHECK_EQ(c.blocks, 4);
    CHECK_EQ(c.crc, la_crc32(0u, g_buf, BUF));
    /* The session's CRC-32 is the link's. */
    CHECK_EQ(c.crc, base_crc32_small(0u, g_buf, BUF));

    uint8_t got[BUF];
    la_fetch_t f;
    CHECK(la_fetch_begin(&f, &c, got, sizeof(got)));
    la_fetch_state_t st = LA_FETCH_RUNNING;
    for (int i = 0; i < 20 && st == LA_FETCH_RUNNING; ++i) {
        st = la_fetch_step(&f, &k_t, 2u);
    }
    CHECK_EQ(st, LA_FETCH_DONE);
    CHECK_EQ(memcmp(got, g_buf, BUF), 0);
}

TEST_CASE(an_edge_capture_waits_for_its_trigger_and_reads_in_edge_layout)
{
    fresh();
    la_req_t q;
    la_req_default(&q);
    q.pins[0] = 13u;
    q.pin_count = 1u;
    q.trig.kind = LA_TRIG_EDGE;
    q.pre_pct = 0u;
    CHECK_EQ(arm(&q), LINK_LA_REF_NONE);
    /* Event 0 only: the trigger waits for a change. */
    g_ring_states[0] = 0u;
    g_ring_stamps[0] = 10u;
    g_ring_head = 1u;
    g_now = 2000u;
    la_run_pass(&g_run, false);
    la_ctl_t c = status();
    CHECK_EQ(c.state, LINK_LA_WAIT);
    CHECK_EQ(c.format, LINK_LA_FMT_EDGE);
    CHECK_EQ(c.trig, LINK_LA_NO_TRIG);
    /* A change of the pin: it fires. */
    g_ring_states[1] = 1u;
    g_ring_stamps[1] = 20u;
    g_ring_states[2] = 0u;
    g_ring_stamps[2] = 30u;
    g_ring_head = 3u;
    la_run_pass(&g_run, false);
    c = status();
    CHECK_EQ(c.state, LINK_LA_RUN);
    CHECK(c.trig != LINK_LA_NO_TRIG);

    CHECK_EQ(command(LINK_LA_OP_STOP), LINK_LA_REF_NONE);
    for (int i = 0; i < 4 && !g_run.crc_ok; ++i) {
        la_run_pass(&g_run, false);
    }
    c = status();
    CHECK_EQ(c.state, LINK_LA_DONE);
    CHECK_EQ(c.end, LINK_LA_END_STOP);
    CHECK(c.count > 0u);
    CHECK_EQ(c.bytes, c.count * LA_EVENT_BYTES);
    uint8_t s[64];
    CHECK_EQ(la_run_read(&g_run, 0u, s, c.bytes), c.bytes);
    CHECK_EQ(c.crc, base_crc32_small(0u, s, c.bytes));
    CHECK_EQ(command(LINK_LA_OP_CLEAR), LINK_LA_REF_NONE);
    CHECK_EQ(status().state, LINK_LA_IDLE);
}

TEST_CASE(gen_counts_a_capture_the_console_started)
{
    fresh();
    const la_req_t q = raw_request();
    CHECK_EQ(arm(&q), LINK_LA_REF_NONE);
    CHECK_EQ(status().gen, 1);
    CHECK_EQ(status().gen, 1);   /* looking again counts nothing */
    CHECK(la_run_stop(&g_run));
    g_now += 5000u;
    /* `la arm` on the console, past the pages. */
    CHECK_EQ(la_run_arm(&g_run, &q, NULL, 0u), LA_ARM_OK);
    CHECK_EQ(status().gen, 2);
    /* Two console captures between two page reads count two. */
    CHECK(la_run_stop(&g_run));
    CHECK_EQ(la_run_arm(&g_run, &q, NULL, 0u), LA_ARM_OK);
    CHECK(la_run_stop(&g_run));
    CHECK_EQ(la_run_arm(&g_run, &q, NULL, 0u), LA_ARM_OK);
    CHECK_EQ(status().gen, 4);
    /* A capture cleared before any read counts all the same. */
    CHECK(la_run_stop(&g_run));
    CHECK_EQ(la_run_arm(&g_run, &q, NULL, 0u), LA_ARM_OK);
    CHECK(la_run_stop(&g_run));
    CHECK(la_run_clear(&g_run));
    CHECK_EQ(status().state, LINK_LA_IDLE);
    CHECK_EQ(status().gen, 5);
    /* A refused start counts nothing. */
    g_start = LA_START_NO_PIO;
    CHECK(la_run_arm(&g_run, &q, NULL, 0u) == LA_ARM_ENGINE);
    CHECK_EQ(status().gen, 5);
    g_start = LA_START_OK;
    /* At 65535 the next start is 1: 0 stays "none yet". */
    g_run.gen = 0xFFFFu;
    CHECK_EQ(la_run_arm(&g_run, &q, NULL, 0u), LA_ARM_OK);
    CHECK_EQ(status().gen, 1);
}

TEST_CASE(gen_counts_a_start_and_stop_between_reads)
{
    /* Codex's case: armed through the pages, then the console starts and
     * stops another between two reads: GEN 3 after a first page capture
     * and a second. */
    fresh();
    const la_req_t q = raw_request();
    CHECK_EQ(arm(&q), LINK_LA_REF_NONE);
    CHECK_EQ(command(LINK_LA_OP_STOP), LINK_LA_REF_NONE);
    la_run_pass(&g_run, false);   /* the stopped capture's CRC */
    CHECK_EQ(arm(&q), LINK_LA_REF_NONE);
    CHECK_EQ(status().gen, 2);
    CHECK(la_run_stop(&g_run));
    CHECK_EQ(la_run_arm(&g_run, &q, NULL, 0u), LA_ARM_OK);
    CHECK(la_run_stop(&g_run));
    CHECK_EQ(status().gen, 3);
}

TEST_CASE(each_refusal_of_the_session_reads_as_lactls_ref)
{
    fresh();
    la_req_t q = raw_request();

    /* An ARM the session counts as pending: the bank. */
    g_bank = LA_BANK_PENDING;
    CHECK_EQ(arm(&q), LINK_LA_REF_ARMED);
    g_bank = LA_BANK_SAFE;

    /* The configuration check, with its reason and pin. */
    q.pins[0] = 26u;
    CHECK_EQ(arm(&q), LINK_LA_REF_CONFIG);
    CHECK_EQ(status().cfg_err, LA_E_ADC);
    CHECK_EQ(status().cfg_gpio, 26);
    q.pins[0] = 13u;

    /* No PIO block. */
    g_start = LA_START_NO_PIO;
    CHECK_EQ(arm(&q), LINK_LA_REF_NO_ROOM);
    g_start = LA_START_OK;
    CHECK_EQ(status().state, LINK_LA_IDLE);

    /* A capture runs: ARM and CLEAR refused, STOP keeps it. */
    CHECK_EQ(arm(&q), LINK_LA_REF_NONE);
    CHECK_EQ(arm(&q), LINK_LA_REF_RUNNING);
    CHECK_EQ(command(LINK_LA_OP_CLEAR), LINK_LA_REF_RUNNING);
    CHECK_EQ(command(LINK_LA_OP_STOP), LINK_LA_REF_NONE);
    CHECK_EQ(g_run.state, LA_DONE);
    CHECK_EQ(g_run.end, LA_END_STOP);
}

int main(void)
{
    RUN(a_raw_capture_is_armed_run_and_fetched_through_the_pages);
    RUN(an_edge_capture_waits_for_its_trigger_and_reads_in_edge_layout);
    RUN(gen_counts_a_capture_the_console_started);
    RUN(gen_counts_a_start_and_stop_between_reads);
    RUN(each_refusal_of_the_session_reads_as_lactls_ref);
    return test_summary("la_page_run");
}
