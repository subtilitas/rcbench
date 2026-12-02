/**
 * @file test_prn_s001.c
 * @brief The ORGSTA S001 file (protocols/printers/orgsta-s001.prn) on the
 *        engine, against a fake S001 that follows the station's decode of
 *        2026-12-02: 7 credits at the connect, one back after each write,
 *        status 0x10 answered by FF, an open cover silent with the next
 *        write refused (ATT error 0x0E).
 *
 * Cases: the file's values and its match; a PRINT whose writes are the
 * decoded sequence byte for byte, one credit each and none over 180B; the
 * answer joined from pieces with a pushed status between; the QUERY; an
 * open cover before and during a PRINT ends SILENT, within a bound; busy
 * high then low is PRINTED, anything else SENT; flags other than busy and
 * paper out change nothing; paper out is NO_LABEL; the `else SENT` and
 * `write refused` rules of the reader; paper out in either completion
 * poll; the file's 12 x 30mm roll laid out as a narrow label; the T50M Pro
 * file keeps a refused write as WRITE.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "label_layout.h"
#include "prn_fixture.h"
#include "prn_job.h"
#include "print_spec.h"

/** @brief The S001 file, from the suite's directory. */
#define S001_PATH "../../protocols/printers/orgsta-s001.prn"

static char s_txt[PRN_FILE_MAX + 1u];
static size_t s_len;
static prn_spec_t s_s001;
static prn_spec_t s_tmp;
static prn_job_t s_j;
static uint32_t s_now;

/** @brief The fake S001's write credits on FF03: 7 at the connect. */
static unsigned s_credits;
/** @brief The writes handed out, and the longest. */
static unsigned s_writes;
static unsigned s_longest;

/** @brief The last write handed out. */
static struct {
    uint8_t b[PRN_FRAME_MAX];
    uint16_t n;
    prn_write_t kind;
} s_w;

/** @brief A 30-line image of 12B lines: chunks of 288B and 72B. */
static uint8_t s_img[30u * 12u];

/**
 * @brief Run the clock until the job hands out a write, at most @p ms; the
 *        write takes one credit of the fake.
 * @param ms the time
 * @return true when a write went out on a credit
 */
static bool next_write(uint32_t ms)
{
    for (uint32_t i = 0; i <= ms; ++i) {
        const uint8_t *p = NULL;
        uint16_t n = 0u;
        prn_write_t k = PRN_W_REQ;
        if (prn_job_tx(&s_j, s_now, &p, &n, &k)) {
            memcpy(s_w.b, p, n);
            s_w.n = n;
            s_w.kind = k;
            ++s_writes;
            s_longest = (n > s_longest) ? n : s_longest;
            if (s_credits == 0u) {
                return false;
            }
            --s_credits;
            return true;
        }
        if (prn_job_ended(&s_j)) {
            return false;
        }
        s_now++;
    }
    return false;
}

/**
 * @brief The printer takes the write: its link answer, and FF03 "01 01"
 *        gives the credit back.
 */
static void taken(void)
{
    prn_job_written(&s_j, true, s_now);
    ++s_credits;
}

/**
 * @brief Run the clock until the job ends, at most @p ms, writing nothing.
 * @param ms the time
 * @return true when it ended
 */
static bool run_out(uint32_t ms)
{
    for (uint32_t i = 0; i <= ms && !prn_job_ended(&s_j); ++i) {
        prn_job_tick(&s_j, s_now);
        if (!prn_job_ended(&s_j)) {
            s_now++;
        }
    }
    return prn_job_ended(&s_j);
}

/**
 * @brief A status answer FF as the S001 sends it: 2016 x 2mV, the flags,
 *        09 03 32 43, two check bytes, 34 12, 9B.
 * @param flags the flags word
 * @param out   18 bytes
 */
static void status_frame(uint16_t flags, uint8_t out[18])
{
    const uint8_t f[18] = {
        0x64u, 0xFFu, 0x05u, 0x08u, 0x00u, 0xE0u, 0x07u, (uint8_t)flags,
        (uint8_t)(flags >> 8), 0x09u, 0x03u, 0x32u, 0x43u, 0x5Au, 0xA5u,
        0x34u, 0x12u, 0x9Bu,
    };
    memcpy(out, f, sizeof f);
}

/**
 * @brief Send a status answer in one notification.
 * @param flags the flags word
 */
