/**
 * @file
 * @brief The LA_CTL and LA_DATA pages (la_page.c) against a capture source
 *         modelled in memory: the SAFE gate on ARM, the bank's ARM ending a
 *         capture and keeping it, the command's SEQ and its repeat, the staged
 *         request and its CRC, the 32-bit fields, and the blocks of LA_DATA.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "base_crc32.h"
#include "la_page.h"
#include "link_crc.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_la.h"
#include "link_version.h"

/* ------------------------------------------------------------ the source */

#define SRC_CAP 2000u

typedef struct {
    la_src_status_t st;
    uint8_t         data[SRC_CAP];
    la_req_t        last_req;
    int             arms, stops, clears, reads;
    link_la_end_t   stop_why;
    link_la_ref_t   arm_answer; /* what arm() says */
    la_err_t        arm_err;
    uint8_t         arm_gpio;
} fake_t;

static fake_t g_src;

/* The member of la_src_t is a non-const void *ctx; this one only reads
 * through it. */
// cppcheck-suppress constParameterCallback
static void src_status(void *ctx, la_src_status_t *out)
{
    *out = ((const fake_t *)ctx)->st;
}

static uint32_t src_read(void *ctx, uint32_t off, uint8_t *dst, uint32_t n)
{
    fake_t *s = (fake_t *)ctx;
    ++s->reads;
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
    ++s->arms;
    s->last_req = *req;
    if (s->arm_answer == LINK_LA_REF_CONFIG) {
        *err = s->arm_err;
        *gpio = s->arm_gpio;
        return LINK_LA_REF_CONFIG;
    }
    if (s->arm_answer != LINK_LA_REF_NONE) {
        return s->arm_answer;
    }
    s->st.state = LINK_LA_WAIT;
    s->st.format = req->mode == LA_MODE_RAW ? LINK_LA_FMT_RAW4
                                            : LINK_LA_FMT_EDGE;
    s->st.span_base = req->pins[0];
    s->st.span_width = 1u;
    s->st.mask = 1u;
    s->st.rate_hz = 1000000u;
    s->st.count = 0u;
    s->st.bytes = 0u;
    s->st.trig = LINK_LA_NO_TRIG;
    s->st.end = LINK_LA_END_NONE;
    ++s->st.gen;
    return LINK_LA_REF_NONE;
}

static void src_stop(void *ctx, link_la_end_t why)
{
    fake_t *s = (fake_t *)ctx;
    ++s->stops;
    s->stop_why = why;
    s->st.state = LINK_LA_DONE;
    s->st.end = why;
}

static void src_clear(void *ctx)
{
    fake_t *s = (fake_t *)ctx;
    ++s->clears;
    s->st.state = LINK_LA_IDLE;
    s->st.bytes = 0u;
}

static const la_src_t k_src = { src_status, src_read, src_arm, src_stop,
                                src_clear, &g_src };

static la_page_t g_p;
static const la_gate_t k_safe = { false, false };
static const la_gate_t k_armed = { true, false };
static const la_gate_t k_update = { false, true };

/* A capture of @p bytes held: data i * 7 + 3, its CRC, as the source ends one. */
static void hold(uint32_t bytes)
{
    for (uint32_t i = 0; i < SRC_CAP; ++i) {
        g_src.data[i] = (uint8_t)(i * 7u + 3u);
    }
    g_src.st.state = LINK_LA_DONE;
    g_src.st.format = LINK_LA_FMT_EDGE;
    g_src.st.end = LINK_LA_END_FULL;
    g_src.st.span_base = 13u;
    g_src.st.span_width = 2u;
    g_src.st.mask = 0x3u;
    g_src.st.rate_hz = 1000000u;
    g_src.st.count = bytes / 5u;
    g_src.st.trig = 7u;
    g_src.st.bytes = bytes;
    g_src.st.crc = base_crc32_small(0u, g_src.data, bytes);
    g_src.st.gen = 9u;
}

static void fresh(void)
{
    memset(&g_src, 0, sizeof(g_src));
    g_src.st.trig = LINK_LA_NO_TRIG;
    g_src.arm_answer = LINK_LA_REF_NONE;
    la_page_init(&g_p, &k_src);
}

