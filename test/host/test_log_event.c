/**
 * @file test_log_event.c
 * @brief The `event` column of MOTOR, SERVO and SUPPL files (log_event.h):
 *        each word written and read back, the run's events as the control
 *        task keeps them, the writer's event cell and end row against the
 *        reader, the fullest SERVO file of 27 columns against the ceilings
 *        of 32, 26 (firmware 0.23.18) and 25 (0.23.17), an event on the
 *        run's first and last row, the graph's EVENT marks, and a file
 *        without the column.
 *
 * The failures under test: a word that does not read back as its kind or
 * site; a later STOP or error that overwrites the first; a run that ends
 * with its outputs on named SAFE; a gap that is not said on the next row or
 * said on two; an end row with fewer or more cells than its header; an
 * event that stays on the row after its own; a file the reader refuses or
 * reads with a shifted column; an EVENT mark at another row than the
 * file's or with another word.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "link_pages_bench.h"
#include "log_cols.h"
#include "log_csv.h"
#include "log_event.h"
#include "log_fields.h"
#include "log_marks.h"
#include "log_preset.h"
#include "log_writer.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

/* ------------------------------------------------------------- the sink */

typedef struct {
    char   buf[32 * 1024];
    size_t len;
} mem_sink_t;

static mem_sink_t g_mem;

static int mem_write(void *ctx, const void *data, size_t len)
{
    mem_sink_t *m = (mem_sink_t *)ctx;
    if (m->len + len >= sizeof(m->buf)) {
        return -1;
    }
    memcpy(m->buf + m->len, data, len);
    m->len += len;
    m->buf[m->len] = '\0';
    return (int)len;
}

static log_writer_t writer(void)
{
    memset(&g_mem, 0, sizeof(g_mem));
    const log_sink_t sink = { .write = mem_write, .flush = NULL,
                              .ctx = &g_mem };
    log_writer_t w;
    log_writer_init(&w, &sink);
    return w;
}

/* Row @p k of the file, 0 the header, without its line feed. */
static void line_of(unsigned k, char *out, size_t cap)
{
    const char *p = g_mem.buf;
    for (unsigned i = 0u; i < k && p != NULL; ++i) {
        p = strchr(p, '\n');
        if (p != NULL) {
            ++p;
        }
    }
    out[0] = '\0';
    if (p == NULL) {
        return;
    }
    const char *e = strchr(p, '\n');
    const size_t n = (e != NULL) ? (size_t)(e - p) : strlen(p);
    const size_t take = (n < cap - 1u) ? n : cap - 1u;
    memcpy(out, p, take);
    out[take] = '\0';
}

/* The cells of @p line: separators plus one. */
static int cells_of(const char *line)
{
    int n = 1;
    for (const char *c = line; *c != '\0'; ++c) {
        n += *c == ';';
    }
    return n;
}

/* Cell @p c (from 0) of @p line, into @p out. */
static void cell_of(const char *line, int c, char *out, size_t cap)
{
    const char *p = line;
    for (int i = 0; i < c && p != NULL; ++i) {
        p = strchr(p, ';');
        if (p != NULL) {
            ++p;
        }
    }
    out[0] = '\0';
    if (p == NULL) {
        return;
    }
    const char *e = strchr(p, ';');
    const size_t n = (e != NULL) ? (size_t)(e - p) : strlen(p);
    const size_t take = (n < cap - 1u) ? n : cap - 1u;
    memcpy(out, p, take);
    out[take] = '\0';
}

static bench_state_t bench_measured(float v)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.flags = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    b.voltage = v;
    b.current = 1.5f;
    b.power = v * 1.5f;
    return b;
}

static log_cols_t three_groups(void)
{
    log_cols_t cols;
    memset(&cols, 0, sizeof(cols));
    cols.n = LOG_COLS_GROUPS;
    for (unsigned k = 0u; k < cols.n; ++k) {
        cols.ch[k] = (uint8_t)k;
        snprintf(cols.name[k], sizeof(cols.name[k]), "out %u", k + 1u);
    }
    return cols;
}

/* ------------------------------------------------------ the reader side */

static log_analysis_t g_an;
static log_markset_t g_mk;
static log_data_t g_data;
static log_mem_ctx_t g_ctx;
static uint8_t g_cells[4096];

/* Analyse the sink's text with a column ceiling of @p max_cols. */
static log_err_t analyse(int max_cols)
{
    log_source_t src;
    log_source_memory(&src, &g_ctx, g_mem.buf, g_mem.len);
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    opts.max_columns = max_cols;
    return log_csv_analyse(&src, &opts, &g_an);
}

