/**
 * @file
 * @brief The servo node's columns in a SERVO and a MOTOR file (log_node.h,
 *         log_writer_set_node_ports(), log_writer_set_node()) and the stream's
 *         windows on their way into them (srv_win_log.h).
 *
 * The failures this is about: a file without a node target that changes
 * shape (an old reader reads it no more), a column named after the wrong
 * port, a row without a window that repeats the last one's figures, a
 * window logged twice or a repeated packet taken as a new window, a radio
 * gap that leaves no mark, a row of nine ports that does not fit the line,
 * and `source` that does not say `node`.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "link_pages_bench.h"
#include "log_csv.h"
#include "log_node.h"
#include "log_writer.h"
#include "srv_win_log.h"
#include "../../shared/node_link/srv_win_log_test.h"
#include "../../shared/node_link/srv_win_test.h"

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

/* Cell @p c (0 the time) of row @p k into @p out. */
static void cell_of(unsigned k, unsigned c, char *out, size_t cap)
{
    char row[LOG_WRITER_LINE_MAX];
    line_of(k, row, sizeof(row));
    const char *p = row;
    for (unsigned i = 0u; i < c && p != NULL; ++i) {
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
    snprintf(out, cap, "%.*s", (int)n, p);
}

/* The separators of row @p k. */
static unsigned seps_of(unsigned k)
{
    char row[LOG_ROW_MAX + 1];
    line_of(k, row, sizeof(row));
    unsigned n = 0u;
    for (const char *p = row; *p != '\0'; ++p) {
        n += (*p == ';') ? 1u : 0u;
    }
    return n;
}

static bench_state_t bench_empty(void)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.valid = true;
    return b;
}

/* A window on every port: port k carries 100(k+1)mA mean, 200(k+1)mA
 * highest, 5000 + k mV, numbered @p swin. */
static log_node_t node_win(uint16_t swin)
{
    log_node_t n;
    memset(&n, 0, sizeof(n));
    n.have = true;
    n.swin = swin;
    n.have_i = LOG_NODE_MASK;
    n.have_v = LOG_NODE_MASK;
    for (unsigned k = 0u; k < LOG_NODE_PORTS; ++k) {
        n.mean_ma[k] = (int16_t)(100 * (int)(k + 1u));
        n.max_ma[k]  = (int16_t)(200 * (int)(k + 1u));
        n.mean_mv[k] = (uint16_t)(5000u + k);
    }
    return n;
}

/* The SERVO file's header without the node, as firmware writes it today. */
static const char *const k_servo_head =
    "time (s);voltage (V);current (A);power (W);rpm (rpm);esc (C);"
    "motor (C);charge (mAh);energy (Wh);ina voltage (V);ina current (A);"
    "esc current (A);window;ch1 current (A);ch1 max (A);ch1 voltage (V);"
    "ch2 current (A);ch2 max (A);ch2 voltage (V);ch3 current (A);"
    "ch3 max (A);ch3 voltage (V);pulse (us);angle (deg);";

/* --------------------------------------------------------- the header */

TEST_CASE(a_servo_file_on_node_s3_names_its_node_columns)
{
    log_writer_t w = writer();
    log_writer_set_node_ports(&w, 1u << 2);
    const bench_state_t b = bench_empty();
    CHECK(log_writer_servo_row(&w, 0.05f, &b, NULL, NULL));
    char head[1024];
    line_of(0u, head, sizeof(head));
    char want[1024];
    snprintf(want, sizeof(want), "%s%s", k_servo_head,
             "node window;node s3 current (A);node s3 max (A);"
             "node s3 voltage (V);source;event;info");
    CHECK_STR_EQ(head, want);
    CHECK_EQ(w.n_cols, 31u);
    CHECK_EQ(seps_of(1u), 30u);
}