static void status(uint16_t flags)
{
    uint8_t f[18];
    status_frame(flags, f);
    prn_job_rx(&s_j, f, sizeof f, s_now);
}

/** @brief The status request, 0x10, no data. */
static const uint8_t k_status[] = { 0x64u, 0x10u, 0x00u, 0x00u, 0x00u,
                                    0x00u, 0x00u, 0x00u, 0x00u, 0x9Bu };

/**
 * @brief Whether the last write is these bytes.
 * @param b the bytes
 * @param n their count
 * @return true when equal
 */
static bool wrote(const uint8_t *b, size_t n)
{
    return s_w.n == n && memcmp(s_w.b, b, n) == 0 && s_w.kind == PRN_W_REQ;
}

/**
 * @brief Start a PRINT of s_img at @p t with the fake's credits fresh.
 * @param s the spec
 * @param t the clock
 * @return prn_job_start()'s answer
 */
static bool print_start(const prn_spec_t *s, uint32_t t)
{
    for (unsigned i = 0; i < sizeof s_img; ++i) {
        s_img[i] = (uint8_t)(i * 7u + 1u);
    }
    const prn_stream_t z = { s_img, sizeof s_img, 0u, 30u, 12u, 30u };
    s_now = t;
    s_credits = 7u;
    s_writes = 0u;
    s_longest = 0u;
    return prn_job_start(&s_j, s, PRN_JOB_PRINT, &z, t);
}

/**
 * @brief Run a PRINT up to the first status of the busy step: status and
 *        ready answered clear, then speed, density, lead, the raster in
 *        three writes and the gap search.
 * @return true when every write was the decoded one
 */
static bool print_to_busy(void)
{
    static const uint8_t k_speed[] = { 0x64u, 0x0Au, 0x00u, 0x01u, 0x00u,
                                       0x03u, 0x00u, 0x00u, 0x00u, 0x00u,
                                       0x9Bu };
    static const uint8_t k_density[] = { 0x64u, 0x09u, 0x00u, 0x01u, 0x00u,
                                         0x09u, 0x00u, 0x00u, 0x00u, 0x00u,
                                         0x9Bu };
    static const uint8_t k_lead[] = { 0x64u, 0x02u, 0x00u, 0x02u, 0x00u,
                                      0x08u, 0x00u, 0x00u, 0x00u, 0x00u,
                                      0x00u, 0x9Bu };
    static const uint8_t k_search[] = { 0x64u, 0x03u, 0x00u, 0x03u, 0x00u,
                                        0x00u, 0x98u, 0x01u, 0x00u, 0x00u,
                                        0x00u, 0x00u, 0x9Bu };
    bool ok = true;
    for (unsigned i = 0; i < 2u; ++i) { /* status, ready */
        ok = ok && next_write(10u) && wrote(k_status, sizeof k_status);
        taken();
        status(0x0000u);
    }
    const uint8_t *cmds[3] = { k_speed, k_density, k_lead };
    const size_t lens[3] = { sizeof k_speed, sizeof k_density, sizeof k_lead };
    for (unsigned i = 0; i < 3u; ++i) {
        ok = ok && next_write(10u) && wrote(cmds[i], lens[i]);
        taken();
    }
    /* chunk 0: 64 00 00 len 288, 288 bytes, trailer: 298B in 180 + 118 */
    uint8_t f0[298];
    const uint8_t h0[5] = { 0x64u, 0x00u, 0x00u, 0x20u, 0x01u };
    const uint8_t tail[5] = { 0x00u, 0x00u, 0x00u, 0x00u, 0x9Bu };
    memcpy(f0, h0, 5u);
    memcpy(f0 + 5, s_img, 288u);
    memcpy(f0 + 293, tail, 5u);
    ok = ok && next_write(10u) && wrote(f0, 180u);
    taken();
    ok = ok && next_write(10u) && wrote(f0 + 180, 118u);
    taken();
    /* chunk 1: index 1 in the sequence byte, 72 bytes, sent short */
    uint8_t f1[82];
    const uint8_t h1[5] = { 0x64u, 0x00u, 0x01u, 0x48u, 0x00u };
    memcpy(f1, h1, 5u);
    memcpy(f1 + 5, s_img + 288, 72u);
    memcpy(f1 + 77, tail, 5u);
    ok = ok && next_write(10u) && wrote(f1, sizeof f1);
    taken();
    ok = ok && next_write(10u) && wrote(k_search, sizeof k_search);
    taken();
    ok = ok && next_write(10u) && wrote(k_status, sizeof k_status);
    taken();
    return ok;
}