/* Analyse @p text, build its preset's picks and read its marks. */
static log_err_t read_marks(const char *text, log_preset_id_t id)
{
    log_source_t src;
    log_source_memory(&src, &g_ctx, text, strlen(text));
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    log_err_t err = log_csv_analyse(&src, &opts, &g_an);
    if (err != LOG_OK) {
        return err;
    }
    int picks[LOG_MAX_SERIES];
    const int n = log_preset_picks(id, &g_an, picks, LOG_MAX_SERIES);
    log_data_free(&g_data);
    err = log_csv_build(&src, &g_an, n > 0 ? picks : NULL, n, &g_data);
    if (err != LOG_OK) {
        return err;
    }
    g_mk.cells = g_cells;
    g_mk.cells_cap = (int)sizeof(g_cells);
    return log_marks_read(&src, &g_an, id, &g_mk);
}

/* The EVENT marks, in order: their rows into @p rows, at most @p max. */
static int event_marks(int *rows, int max)
{
    int n = 0;
    for (int m = 0; m < g_mk.n_marks; ++m) {
        if (g_mk.mark[m].kind == LOG_MARK_EVENT) {
            if (n < max) {
                rows[n] = g_mk.mark[m].row;
            }
            ++n;
        }
    }
    return n;
}

/* EVENT mark @p i's word, "" for one past the set's words. */
static const char *event_word(int i)
{
    int n = 0;
    for (int m = 0; m < g_mk.n_marks; ++m) {
        if (g_mk.mark[m].kind != LOG_MARK_EVENT) {
            continue;
        }
        if (n++ == i) {
            const int k = (int)g_mk.mark[m].at;
            return (k >= 0 && k < g_mk.n_events) ? g_mk.event[k] : "";
        }
    }
    return "";
}

/* ---------------------------------------------------------- the words */

/* Every kind and every site written and read back; NONE writes "". */
TEST_CASE(every_word_reads_back_as_its_kind_and_site)
{
    char cell[LOG_EVENT_MAX];
    for (int k = 0; k < (int)LOG_EVT_KINDS; ++k) {
        const log_event_t e = { (uint8_t)k, (uint8_t)LOG_SITE_NONE };
        const size_t n = log_event_format(&e, cell, sizeof(cell));
        log_event_t back;
        const bool ok = log_event_parse(cell, &back);
        if (k == (int)LOG_EVT_NONE) {
            CHECK_EQ(n, 0);
            CHECK_STR_EQ(cell, "");
            CHECK(!ok);
        } else {
            CHECK_EQ(n, strlen(log_event_word((log_ev_kind_t)k)));
            CHECK(ok);
            CHECK_EQ(back.kind, k);
            CHECK_EQ(back.site, LOG_SITE_NONE);
        }
    }
    for (int s = 1; s < (int)LOG_SITE_COUNT; ++s) {
        const log_event_t e = { (uint8_t)LOG_EVT_ERROR, (uint8_t)s };
        const size_t n = log_event_format(&e, cell, sizeof(cell));
        CHECK(n > 6u && n < LOG_EVENT_MAX);
        CHECK(strncmp(cell, "ERROR ", 6) == 0);
        CHECK_STR_EQ(cell + 6, log_site_word((log_site_t)s));
        log_event_t back;
        CHECK(log_event_parse(cell, &back));
        CHECK_EQ(back.kind, LOG_EVT_ERROR);
        CHECK_EQ(back.site, s);
    }
    const log_event_t stop = { (uint8_t)LOG_EVT_STOP, (uint8_t)LOG_SITE_TRIP };
    CHECK_EQ(log_event_format(&stop, cell, sizeof(cell)), 4);
    CHECK_STR_EQ(cell, "STOP");   /* a site only on an error */
    CHECK_STR_EQ(log_event_word(LOG_EVT_KINDS), "");
    CHECK_STR_EQ(log_site_word(LOG_SITE_COUNT), "");
}

/* The render watchdog's stop is a site of its own, the table's last:
 * ERROR RENDER writes and reads back, and the 12 sites before it keep
 * their numbers. */