static uint16_t ctl(unsigned reg)
{
    uint16_t r[LINK_LC_COUNT];
    la_page_ctl_read(&g_p, 0u, (uint8_t)LINK_LC_COUNT, r);
    return r[reg];
}

static uint32_t ctl32(unsigned reg)
{
    return (uint32_t)ctl(reg) | ((uint32_t)ctl(reg + 1u) << 16);
}

/* The request of an edge capture on GPIO 13 and 14 with a UART trigger. */
static la_req_t a_request(void)
{
    la_req_t r;
    la_req_default(&r);
    r.pins[0] = 13u;
    r.pins[1] = 14u;
    r.pin_count = 2u;
    r.trig.kind = LA_TRIG_UART;
    r.trig.gpio = 13u;
    r.trig.baud = 19200u;
    r.trig.len = 3u;
    r.trig.pattern[0] = 0x55u;
    r.trig.pattern[1] = 0xAAu;
    r.trig.pattern[2] = 0x01u;
    r.pre_pct = 25u;
    r.pull = LA_PULL_UP;
    r.timeout_ms = 600000u;
    r.rate_hz = 123456u;
    return r;
}

/* Stage @p r in frames of 4, as the panel's link sends it. */
static void stage(const la_req_t *r)
{
    uint16_t st[LINK_LC_W_STAGED];
    la_page_stage(r, st);
    for (unsigned i = 0; i < LINK_LC_W_STAGED; i += 4u) {
        CHECK_EQ(la_page_ctl_write(&g_p, (uint8_t)(LINK_LC_W_STAGED0 + i), 4u,
                                   &st[i], &k_safe), 0);
    }
}

/* A command frame: its NACK, or 0. */
static uint8_t command(uint16_t op, uint16_t seq, uint16_t crc,
                       const la_gate_t *g)
{
    const uint16_t f[LINK_LC_W_CMD_FRAME] = { op, seq, crc, 0u };
    return la_page_ctl_write(&g_p, 0u, 4u, f, g);
}

static uint16_t staged_crc(const la_req_t *r)
{
    uint16_t st[LINK_LC_W_STAGED];
    la_page_stage(r, st);
    return link_regs_crc(st, LINK_LC_W_STAGED);
}

/* ARM with @p r, the next SEQ, under @p g. */
static uint8_t arm(const la_req_t *r, const la_gate_t *g)
{
    stage(r);
    return command(LINK_LA_OP_ARM, (uint16_t)(g_p.seq + 1u), staged_crc(r), g);
}

/* ---------------------------------------------------------------- cases */

TEST_CASE(the_crc32_is_the_one_zip_takes)
{
    CHECK_EQ(base_crc32_small(0u, "123456789", 9u), BASE_CRC32_CHECK);
    /* Continued: two halves give the whole. */
    const uint32_t half = base_crc32_small(0u, "1234", 4u);
    CHECK_EQ(base_crc32_small(half, "56789", 5u), BASE_CRC32_CHECK);
    CHECK_EQ(base_crc32_small(0u, "", 0u), 0u);
}

TEST_CASE(the_page_numbers_and_the_minor)
{
    CHECK_EQ(LINK_PAGE_LA_CTL, 0x46u);
    CHECK_EQ(LINK_PAGE_LA_DATA, 0x47u);
    CHECK_EQ(LINK_MINOR_LA, 43u);
    CHECK(LINK_PROTOCOL_MINOR >= LINK_MINOR_LA);
    CHECK_EQ(LINK_LC_COUNT, 22);
    CHECK_EQ(LINK_LC_W_COUNT, 20);
    CHECK_EQ(LINK_LD_COUNT, 32);
    CHECK_EQ(LINK_LD_BYTES, 62u);
    CHECK_EQ(LINK_LA_BYTES_MAX, 4063170u);
}

