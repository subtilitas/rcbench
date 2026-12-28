/**
 * @file
 * @brief The label printer's controller (print_ctl.h) driven by its
 *        printer file: the built-in T50M Pro file, its profile and its
 *        scan match, each
 *        value the controller takes from a file at its ends (the least MTU,
 *        the roll limits, the heap block's cap, a stream without
 *        compression, the dictionary in the stream's header),
 *        print_ctl_driver()'s refusals, print_ctl_no_driver() ending every
 *        request with NO PRINTER FILE, a request waiting for the driver
 *        on its way (print_ctl_drv_wait()), and the roll a file of `roll
 *        source fixed` takes from print_ctl_roll(), whose new pick drops
 *        the roll read.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "print_rig.h"
#include "prn_builtin.h"
#include "wireless_printer.h"
#include "../../shared/ui/label/print_ctl_test.h"

/** @brief The rig, too big for a stack frame. */
static pr_rig_t s_r;
/** @brief A spec a case changes. */
static prn_spec_t s_spec;
/** @brief The stream a label must carry. */
static uint8_t s_want[SIM_STREAM_MAX];

/** @brief Fail the case and return when @p c is false. */
#define REQUIRE(c)                                                         \
    do {                                                                   \
        if (!(c)) {                                                        \
            T_FAIL("required: %s", #c);                                    \
            return;                                                        \
        }                                                                  \
    } while (0)

/**
 * @brief The built-in T50M Pro spec in s_spec.
 * @return true when it parsed
 */
static bool t50m(void)
{
    prn_perr_t err;
    return print_builtin_spec(PRINT_BUILTIN_T50M, &s_spec, &err)
           && err.code == 0u;
}

/**
 * @brief A rig with s_spec as the driver.
 * @param r the rig
 * @return print_ctl_driver()'s answer
 */
static bool rig_with_spec(pr_rig_t *r)
{
    pr_init(r);
    return print_ctl_driver(&r->c, &s_spec, r->now);
}

/**
 * @brief End the request in work and hand its block back: an abort, the run
 *        to its end, every block given also freed.
 * @param r the rig
 */
static void end_job(pr_rig_t *r)
{
    print_req_t q;
    memset(&q, 0, sizeof q);
    q.kind = PRINT_REQ_ABORT;
    (void)print_ctl_request(&r->c, &q, r->now);
    CHECK(pr_run(r, 20000u));
    pr_wait(r, 10u);
    CHECK_EQ(r->frees, r->allocs);
    CHECK(r->c.blk == NULL);
}

TEST_CASE(the_built_in_file_is_the_t50m_pro_with_the_supvan_profile)
{
    REQUIRE(prn_builtin_n == 1u);
    CHECK_STR_EQ(prn_builtin[0].name, "supvan-t50m-pro.prn");
    REQUIRE(t50m());
    CHECK_STR_EQ(s_spec.id, "supvan-t50m-pro");
    CHECK_EQ(s_spec.mtu_min, 131);
    prn_perr_t err;
    CHECK(!print_builtin_spec("niimbot-b1", &s_spec, &err));
    CHECK_EQ(err.code, 0u);
    CHECK(!print_builtin_spec("", &s_spec, &err));
    CHECK(!print_builtin_spec("supvan-t50m-pro.prn", &s_spec, &err));
    /* the profile: the vendor service, FFE1 STREAM, FFE9 CMD, FFEA named,
     * each in 16 bits; the prefix A4:93:40; the CCCD after FFE1 */
    static print_ctl_t c;
    print_ctl_init(&c, "0.0.0");
    REQUIRE(c.spec_ok);
    const bleu_profile_t *p = print_ctl_profile(&c);
    REQUIRE(p != NULL);
    static const uint8_t svc[16] = { 0x12, 0xA2, 0x4D, 0x2E, 0xFE, 0x14,
                                     0x48, 0x8E, 0x93, 0xD2, 0x17, 0x3C,
                                     0xFF, 0xE0, 0x00, 0x00 };
    CHECK(memcmp(p->svc, svc, 16u) == 0);
    REQUIRE(p->chr_n == 3u);
    CHECK_EQ(p->chr[0].role, BLEU_ROLE_STREAM);
    CHECK_EQ(p->chr[0].uuid16, 0xFFE1u);
    CHECK(p->chr[0].uuid == NULL);
    CHECK_EQ(p->chr[1].role, BLEU_ROLE_CMD);
    CHECK_EQ(p->chr[1].uuid16, 0xFFE9u);
    CHECK_EQ(p->chr[2].role, BLEU_ROLE_NONE);
    CHECK_EQ(p->chr[2].uuid16, 0xFFEAu);
    for (unsigned i = 0u; i < 3u; ++i) {
        CHECK_EQ(p->chr[i].flags, 0u);
    }
    CHECK_EQ(p->conn.itvl_min, 16u);
    CHECK_EQ(p->conn.itvl_max, 32u);
    CHECK_EQ(p->conn.latency, 0u);
    CHECK_EQ(p->conn.supervision, 400u);
    CHECK_EQ(p->conn.scan_itvl, BLEU_CONN_SCAN_ITVL);
    CHECK_EQ(p->conn.scan_window, BLEU_CONN_SCAN_WINDOW);
    CHECK(p->cccd_next);
    /* the scan lists by the file's match lines, over this one file */
    CHECK(c.b.match_fn == prn_ble_match);
    CHECK(c.b.match_ctx == &c.files);
    CHECK_EQ(c.files.n, 1u);
    CHECK(c.files.spec[0] == &c.spec);
}

TEST_CASE(a_file_with_another_mtu_min_refuses_at_it)
{
    /* the rig's exchange answers 240: a file asking 241 takes no job, one
     * asking 240 prints */
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.mtu_min = 241u;
    s_spec.frag = 128u;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.phase, PRINT_FAILED);
    CHECK_EQ(r->c.err, PRINT_ERR_MTU);
    CHECK_EQ(r->cmds, 0u);
    s_spec.mtu_min = 240u;
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.phase, PRINT_DONE);
    CHECK_EQ(r->c.err, PRINT_OK);
}