TEST_CASE(a_motor_file_names_each_node_output_in_port_order)
{
    log_writer_t w = writer();
    /* S4 and S1, and a bit past S9 that no port is. */
    log_writer_set_node_ports(&w, (uint16_t)(0x8000u | (1u << 3) | 1u));
    CHECK_EQ(w.node_ports, (uint16_t)((1u << 3) | 1u));
    CHECK(log_writer_header(&w));
    char head[1024];
    line_of(0u, head, sizeof(head));
    CHECK(strstr(head, "throttle (%);") != NULL);
    CHECK(strstr(head, ";ch3 voltage (V);node window;node s1 current (A);"
                       "node s1 max (A);node s1 voltage (V);"
                       "node s4 current (A);node s4 max (A);"
                       "node s4 voltage (V);source;event;info") != NULL);
    /* Taken until the header only. */
    log_writer_set_node_ports(&w, 0u);
    CHECK_EQ(w.node_ports, (uint16_t)((1u << 3) | 1u));
}

TEST_CASE(a_file_without_a_node_target_keeps_its_header)
{
    log_writer_t w = writer();
    const bench_state_t b = bench_empty();
    CHECK(log_writer_servo_row(&w, 0.05f, &b, NULL, NULL));
    char head[1024];
    line_of(0u, head, sizeof(head));
    char want[1024];
    snprintf(want, sizeof(want), "%ssource;event;info", k_servo_head);
    CHECK_STR_EQ(head, want);
    /* A window handed to a file without node columns changes nothing. */
    log_writer_t v = writer();
    const log_node_t n = node_win(7u);
    log_writer_set_node(&v, &n);
    CHECK(log_writer_servo_row(&v, 0.05f, &b, NULL, NULL));
    char row[LOG_WRITER_LINE_MAX];
    line_of(1u, row, sizeof(row));
    CHECK_EQ(seps_of(1u), 26u);
    CHECK(strstr(row, ";measured;") != NULL);
}

TEST_CASE(column_names_and_counts_at_their_ends)
{
    char name[LOG_NODE_NAME_MAX];
    CHECK_EQ(log_node_cols(0u), 0u);
    CHECK_EQ(log_node_cols(1u), 4u);
    CHECK_EQ(log_node_cols(LOG_NODE_MASK), 28u);
    CHECK_EQ(log_node_cols(0xFE00u), 0u);
    CHECK(log_node_head(LOG_NODE_MASK, 27u, name, sizeof(name)));
    CHECK_STR_EQ(name, "node s9 voltage (V)");
    CHECK(log_node_head(LOG_NODE_MASK, 1u, name, sizeof(name)));
    CHECK_STR_EQ(name, "node s1 current (A)");
    CHECK(!log_node_head(LOG_NODE_MASK, 28u, name, sizeof(name)));
    CHECK_STR_EQ(name, "");
    CHECK(!log_node_head(0u, 0u, name, sizeof(name)));
    CHECK(!log_node_head(1u, 0u, NULL, 8u));
    CHECK(!log_node_head(1u, 0u, name, 0u));
    int n = 0;
    CHECK(!log_node_cells(NULL, 8u, &n, ';', 1u, NULL));
    CHECK(!log_node_cells(name, sizeof(name), NULL, ';', 1u, NULL));
    CHECK(log_node_cells(name, sizeof(name), &n, ';', 0u, NULL));
    CHECK_EQ(n, 0);
    /* A line too short for the cells is refused, not overrun. */
    char tiny[6];
    n = 0;
    const log_node_t win = node_win(65535u);
    CHECK(!log_node_cells(tiny, sizeof(tiny), &n, ';', 1u, &win));
    n = 0;
    CHECK(!log_node_cells(tiny, 2u, &n, ';', 1u, NULL));
    n = -1;
    CHECK(!log_node_cells(tiny, sizeof(tiny), &n, ';', 1u, NULL));
    log_writer_set_node_ports(NULL, 1u);
    log_writer_set_node(NULL, &win);
}

/* ------------------------------------------------------------ the cells */