TEST_CASE(a_build_without_a_source_serves_both_pages_and_starts_nothing)
{
    fresh();
    la_page_init(&g_p, NULL);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_IDLE);
    CHECK_EQ(ctl(LINK_LC_FLAGS) & LINK_LC_F_SOURCE, 0);
    CHECK_EQ(ctl32(LINK_LC_TRIG_LO), LINK_LA_NO_TRIG);
    const la_req_t r = a_request();
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NO_SOURCE);
    CHECK_EQ(command(LINK_LA_OP_STOP, 2u, 0u, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NO_SOURCE);
    CHECK_EQ(command(LINK_LA_OP_CLEAR, 3u, 0u, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NO_SOURCE);
    CHECK_EQ(ctl(LINK_LC_SEQ), 3);

    uint16_t d[LINK_LD_COUNT];
    la_page_data_read(&g_p, 0u, (uint8_t)LINK_LD_COUNT, d);
    CHECK_EQ(d[LINK_LD_BLOCK], LINK_LD_NONE);
    const uint16_t b = 0u;
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &b), LINK_NACK_BUSY);
    la_page_service(&g_p, &k_armed);   /* nothing to end, nothing called */

    /* The driver comes up later. */
    la_page_source(&g_p, &k_src);
    CHECK_EQ(ctl(LINK_LC_FLAGS) & LINK_LC_F_SOURCE, LINK_LC_F_SOURCE);
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NONE);
    CHECK_EQ(g_src.arms, 1);
}

TEST_CASE(arm_is_refused_unless_the_bank_is_safe)
{
    fresh();
    const la_req_t r = a_request();
    CHECK_EQ(arm(&r, &k_armed), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_ARMED);
    CHECK_EQ(arm(&r, NULL), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_ARMED);
    CHECK_EQ(arm(&r, &k_update), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_UPDATE);
    /* ARMED is the answer whatever else is wrong: a bad CRC as well. */
    stage(&r);
    CHECK_EQ(command(LINK_LA_OP_ARM, (uint16_t)(g_p.seq + 1u), 0x1234u,
                     &k_armed), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_ARMED);
    CHECK_EQ(g_src.arms, 0);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_IDLE);

    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NONE);
    CHECK_EQ(g_src.arms, 1);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_WAIT);
}

TEST_CASE(the_request_crosses_the_staged_registers_whole)
{
    fresh();
    const la_req_t r = a_request();
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(g_src.arms, 1);
    const la_req_t *got = &g_src.last_req;
    CHECK_EQ(got->pin_count, 2);
    CHECK_EQ(got->pins[0], 13);
    CHECK_EQ(got->pins[1], 14);
    CHECK_EQ(got->mode, LA_MODE_EDGE);
    CHECK_EQ(got->pull, LA_PULL_UP);
    CHECK_EQ(got->rate_hz, 123456u);
    CHECK_EQ(got->trig.kind, LA_TRIG_UART);
    CHECK_EQ(got->trig.gpio, 13);
    CHECK_EQ(got->trig.baud, 19200u);
    CHECK_EQ(got->trig.len, 3);
    CHECK_EQ(memcmp(got->trig.pattern, r.trig.pattern, LA_PATTERN_MAX), 0);
    CHECK_EQ(got->pre_pct, 25);
    CHECK_EQ(got->timeout_ms, 600000u);

    /* Four pins, 8 pattern bytes, a level trigger: every byte its place. */
    la_req_t w = r;
    w.pins[2] = 15u;
    w.pins[3] = 0u;
    w.pin_count = 4u;
    w.mode = LA_MODE_RAW;
    w.trig.kind = LA_TRIG_LEVEL;
    w.trig.level = 1u;
    w.trig.len = 8u;
    for (unsigned i = 0; i < 8u; ++i) {
        w.trig.pattern[i] = (uint8_t)(0xF0u + i);
    }
    uint16_t st[LINK_LC_W_STAGED];
    la_req_t back;
    la_page_stage(&w, st);
    CHECK(la_page_unstage(st, &back));
    CHECK_EQ(back.pin_count, 4);
    CHECK_EQ(back.pins[3], 0);
    CHECK_EQ(back.mode, LA_MODE_RAW);
    CHECK_EQ(back.trig.level, 1);
    CHECK_EQ(memcmp(back.trig.pattern, w.trig.pattern, 8u), 0);

    /* No request stages no pin. */
    la_page_stage(NULL, st);
    CHECK(la_page_unstage(st, &back));
    CHECK_EQ(back.pin_count, 0);
}