TEST_CASE(the_files_roll_limits_refuse_a_roll_before_the_block)
{
    /* the rig's roll is 40 x 30mm */
    pr_rig_t *r = &s_r;
    static const struct {
        uint8_t lim[4];
        uint8_t err;
    } k[] = {
        { { 15u, 39u, 20u, 100u }, PRINT_ERR_LARGE },
        { { 41u, 48u, 20u, 100u }, PRINT_ERR_SMALL },
        { { 15u, 48u, 20u, 29u }, PRINT_ERR_LARGE },
        { { 15u, 48u, 31u, 100u }, PRINT_ERR_SMALL },
        { { 40u, 40u, 30u, 30u }, PRINT_OK },
    };
    for (unsigned i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        REQUIRE(t50m());
        memcpy(s_spec.roll_lim, k[i].lim, 4u);
        REQUIRE(rig_with_spec(r));
        const label_roll_t roll = { 40u, 30u };
        label_bmp_t bmp;
        const size_t n = pr_expect(&roll, "KST_X10-0000A", "", "0.23.17",
                                   s_want, sizeof s_want, &bmp);
        r->sim.expect = s_want;
        r->sim.expect_len = (uint32_t)n;
        CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
        CHECK(pr_run(r, 10000u));
        CHECK_EQ(r->c.err, k[i].err);
        CHECK_EQ(r->allocs, k[i].err == PRINT_OK ? 1u : 0u);
        CHECK_EQ(sim_count(&r->sim, SV_C_START), k[i].err == PRINT_OK);
    }
}

TEST_CASE(a_label_whose_block_passes_the_cap_is_too_large_and_asks_none)
{
    /* one head line a page: 224 pages of 4,096 bytes, over 131,072 */
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.page_lines = 1u;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.phase, PRINT_FAILED);
    CHECK_EQ(r->c.err, PRINT_ERR_LARGE);
    CHECK_EQ(r->allocs, 0u);
    CHECK_EQ(r->last_want, 0u);
    CHECK_EQ(sim_count(&r->sim, SV_C_START), 0u);
    /* the T50M Pro's largest label, 48 x 100mm, stays under it */
    REQUIRE(t50m());
    REQUIRE(rig_with_spec(r));
    r->sim.roll.w_mm = 48u;
    r->sim.roll.h_mm = 100u;
    CHECK(pr_ask(r, PRINT_REQ_TEST, NULL, NULL));
    CHECK(pr_run_to(r, PRINT_SENDING, 10000u));
    CHECK_EQ(r->allocs, 1u);
    CHECK(r->last_want <= PRINT_BLOCK_MAX);
    CHECK(r->last_want > 90000u);
    end_job(r);
}

