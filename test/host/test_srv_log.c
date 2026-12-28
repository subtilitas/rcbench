/**
 * @file
 * @brief The servo node's log (shared/ui/node_link/srv_log.c): when RSRVnnn.CSV
 *        runs, its header and rows, its gaps, the logger's word, and LOGS
 *        reading the file back (shared/logfile).
 *
 * The failures this is about: a log that does not start at ARM or does
 * not end at SAFE, an auto log started again in the ARMED time STOP LOG
 * ended, a manual log ended by SAFE or written while USER LOGS is off, a
 * gap not counted or a repeat written twice, a row whose empty cell reads
 * as 0, a file wider than the reader takes, a file LOGS does not know,
 * and a log that runs on after the card refused its file.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "log_csv.h"
#include "log_fields.h"
#include "log_name.h"
#include "log_preset.h"
#include "srv_log.h"
#include "../../shared/ui/node_link/srv_log_test.h"

#include <stdio.h>
#include <string.h>

/** @brief The rows posted, as the logger would write them. */
static char g_file[64 * SRV_LOG_LINE_MAX];
static size_t g_len;     /**< bytes in g_file */
static int    g_posts;   /**< rows taken */
static bool   g_full;    /**< the queue refuses */
static srv_log_req_t g_last; /**< the last row taken */

/** @brief The logger's queue: a row appended to g_file. */
static bool post(void *ctx, const srv_log_req_t *r)
{
    (void)ctx;
    if (g_full) {
        return false;
    }
    if (g_len == 0u) {
        g_len += srv_log_header(g_file, sizeof(g_file));
    }
    g_len += srv_log_row(&r->win, r->t_ms, g_file + g_len, sizeof(g_file) - g_len);
    ++g_posts;
    g_last = *r;
    return true;
}

static const srv_log_io_t k_io = { post, NULL, NULL };

/** @brief A fresh log and file. */
static void fresh(srv_log_t *m)
{
    srv_log_init(m);
    g_len = 0u;
    g_file[0] = '\0';
    g_posts = 0;
    g_full = false;
}

/**
 * @brief A packet numbered @p num at @p ms: S1 PASS-THROUGH with all its
 *        figures, S2 BENCH with no current samples, the rest OFF.
 */
static srv_win_rec_t rec(uint16_t num, uint32_t ms, uint8_t state)
{
    srv_win_rec_t r;
    memset(&r, 0, sizeof(r));
    r.ms = ms;
    r.win.num = num;
    r.win.state = state;
    r.win.flags = RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    r.win.src = (uint32_t)RCNODE_SSRC_PASS | ((uint32_t)RCNODE_SSRC_BENCH << 2);
    r.win.have_i = 0x0001u;
    r.win.have_v = 0x0003u;
    r.win.ch[0].in_us = 1502u;
    r.win.ch[0].out_us = 1503u;
    r.win.ch[0].mean_ma = 480;
    r.win.ch[0].max_ma = 1920;
    r.win.ch[0].mean_mv = 5980u;
    r.win.ch[1].out_us = 1500u;
    r.win.ch[1].mean_mv = 6010u;
    return r;
}

/** @brief What the log follows. */
static srv_log_in_t in(bool up, bool armed, bool auto_on, bool user_on)
{
    const srv_log_in_t i = { up, armed, auto_on, user_on };
    return i;
}