TEST_CASE(a_staged_request_that_cannot_be_one_is_refused)
{
    fresh();
    la_req_t r = a_request();

    /* The CRC of other registers. */
    stage(&r);
    CHECK_EQ(command(LINK_LA_OP_ARM, 1u, (uint16_t)(staged_crc(&r) ^ 1u),
                     &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_STAGED);

    /* A pin after a gap. */
    uint16_t st[LINK_LC_W_STAGED];
    la_page_stage(&r, st);
    st[0] = 0x0DFFu;   /* pin 0 none, pin 1 GPIO 13 */
    for (unsigned i = 0; i < LINK_LC_W_STAGED; i += 4u) {
        CHECK_EQ(la_page_ctl_write(&g_p, (uint8_t)(LINK_LC_W_STAGED0 + i), 4u,
                                   &st[i], &k_safe), 0);
    }
    CHECK_EQ(command(LINK_LA_OP_ARM, 2u, link_regs_crc(st, LINK_LC_W_STAGED),
                     &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_RANGE);
    la_req_t back;
    CHECK(!la_page_unstage(st, &back));

    /* A pattern of 9 bytes. */
    r.trig.len = 9u;
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_RANGE);
    CHECK_EQ(g_src.arms, 0);
}

TEST_CASE(the_configuration_check_says_what_it_refused)
{
    fresh();
    const la_req_t r = a_request();
    g_src.arm_answer = LINK_LA_REF_CONFIG;
    g_src.arm_err = LA_E_CAN;
    g_src.arm_gpio = 9u;
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_CONFIG);
    CHECK_EQ(ctl(LINK_LC_CFG), (uint16_t)(LA_E_CAN | (9u << 8)));

    g_src.arm_answer = LINK_LA_REF_NO_ROOM;
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NO_ROOM);
    /* The next ARM clears what the last one named. */
    CHECK_EQ(ctl(LINK_LC_CFG), (uint16_t)(LA_OK | (LA_NO_GPIO << 8)));
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_IDLE);
}

TEST_CASE(a_command_is_taken_once_in_its_seq)
{
    fresh();
    const la_req_t r = a_request();
    CHECK_EQ(ctl(LINK_LC_SEQ), 0);
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_SEQ), 1);
    /* A repeat: acknowledged, not done again. */
    CHECK_EQ(command(LINK_LA_OP_ARM, 1u, staged_crc(&r), &k_safe), 0);
    CHECK_EQ(g_src.arms, 1);
    /* The same SEQ with another operation is no repeat. */
    CHECK_EQ(command(LINK_LA_OP_STOP, 1u, 0u, &k_safe), LINK_NACK_BAD_VALUE);
    /* An old SEQ and a skipped one. */
    CHECK_EQ(command(LINK_LA_OP_STOP, 0u, 0u, &k_safe), LINK_NACK_BAD_VALUE);
    CHECK_EQ(command(LINK_LA_OP_STOP, 3u, 0u, &k_safe), LINK_NACK_BAD_VALUE);
    CHECK_EQ(g_src.stops, 0);
    CHECK_EQ(command(LINK_LA_OP_STOP, 2u, 0u, &k_safe), 0);
    CHECK_EQ(g_src.stops, 1);
    CHECK_EQ(ctl(LINK_LC_SEQ), 2);

    /* SEQ wraps at 65536. */
    g_p.seq = 0xFFFFu;
    g_p.op = LINK_LA_OP_NONE;
    CHECK_EQ(command(LINK_LA_OP_CLEAR, 0u, 0u, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_SEQ), 0);
    CHECK_EQ(g_src.clears, 1);
}