/**
 * @brief Read @p text, with @p from replaced by @p to, into s_tmp.
 * @param from text of the file, once
 * @param to   its replacement
 * @param err  set to the refusal
 * @return prn_parse()'s answer
 */
static bool parse_with(const char *from, const char *to, prn_perr_t *err)
{
    static char buf[PRN_FILE_MAX + 64u];
    const char *at = strstr(s_txt, from);
    if (at == NULL) {
        err->code = 99u;
        return false;
    }
    const size_t head = (size_t)(at - s_txt);
    const size_t nf = strlen(from);
    const size_t nt = strlen(to);
    if (s_len - nf + nt > sizeof buf) {
        err->code = 98u;
        return false;
    }
    memcpy(buf, s_txt, head);
    memcpy(buf + head, to, nt);
    memcpy(buf + head + nt, at + nf, s_len - head - nf);
    return prn_parse(buf, s_len - nf + nt, "orgsta-s001.prn", &s_tmp, err);
}

TEST_CASE(the_file_holds_the_decoded_link_head_and_jobs)
{
    CHECK_STR_EQ(s_s001.id, "orgsta-s001");
    CHECK_STR_EQ(s_s001.name, "S001");
    CHECK_EQ(s_s001.service.len, 2u);
    CHECK_EQ(s_s001.service.b[0], 0xFFu);
    CHECK_EQ(s_s001.service.b[1], 0x00u);
    CHECK_EQ(s_s001.chr[PRN_CHR_CMD].uuid.b[1], 0x02u);
    CHECK_EQ(s_s001.chr[PRN_CHR_RX].uuid.b[1], 0x01u);
    CHECK_EQ(s_s001.chr[PRN_CHR_OTHER].uuid.b[1], 0x03u);
    CHECK_EQ(s_s001.mtu_min, 183u);
    CHECK_EQ(s_s001.frag, 180u);
    CHECK(!s_s001.data_nr && !s_s001.cmd_nr);
    CHECK_EQ(s_s001.head_dots, 96u);
    CHECK_EQ(s_s001.line_bytes, 12u);
    CHECK(s_s001.line_msb && !s_s001.line_black0 && !s_s001.line_reverse);
    CHECK_EQ(s_s001.feed, PRN_EDGE_TOP);
    CHECK_EQ(s_s001.dot0, PRN_EDGE_LEFT);
    CHECK_EQ(s_s001.chunk_size, 288u);
    CHECK(!s_s001.chunk_pad);
    CHECK_EQ(s_s001.chunk_max, 64u);
    CHECK(!s_s001.lzma);
    CHECK_EQ(s_s001.page_size, 0u);
    CHECK_EQ(s_s001.refused, PRN_SILENT);
    CHECK_EQ(s_s001.verdict, PRN_VD_DONE);
    CHECK_EQ(s_s001.nquery, 1u);
    CHECK_EQ(s_s001.nprint, 9u);
    CHECK(s_s001.roll_fixed);
    CHECK_EQ(s_s001.roll_lim[0], 12u);
    CHECK_EQ(s_s001.roll_lim[1], 12u);
    CHECK_EQ(prn_spec_check(&s_s001), 0u);
}

TEST_CASE(the_name_and_the_oui_match_together)
{
    prn_adv_t a = { .addr = { 0x06u, 0x09u, 0x13u, 0x95u, 0x84u, 0xC3u },
                    .addr_public = true, .name = "S001" };
    CHECK_EQ(prn_match(&s_s001, &a), 6u);
    a.name = "S002";
    CHECK_EQ(prn_match(&s_s001, &a), 0u);
    a.name = "S001";
    a.addr_public = false;
    CHECK_EQ(prn_match(&s_s001, &a), 0u);
    a.addr_public = true;
    a.addr[0] = 0xA4u;
    CHECK_EQ(prn_match(&s_s001, &a), 0u);
}

TEST_CASE(a_print_writes_the_decoded_sequence_on_one_credit_each)
{
    if (!print_start(&s_s001, 1000u)) {
        T_FAIL("the PRINT does not start");
        return;
    }
    CHECK(print_to_busy());
    status(0x0008u); /* busy high */
    CHECK(next_write(200u) && wrote(k_status, sizeof k_status));
    taken();
    status(0x0000u); /* busy low */
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_OK);
    CHECK_EQ(s_writes, 11u);
    CHECK(s_longest <= 180u);
    CHECK_EQ(s_credits, 7u);
    uint64_t v = 0u;
    CHECK(prn_job_field(&s_j, PRN_F_BATTERY, &v));
    CHECK_EQ(v, 2016u); /* x 2mV: 4.03V */
}

