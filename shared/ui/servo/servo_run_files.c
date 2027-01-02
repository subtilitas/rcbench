/**
 * @file
 * @brief The files of SERVO's three runs: the outbox the card writer
 *        drains, TEST's first, then LIMIT RUN's, then RUDDER AUTO's, and
 *        what it answers of each run's CSV and report.
 *
 * One of the runs goes on at a time and each is drained before another
 * starts.  The answers are static here, one entry a run
 * (servo_run_files_int.h); the runs begin an entry at their start, and
 * their cards, GRAPH and the run's result read it.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "log_name.h"
#include "log_viewer_screen.h"
#include "settings.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"
#include "servo_state_test.h"

/** @brief What the card writer took and answered. */
typedef struct {
    uint8_t          from;   /**< the outbox last peeked, PEEK_*         */
    servo_test_out_t kind;   /**< the kind of what it gave               */
    uint8_t          open;   /**< the outbox of the last OPEN taken      */
    /** @brief The logger has an OPEN or an END of the last run not
     *  answered yet (servo_screen_test_logger_busy()). */
    bool             busy;
    svs_run_file_t   run[PEEK_RAUTO + 1]; /**< each run's files, by PEEK_* */
} run_files_t;

/** @brief The one instance. */
static run_files_t s_files;

void svs_run_files_reset(void)
{
    memset(&s_files, 0, sizeof(s_files));
}

void svs_run_file_begin(uint8_t peek)
{
    s_files.run[peek].number = 0;
    s_files.run[peek].report = false;
    s_files.run[peek].off    = !settings_get_bool(SET_LOG_USER);
}

const svs_run_file_t *svs_run_file(uint8_t peek)
{
    return &s_files.run[peek];
}

svs_run_file_t *servo_state_file(uint8_t peek)
{
    return &s_files.run[peek];
}

void servo_state_file_open(uint8_t peek)
{
    s_files.open = peek;
}

bool svs_logger_busy(void)
{
    return s_files.busy;
}

bool svs_run_files_busy(void)
{
    return !servo_test_drained(svs_test()) || !servo_limrun_drained(svs_lim())
           || !servo_rauto_drained(svs_rauto()) || s_files.busy;
}

/** @brief The entry last peeked of outbox @p from has been taken.
 *  @param from PEEK_* */
static void outbox_pop(uint8_t from)
{
    if (from == PEEK_LIM) {
        lim_outbox_pop();
    } else if (from == PEEK_RAUTO) {
        rauto_outbox_pop();
    } else {
        test_outbox_pop();
    }
}

/*
 * The automatic test's outbox first, then the limit run's, then AUTO's on
 * RUDDER: one of the runs at a time, and each drained before another
 * starts.  A run started with USER LOGS off hands the logger nothing: its
 * lines are taken here and dropped, so no OPEN reaches the logger, no
 * number is taken and no card alert can follow.
 */
servo_test_out_t servo_screen_test_peek(const char **text)
{
    for (;;) {
        servo_test_out_t k = test_outbox_peek(text);
        uint8_t from = PEEK_TEST;
        if (k == SERVO_TEST_OUT_NONE) {
            k = lim_outbox_peek(text);
            from = PEEK_LIM;
        }
        if (k == SERVO_TEST_OUT_NONE) {
            k = rauto_outbox_peek(text);
            from = PEEK_RAUTO;
        }
        if (k != SERVO_TEST_OUT_NONE && s_files.run[from].off) {
            outbox_pop(from);
            continue;
        }
        s_files.from = k == SERVO_TEST_OUT_NONE ? PEEK_TEST : from;
        s_files.kind = k;
        return k;
    }
}

/** @brief What LIMIT RUN's outbox files as: a LOAD RUN by its own name.
 *  @return LOG_PREFIX_LIMIT or LOG_PREFIX_LOADR */
static log_prefix_t lim_prefix(void)
{
    return svs_lim()->cfg.load != 0u ? LOG_PREFIX_LOADR : LOG_PREFIX_LIMIT;
}