TEST_CASE(a_row_without_a_window_has_the_node_cells_empty)
{
    log_writer_t w = writer();
    log_writer_set_node_ports(&w, 1u << 2);
    const bench_state_t b = bench_empty();
    const log_node_t n = node_win(41u);
    log_writer_set_node(&w, &n);
    CHECK(log_writer_servo_row(&w, 0.05f, &b, NULL, NULL));
    CHECK(log_writer_servo_row(&w, 0.10f, &b, NULL, NULL));
    log_writer_set_node(&w, NULL);
    CHECK(log_writer_servo_row(&w, 0.15f, &b, NULL, NULL));
    char got[32];
    /* Row 1: the window, S3's figures, source node. */
    cell_of(1u, 24u, got, sizeof(got));
    CHECK_STR_EQ(got, "41");
    cell_of(1u, 25u, got, sizeof(got));
    CHECK_STR_EQ(got, "0.300");
    cell_of(1u, 26u, got, sizeof(got));
    CHECK_STR_EQ(got, "0.600");
    cell_of(1u, 27u, got, sizeof(got));
    CHECK_STR_EQ(got, "5.002");
    cell_of(1u, 28u, got, sizeof(got));
    CHECK_STR_EQ(got, "node");
    /* Rows 2 and 3: no window, every node cell empty, the bench's source. */
    for (unsigned r = 2u; r <= 3u; ++r) {
        for (unsigned c = 24u; c <= 27u; ++c) {
            cell_of(r, c, got, sizeof(got));
            CHECK_STR_EQ(got, "");
        }
        cell_of(r, 28u, got, sizeof(got));
        CHECK_STR_EQ(got, "measured");
        CHECK_EQ(seps_of(r), 30u);
    }
}

TEST_CASE(a_window_without_samples_leaves_its_quantity_empty)
{
    log_writer_t w = writer();
    log_writer_set_node_ports(&w, 1u << 2);
    const bench_state_t b = bench_empty();
    log_node_t n = node_win(3u);
    n.have_i = 0u;            /* clipped only: no current */
    log_writer_set_node(&w, &n);
    CHECK(log_writer_servo_row(&w, 0.05f, &b, NULL, NULL));
    n = node_win(4u);
    n.have_v = 0u;
    n.mean_ma[2] = -32768;    /* the far end of the register */
    n.max_ma[2] = 32767;
    log_writer_set_node(&w, &n);
    CHECK(log_writer_servo_row(&w, 0.10f, &b, NULL, NULL));
    char got[32];
    cell_of(1u, 24u, got, sizeof(got));
    CHECK_STR_EQ(got, "3");
    cell_of(1u, 25u, got, sizeof(got));
    CHECK_STR_EQ(got, "");
    cell_of(1u, 26u, got, sizeof(got));
    CHECK_STR_EQ(got, "");
    cell_of(1u, 27u, got, sizeof(got));
    CHECK_STR_EQ(got, "5.002");
    cell_of(2u, 25u, got, sizeof(got));
    CHECK_STR_EQ(got, "-32.768");
    cell_of(2u, 26u, got, sizeof(got));
    CHECK_STR_EQ(got, "32.767");
    cell_of(2u, 27u, got, sizeof(got));
    CHECK_STR_EQ(got, "");
}

TEST_CASE(a_modelled_row_stays_model_with_a_window)
{
    log_writer_t w = writer();
    log_writer_set_node_ports(&w, 1u);
    bench_state_t b = bench_empty();
    b.flags = (uint16_t)LINK_BN_SIMULATED;
    const log_node_t n = node_win(9u);
    log_writer_set_node(&w, &n);
    CHECK(log_writer_row(&w, 0.05f, &b));
    char row[LOG_WRITER_LINE_MAX];
    line_of(1u, row, sizeof(row));
    CHECK(strstr(row, ";9;0.100;0.200;5.000;model;") != NULL);
}