TEST_CASE(the_render_watchdog_has_its_own_site)
{
    CHECK_EQ(LOG_SITE_RENDER, 13);
    CHECK_EQ(LOG_SITE_COUNT, 14);
    CHECK_EQ(LOG_SITE_LINK, 12);
    CHECK_STR_EQ(log_site_word(LOG_SITE_RENDER), "RENDER");
    char cell[LOG_EVENT_MAX];
    const log_event_t e = { (uint8_t)LOG_EVT_ERROR, (uint8_t)LOG_SITE_RENDER };
    CHECK_EQ(log_event_format(&e, cell, sizeof(cell)), 12);
    CHECK_STR_EQ(cell, "ERROR RENDER");
    log_event_t back;
    CHECK(log_event_parse("ERROR RENDER", &back));
    CHECK_EQ(back.site, LOG_SITE_RENDER);
    log_event_run_t r;
    log_event_run_start(&r);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_RENDER);
    CHECK_EQ(log_event_run_end(&r, true, true).site, LOG_SITE_RENDER);
}

/* The longest cell, ERROR WATCHDOG, fits LOG_EVENT_MAX; a buffer a byte
 * short of a cell takes none. */
TEST_CASE(the_longest_cell_fits_and_a_byte_less_takes_none)
{
    size_t longest = 0u;
    for (int s = 0; s < (int)LOG_SITE_COUNT; ++s) {
        const size_t n = strlen(log_site_word((log_site_t)s));
        longest = (n > longest) ? n : longest;
    }
    CHECK(6u + longest + 1u <= LOG_EVENT_MAX);
    char cell[LOG_EVENT_MAX];
    const log_event_t e = { (uint8_t)LOG_EVT_ERROR,
                            (uint8_t)LOG_SITE_WATCHDOG };
    CHECK_EQ(log_event_format(&e, cell, sizeof(cell)), 14);
    CHECK_STR_EQ(cell, "ERROR WATCHDOG");
    CHECK_EQ(log_event_format(&e, cell, 15), 14);
    CHECK_EQ(log_event_format(&e, cell, 14), 0);
    CHECK_STR_EQ(cell, "");
    CHECK_EQ(log_event_format(NULL, cell, sizeof(cell)), 0);
    CHECK_EQ(log_event_format(&e, NULL, 8), 0);
}

/* A reader takes white space around the words and an ERROR with an
 * unknown site or none; an unknown word, a word in lower case, a prefix of
 * a word and an empty cell are no event. */
TEST_CASE(the_reader_takes_known_words_only)
{
    log_event_t e;
    CHECK(log_event_parse("  STOP ", &e));
    CHECK_EQ(e.kind, LOG_EVT_STOP);
    CHECK(log_event_parse("ERROR", &e));
    CHECK_EQ(e.kind, LOG_EVT_ERROR);
    CHECK_EQ(e.site, LOG_SITE_NONE);
    CHECK(log_event_parse("ERROR FROG", &e));
    CHECK_EQ(e.kind, LOG_EVT_ERROR);
    CHECK_EQ(e.site, LOG_SITE_NONE);
    CHECK(log_event_parse("ERROR  TRIP\r", &e));
    CHECK_EQ(e.site, LOG_SITE_TRIP);
    CHECK(!log_event_parse("stop", &e));
    CHECK_EQ(e.kind, LOG_EVT_NONE);
    CHECK(!log_event_parse("STO", &e));
    CHECK(!log_event_parse("STOPPED", &e));
    CHECK(!log_event_parse("", &e));
    CHECK(!log_event_parse(NULL, &e));
    CHECK(log_event_parse("STOP", NULL));
}

/* -------------------------------------------------- the run's events */

/* The first STOP or error is kept; a later one, another kind and a site
 * outside the table change nothing; a run's start forgets it. */