TEST_CASE(a_file_without_compression_sends_its_pages_as_they_are)
{
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.lzma = false;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    REQUIRE(pr_run_to(r, PRINT_SENDING, 10000u));
    /* 224 lines: 3 pages of 4,096 bytes, the stream their bytes; the block
     * holds no page of its own */
    CHECK_EQ(r->c.bufs, 3u);
    CHECK_EQ(r->c.zlen, 3u * 4096u);
    CHECK(r->c.buf == NULL);
    static uint8_t page[4096];
    prn_ctx_t ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.var[PRN_V_MLEAD] = s_spec.mlead;
    ctx.var[PRN_V_MTRAIL] = s_spec.mtrail;
    ctx.var[PRN_V_DENSITY] = s_spec.density;
    ctx.var[PRN_V_LINE_BYTES] = s_spec.line_bytes;
    for (uint32_t i = 0u; i < 3u; ++i) {
        REQUIRE(prn_page_fill(&s_spec, &ctx, r->c.bmp.bits, r->c.bmp.lines,
                              i, page));
        CHECK(memcmp(r->c.stream + (size_t)i * 4096u, page, 4096u) == 0);
    }
    CHECK_EQ(r->c.job.frames, 25u);
    end_job(r);
}

TEST_CASE(the_files_dictionary_goes_into_the_stream_header)
{
    /* the literal stream is the T50M Pro's but for bytes 1 to 4 */
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.lzma_dict = 16384u;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    const label_roll_t roll = { 40u, 30u };
    label_bmp_t bmp;
    const size_t n = pr_expect(&roll, "KST_X10-0000A", "", "0.23.17", s_want,
                               sizeof s_want, &bmp);
    REQUIRE(n > 13u);
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    REQUIRE(pr_run_to(r, PRINT_SENDING, 10000u));
    REQUIRE(r->c.zlen == n);
    CHECK_EQ(r->c.stream[0], 0x5Du);
    CHECK_EQ(r->c.stream[1], 0x00u);
    CHECK_EQ(r->c.stream[2], 0x40u);
    CHECK_EQ(r->c.stream[3], 0x00u);
    CHECK_EQ(r->c.stream[4], 0x00u);
    CHECK_EQ(s_want[2], 0x20u);
    CHECK(memcmp(r->c.stream + 5, s_want + 5, n - 5u) == 0);
    end_job(r);
}

TEST_CASE(a_file_that_writes_without_response_does_so_for_every_length)
{
    /* write cmd nr: every 16B command goes without response; the T50M
     * Pro's own file writes none so */
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    CHECK(r->cmds > 0u);
    CHECK_EQ(r->nr_writes, 0u);
    REQUIRE(t50m());
    s_spec.cmd_nr = true;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    CHECK(r->nr_writes >= 3u);
    CHECK_EQ(r->cmds, 0u);
    CHECK_EQ(r->bad_ext, 0u);
}

TEST_CASE(a_page_head_reads_the_roll_it_was_laid_out_for)
{
    /* the page head's byte 3 (50 in the T50M Pro file) as {roll_w:u8},
     * byte 7 as {roll_h:u8}: 40 and 30 on the rig's roll */
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.lzma = false;
    prn_tok_t *t = &s_spec.tok[s_spec.page_head.first];
    REQUIRE(t[2].type == PRN_T_BYTE && t[2].x == 0x50u);
    t[2].type = PRN_T_VAR;
    t[2].x = PRN_E_U8;
    t[2].a = (int8_t)PRN_V_ROLL_W;
    REQUIRE(t[5].type == PRN_T_BYTE && t[5].x == 0x00u);
    t[5].type = PRN_T_VAR;
    t[5].x = PRN_E_U8;
    t[5].a = (int8_t)PRN_V_ROLL_H;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    REQUIRE(pr_run_to(r, PRINT_SENDING, 10000u));
    for (unsigned i = 0u; i < r->c.bufs; ++i) {
        CHECK_EQ(r->c.stream[(size_t)i * 4096u + 3u], 40u);
        CHECK_EQ(r->c.stream[(size_t)i * 4096u + 7u], 30u);
    }
    end_job(r);
}