TEST_CASE(a_write_that_is_no_command_frame_is_refused)
{
    fresh();
    const uint16_t f[LINK_LC_W_COUNT] = { LINK_LA_OP_STOP, 1u, 0u, 0u };
    CHECK_EQ(la_page_ctl_write(&g_p, 0u, 0u, f, &k_safe), 0);
    CHECK_EQ(la_page_ctl_write(&g_p, 0u, 3u, f, &k_safe), LINK_NACK_BAD_RANGE);
    CHECK_EQ(la_page_ctl_write(&g_p, 1u, 3u, f, &k_safe), LINK_NACK_BAD_RANGE);
    CHECK_EQ(la_page_ctl_write(&g_p, 3u, 1u, f, &k_safe), LINK_NACK_BAD_RANGE);
    CHECK_EQ(la_page_ctl_write(&g_p, 16u, 5u, f, &k_safe), LINK_NACK_BAD_RANGE);
    CHECK_EQ(la_page_ctl_write(&g_p, 20u, 1u, f, &k_safe), LINK_NACK_BAD_RANGE);
    const uint16_t none[4] = { LINK_LA_OP_NONE, 1u, 0u, 0u };
    CHECK_EQ(la_page_ctl_write(&g_p, 0u, 4u, none, &k_safe),
             LINK_NACK_BAD_VALUE);
    const uint16_t past[4] = { LINK_LA_OP_COUNT, 1u, 0u, 0u };
    CHECK_EQ(la_page_ctl_write(&g_p, 0u, 4u, past, &k_safe),
             LINK_NACK_BAD_VALUE);
    const uint16_t three[4] = { LINK_LA_OP_STOP, 1u, 0u, 1u };
    CHECK_EQ(la_page_ctl_write(&g_p, 0u, 4u, three, &k_safe),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(ctl(LINK_LC_SEQ), 0);

    /* One write of all 20 registers: staged first, then the command. */
    const la_req_t r = a_request();
    uint16_t all[LINK_LC_W_COUNT];
    la_page_stage(&r, &all[LINK_LC_W_STAGED0]);
    all[LINK_LC_W_CMD] = LINK_LA_OP_ARM;
    all[LINK_LC_W_SEQ] = 1u;
    all[LINK_LC_W_CRC] = staged_crc(&r);
    all[LINK_LC_W_ZERO] = 0u;
    CHECK_EQ(la_page_ctl_write(&g_p, 0u, (uint8_t)LINK_LC_W_COUNT, all,
                               &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NONE);
    CHECK_EQ(g_src.arms, 1);
}

TEST_CASE(stop_keeps_the_data_and_clear_drops_it)
{
    fresh();
    const la_req_t r = a_request();
    /* Nothing runs: STOP does nothing and says so with REF NONE. */
    CHECK_EQ(command(LINK_LA_OP_STOP, 1u, 0u, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_NONE);
    CHECK_EQ(g_src.stops, 0);

    CHECK_EQ(arm(&r, &k_safe), 0);
    g_src.st.state = LINK_LA_RUN;
    /* Neither ARM nor CLEAR while it runs. */
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_RUNNING);
    CHECK_EQ(command(LINK_LA_OP_CLEAR, (uint16_t)(g_p.seq + 1u), 0u, &k_safe),
             0);
    CHECK_EQ(ctl(LINK_LC_REF), LINK_LA_REF_RUNNING);
    CHECK_EQ(g_src.arms, 1);
    CHECK_EQ(g_src.clears, 0);

    CHECK_EQ(command(LINK_LA_OP_STOP, (uint16_t)(g_p.seq + 1u), 0u, &k_safe),
             0);
    CHECK_EQ(g_src.stops, 1);
    CHECK_EQ(g_src.stop_why, LINK_LA_END_STOP);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_DONE);
    CHECK_EQ(ctl(LINK_LC_END), LINK_LA_END_STOP);

    CHECK_EQ(command(LINK_LA_OP_CLEAR, (uint16_t)(g_p.seq + 1u), 0u, &k_safe),
             0);
    CHECK_EQ(g_src.clears, 1);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_IDLE);
}

TEST_CASE(the_banks_arm_ends_a_capture_and_keeps_it)
{
    fresh();
    const la_req_t r = a_request();
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_WAIT);
    /* SAFE: the capture runs on. */
    la_page_service(&g_p, &k_safe);
    CHECK_EQ(g_src.stops, 0);
    /* The bank arms: at once, with END ARMED; the data stays. */
    hold(100u);
    g_src.st.state = LINK_LA_RUN;
    la_page_service(&g_p, &k_armed);
    CHECK_EQ(g_src.stops, 1);
    CHECK_EQ(g_src.stop_why, LINK_LA_END_ARMED);
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_DONE);
    CHECK_EQ(ctl(LINK_LC_END), LINK_LA_END_ARMED);
    CHECK_EQ(ctl32(LINK_LC_BYTES_LO), 100u);
    CHECK_EQ(ctl(LINK_LC_BLOCKS), 2);
    CHECK_EQ(g_src.clears, 0);
    /* A capture held is not ended again, and nothing is cleared. */
    la_page_service(&g_p, &k_armed);
    CHECK_EQ(g_src.stops, 1);
    /* A bank not known counts as ARMED. */
    g_src.st.state = LINK_LA_WAIT;
    la_page_service(&g_p, NULL);
    CHECK_EQ(g_src.stops, 2);
}