TEST_CASE(the_first_stop_or_error_is_the_runs)
{
    log_event_run_t r;
    log_event_run_start(&r);
    log_event_t e = log_event_run_end(&r, true, true);
    CHECK_EQ(e.kind, LOG_EVT_SAFE);
    e = log_event_run_end(&r, false, true);
    CHECK_EQ(e.kind, LOG_EVT_OFF);
    log_event_note(&r, LOG_EVT_SAFE, LOG_SITE_NONE);   /* not a stop */
    log_event_note(&r, LOG_EVT_CARD, LOG_SITE_NONE);
    CHECK_EQ(log_event_run_end(&r, true, true).kind, LOG_EVT_SAFE);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_TRIP);
    log_event_note(&r, LOG_EVT_STOP, LOG_SITE_NONE);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_CARD);
    e = log_event_run_end(&r, false, true);
    CHECK_EQ(e.kind, LOG_EVT_ERROR);
    CHECK_EQ(e.site, LOG_SITE_TRIP);
    log_event_run_start(&r);
    log_event_note(&r, LOG_EVT_STOP, LOG_SITE_LINK);   /* a STOP has none */
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_LINK);
    e = log_event_run_end(&r, true, true);
    CHECK_EQ(e.kind, LOG_EVT_STOP);
    CHECK_EQ(e.site, LOG_SITE_NONE);
    log_event_run_start(&r);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_COUNT);
    e = log_event_run_end(&r, true, true);
    CHECK_EQ(e.kind, LOG_EVT_ERROR);
    CHECK_EQ(e.site, LOG_SITE_NONE);
    log_event_note(NULL, LOG_EVT_STOP, LOG_SITE_NONE);
    log_event_run_start(NULL);
    CHECK_EQ(log_event_run_end(NULL, true, true).kind, LOG_EVT_SAFE);
}

/* STOP, then an error from elsewhere: STOP stays, whole; a run's start
 * clears it, and a later note cannot bring the old one back. */
TEST_CASE(stop_then_error_keeps_stop_and_a_reset_forgets_it)
{
    log_event_run_t r;
    log_event_run_start(&r);
    log_event_note(&r, LOG_EVT_STOP, LOG_SITE_NONE);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_WATCHDOG);
    log_event_t e = log_event_run_end(&r, true, true);
    CHECK_EQ(e.kind, LOG_EVT_STOP);
    CHECK_EQ(e.site, LOG_SITE_NONE);
    log_event_run_start(&r);
    CHECK_EQ(log_event_run_end(&r, true, true).kind, LOG_EVT_SAFE);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_LINK);
    e = log_event_run_end(&r, true, true);
    CHECK_EQ(e.kind, LOG_EVT_ERROR);
    CHECK_EQ(e.site, LOG_SITE_LINK);
}

/* The race: two writers on their own threads, a STOP and an ERROR LIMIT,
 * against the same run, 20,000 times.  The kept event is always one of the
 * two whole, never a STOP with LIMIT's site, and each reset in between
 * starts empty. */
static log_event_run_t g_race;
static atomic_int g_go;

static void *race_stop(void *arg)
{
    (void)arg;
    while (atomic_load(&g_go) == 0) {
    }
    log_event_note(&g_race, LOG_EVT_STOP, LOG_SITE_NONE);
    return NULL;
}

static void *race_error(void *arg)
{
    (void)arg;
    while (atomic_load(&g_go) == 0) {
    }
    log_event_note(&g_race, LOG_EVT_ERROR, LOG_SITE_LIMIT);
    return NULL;
}

TEST_CASE(two_writers_racing_keep_one_whole_event)
{
    int stops = 0;
    int errors = 0;
    for (int i = 0; i < 20000; ++i) {
        log_event_run_start(&g_race);
        REQUIRE(log_event_run_end(&g_race, false, true).kind == LOG_EVT_OFF);
        atomic_store(&g_go, 0);
        pthread_t a;
        pthread_t b;
        REQUIRE(pthread_create(&a, NULL, race_stop, NULL) == 0);
        REQUIRE(pthread_create(&b, NULL, race_error, NULL) == 0);
        atomic_store(&g_go, 1);
        pthread_join(a, NULL);
        pthread_join(b, NULL);
        const log_event_t e = log_event_run_end(&g_race, false, true);
        if (e.kind == LOG_EVT_STOP) {
            REQUIRE(e.site == LOG_SITE_NONE);
            ++stops;
        } else {
            REQUIRE(e.kind == LOG_EVT_ERROR);
            REQUIRE(e.site == LOG_SITE_LIMIT);
            ++errors;
        }
    }
    CHECK_EQ(stops + errors, 20000);
}

/* A run that ends with its outputs on (AUTO LOGS off, the bench taking the
 * supply's log) ends with END, whatever STOP or error was kept. */
TEST_CASE(a_run_ended_with_its_outputs_on_is_an_end)
{
    log_event_run_t r;
    log_event_run_start(&r);
    CHECK_EQ(log_event_run_end(&r, true, false).kind, LOG_EVT_END);
    CHECK_EQ(log_event_run_end(&r, false, false).kind, LOG_EVT_END);
    log_event_note(&r, LOG_EVT_ERROR, LOG_SITE_SUPPLY);
    CHECK_EQ(log_event_run_end(&r, false, false).kind, LOG_EVT_END);
    CHECK_EQ(log_event_run_end(&r, false, false).site, LOG_SITE_NONE);
    CHECK_EQ(log_event_run_end(NULL, true, false).kind, LOG_EVT_END);
}