TEST_CASE(a_fixed_roll_file_prints_on_its_first_roll)
{
    /* roll source fixed, one roll of 40 x 30mm gap 3mm, no roll fields
     * in the answers: the label is laid out for that roll */
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.roll_fixed = true;
    s_spec.nroll = 1u;
    s_spec.roll[0] = (prn_roll_t){ .w = 40u, .h = 30u, .gap = 3u };
    uint8_t k = 0u;
    for (uint8_t i = 0u; i < s_spec.nfield; ++i) {
        const uint8_t n = s_spec.field[i].name;
        if (n != PRN_F_ROLL_W && n != PRN_F_ROLL_H && n != PRN_F_ROLL_GAP) {
            s_spec.field[k++] = s_spec.field[i];
        }
    }
    s_spec.nfield = k;
    for (uint8_t i = 0u; i < s_spec.nstep; ++i) {
        s_spec.step[i].ncheck = 0u;
        s_spec.step[i].roll = false;
    }
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    const label_roll_t roll = { 40u, 30u };
    label_bmp_t bmp;
    const size_t n = pr_expect(&roll, "KST_X10-0000A", "", "0.23.17", s_want,
                               sizeof s_want, &bmp);
    r->sim.expect = s_want;
    r->sim.expect_len = (uint32_t)n;
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    CHECK_EQ(r->c.roll.w_mm, 40u);
    CHECK_EQ(r->c.roll.h_mm, 30u);
    CHECK_EQ(r->c.roll.gap_mm, 3u);
    CHECK(r->sim.printed);
    CHECK_EQ(r->frees, r->allocs);
}

TEST_CASE(the_driver_is_refused_while_a_job_runs_and_for_a_bad_spec)
{
    pr_rig_t *r = &s_r;
    pr_init(r);
    REQUIRE(t50m());
    s_spec.mtu_min = 200u;
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(!print_ctl_driver(&r->c, &s_spec, r->now));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    CHECK_EQ(r->c.spec.mtu_min, 131u);
    /* a scan refuses it too */
    CHECK(pr_ask(r, PRINT_REQ_SCAN, NULL, NULL));
    CHECK(!print_ctl_driver(&r->c, &s_spec, r->now));
    pr_wait(r, BLEU_SCAN_MS + 2000u);
    /* a spec the check refuses leaves the driver */
    s_spec.head_dots = 0u;
    CHECK(!print_ctl_driver(&r->c, &s_spec, r->now));
    CHECK(r->c.spec_ok);
    CHECK_EQ(r->c.spec.mtu_min, 131u);
    /* a spec the profile refuses too */
    REQUIRE(t50m());
    s_spec.chr[PRN_CHR_DATA] = s_spec.chr[PRN_CHR_OTHER];
    s_spec.chr[PRN_CHR_DATA].props = PRN_P_WRITE;
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    CHECK(!print_ctl_driver(&r->c, &s_spec, r->now));
    CHECK(r->c.spec_ok);
    /* taken between requests: the lingering link ends, the roll is unknown */
    REQUIRE(t50m());
    CHECK(r->c.roll_known);
    CHECK(print_ctl_driver(&r->c, &s_spec, r->now));
    CHECK(!r->c.roll_known);
    CHECK_EQ(r->c.left, -1);
    pr_wait(r, 100u);
    CHECK(!r->connected);
}

TEST_CASE(a_controller_without_a_valid_file_makes_no_link)
{
    pr_rig_t *r = &s_r;
    pr_init(r);
    r->c.spec_ok = false;
    CHECK(print_ctl_profile(&r->c) == NULL);
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    CHECK_EQ(r->c.phase, PRINT_FAILED);
    CHECK_EQ(r->c.err, PRINT_ERR_NO_FILE);
    pr_wait(r, 100u);
    CHECK_EQ(r->connects, 0u);
}