TEST_CASE(an_answer_joins_from_pieces_and_a_pushed_status_is_one)
{
    /* the QUERY: one status; its answer in three notifications with stray
     * bytes before it */
    s_now = 50u;
    s_credits = 7u;
    if (!prn_job_start(&s_j, &s_s001, PRN_JOB_QUERY, NULL, s_now)) {
        T_FAIL("the QUERY does not start");
        return;
    }
    CHECK(next_write(10u) && wrote(k_status, sizeof k_status));
    taken();
    uint8_t f[18];
    status_frame(0x3000u, f); /* label present bits only */
    const uint8_t junk[3] = { 0x01u, 0x07u, 0x9Bu };
    prn_job_rx(&s_j, junk, sizeof junk, s_now);
    prn_job_rx(&s_j, f, 4u, s_now);
    CHECK(!prn_job_ended(&s_j));
    prn_job_rx(&s_j, f + 4, 9u, s_now);
    CHECK(!prn_job_ended(&s_j));
    prn_job_rx(&s_j, f + 13, 5u, s_now);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_OK);
    uint64_t v = 0u;
    CHECK(prn_job_field(&s_j, PRN_F_X0, &v) && v == 1u);
    CHECK(prn_job_field(&s_j, PRN_F_X1, &v) && v == 1u);
    /* a frame without the 9B tail is dropped and counted */
    CHECK(prn_job_start(&s_j, &s_s001, PRN_JOB_QUERY, NULL, s_now));
    CHECK(next_write(10u));
    taken();
    status_frame(0x0000u, f);
    f[17] = 0x00u;
    prn_job_rx(&s_j, f, sizeof f, s_now);
    CHECK(!prn_job_ended(&s_j));
    CHECK_EQ(s_j.rx_bad, 1u);
    /* the status the S001 pushes every 5s answers the poll it meets */
    status(0x0000u);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_OK);
}

TEST_CASE(an_open_cover_ends_silent_and_never_hangs)
{
    /* before the job: the status is never answered, two tries of 1s */
    s_now = 0u;
    s_credits = 7u;
    CHECK(prn_job_start(&s_j, &s_s001, PRN_JOB_QUERY, NULL, s_now));
    CHECK(next_write(10u));
    taken();
    CHECK(next_write(1100u));
    taken();
    const uint32_t t0 = s_now;
    CHECK(run_out(1100u));
    CHECK_EQ(s_j.err, PRN_SILENT);
    CHECK(s_now - t0 <= 1000u);
    /* the next write refused, ATT error 0x0E: SILENT, not WRITE */
    CHECK(print_start(&s_s001, 5000u));
    CHECK(next_write(10u));
    prn_job_written(&s_j, false, s_now);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_SILENT);
    /* opened during the raster: the second fragment refused */
    CHECK(print_start(&s_s001, 9000u));
    for (unsigned i = 0; i < 2u; ++i) {
        CHECK(next_write(10u));
        taken();
        status(0x0000u);
    }
    for (unsigned i = 0; i < 4u; ++i) {
        CHECK(next_write(10u));
        taken();
    }
    CHECK(next_write(10u));
    CHECK_EQ(s_w.n, 118u);
    prn_job_written(&s_j, false, s_now);
    CHECK_EQ(s_j.err, PRN_SILENT);
    /* opened after the gap search: the polls go unanswered */
    CHECK(print_start(&s_s001, 20000u));
    CHECK(print_to_busy());
    CHECK(run_out(2000u));
    CHECK_EQ(s_j.err, PRN_SILENT);
    /* a write whose link answer never comes */
    CHECK(print_start(&s_s001, 40000u));
    CHECK(next_write(10u));
    CHECK(run_out(2000u));
    CHECK_EQ(s_j.err, PRN_SILENT);
}