/* A refused row puts CARD on the next row, and only on it; two refused in
 * a row put it on the one after both; a run's start forgets a gap. */
TEST_CASE(a_refused_row_puts_card_on_the_next_one)
{
    log_event_run_t r;
    log_event_run_start(&r);
    CHECK_EQ(log_event_row(&r).kind, LOG_EVT_NONE);
    log_event_posted(&r, true);
    CHECK_EQ(log_event_row(&r).kind, LOG_EVT_NONE);
    log_event_posted(&r, false);
    CHECK_EQ(log_event_row(&r).kind, LOG_EVT_CARD);
    log_event_posted(&r, false);
    CHECK_EQ(log_event_row(&r).kind, LOG_EVT_CARD);
    log_event_posted(&r, true);
    CHECK_EQ(log_event_row(&r).kind, LOG_EVT_NONE);
    log_event_posted(&r, false);
    log_event_run_start(&r);
    CHECK_EQ(log_event_row(&r).kind, LOG_EVT_NONE);
    CHECK_EQ(log_event_row(NULL).kind, LOG_EVT_NONE);
    log_event_posted(NULL, false);
}

/* ------------------------------------------------- the writer's side */

/* The fullest SERVO file, three INA3221 groups: 27 columns, `event` the
 * second last; the reader of 32 takes it, 26 (firmware 0.23.18) and 25
 * (0.23.17) refuse it.  The 3-group MOTOR file has 26: 0.23.18 takes it. */
TEST_CASE(the_fullest_servo_file_has_27_columns_and_reads_back)
{
    const log_cols_t cols = three_groups();
    log_writer_t w = writer();
    log_writer_set_cols(&w, &cols);
    const bench_state_t b = bench_measured(5.0f);
    log_servo_t sv;
    log_servo_unpack(log_servo_pack(true, 1500u, true, 1.0f), false, &sv);
    for (int k = 0; k < 10; ++k) {
        CHECK(log_writer_servo_row(&w, 0.05f * (float)k, &b, NULL, &sv));
    }
    log_writer_set_event(&w, "STOP");
    CHECK(log_writer_event_row(&w, 0.6f));
    char head[LOG_WRITER_LINE_MAX];
    line_of(0, head, sizeof(head));
    CHECK_EQ(cells_of(head), 27);
    CHECK(strstr(head, ";source;event;info") != NULL);
    REQUIRE(analyse(0) == LOG_OK);
    CHECK_EQ(LOG_MAX_COLUMNS, 64);
    CHECK_EQ(g_an.n_columns, 27);
    CHECK_EQ(g_an.ragged_rows, 0);
    CHECK_EQ(g_an.row_count, 11);
    CHECK_STR_EQ(g_an.columns[24].name, "source");
    CHECK_STR_EQ(g_an.columns[25].name, "event");
    CHECK_STR_EQ(g_an.columns[26].name, "info");
    CHECK(!g_an.columns[25].numeric);
    CHECK_EQ(log_fields_find(&g_an, "event", false), 25);
    CHECK_EQ(analyse(26), LOG_ERR_TOO_MANY_COLUMNS);
    CHECK_EQ(analyse(25), LOG_ERR_TOO_MANY_COLUMNS);

    w = writer();
    log_writer_set_cols(&w, &cols);
    CHECK(log_writer_row(&w, 0.0f, &b));
    line_of(0, head, sizeof(head));
    CHECK_EQ(cells_of(head), 26);
    REQUIRE(analyse(26) == LOG_OK);
    CHECK_EQ(g_an.n_columns, 26);
    CHECK_EQ(analyse(25), LOG_ERR_TOO_MANY_COLUMNS);
}

/* Each end word on the end row of each kind of file: the row has as many
 * cells as the header, its time, its word in `event`, every other cell
 * empty; the file reads back with no ragged row. */