TEST_CASE(no_driver_ends_every_request_with_no_printer_file)
{
    pr_rig_t *r = &s_r;
    pr_init(r);
    /* Refused while a job runs: the file stays. */
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(!print_ctl_no_driver(&r->c, r->now));
    CHECK(pr_run(r, 10000u));
    CHECK(r->c.spec_ok);
    /* Refused while a scan runs. */
    CHECK(pr_ask(r, PRINT_REQ_SCAN, NULL, NULL));
    CHECK(!print_ctl_no_driver(&r->c, r->now));
    pr_wait(r, BLEU_SCAN_MS + 2000u);
    /* Taken: the link ends, the roll is unknown, the view says so. */
    const unsigned links = r->connects;
    CHECK(print_ctl_no_driver(&r->c, r->now));
    CHECK(!r->c.spec_ok);
    CHECK(!r->c.roll_known);
    CHECK(print_ctl_profile(&r->c) == NULL);
    print_view_t v;
    print_ctl_view_of(&r->c, &v);
    CHECK(!v.has_file);
    CHECK_STR_EQ(v.drv, "");
    /* Each request ends at once, no Bluetooth action. */
    CHECK(pr_ask(r, PRINT_REQ_LABEL, "KST_X10-0000A", ""));
    CHECK_EQ(r->c.phase, PRINT_FAILED);
    CHECK_EQ(r->c.err, PRINT_ERR_NO_FILE);
    CHECK(pr_ask(r, PRINT_REQ_TEST, NULL, NULL));
    CHECK_EQ(r->c.err, PRINT_ERR_NO_FILE);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK_EQ(r->c.err, PRINT_ERR_NO_FILE);
    pr_wait(r, 1000u);
    CHECK_EQ(r->connects, links);
    CHECK_EQ(print_err_text(PRINT_ERR_NO_FILE), TX_PRINT_ERR_NO_FILE);
    CHECK_EQ(print_err_text(PRINT_ERR_ENGINE), TX_PRINT_ERR_ENGINE);
    /* A file again: the next request links. */
    REQUIRE(t50m());
    CHECK(print_ctl_driver(&r->c, &s_spec, r->now));
    print_ctl_view_of(&r->c, &v);
    CHECK(v.has_file);
    CHECK_STR_EQ(v.drv, "supvan-t50m-pro");
    CHECK_EQ(v.drv_version, 1u);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    CHECK(r->connects > links);
    CHECK(!print_ctl_no_driver(NULL, r->now));
}

TEST_CASE(a_file_of_fixed_rolls_takes_the_roll_picked)
{
    pr_rig_t *r = &s_r;
    REQUIRE(t50m());
    s_spec.roll_fixed = true;
    s_spec.nroll = 2u;
    s_spec.roll[0] = (prn_roll_t){ 40u, 30u, 3u };
    s_spec.roll[1] = (prn_roll_t){ 48u, 40u, 2u };
    REQUIRE(prn_spec_check(&s_spec) == 0u);
    REQUIRE(rig_with_spec(r));
    print_view_t v;
    print_ctl_view_of(&r->c, &v);
    CHECK(v.roll_fixed);
    CHECK_EQ(v.nroll, 2u);
    CHECK_EQ(v.rolls[1].w, 48u);
    CHECK_EQ(v.roll_pick, 0u);
    /* The second picked: the QUERY's roll is it, not the printer's. */
    print_ctl_roll(&r->c, 48u, 40u);
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.roll_pick, 1u);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.w_mm, 48u);
    CHECK_EQ(v.h_mm, 40u);
    CHECK_EQ(v.gap_mm, 2u);
    /* A pick the file does not list: its first roll. */
    print_ctl_roll(&r->c, 99u, 99u);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.roll_pick, 0u);
    CHECK_EQ(v.w_mm, 40u);
    CHECK_EQ(v.gap_mm, 3u);
    /* A file that reads its roll ignores the pick. */
    REQUIRE(t50m());
    REQUIRE(rig_with_spec(r));
    print_ctl_roll(&r->c, 48u, 40u);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    print_ctl_view_of(&r->c, &v);
    CHECK(!v.roll_fixed);
    CHECK_EQ(v.w_mm, 40u);
    CHECK_EQ(v.h_mm, 30u);
}

/**
 * @brief s_spec as the T50M file with two fixed rolls, 40x30 and 48x40.
 * @return true when the spec passes prn_spec_check()
 */
static bool fixed_rolls(void)
{
    if (!t50m()) {
        return false;
    }
    s_spec.roll_fixed = true;
    s_spec.nroll = 2u;
    s_spec.roll[0] = (prn_roll_t){ 40u, 30u, 3u };
    s_spec.roll[1] = (prn_roll_t){ 48u, 40u, 2u };
    return prn_spec_check(&s_spec) == 0u;
}