TEST_CASE(busy_high_then_low_is_printed_anything_else_sent)
{
    /* busy never high within 3s: SENT */
    CHECK(print_start(&s_s001, 0u));
    CHECK(print_to_busy());
    for (unsigned i = 0; i < 40u && !prn_job_ended(&s_j); ++i) {
        status(0x0000u);
        if (!prn_job_ended(&s_j) && next_write(200u)) {
            taken();
        }
    }
    CHECK(run_out(3000u));
    CHECK_EQ(s_j.err, PRN_SENT);
    CHECK(s_now <= 3500u + 100u + 1000u);
    /* busy high, never low within 15s: SENT */
    CHECK(print_start(&s_s001, 10000u));
    CHECK(print_to_busy());
    status(0x0008u);
    for (unsigned i = 0; i < 200u && !prn_job_ended(&s_j); ++i) {
        if (next_write(200u)) {
            taken();
            status(0x0008u);
        }
    }
    CHECK(run_out(15000u));
    CHECK_EQ(s_j.err, PRN_SENT);
    /* high then low after polls: PRINTED */
    CHECK(print_start(&s_s001, 60000u));
    CHECK(print_to_busy());
    status(0x0000u); /* not yet */
    CHECK(next_write(200u));
    taken();
    status(0x0008u);
    for (unsigned i = 0; i < 3u; ++i) {
        CHECK(next_write(200u));
        taken();
        status(0x0008u);
    }
    CHECK(next_write(200u));
    taken();
    status(0x0000u);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_OK);
}

TEST_CASE(flags_other_than_busy_and_paper_out_change_nothing)
{
    /* every bit but 3, 11, 12 and 13 set, label present bits clear */
    const uint16_t other = (uint16_t)(0xFFFFu & ~0x3808u);
    CHECK(print_start(&s_s001, 0u));
    for (unsigned i = 0; i < 2u; ++i) {
        CHECK(next_write(10u));
        taken();
        status(other);
    }
    CHECK(next_write(10u));
    CHECK_EQ(s_w.b[1], 0x0Au); /* the speed: the job goes on */
    uint64_t v = 1u;
    CHECK(prn_job_field(&s_j, PRN_F_BUSY, &v) && v == 0u);
    CHECK(prn_job_field(&s_j, PRN_F_PAPER_OUT, &v) && v == 0u);
    /* paper out, bit 11: NO_LABEL at the first status */
    CHECK(print_start(&s_s001, 1000u));
    CHECK(next_write(10u));
    taken();
    status(0x0800u);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_NO_LABEL);
    /* busy at the start: polled until clear */
    CHECK(print_start(&s_s001, 2000u));
    CHECK(next_write(10u));
    taken();
    status(0x0008u);
    CHECK(next_write(10u) && wrote(k_status, sizeof k_status));
    taken();
    status(0x0008u);
    CHECK(next_write(200u) && wrote(k_status, sizeof k_status));
    taken();
    status(0x0000u);
    CHECK(next_write(10u));
    CHECK_EQ(s_w.b[1], 0x0Au);
}

TEST_CASE(sent_and_refused_lines_hold_to_their_places)
{
    prn_perr_t e;
    /* else SENT before the data step, or in the QUERY: E15 */
    CHECK(!parse_with("  else BUSY\n", "  else SENT\n", &e));
    CHECK_EQ(e.code, 15u);
    CHECK(!parse_with("  tries 2\n  else SILENT\n", "  tries 2\n  else SENT\n",
                      &e));
    CHECK_EQ(e.code, 15u);
    /* SENT names no check, error or refused write */
    CHECK(!parse_with("error paper_out NO_LABEL", "error paper_out SENT", &e));
    CHECK_EQ(e.code, 7u);
    CHECK(!parse_with("write refused SILENT", "write refused SENT", &e));
    CHECK_EQ(e.code, 7u);
    /* WRITE and LINK are the engine's own */
    CHECK(!parse_with("write refused SILENT", "write refused WRITE", &e));
    CHECK_EQ(e.code, 7u);
    CHECK(!parse_with("write refused SILENT", "write refused SILENT x", &e));
    CHECK_EQ(e.code, 7u);
    CHECK(!parse_with("write refused SILENT",
                      "write refused SILENT\nwrite refused COVER", &e));
    CHECK_EQ(e.code, 8u);
    /* another code is taken; none leaves WRITE */
    CHECK(parse_with("write refused SILENT", "write refused COVER", &e));
    CHECK_EQ(s_tmp.refused, PRN_COVER);
    CHECK(parse_with("write refused SILENT\n", "", &e));
    CHECK_EQ(s_tmp.refused, 0u);
    CHECK(print_start(&s_tmp, 0u));
    CHECK(next_write(10u));
    prn_job_written(&s_j, false, s_now);
    CHECK_EQ(s_j.err, PRN_WRITE);
    /* a spec changed after the read: prn_spec_check() refuses it */
    s_tmp = s_s001;
    s_tmp.refused = PRN_SENT;
    CHECK_EQ(prn_spec_check(&s_tmp), 7u);
    s_tmp.refused = PRN_WRITE;
    CHECK_EQ(prn_spec_check(&s_tmp), 7u);
    s_tmp.refused = PRN_ROLL;
    CHECK_EQ(prn_spec_check(&s_tmp), 0u);
    s_tmp = s_s001;
    s_tmp.step[s_tmp.query[0]].else_err = PRN_SENT;
    CHECK_EQ(prn_spec_check(&s_tmp), 15u);
}