TEST_CASE(an_auto_log_runs_from_arm_to_safe)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, false, true, true);
    srv_log_step(&m, &i);
    CHECK(!m.on);
    CHECK_EQ(srv_log_level(&m), 0u);
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
    CHECK_EQ(m.by, SRV_LOG_BY_ARM);
    CHECK_EQ(srv_log_level(&m), 1u);
    srv_win_rec_t r = rec(10u, 5000u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &k_io));
    CHECK_EQ(g_last.user, 0u);
    CHECK_EQ(g_last.t_ms, 0u);
    r = rec(11u, 5050u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &k_io));
    CHECK_EQ(g_last.t_ms, 50u);
    i.armed = false;
    srv_log_step(&m, &i);
    CHECK(!m.on);
    CHECK_EQ(srv_log_level(&m), 0u);
    CHECK_EQ(m.rows, 2u);
    /* No row after the end. */
    r = rec(12u, 5100u, RCNODE_SRV_SAFE);
    CHECK(!srv_log_take(&m, &r, &k_io));
    /* The next ARMED time is the next log. */
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
    CHECK_EQ(srv_log_level(&m), 2u);
    CHECK_EQ(m.rows, 0u);
}

TEST_CASE(auto_logs_off_writes_no_auto_log)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, true, false, true);
    srv_log_step(&m, &i);
    CHECK(!m.on);
    /* Switched on in the ARMED time: a log starts; off again: it ends. */
    i.auto_on = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
    i.auto_on = false;
    srv_log_step(&m, &i);
    CHECK(!m.on);
}

TEST_CASE(stop_log_holds_the_armed_time_without_a_log)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, true, true, true);
    srv_log_step(&m, &i);
    CHECK(m.on);
    if (!(m.on)) {
        return;
    }
    srv_log_stop(&m);
    CHECK(!m.on);
    srv_log_step(&m, &i);
    CHECK(!m.on);
    /* SAFE, then ARMED again: a new log. */
    i.armed = false;
    srv_log_step(&m, &i);
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
    srv_log_stop(NULL);
}

TEST_CASE(a_manual_log_runs_through_arm_and_safe_until_stop)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, false, true, false);
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_USER_OFF);
    CHECK(!m.on);
    i.user_on = true;
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_OK);
    CHECK_EQ(m.by, SRV_LOG_BY_USER);
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_RUNNING);
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
    CHECK_EQ(m.by, SRV_LOG_BY_USER);    /* no auto log beside it */
    CHECK_EQ(srv_log_level(&m), 1u);
    const srv_win_rec_t r = rec(1u, 10u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &k_io));
    CHECK_EQ(g_last.user, 1u);
    i.armed = false;
    srv_log_step(&m, &i);
    CHECK(m.on);
    srv_log_stop(&m);
    CHECK(!m.on);
    i.up = false;
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_NO_NODE);
    CHECK_EQ(srv_log_start(NULL, &i), SRV_LOG_NO_NODE);
}

TEST_CASE(the_node_going_ends_either_log)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, false, true, true);
    const srv_log_why_t why = srv_log_start(&m, &i);
    CHECK_EQ(why, SRV_LOG_OK);
    i.up = false;
    srv_log_step(&m, &i);
    CHECK(!m.on);
    i = in(true, true, true, true);
    srv_log_step(&m, &i);
    CHECK(m.on);
    if (!(m.on)) {
        return;
    }
    i.up = false;
    srv_log_step(&m, &i);
    CHECK(!m.on);
}

TEST_CASE(gaps_count_the_missing_window_numbers_and_a_repeat_is_skipped)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, true, true, true);
    srv_log_step(&m, &i);
    srv_win_rec_t r = rec(65534u, 0u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &k_io));
    r = rec(65535u, 50u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &k_io));
    r = rec(65535u, 60u, RCNODE_SRV_ARMED);
    CHECK(!srv_log_take(&m, &r, &k_io));    /* the same window again */
    r = rec(3u, 250u, RCNODE_SRV_ARMED);     /* 0, 1, 2 lost, across the wrap */
    CHECK(srv_log_take(&m, &r, &k_io));
    CHECK_EQ(m.gaps, 3u);
    CHECK_EQ(m.rows, 3u);
    r = rec(3000u, 300u, RCNODE_SRV_ARMED);  /* a restart: no gap */
    CHECK(srv_log_take(&m, &r, &k_io));
    CHECK_EQ(m.gaps, 3u);
    /* A full queue: the row is counted as dropped. */
    g_full = true;
    r = rec(3001u, 350u, RCNODE_SRV_ARMED);
    CHECK(!srv_log_take(&m, &r, &k_io));
    CHECK_EQ(m.dropped, 1u);
    CHECK(!srv_log_take(&m, NULL, &k_io));
}