TEST_CASE(a_request_waits_for_the_driver_on_its_way)
{
    pr_rig_t *r = &s_r;
    pr_init(r);
    /* A BIND to a printer of another file: its driver is on its way. */
    print_ctl_drv_wait(&r->c, true);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    print_view_t v;
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.phase, PRINT_CONNECTING);
    CHECK_EQ(v.kind, PRINT_REQ_QUERY);
    CHECK(print_ctl_busy(&r->c));
    /* Another request and a scan are refused; nothing links. */
    CHECK(!pr_ask(r, PRINT_REQ_TEST, NULL, NULL));
    CHECK(!pr_ask(r, PRINT_REQ_SCAN, NULL, NULL));
    pr_wait(r, 1000u);
    CHECK_EQ(r->connects, 0u);
    /* The driver comes in although the request waits, then it runs. */
    REQUIRE(fixed_rolls());
    print_ctl_roll(&r->c, 48u, 40u);
    CHECK(print_ctl_driver(&r->c, &s_spec, r->now));
    pr_wait(r, 100u);
    CHECK_EQ(r->connects, 0u);
    print_ctl_drv_wait(&r->c, false);
    CHECK(pr_run(r, 10000u));
    CHECK_EQ(r->c.err, PRINT_OK);
    CHECK(r->connects > 0u);
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.w_mm, 48u);
    CHECK_EQ(v.h_mm, 40u);
    /* An abort ends a waiting request without a link. */
    const unsigned links = r->connects;
    pr_wait(r, PRINT_LINGER_MS + 1000u);
    print_ctl_drv_wait(&r->c, true);
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_ask(r, PRINT_REQ_ABORT, NULL, NULL));
    CHECK_EQ(r->c.phase, PRINT_FAILED);
    CHECK_EQ(r->c.err, PRINT_ERR_ABORTED);
    CHECK(!print_ctl_busy(&r->c));
    print_ctl_drv_wait(&r->c, false);
    pr_wait(r, 1000u);
    CHECK_EQ(r->connects, links);
    print_ctl_drv_wait(NULL, true);
}

TEST_CASE(a_new_roll_pick_drops_the_roll_read)
{
    pr_rig_t *r = &s_r;
    REQUIRE(fixed_rolls());
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    print_view_t v;
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.w_mm, 40u);
    /* Another roll picked: the 40x30 of the last job is not shown. */
    print_ctl_roll(&r->c, 48u, 40u);
    CHECK(!r->c.roll_known);
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.w_mm, 0u);
    CHECK_EQ(v.h_mm, 0u);
    CHECK_EQ(v.roll_pick, 1u);
    /* A file that reads its roll keeps the roll read. */
    REQUIRE(t50m());
    REQUIRE(rig_with_spec(r));
    CHECK(pr_ask(r, PRINT_REQ_QUERY, NULL, NULL));
    CHECK(pr_run(r, 10000u));
    print_ctl_roll(&r->c, 40u, 30u);
    CHECK(r->c.roll_known);
}

int main(void)
{
    RUN(the_built_in_file_is_the_t50m_pro_with_the_supvan_profile);
    RUN(a_file_with_another_mtu_min_refuses_at_it);
    RUN(the_files_roll_limits_refuse_a_roll_before_the_block);
    RUN(a_label_whose_block_passes_the_cap_is_too_large_and_asks_none);
    RUN(a_file_without_compression_sends_its_pages_as_they_are);
    RUN(the_files_dictionary_goes_into_the_stream_header);
    RUN(a_file_that_writes_without_response_does_so_for_every_length);
    RUN(a_page_head_reads_the_roll_it_was_laid_out_for);
    RUN(a_fixed_roll_file_prints_on_its_first_roll);
    RUN(the_driver_is_refused_while_a_job_runs_and_for_a_bad_spec);
    RUN(a_controller_without_a_valid_file_makes_no_link);
    RUN(no_driver_ends_every_request_with_no_printer_file);
    RUN(a_file_of_fixed_rolls_takes_the_roll_picked);
    RUN(a_request_waits_for_the_driver_on_its_way);
    RUN(a_new_roll_pick_drops_the_roll_read);
    return test_summary("print_ctl_spec");
}