TEST_CASE(each_word_on_the_end_row_of_each_kind_of_file)
{
    static const char *const k_cells[] = {
        "STOP", "ERROR TRIP", "ERROR WATCHDOG", "SAFE", "OFF", "END",
    };
    const bench_state_t b = bench_measured(7.4f);
    supply_state_t s;
    memset(&s, 0, sizeof(s));
    s.online = true;
    s.output = true;
    s.set_v = 7.4f;
    s.set_i = 2.0f;
    for (size_t c = 0; c < sizeof(k_cells) / sizeof(k_cells[0]); ++c) {
        for (int kind = 0; kind < 3; ++kind) {
            log_writer_t w = writer();
            for (int k = 0; k < 3; ++k) {
                const float t = 0.05f * (float)k;
                if (kind == 0) {
                    CHECK(log_writer_row(&w, t, &b));
                } else if (kind == 1) {
                    CHECK(log_writer_servo_row(&w, t, &b, NULL, NULL));
                } else {
                    CHECK(log_writer_supply_row(&w, t, &s));
                }
            }
            log_writer_set_event(&w, k_cells[c]);
            CHECK(log_writer_event_row(&w, 0.2f));
            char head[LOG_WRITER_LINE_MAX];
            char last[LOG_WRITER_LINE_MAX];
            char cell[LOG_EVENT_MAX + 4];
            line_of(0, head, sizeof(head));
            line_of(4, last, sizeof(last));
            const int n = cells_of(head);
            CHECK_EQ(cells_of(last), n);
            cell_of(last, 0, cell, sizeof(cell));
            CHECK_STR_EQ(cell, "0.200");
            cell_of(last, n - 2, cell, sizeof(cell));
            CHECK_STR_EQ(cell, k_cells[c]);
            for (int i = 1; i < n - 2; ++i) {
                cell_of(last, i, cell, sizeof(cell));
                CHECK_STR_EQ(cell, "");
            }
            cell_of(head, n - 2, cell, sizeof(cell));
            CHECK_STR_EQ(cell, "event");
            REQUIRE(analyse(0) == LOG_OK);
            CHECK_EQ(g_an.ragged_rows, 0);
            CHECK_EQ(g_an.row_count, 4);
        }
    }
}

/* An event set before the first row stands on the first row beside the
 * info cell; the next row has its cell empty again; a word with `;`, `"`
 * or a control character keeps to one cell; a cell past LOG_EVENT_MAX - 1
 * bytes is cut there. */
TEST_CASE(an_event_on_the_first_row_and_none_after_it)
{
    const bench_state_t b = bench_measured(12.0f);
    log_writer_t w = writer();
    log_writer_set_info(&w, "note=x");
    log_writer_set_event(&w, "CARD");
    CHECK(log_writer_row(&w, 0.0f, &b));
    CHECK(log_writer_row(&w, 0.05f, &b));
    log_writer_set_event(&w, "A;B\"C\tD");
    CHECK(log_writer_row(&w, 0.1f, &b));
    log_writer_set_event(&w, "0123456789012345678901234");
    CHECK(log_writer_row(&w, 0.15f, &b));
    log_writer_set_event(NULL, "STOP");
    char head[LOG_WRITER_LINE_MAX];
    char row[LOG_WRITER_LINE_MAX];
    char cell[LOG_INFO_MAX];
    line_of(0, head, sizeof(head));
    const int n = cells_of(head);
    line_of(1, row, sizeof(row));
    CHECK_EQ(cells_of(row), n);
    cell_of(row, n - 2, cell, sizeof(cell));
    CHECK_STR_EQ(cell, "CARD");
    cell_of(row, n - 1, cell, sizeof(cell));
    CHECK_STR_EQ(cell, "note=x");
    line_of(2, row, sizeof(row));
    cell_of(row, n - 2, cell, sizeof(cell));
    CHECK_STR_EQ(cell, "");
    line_of(3, row, sizeof(row));
    CHECK_EQ(cells_of(row), n);
    cell_of(row, n - 2, cell, sizeof(cell));
    CHECK_STR_EQ(cell, "A_B_C_D");
    line_of(4, row, sizeof(row));
    cell_of(row, n - 2, cell, sizeof(cell));
    CHECK_EQ(strlen(cell), LOG_EVENT_MAX - 1u);
    REQUIRE(analyse(0) == LOG_OK);
    CHECK_EQ(g_an.ragged_rows, 0);
}

/* The end row is refused before the header, with a time that is not
 * finite, and with NULL, with nothing latched; after a failed write it is
 * refused too. */