TEST_CASE(the_header_and_a_row_carry_57_cells_with_empty_for_none)
{
    char line[SRV_LOG_LINE_MAX];
    const size_t n = srv_log_header(line, sizeof(line));
    CHECK(n > 0u);
    if (!(n > 0u)) {
        return;
    }
    CHECK(n < (size_t)LOG_ROW_MAX);
    int cells = 1;
    for (size_t k = 0; k < n; ++k) {
        cells += line[k] == ';' ? 1 : 0;
    }
    CHECK_EQ(cells, SRV_LOG_COLS);
    CHECK_EQ(SRV_LOG_COLS, 57);
    static const char k_head[] = "time (ms);window;state;s1 source;s1 out (us);"
                                 "s1 in (us);s1 current (mA);s1 max (mA);"
                                 "s1 voltage (mV);s2 source";
    CHECK(strncmp(line, k_head, sizeof(k_head) - 1u) == 0);
    CHECK(strstr(line, ";s9 voltage (mV)\n") != NULL);
    const srv_win_rec_t r = rec(42u, 0u, RCNODE_SRV_ARMED);
    CHECK(srv_log_row(&r.win, 1234u, line, sizeof(line)) > 0u);
    static const char k_row[] = "1234;42;ARMED;PASS;1503;1502;480;1920;5980;"
                                "BENCH;1500;;;;6010;OFF;;;;;;OFF";
    CHECK(strncmp(line, k_row, sizeof(k_row) - 1u) == 0);
    CHECK(strstr(line, ";OFF;;;;;\n") != NULL);
    /* Without PASS the sources are empty; a short buffer writes nothing. */
    srv_win_rec_t q = r;
    q.win.flags = 0u;
    CHECK(srv_log_row(&q.win, 0u, line, sizeof(line)) > 0u);
    CHECK(strncmp(line, "0;42;ARMED;;1503", 16) == 0);
    CHECK_EQ(srv_log_row(&r.win, 0u, line, 20u), 0u);
    CHECK_STR_EQ(line, "");
    CHECK_EQ(srv_log_header(line, 20u), 0u);
    CHECK_EQ(srv_log_row(NULL, 0u, line, sizeof(line)), 0u);
    CHECK_STR_EQ(srv_log_state(RCNODE_SRV_SAFE), "SAFE");
    CHECK_STR_EQ(srv_log_state(RCNODE_SRV_ARM_WAIT), "ARMING");
    CHECK_STR_EQ(srv_log_state(RCNODE_SRV_ARM_WRITE), "ARMING");
    CHECK_STR_EQ(srv_log_state(RCNODE_SRV_ARM_ASK), "CONFIRM");
    CHECK_STR_EQ(srv_log_state(9u), "");
}

TEST_CASE(the_card_refusing_the_file_ends_the_log_and_holds_the_armed_time)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, true, true, true);
    srv_log_step(&m, &i);
    CHECK(m.on);
    if (!(m.on)) {
        return;
    }
    srv_log_card_t c;
    memset(&c, 0, sizeof(c));
    c.id = m.id;
    c.st = SRV_LOG_CARD_OPEN;
    snprintf(c.name, sizeof(c.name), "RSRV007.CSV");
    srv_log_card(&m, &c);
    CHECK(m.on);
    CHECK_STR_EQ(m.card.name, "RSRV007.CSV");
    /* A word about another log is not taken. */
    c.id = m.id + 5u;
    c.st = SRV_LOG_CARD_FULL;
    srv_log_card(&m, &c);
    CHECK(m.on);
    c.id = m.id;
    c.st = SRV_LOG_CARD_FULL;
    srv_log_card(&m, &c);
    CHECK(!m.on);
    srv_log_step(&m, &i);
    CHECK(!m.on);        /* not again in this ARMED time */
    c.st = SRV_LOG_CARD_FAILED;
    srv_log_card(&m, &c);
    CHECK(!m.on);
    srv_log_card(NULL, &c);
    srv_log_card(&m, NULL);
}