TEST_CASE(an_event_row_has_every_node_cell)
{
    log_writer_t w = writer();
    log_writer_set_node_ports(&w, LOG_NODE_MASK);
    const bench_state_t b = bench_empty();
    CHECK(log_writer_servo_row(&w, 0.05f, &b, NULL, NULL));
    const log_node_t n = node_win(9u);
    log_writer_set_node(&w, &n);
    log_writer_set_event(&w, "STOP");
    CHECK(log_writer_event_row(&w, 0.10f));
    CHECK_EQ(seps_of(2u), seps_of(0u));
    CHECK_EQ(seps_of(1u), seps_of(0u));
    char row[LOG_WRITER_LINE_MAX];
    line_of(2u, row, sizeof(row));
    CHECK(strstr(row, ";STOP;") != NULL);
    CHECK(strstr(row, "0.100") != NULL);
    CHECK(strstr(row, "node") == NULL);
}

TEST_CASE(nine_ports_at_their_widest_fit_and_read_back)
{
    /* The fullest SERVO file: three INA3221 groups, all nine ports and the
     * telemetry sensor, every figure at its widest. */
    log_cols_t cols;
    memset(&cols, 0, sizeof(cols));
    cols.n = LOG_COLS_GROUPS;
    for (unsigned k = 0u; k < cols.n; ++k) {
        cols.ch[k] = (uint8_t)k;
        snprintf(cols.name[k], sizeof(cols.name[k]), "out %u", k + 1u);
    }
    log_writer_t w = writer();
    log_writer_set_cols(&w, &cols);
    log_writer_set_node_ports(&w, LOG_NODE_MASK);
    char info[LOG_INFO_MAX];
    memset(info, 'x', sizeof(info) - 1u);
    info[sizeof(info) - 1u] = '\0';
    log_writer_set_info(&w, info);
    bench_state_t b = bench_empty();
    const log_bus_t bus = { .cols = true, .at = {
        .volt_ok = true, .curr_ok = true, .volts = 655.35f, .amps = -327.67f,
        .age_ms = 65535u, .iv_mean = 65535u, .iv_n = 65535u } };
    log_node_t n = node_win(65535u);
    for (unsigned k = 0u; k < LOG_NODE_PORTS; ++k) {
        n.mean_ma[k] = -32768;
        n.max_ma[k] = -32768;
        n.mean_mv[k] = 65535u;
    }
    for (int r = 0; r < 10; ++r) {
        log_writer_set_node(&w, &n);
        log_writer_set_bus(&w, &bus);
        log_writer_set_event(&w, "ERROR NODE LINK");
        CHECK(log_writer_servo_row(&w, 0.05f * (float)r, &b, NULL, NULL));
    }
    CHECK(!log_writer_failed(&w));
    log_source_t src;
    log_mem_ctx_t ctx;
    log_source_memory(&src, &ctx, g_mem.buf, g_mem.len);
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    log_analysis_t a;
    CHECK_EQ(log_csv_analyse(&src, &opts, &a), LOG_OK);
    CHECK_EQ(a.n_columns, 59);
    CHECK(a.n_columns <= LOG_MAX_COLUMNS);
    CHECK_EQ(a.ragged_rows, 0);
    CHECK_STR_EQ(a.columns[24].name, "node window");
    CHECK_STR_EQ(a.columns[51].name, "node s9 voltage");
    CHECK_STR_EQ(a.columns[55].name, "bus sensor interval");
    CHECK(a.columns[24].numeric && a.columns[51].numeric);
    /* The header, the longest line, within the reader's row. */
    const char *e = strchr(g_mem.buf, '\n');
    CHECK(e != NULL && (size_t)(e - g_mem.buf) < LOG_ROW_MAX);
}

/* ----------------------------------------------- the stream to the rows */