TEST_CASE(the_end_row_is_refused_without_a_header_or_a_time)
{
    log_writer_t w = writer();
    log_writer_set_event(&w, "STOP");
    CHECK(!log_writer_event_row(&w, 0.1f));
    CHECK(!log_writer_failed(&w));
    CHECK_EQ(g_mem.len, 0);
    CHECK(!log_writer_event_row(NULL, 0.1f));
    const bench_state_t b = bench_measured(5.0f);
    CHECK(log_writer_row(&w, 0.0f, &b));
    CHECK(!log_writer_event_row(&w, NAN));
    CHECK(!log_writer_event_row(&w, INFINITY));
    CHECK(!log_writer_failed(&w));
    CHECK_EQ(w.rows, 1);
    CHECK(log_writer_event_row(&w, 0.1f));
    CHECK_EQ(w.rows, 2);
    w.failed = true;
    CHECK(!log_writer_event_row(&w, 0.2f));
}

/* The end row as the first row after the header, the info cell on it. */
TEST_CASE(an_end_row_right_after_the_header_carries_the_info_cell)
{
    log_writer_t w = writer();
    log_writer_set_info(&w, "fw=0.23.19");
    CHECK(log_writer_header(&w));
    log_writer_set_event(&w, "ERROR CARD");
    CHECK(log_writer_event_row(&w, 0.0f));
    char head[LOG_WRITER_LINE_MAX];
    char row[LOG_WRITER_LINE_MAX];
    char cell[LOG_INFO_MAX];
    line_of(0, head, sizeof(head));
    line_of(1, row, sizeof(row));
    const int n = cells_of(head);
    CHECK_EQ(cells_of(row), n);
    cell_of(row, n - 2, cell, sizeof(cell));
    CHECK_STR_EQ(cell, "ERROR CARD");
    cell_of(row, n - 1, cell, sizeof(cell));
    CHECK_STR_EQ(cell, "fw=0.23.19");
}

/* ------------------------------------------------------- the graph */

/* A SERVO run of 20 rows with CARD on row 7 and STOP on its end row: two
 * EVENT marks at those rows, each with its word and kind; a MOTOR and a
 * SUPPL file the same. */
TEST_CASE(the_graph_marks_each_event_at_its_row)
{
    const bench_state_t b = bench_measured(6.0f);
    supply_state_t s;
    memset(&s, 0, sizeof(s));
    s.online = true;
    s.output = true;
    s.set_v = 6.0f;
    for (int kind = 0; kind < 3; ++kind) {
        log_writer_t w = writer();
        log_servo_t sv;
        log_servo_unpack(log_servo_pack(true, 1500u, false, 0.0f), false,
                         &sv);
        for (int k = 0; k < 20; ++k) {
            if (k == 7) {
                log_writer_set_event(&w, "CARD");
            }
            const float t = 0.05f * (float)k;
            if (kind == 0) {
                CHECK(log_writer_servo_row(&w, t, &b, NULL, &sv));
            } else if (kind == 1) {
                CHECK(log_writer_row(&w, t, &b));
            } else {
                CHECK(log_writer_supply_row(&w, t, &s));
            }
        }
        log_writer_set_event(&w, kind == 2 ? "ERROR TRIP" : "STOP");
        CHECK(log_writer_event_row(&w, 1.0f));
        const log_preset_id_t id = kind == 0   ? LOG_PRESET_SERVO
                                   : kind == 1 ? LOG_PRESET_MOTOR
                                               : LOG_PRESET_SUPPL;
        REQUIRE(read_marks(g_mem.buf, id) == LOG_OK);
        CHECK_EQ(log_preset_match(&g_an, NULL), id);
        int rows[4] = { -1, -1, -1, -1 };
        CHECK_EQ(event_marks(rows, 4), 2);
        CHECK_EQ(rows[0], 7);
        CHECK_EQ(rows[1], 20);
        CHECK_STR_EQ(event_word(0), "CARD");
        CHECK_STR_EQ(event_word(1), kind == 2 ? "ERROR TRIP" : "STOP");
        CHECK_EQ(g_mk.n_events, 2);
        int seen = 0;
        for (int m = 0; m < g_mk.n_marks; ++m) {
            const log_mark_t *mk = &g_mk.mark[m];
            if (mk->kind != LOG_MARK_EVENT) {
                continue;
            }
            CHECK(!mk->level);
            CHECK_EQ(mk->row_end, mk->row);
            CHECK_EQ(mk->ev, seen == 0 ? LOG_EVT_CARD
                             : kind == 2 ? LOG_EVT_ERROR : LOG_EVT_STOP);
            ++seen;
        }
        CHECK_EQ(g_mk.rows, 21);
        CHECK_EQ(g_data.count, 21);
    }
}