TEST_CASE(lactl_reports_the_capture_in_32_bit_halves)
{
    fresh();
    hold(1000u);
    g_src.st.mask = 0x00030001u;
    g_src.st.rate_hz = 25000000u;
    g_src.st.count = 0x00012345u;
    g_src.st.trig = 0x00010002u;
    g_src.st.flags = LINK_LC_F_OVERFLOW | LINK_LC_F_WATCHED;
    CHECK_EQ(ctl(LINK_LC_STATE), LINK_LA_DONE);
    CHECK_EQ(ctl(LINK_LC_FORMAT), LINK_LA_FMT_EDGE);
    CHECK_EQ(ctl(LINK_LC_SPAN), (uint16_t)(13u | (2u << 8)));
    CHECK_EQ(ctl32(LINK_LC_MASK_LO), 0x00030001u);
    CHECK_EQ(ctl32(LINK_LC_RATE_LO), 25000000u);
    CHECK_EQ(ctl32(LINK_LC_COUNT_LO), 0x00012345u);
    CHECK_EQ(ctl32(LINK_LC_TRIG_LO), 0x00010002u);
    CHECK_EQ(ctl32(LINK_LC_BYTES_LO), 1000u);
    CHECK_EQ(ctl32(LINK_LC_CRC_LO), base_crc32_small(0u, g_src.data, 1000u));
    CHECK_EQ(ctl(LINK_LC_BLOCKS), 17);   /* 16 x 62 = 992, and 8 more */
    CHECK_EQ(ctl(LINK_LC_GEN), 9);
    CHECK_EQ(ctl(LINK_LC_END), LINK_LA_END_FULL);
    CHECK_EQ(ctl(LINK_LC_FLAGS), LINK_LC_F_SOURCE | LINK_LC_F_OVERFLOW
                                     | LINK_LC_F_WATCHED);
    /* A window of the page reads the same registers. */
    uint16_t w[3];
    la_page_ctl_read(&g_p, (uint8_t)LINK_LC_BYTES_LO, 3u, w);
    CHECK_EQ(w[0], 1000u);
    CHECK_EQ(w[2], ctl(LINK_LC_CRC_LO));

    /* While it runs: what it is, not what it holds. */
    g_src.st.state = LINK_LA_RUN;
    CHECK_EQ(ctl(LINK_LC_FORMAT), LINK_LA_FMT_EDGE);
    CHECK_EQ(ctl32(LINK_LC_RATE_LO), 25000000u);
    CHECK_EQ(ctl32(LINK_LC_TRIG_LO), 0x00010002u);
    CHECK_EQ(ctl32(LINK_LC_BYTES_LO), 0u);
    CHECK_EQ(ctl32(LINK_LC_CRC_LO), 0u);
    CHECK_EQ(ctl(LINK_LC_BLOCKS), 0);
    CHECK_EQ(ctl(LINK_LC_END), LINK_LA_END_NONE);

    /* Idle: nothing of a capture. */
    g_src.st.state = LINK_LA_IDLE;
    CHECK_EQ(ctl(LINK_LC_FORMAT), LINK_LA_FMT_NONE);
    CHECK_EQ(ctl32(LINK_LC_MASK_LO), 0u);
    CHECK_EQ(ctl32(LINK_LC_TRIG_LO), LINK_LA_NO_TRIG);
    CHECK_EQ(ctl(LINK_LC_GEN), 9);
}