/* Packet @p num of the stream into @p m, window @p swin, flags @p flags. */
static void stream(srv_win_t *m, uint16_t num, uint16_t swin, uint8_t flags,
                   uint32_t now)
{
    rcnode_pkt_t p;
    memset(&p, 0, sizeof(p));
    p.hdr.type = RCNODE_T_SRV_WIN;
    p.u.srv_win.num = num;
    p.u.srv_win.swin = swin;
    p.u.srv_win.flags = flags;
    p.u.srv_win.have_i = 1u << 2;
    p.u.srv_win.have_v = 1u << 2;
    p.u.srv_win.ch[2].mean_ma = (int16_t)(10 * swin);
    p.u.srv_win.ch[2].max_ma = (int16_t)(20 * swin);
    p.u.srv_win.ch[2].mean_mv = 6000u;
    CHECK(srv_win_take(m, &p, now));
}

TEST_CASE(a_window_number_step_of_2_marks_a_gap)
{
    static srv_win_t m;
    srv_win_init(&m);
    srv_win_expect(&m, 0u);
    srv_win_cursor_t c;
    memset(&c, 0, sizeof(c));
    const uint8_t f = (uint8_t)(RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE);
    /* A window before the run: passed at its start. */
    stream(&m, 1u, 99u, f, 0u);
    CHECK_EQ(srv_win_log_next(&m, &c, NULL, 0u), 0u);
    /* 100, 101, the packet with 102 lost on the radio, 103; a packet that
     * repeats 103 and one without a closed window add none. */
    stream(&m, 2u, 100u, f, 50u);
    stream(&m, 3u, 101u, f, 100u);
    stream(&m, 5u, 103u, f, 200u);
    stream(&m, 6u, 103u, (uint8_t)(f | RCNODE_SWF_REPEAT), 250u);
    stream(&m, 7u, 104u, RCNODE_SWF_IOMCU, 300u);
    log_node_t rows[SRV_WIN_RING];
    CHECK_EQ(srv_win_log_next(&m, &c, rows, 2u), 2u);
    CHECK_EQ(srv_win_log_next(&m, &c, rows + 2, SRV_WIN_RING), 1u);
    CHECK_EQ(srv_win_log_next(&m, &c, rows, SRV_WIN_RING), 0u);
    CHECK_EQ(rows[2].swin, 103u);
    CHECK_EQ(rows[2].mean_ma[2], 1030);
    CHECK_EQ(rows[2].max_ma[2], 2060);
    CHECK_EQ(rows[2].mean_mv[2], 6000u);
    CHECK_EQ(rows[2].have_i, 1u << 2);

    /* Into the file, one window a row: the step of 2 shows the gap. */
    log_writer_t w = writer();
    log_writer_set_node_ports(&w, 1u << 2);
    const bench_state_t b = bench_empty();
    for (unsigned k = 0u; k < 3u; ++k) {
        log_writer_set_node(&w, &rows[k]);
        CHECK(log_writer_servo_row(&w, 0.05f * (float)(k + 1u), &b, NULL,
                                   NULL));
    }
    char got[16];
    unsigned prev = 0u;
    unsigned gaps = 0u;
    for (unsigned r = 1u; r <= 3u; ++r) {
        cell_of(r, 24u, got, sizeof(got));
        unsigned v = 0u;
        CHECK_EQ(sscanf(got, "%u", &v), 1);
        if (r > 1u) {
            CHECK(v - prev == 1u || v - prev == 2u);
            gaps += (v - prev == 2u) ? 1u : 0u;
        }
        prev = v;
    }
    CHECK_EQ(gaps, 1u);
    cell_of(3u, 24u, got, sizeof(got));
    CHECK_STR_EQ(got, "103");
}

/* The control task's log loop: a pass every 5ms, a bench sample (a pass
 * that writes rows) every 50ms, the node's packets every 50ms between two
 * samples, 20ms after each.  Every window must reach a row, once. */