/** @brief The analysis of g_file (static: 64 columns of it). */
static log_analysis_t g_an;

TEST_CASE(logs_reads_an_rsrv_file_and_plots_s1_to_s4_current_over_time)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, true, true, true);
    srv_log_step(&m, &i);
    for (uint16_t n = 1; n <= 40u; ++n) {
        if (n == 20u) {
            continue;   /* lost */
        }
        const srv_win_rec_t r = rec(n, 1000u + n * 50u, RCNODE_SRV_ARMED);
        CHECK(srv_log_take(&m, &r, &k_io));
    }
    log_source_t src;
    log_mem_ctx_t ctx;
    log_source_memory(&src, &ctx, g_file, g_len);
    CHECK(log_csv_analyse(&src, NULL, &g_an) == LOG_OK);
    if (!(log_csv_analyse(&src, NULL, &g_an) == LOG_OK)) {
        return;
    }
    CHECK_EQ(g_an.n_columns, 57);
    CHECK_EQ(g_an.row_count, 39);
    CHECK_EQ(g_an.ragged_rows, 0);
    CHECK_EQ(g_an.time_index, 0);
    CHECK_STR_EQ(g_an.time_unit, "ms");
    CHECK_EQ(log_preset_match(&g_an, "RSRV007.CSV"), LOG_PRESET_RSRV);
    CHECK_EQ(log_preset_match(&g_an, "x.csv"), LOG_PRESET_RSRV);
    CHECK_EQ(log_preset_by_name("RSRV007.CSV"), LOG_PRESET_RSRV);
    CHECK_EQ(log_preset_by_name("RSRV007_trim.CSV"), LOG_PRESET_RSRV);
    int picks[LOG_MAX_SERIES];
    const int np = log_preset_picks(LOG_PRESET_RSRV, &g_an, picks, LOG_MAX_SERIES);
    /* S1's current only: S2 to S4 have no samples in these rows. */
    CHECK_EQ(np, 1);
    CHECK_EQ(picks[0], log_fields_find(&g_an, "s1 current", true));
    CHECK(g_an.columns[log_fields_find(&g_an, "s1 out", true)].numeric);
    CHECK(!g_an.columns[log_fields_find(&g_an, "s3 current", false)].numeric);
    CHECK_EQ(log_name_number("RSRV007.CSV"), 7);
    char name[LOG_RUN_NAME_MAX];
    log_name_build(name, sizeof(name), LOG_PREFIX_RSRV, 7, false);
    CHECK_STR_EQ(name, "RSRV007.CSV");
}

/** @brief What the logger saw, in order: 'L' a level, 'R' a row. */
static char g_seen[64];
static size_t g_seen_n;      /**< entries in g_seen */
static uint32_t g_level;     /**< the last level handed over */

/** @brief The level hook: kept and noted. */
static void level(void *ctx, uint32_t id)
{
    (void)ctx;
    g_level = id;
    if (g_seen_n < sizeof(g_seen)) {
        g_seen[g_seen_n++] = 'L';
    }
}

/** @brief The row hook: refused unless the level is the row's log. */
static bool post_checked(void *ctx, const srv_log_req_t *r)
{
    (void)ctx;
    CHECK_EQ(g_level, r->id);
    if (g_seen_n < sizeof(g_seen)) {
        g_seen[g_seen_n++] = 'R';
    }
    return true;
}