TEST_CASE(ladata_serves_the_block_named_low_byte_first)
{
    fresh();
    hold(130u);   /* 2 blocks of 62 and 6 bytes */
    uint16_t d[LINK_LD_COUNT];
    la_page_data_read(&g_p, 0u, (uint8_t)LINK_LD_COUNT, d);
    CHECK_EQ(d[LINK_LD_BLOCK], 0);
    CHECK_EQ(d[LINK_LD_DATA], (uint16_t)(g_src.data[0] | (g_src.data[1] << 8)));
    CHECK_EQ(d[31], (uint16_t)(g_src.data[60] | (g_src.data[61] << 8)));

    const uint16_t two = 2u;
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &two), 0);
    la_page_data_read(&g_p, 0u, (uint8_t)LINK_LD_COUNT, d);
    CHECK_EQ(d[LINK_LD_BLOCK], 2);
    CHECK_EQ(d[LINK_LD_DATA], (uint16_t)(g_src.data[124] | (g_src.data[125] << 8)));
    CHECK_EQ(d[LINK_LD_DATA + 2], (uint16_t)(g_src.data[128] | (g_src.data[129] << 8)));
    /* Past the capture: zeros. */
    CHECK_EQ(d[LINK_LD_DATA + 3], 0);
    CHECK_EQ(d[31], 0);
    /* A window of the page. */
    uint16_t w[2];
    la_page_data_read(&g_p, 1u, 2u, w);
    CHECK_EQ(w[0], d[1]);
    CHECK_EQ(w[1], d[2]);

    const uint16_t three = 3u;
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &three), LINK_NACK_BAD_VALUE);
    CHECK_EQ(la_page_data_write(&g_p, 1u, 1u, &three), LINK_NACK_READ_ONLY);
    CHECK_EQ(la_page_data_write(&g_p, 0u, 2u, d), LINK_NACK_READ_ONLY);
    CHECK_EQ(la_page_data_write(&g_p, 31u, 2u, d), LINK_NACK_BAD_RANGE);
    CHECK_EQ(la_page_data_write(&g_p, 0u, 0u, d), 0);

    /* While a capture runs no block is served or named. */
    g_src.st.state = LINK_LA_RUN;
    la_page_data_read(&g_p, 0u, (uint8_t)LINK_LD_COUNT, d);
    CHECK_EQ(d[LINK_LD_BLOCK], LINK_LD_NONE);
    CHECK_EQ(d[LINK_LD_DATA], 0);
    const uint16_t zero = 0u;
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &zero), LINK_NACK_BUSY);
}

TEST_CASE(a_capture_longer_than_the_pages_carry_is_not_served)
{
    fresh();
    hold(100u);
    g_src.st.bytes = LINK_LA_BYTES_MAX + 1u;
    CHECK_EQ(ctl(LINK_LC_BLOCKS), 0);
    CHECK_EQ(ctl32(LINK_LC_BYTES_LO), 0u);
    uint16_t d[LINK_LD_COUNT];
    la_page_data_read(&g_p, 0u, (uint8_t)LINK_LD_COUNT, d);
    CHECK_EQ(d[LINK_LD_BLOCK], LINK_LD_NONE);
    const uint16_t zero = 0u;
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &zero), LINK_NACK_BUSY);
    /* The longest one is. */
    g_src.st.bytes = LINK_LA_BYTES_MAX;
    CHECK_EQ(ctl(LINK_LC_BLOCKS), 0xFFFF);
}

TEST_CASE(a_new_capture_and_a_clear_name_block_0_again)
{
    fresh();
    hold(130u);
    const uint16_t two = 2u;
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &two), 0);
    CHECK_EQ(command(LINK_LA_OP_CLEAR, 1u, 0u, &k_safe), 0);
    CHECK_EQ(g_p.block, 0);
    hold(130u);
    CHECK_EQ(la_page_data_write(&g_p, 0u, 1u, &two), 0);
    const la_req_t r = a_request();
    CHECK_EQ(arm(&r, &k_safe), 0);
    CHECK_EQ(g_p.block, 0);
}

int main(void)
{
    RUN(the_crc32_is_the_one_zip_takes);
    RUN(the_page_numbers_and_the_minor);
    RUN(a_build_without_a_source_serves_both_pages_and_starts_nothing);
    RUN(arm_is_refused_unless_the_bank_is_safe);
    RUN(the_request_crosses_the_staged_registers_whole);
    RUN(a_staged_request_that_cannot_be_one_is_refused);
    RUN(the_configuration_check_says_what_it_refused);
    RUN(a_command_is_taken_once_in_its_seq);
    RUN(a_write_that_is_no_command_frame_is_refused);
    RUN(stop_keeps_the_data_and_clear_drops_it);
    RUN(the_banks_arm_ends_a_capture_and_keeps_it);
    RUN(lactl_reports_the_capture_in_32_bit_halves);
    RUN(ladata_serves_the_block_named_low_byte_first);
    RUN(a_capture_longer_than_the_pages_carry_is_not_served);
    RUN(a_new_capture_and_a_clear_name_block_0_again);
    return test_summary("la_page");
}