TEST_CASE(the_files_roll_lays_out_as_a_narrow_label)
{
    label_geom_t g;
    print_geom_of(&s_s001, &g);
    const label_roll_t roll = { 12u, 30u };
    uint16_t w = 0u;
    uint16_t lines = 0u;
    CHECK_EQ(label_roll_check_geom(&g, &roll, &w, NULL, &lines), LABEL_OK);
    CHECK_EQ(w, 96u);
    CHECK_EQ(lines, 232u);
    static uint8_t bits[12u * 232u];
    static label_info_t info;
    label_bmp_t bmp = { .bits = bits, .cap = sizeof bits };
    const label_text_t t = { .id = "KST_X10-0000A", .dut = "" };
    CHECK_EQ(label_layout_geom(&g, &roll, &t, &bmp, &info), LABEL_OK);
    CHECK_EQ(info.module, 3u);
    CHECK_EQ(label_layout_test_geom(&g, &roll, "0.23.17", &bmp, &info),
             LABEL_OK);
}

TEST_CASE(paper_out_in_either_completion_poll_ends_no_label)
{
    /* busy poll */
    CHECK(print_start(&s_s001, 0u));
    CHECK(print_to_busy());
    status(0x0800u);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_NO_LABEL);
    /* idle poll, after busy went high */
    CHECK(print_start(&s_s001, 10000u));
    CHECK(print_to_busy());
    status(0x0008u);
    CHECK(next_write(200u) && wrote(k_status, sizeof k_status));
    taken();
    status(0x0808u);
    CHECK(prn_job_ended(&s_j));
    CHECK_EQ(s_j.err, PRN_NO_LABEL);
}

TEST_CASE(the_t50m_pro_keeps_a_refused_write_as_write)
{
    static prn_spec_t t50m;
    if (!prn_load_t50m(&t50m, NULL, NULL)) {
        T_FAIL("the T50M Pro file does not parse");
        return;
    }
    CHECK_EQ(t50m.refused, 0u);
    s_now = 0u;
    CHECK(prn_job_start(&s_j, &t50m, PRN_JOB_QUERY, NULL, s_now));
    const uint8_t *p = NULL;
    uint16_t n = 0u;
    prn_write_t k = PRN_W_REQ;
    CHECK(prn_job_tx(&s_j, s_now, &p, &n, &k));
    prn_job_written(&s_j, false, s_now);
    CHECK_EQ(s_j.err, PRN_WRITE);
}

int main(void)
{
    s_len = prn_read(S001_PATH, s_txt, sizeof s_txt - 1u);
    s_txt[s_len] = '\0';
    prn_perr_t err;
    if (!prn_parse(s_txt, s_len, "orgsta-s001.prn", &s_s001, &err)) {
        printf("%s: E%02u line %u\n", S001_PATH, err.code, err.line);
        return 1;
    }
    RUN(the_file_holds_the_decoded_link_head_and_jobs);
    RUN(the_name_and_the_oui_match_together);
    RUN(a_print_writes_the_decoded_sequence_on_one_credit_each);
    RUN(an_answer_joins_from_pieces_and_a_pushed_status_is_one);
    RUN(an_open_cover_ends_silent_and_never_hangs);
    RUN(busy_high_then_low_is_printed_anything_else_sent);
    RUN(flags_other_than_busy_and_paper_out_change_nothing);
    RUN(sent_and_refused_lines_hold_to_their_places);
    RUN(the_files_roll_lays_out_as_a_narrow_label);
    RUN(paper_out_in_either_completion_poll_ends_no_label);
    RUN(the_t50m_pro_keeps_a_refused_write_as_write);
    return test_summary("prn_s001");
}