TEST_CASE(the_level_reaches_the_logger_before_the_first_row_of_its_log)
{
    static const srv_log_io_t io = { post_checked, level, NULL };
    srv_log_t m;
    fresh(&m);
    g_seen_n = 0u;
    g_level = 0u;
    srv_log_in_t i = in(true, true, true, true);
    srv_log_step(&m, &i);
    srv_win_rec_t r = rec(1u, 0u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &io));
    r = rec(2u, 50u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &io));
    CHECK_EQ(g_seen_n, 3u);
    CHECK(memcmp(g_seen, "LRR", 3u) == 0);
    /* The end: told once, then a new log's level before its row. */
    i.armed = false;
    srv_log_step(&m, &i);
    srv_log_tell(&m, &io);
    srv_log_tell(&m, &io);
    CHECK_EQ(g_level, 0u);
    i.armed = true;
    srv_log_step(&m, &i);
    r = rec(3u, 100u, RCNODE_SRV_ARMED);
    CHECK(srv_log_take(&m, &r, &io));
    CHECK_EQ(g_level, 2u);
    CHECK_EQ(g_seen_n, 6u);
    CHECK(memcmp(g_seen, "LRRLLR", 6u) == 0);
    srv_log_tell(NULL, &io);
    srv_log_tell(&m, NULL);
}

TEST_CASE(stop_log_on_a_manual_log_holds_its_armed_time_too)
{
    srv_log_t m;
    fresh(&m);
    srv_log_in_t i = in(true, false, true, true);
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_OK);
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK_EQ(m.by, SRV_LOG_BY_USER);
    srv_log_stop(&m);
    srv_log_step(&m, &i);
    CHECK(!m.on);              /* no auto log in this ARMED time */
    i.armed = false;
    srv_log_step(&m, &i);
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
    CHECK_EQ(m.by, SRV_LOG_BY_ARM);
    /* A manual log's card fault in an ARMED time: the same. */
    srv_log_stop(&m);
    i.armed = false;
    srv_log_step(&m, &i);
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_OK);
    i.armed = true;
    srv_log_step(&m, &i);
    srv_log_card_t c;
    memset(&c, 0, sizeof(c));
    c.id = m.id;
    c.st = SRV_LOG_CARD_NO_CARD;
    srv_log_card(&m, &c);
    CHECK(!m.on);
    srv_log_step(&m, &i);
    CHECK(!m.on);
    /* A manual log stopped while SAFE holds nothing. */
    i.armed = false;
    srv_log_step(&m, &i);
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_OK);
    srv_log_stop(&m);
    i.armed = true;
    srv_log_step(&m, &i);
    CHECK(m.on);
}

TEST_CASE(the_log_id_skips_0_when_it_wraps)
{
    srv_log_t m;
    fresh(&m);
    const srv_log_in_t i = in(true, false, true, true);
    m.id = UINT32_MAX - 1u;
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_OK);
    CHECK_EQ(m.id, UINT32_MAX);
    srv_log_stop(&m);
    CHECK_EQ(srv_log_start(&m, &i), SRV_LOG_OK);
    CHECK_EQ(m.id, 1u);
}

int main(void)
{
    RUN(the_log_id_skips_0_when_it_wraps);
    RUN(the_level_reaches_the_logger_before_the_first_row_of_its_log);
    RUN(stop_log_on_a_manual_log_holds_its_armed_time_too);
    RUN(an_auto_log_runs_from_arm_to_safe);
    RUN(auto_logs_off_writes_no_auto_log);
    RUN(stop_log_holds_the_armed_time_without_a_log);
    RUN(a_manual_log_runs_through_arm_and_safe_until_stop);
    RUN(the_node_going_ends_either_log);
    RUN(gaps_count_the_missing_window_numbers_and_a_repeat_is_skipped);
    RUN(the_header_and_a_row_carry_57_cells_with_empty_for_none);
    RUN(the_card_refusing_the_file_ends_the_log_and_holds_the_armed_time);
    RUN(logs_reads_an_rsrv_file_and_plots_s1_to_s4_current_over_time);
    return test_summary("srv_log");
}