TEST_CASE(a_window_between_two_samples_waits_for_the_next)
{
    static srv_win_t m;
    srv_win_init(&m);
    srv_win_expect(&m, 0u);
    srv_win_cursor_t c;
    memset(&c, 0, sizeof(c));
    const uint8_t f = (uint8_t)(RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE);
    log_node_t rows[SRV_WIN_RING];
    uint16_t got[64];
    unsigned n_got = 0u;
    uint16_t num = 0u;
    for (uint32_t t = 0u; t < 1000u; t += 5u) {
        if (t % 50u == 20u) {
            ++num;
            stream(&m, num, (uint16_t)(200u + num), f, t);
        }
        const bool logged = t % 50u == 0u;
        const size_t n = srv_win_log_pass(&m, &c, logged, rows,
                                          SRV_WIN_RING);
        CHECK(logged || n == 0u);
        for (size_t k = 0u; k < n && n_got < 64u; ++k) {
            got[n_got++] = rows[k].swin;
        }
    }
    /* 20 packets; the last, at 970ms, waits past the loop's end. */
    CHECK_EQ(num, 20u);
    CHECK_EQ(n_got, 19u);
    for (unsigned k = 0u; k < n_got; ++k) {
        CHECK_EQ(got[k], (uint16_t)(201u + k));   /* each once, no step */
    }
    CHECK_EQ(srv_win_log_pass(&m, &c, true, rows, SRV_WIN_RING), 1u);
    CHECK_EQ(rows[0].swin, 220u);
    CHECK_EQ(c.missed, 0u);
    CHECK_EQ(srv_win_log_pass(&m, &c, true, NULL, 4u), 0u);

    /* The bound: no pass with rows for longer than the ring holds.  The
     * windows the ring dropped are passed, and the file shows the step. */
    for (uint16_t k = 1u; k <= SRV_WIN_RING + 2u; ++k) {
        stream(&m, (uint16_t)(20u + k), (uint16_t)(220u + k), f,
               1000u + 50u * k);
        CHECK_EQ(srv_win_log_pass(&m, &c, false, rows, SRV_WIN_RING), 0u);
    }
    CHECK_EQ(srv_win_log_pass(&m, &c, true, rows, SRV_WIN_RING),
             SRV_WIN_RING);
    CHECK_EQ(c.missed, 2u);
    CHECK_EQ(rows[0].swin, 223u);   /* 221 and 222 dropped: a step of 3 */
}

TEST_CASE(the_stream_helpers_take_null)
{
    log_node_t n = node_win(5u);
    srv_win_log_take(&n, NULL);
    CHECK(!n.have);
    CHECK_EQ(n.swin, 0u);
    srv_win_log_take(NULL, NULL);
    srv_win_cursor_t c;
    memset(&c, 0, sizeof(c));
    static srv_win_t m;
    srv_win_init(&m);
    CHECK_EQ(srv_win_log_next(NULL, &c, &n, 1u), 0u);
    CHECK_EQ(srv_win_log_next(&m, NULL, &n, 1u), 0u);
    CHECK_EQ(srv_win_log_next(&m, &c, &n, 1u), 0u);
}

int main(void)
{
    RUN(a_servo_file_on_node_s3_names_its_node_columns);
    RUN(a_motor_file_names_each_node_output_in_port_order);
    RUN(a_file_without_a_node_target_keeps_its_header);
    RUN(column_names_and_counts_at_their_ends);
    RUN(a_row_without_a_window_has_the_node_cells_empty);
    RUN(a_window_without_samples_leaves_its_quantity_empty);
    RUN(a_modelled_row_stays_model_with_a_window);
    RUN(an_event_row_has_every_node_cell);
    RUN(nine_ports_at_their_widest_fit_and_read_back);
    RUN(a_window_number_step_of_2_marks_a_gap);
    RUN(a_window_between_two_samples_waits_for_the_next);
    RUN(the_stream_helpers_take_null);
    return test_summary("log_node_cols");
}