int servo_screen_test_prefix(void)
{
    return s_files.from == PEEK_RAUTO ? (int)LOG_PREFIX_RUDDR
           : s_files.from == PEEK_LIM ? (int)lim_prefix()
                                     : (int)LOG_PREFIX_ATEST;
}

void servo_screen_test_pop(void)
{
    if (s_files.kind == SERVO_TEST_OUT_OPEN
        || s_files.kind == SERVO_TEST_OUT_OPEN_TXT) {
        s_files.open = s_files.from;
    }
    outbox_pop(s_files.from);
    s_files.kind = SERVO_TEST_OUT_NONE;
    s_files.from = PEEK_TEST;
}

/**
 * @brief A token for the file @p f names: its number in a log folder
 *        (1 to 999), its servo_run_mark() in a servo's folder (1,000 to
 *        5,999), 1 for another name; 0 not yet, -1 none.  The cards read a
 *        token above 0 as a file taken.
 * @param f the answer
 * @return the token
 */
static int file_token(const log_test_files_t *f)
{
    if (f->state <= 0) {
        return (f->state < 0) ? -1 : 0;
    }
    const int n = log_name_number(f->name);
    if (n > 0) {
        return n;
    }
    servo_kind_t k = SERVO_KIND_COUNT;
    const unsigned m = servo_run_mark(k, servo_run_parse(f->name, &k, NULL));
    return (m != 0u) ? (int)m : 1;
}

void servo_screen_test_files_at(const log_test_files_t *f, bool report)
{
    /* The last OPEN's answer, which is not the answer for a run whose
     * OPEN never went. */
    const uint8_t fr = s_files.open;
    svs_run_file_t *const r = &s_files.run[fr];
    if (f == NULL || r->off) {
        return;
    }
    const int token = file_token(f);
    const bool moved = token != r->number || strcmp(r->name, f->name) != 0
                       || strcmp(r->dir, f->dir) != 0;
    if (moved || report != r->report) {
        if (moved) {
            /* GRAPH's card and folder, kept for this run whatever the
             * setting or the active servo says since. */
            r->mount = f->mount;
            (void)snprintf(r->dir, sizeof(r->dir), "%s", f->dir);
            (void)snprintf(r->name, sizeof(r->name), "%s",
                           (token > 0) ? f->name : "");
        }
        r->number = token;
        r->report = report;
        ++s.ctrl_rev;
    }
}

void servo_screen_test_files(int number, bool report)
{
    const uint8_t fr = s_files.open;
    const log_prefix_t prefix = fr == PEEK_LIM     ? lim_prefix()
                                : fr == PEEK_RAUTO ? LOG_PREFIX_RUDDR
                                                   : LOG_PREFIX_ATEST;
    log_test_files_t f;
    memset(&f, 0, sizeof(f));
    f.state = (int8_t)((number > 0) ? 1 : (number < 0) ? -1 : 0);
    if (number > 0) {
        log_name_build(f.name, sizeof(f.name), prefix, number, false);
    }
    (void)snprintf(f.dir, sizeof(f.dir), "%s",
                   log_viewer_tab_dir(LOG_TAB_USER));
    f.mount = log_viewer_mount_now();
    servo_screen_test_files_at(&f, report);
}

void svs_report_name(char *b, size_t n, uint8_t peek)
{
    (void)snprintf(b, n, "%s", s_files.run[peek].name);
    const size_t len = strlen(b);
    if (len > 4u && b[len - 4u] == '.') {
        /* The CSV's report beside it: .CSV to .TXT, .csv to .txt. */
        const bool upper = b[len - 3u] == 'C';
        (void)snprintf(b + len - 3u, n - (len - 3u), "%s",
                       upper ? "TXT" : "txt");
    }
}

void servo_screen_test_logger_busy(bool busy)
{
    if (busy != s_files.busy) {
        s_files.busy = busy;
        ++s.ctrl_rev;
    }
}