/* An event on the file's first row and on its last: both marked; a word
 * met twice shares its entry; a 17th word is marked with no word. */
TEST_CASE(events_on_the_first_and_last_row_and_past_the_words)
{
    char text[8192];
    size_t at = (size_t)snprintf(text, sizeof(text), "%s",
                                 "time (s);set (V);voltage (V);limit (A);"
                                 "current (A);power (W);mode;charge (mAh);"
                                 "energy (Wh);source;event;info\n");
    for (int k = 0; k < 20; ++k) {
        char word[LOG_EVENT_MAX] = "";
        if (k == 0 || k == 19) {
            snprintf(word, sizeof(word), "STOP");
        } else if (k >= 2 && k < 2 + LOG_EVENT_WORDS) {
            snprintf(word, sizeof(word), "W%d", k);
        }
        at += (size_t)snprintf(text + at, sizeof(text) - at,
                               "%.2f;5.00;5.00;1.00;0.500;2.50;CV;1;0.01;"
                               "measured;%s;\n", 0.05 * (double)k, word);
    }
    REQUIRE(read_marks(text, LOG_PRESET_SUPPL) == LOG_OK);
    int rows[24];
    const int n = event_marks(rows, 24);
    CHECK_EQ(n, 2 + LOG_EVENT_WORDS);
    CHECK_EQ(rows[0], 0);
    CHECK_EQ(rows[n - 1], 19);
    CHECK_STR_EQ(event_word(0), "STOP");
    CHECK_STR_EQ(event_word(n - 1), "STOP");
    CHECK_EQ(g_mk.n_events, LOG_EVENT_WORDS);
    /* STOP and W2..W16 fill the 16 entries; W17 has none. */
    CHECK_STR_EQ(event_word(LOG_EVENT_WORDS - 1), "W16");
    CHECK_STR_EQ(event_word(LOG_EVENT_WORDS), "");
}

/* A file without the column, as firmware 0.23.18 and older write it, and
 * an ATEST file, whose preset reads no events, have no EVENT mark. */
TEST_CASE(a_file_without_the_column_has_no_event_mark)
{
    static const char k_old[] =
        "time (s);set (V);voltage (V);limit (A);current (A);power (W);mode;"
        "charge (mAh);energy (Wh);source;info\n"
        "0.00;5.00;5.00;1.00;0.500;2.50;CV;1;0.01;measured;fw=0.23.18\n"
        "0.05;5.00;5.00;1.00;0.500;2.50;CV;1;0.01;measured;\n";
    REQUIRE(read_marks(k_old, LOG_PRESET_SUPPL) == LOG_OK);
    int rows[2];
    CHECK_EQ(event_marks(rows, 2), 0);
    CHECK_EQ(g_mk.n_events, 0);
    CHECK_EQ(g_mk.rows, 2);
    /* A column named `event` in a preset that reads none. */
    static const char k_atest[] =
        "time (s);test;step;phase;command (us);current (A);event\n"
        "0.00;1;1;SET;1500;0.10;STOP\n"
        "0.05;1;1;SET;1500;0.10;\n";
    REQUIRE(read_marks(k_atest, LOG_PRESET_ATEST) == LOG_OK);
    CHECK_EQ(event_marks(rows, 2), 0);
}

int main(void)
{
    RUN(every_word_reads_back_as_its_kind_and_site);
    RUN(the_render_watchdog_has_its_own_site);
    RUN(the_longest_cell_fits_and_a_byte_less_takes_none);
    RUN(the_reader_takes_known_words_only);
    RUN(the_first_stop_or_error_is_the_runs);
    RUN(stop_then_error_keeps_stop_and_a_reset_forgets_it);
    RUN(two_writers_racing_keep_one_whole_event);
    RUN(a_run_ended_with_its_outputs_on_is_an_end);
    RUN(a_refused_row_puts_card_on_the_next_one);
    RUN(the_fullest_servo_file_has_27_columns_and_reads_back);
    RUN(each_word_on_the_end_row_of_each_kind_of_file);
    RUN(an_event_on_the_first_row_and_none_after_it);
    RUN(the_end_row_is_refused_without_a_header_or_a_time);
    RUN(an_end_row_right_after_the_header_carries_the_info_cell);
    RUN(the_graph_marks_each_event_at_its_row);
    RUN(events_on_the_first_and_last_row_and_past_the_words);
    RUN(a_file_without_the_column_has_no_event_mark);
    log_data_free(&g_data);
    return test_summary("log_event");
}
