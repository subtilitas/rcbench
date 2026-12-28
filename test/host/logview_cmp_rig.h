/**
 * @file
 * @brief The card and the helpers of LOGS' comparison tests
 *        (test_logview_compare.c, test_logview_compare_more.c): LIMIT,
 *        SUPPLY and RUDDER AUTO files, the panel's taps and pixel counts.
 *        Only static inline helpers and the buffers they fill.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "logview_rig.h"

#include "gfx_work.h"
#include "log_compare.h"
#include "log_cursors.h"
#include "log_table.h"
#include "log_graph.h"
#include "log_preset.h"
#include "../../shared/ui/logs/log_compare_test.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

/** @brief The plot's first and last pixel column, its first and last row. */
#define PLOT_X0 LV_PV_X0
#define PLOT_X1 (LV_PV_X0 + LV_PV_COLS - 1)
#define PLOT_Y0 LV_PV_TOP
#define PLOT_Y1 LV_PV_BOTTOM

/* ------------------------------------------------------------- the card */

/** @brief The most files the card holds. */
#define CARD_MAX 64

/** @brief One file of the card. */
typedef struct {
    char name[LOG_VIEWER_NAME_MAX];  /**< its name           */
    const char *text;                /**< its content        */
    bool gone;                       /**< deleted since      */
} card_file_t;

static card_file_t g_card[CARD_MAX];
static int g_n;
static log_mem_ctx_t g_cmp_ctx;

/** @brief The LIMIT RUNs' contents: a, b, c, d, the disjoint pair, the
 *         paged folder's file. */
static char g_a[8192] __attribute__((unused));
static char g_b[8192] __attribute__((unused));
static char g_c[8192] __attribute__((unused));
static char g_d[8192] __attribute__((unused));
static char g_lo[8192] __attribute__((unused));
static char g_hi[8192] __attribute__((unused));
static char g_many[8192] __attribute__((unused));
static char g_suppl_a[8192] __attribute__((unused));
static char g_suppl_b[8192] __attribute__((unused));
static char g_ruddr_a[4096] __attribute__((unused));
static char g_ruddr_b[4096] __attribute__((unused));
static char g_notime_a[4096] __attribute__((unused));
static char g_notime_b[4096] __attribute__((unused));
static char g_gap[4096] __attribute__((unused));
static char g_milli[8192] __attribute__((unused));
static char g_steep[4096] __attribute__((unused));
static char g_set73[8192] __attribute__((unused));
static char g_set72[8192] __attribute__((unused));
static char g_bench[8192] __attribute__((unused));
static char g_event[8192] __attribute__((unused));
static char g_bad[8192] __attribute__((unused));

/** @brief Put @p name on the card. */
static inline void card_add(const char *name, const char *text)
{
    REQUIRE_ALLOC(g_n < CARD_MAX ? (void *)1 : NULL);
    snprintf(g_card[g_n].name, sizeof(g_card[g_n].name), "%s", name);
    g_card[g_n].text = text;
    g_card[g_n].gone = false;
    ++g_n;
}

/** @brief The card's entry named @p name, or NULL. */
static inline card_file_t *card_find(const char *name)
{
    for (int i = 0; i < g_n; ++i) {
        if (strcmp(g_card[i].name, name) == 0 && !g_card[i].gone) {
            return &g_card[i];
        }
    }
    return NULL;
}

/** @brief List hook: the card's files a page at a time, newest first. */
static inline int cmp_list(log_viewer_file_t *out, int max_entries,
                           log_viewer_page_t *page, void *ctx)
{
    (void)ctx;
    log_select_page_t sel;
    log_select_page_begin(&sel, out, max_entries, page);
    log_viewer_file_t f;
    memset(&f, 0, sizeof(f));
    int n = 0;
    for (int i = 0; i < g_n; ++i) {
        if (g_card[i].gone) {
            continue;
        }
        snprintf(f.name, sizeof(f.name), "%s", g_card[i].name);
        f.size = (uint64_t)strlen(g_card[i].text);
        f.mtime = 1793007660 + (int64_t)i * 60;
        log_select_page_offer(&sel, &f);
        ++n;
    }
    (void)log_select_page_end(&sel, page);
    return n;
}

/** @brief Open hook: a card file as an in-memory source. */
static inline bool cmp_open(const char *name, log_source_t *src, void *ctx)
{
    (void)ctx;
    const card_file_t *f = card_find(name);
    if (f == NULL) {
        return false;
    }
    log_source_memory(src, &g_cmp_ctx, f->text, strlen(f->text));
    return true;
}

/** @brief Remove hook: the file is gone from the card. */
static inline bool cmp_remove(const char *name, void *ctx)
{
    (void)ctx;
    card_file_t *f = card_find(name);
    if (f == NULL) {
        return false;
    }
    f->gone = true;
    return true;
}

static const log_viewer_io_t k_cmp_io = {
    .list = cmp_list,
    .open = cmp_open,
    .volume = fake_volume,
    .remove = cmp_remove,
    .mounts = fake_mounts,
};

/** @brief The LIMIT RUN header. */
static const char k_limit_head[] =
    "row;search;side;pulse (us);current (A);voltage (V);angle (deg);state;"
    "free (A);threshold (A);end point (us);info\n";

/**
 * @brief Append one side of a LIMIT RUN: 20us steps from @p from to @p to,
 *        the current @p amps plus 0.0001A a row, the angle 0.04° a us.
 */
static inline size_t side(char *buf, size_t cap, size_t at, int *row,
                          int from, int to, double amps, const char *info)
{
    const int dir = (to < from) ? -1 : 1;
    for (int us = from;; us += dir * 20) {
        at += (size_t)snprintf(buf + at, cap - at,
                               "%d;1;%s;%d;%.4f;5.00;%.2f;%s;0.050;0.200;;%s\n",
                               *row, dir < 0 ? "LOW" : "HIGH", us,
                               amps + 0.0001 * *row, (us - 1500) * 0.04,
                               *row <= 2 ? "BASE" : "FREE",
                               *row == 1 ? info : "");
        ++*row;
        if (us == to) {
            return at;
        }
    }
}

/**
 * @brief A LIMIT RUN over @p lo to @p hi through 1500us at @p amps.
 */
static inline void limit(char *buf, size_t cap, int lo, int hi, double amps,
                         const char *info)
{
    size_t at = (size_t)snprintf(buf, cap, "%s", k_limit_head);
    int row = 1;
    at = side(buf, cap, at, &row, 1500, lo, amps, info);
    (void)side(buf, cap, at, &row, 1500, hi, amps, "");
}

/** @brief A SUPPLY run of @p rows rows 0.05s apart from @p t0 at @p set V
 *         and @p amps. */
static inline void suppl(char *buf, size_t cap, double t0, int rows,
                         double set, double amps)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "time (s);set (V);voltage (V);limit (A);"
                                 "current (A);power (W);mode;charge (mAh);"
                                 "energy (Wh);source;info\n");
    for (int i = 0; i < rows; ++i) {
        at += (size_t)snprintf(buf + at, cap - at,
                               "%.2f;%.2f;%.3f;2.00;%.3f;1.0;CV;0.0;0.000;"
                               "measured;%s\n", t0 + 0.05 * i, set, set,
                               amps, i == 0 ? "note=dry" : "");
    }
}

/** @brief A RUDDER AUTO of two steps and a search, @p ma mA free. */
static inline void ruddr(char *buf, size_t cap, int ma)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "step;side (us);write;value;measured (deg);"
                                 "goal (deg);measured (mm);goal (mm);within;"
                                 "kind;pulse (us);current (A);info\n");
    at += (size_t)snprintf(buf + at, cap - at,
                           "1;1000;0;;%.2f;-30.00;;;0;STEP;1000;;\n"
                           "2;2000;0;;%.2f;30.00;;;0;STEP;2000;;\n",
                           -20.0 - ma / 10.0, 20.0 + ma / 10.0);
    for (int k = 0; k <= 5; ++k) {
        at += (size_t)snprintf(buf + at, cap - at,
                               "%d;%d;S;%d;%.2f;;;;;SEARCH;%d;%.3f;\n",
                               3 + k, 1500 - 10 * k, ma, -0.9 * k,
                               1500 - 10 * k, ma / 1000.0);
    }
}

/** @brief A SUPPLY run of @p rows rows with no time column. */
static inline void suppl_no_time(char *buf, size_t cap, int rows, double amps)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "set (V);voltage (V);limit (A);current (A);"
                                 "power (W);mode;charge (mAh);energy (Wh);"
                                 "source\n");
    for (int i = 0; i < rows; ++i) {
        /* Every column steps back somewhere: none reads as a time. */
        const int odd = i % 2;
        at += (size_t)snprintf(buf + at, cap - at,
                               "%.2f;%.2f;%.2f;%.3f;%.1f;CV;%.1f;%.3f;"
                               "measured\n", 7.40 - 0.1 * odd,
                               7.40 - 0.1 * odd, 2.00 - 0.1 * odd, amps,
                               1.0 + odd, 0.1 * odd, 0.001 * odd);
    }
}

/** @brief A SUPPLY run of 0.1s rows from 0.00s to 0.70s and from 1.20s to
 *         2.00s: a step of 0.50s, the threshold, which is no gap. */
static inline void suppl_step(char *buf, size_t cap)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "time (s);set (V);voltage (V);limit (A);"
                                 "current (A);power (W);mode;charge (mAh);"
                                 "energy (Wh);source\n");
    for (int i = 0; i <= 20; ++i) {
        if (i > 7 && i < 12) {
            continue;
        }
        at += (size_t)snprintf(buf + at, cap - at,
                               "%.2f;7.40;7.40;2.00;0.500;1.0;CV;0.0;0.000;"
                               "measured\n", 0.1 * i);
    }
}

/** @brief A SUPPLY run of 0.5s rows over 10.00s whose current jumps from
 *         0.10A to 1.90A between 4.50s and 5.00s. */
static inline void suppl_steep(char *buf, size_t cap)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "time (s);set (V);voltage (V);limit (A);"
                                 "current (A);power (W);mode;charge (mAh);"
                                 "energy (Wh);source\n");
    for (int i = 0; i <= 20; ++i) {
        at += (size_t)snprintf(buf + at, cap - at,
                               "%.2f;7.40;7.40;2.00;%.3f;1.0;CV;0.0;0.000;"
                               "measured\n", 0.5 * i, i < 10 ? 0.1 : 1.9);
    }
}

/** @brief A card of LIMIT RUNs 1 to 4, the disjoint pair, a file of
 *         another kind under a LIMIT name, two SUPPLY runs and two RUDDER
 *         AUTOs. */
static inline void make_card(void)
{
    g_n = 0;
    limit(g_a, sizeof(g_a), 1000, 2000, 0.050,
          "dut=MG90S&note=dry&meter=PD mini");
    limit(g_b, sizeof(g_b), 1100, 1900, 0.150,
          "dut=MG90S&note=greased&meter=INA3221 0x41 CH2");
    limit(g_c, sizeof(g_c), 1200, 2000, 0.250, "");
    limit(g_d, sizeof(g_d), 1000, 1800, 0.350, "dut=X10");
    size_t at = (size_t)snprintf(g_lo, sizeof(g_lo), "%s", k_limit_head);
    int row = 1;
    (void)side(g_lo, sizeof(g_lo), at, &row, 1400, 1000, 0.1, "");
    at = (size_t)snprintf(g_hi, sizeof(g_hi), "%s", k_limit_head);
    row = 1;
    (void)side(g_hi, sizeof(g_hi), at, &row, 1600, 2000, 0.1, "");
    suppl(g_suppl_a, sizeof(g_suppl_a), 0.0, 40, 7.40, 0.5);
    suppl(g_suppl_b, sizeof(g_suppl_b), 100.0, 60, 7.60, 0.8);
    ruddr(g_ruddr_a, sizeof(g_ruddr_a), 50);
    ruddr(g_ruddr_b, sizeof(g_ruddr_b), 90);
    card_add("LIMIT001.CSV", g_a);
    card_add("LIMIT002.CSV", g_b);
    card_add("LIMIT003.CSV", g_c);
    card_add("LIMIT004.CSV", g_d);
    card_add("LIMIT005.CSV", g_lo);
    card_add("LIMIT006.CSV", g_hi);
    card_add("LIMIT007.CSV", k_motor_run);
    card_add("SUPPL010.CSV", g_suppl_a);
    card_add("SUPPL011.CSV", g_suppl_b);
    card_add("RUDDR012.CSV", g_ruddr_a);
    card_add("RUDDR013.CSV", g_ruddr_b);
    suppl_no_time(g_notime_a, sizeof(g_notime_a), 40, 0.5);
    suppl_no_time(g_notime_b, sizeof(g_notime_b), 30, 0.8);
    card_add("SUPPL020.CSV", g_notime_a);
    card_add("SUPPL021.CSV", g_notime_b);
    suppl_step(g_gap, sizeof(g_gap));
    card_add("SUPPL022.CSV", g_gap);
    suppl_steep(g_steep, sizeof(g_steep));
    card_add("SUPPL023.CSV", g_steep);
    suppl(g_set73, sizeof(g_set73), 0.0, 40, 7.30, 0.6);
    card_add("SUPPL024.CSV", g_set73);
    suppl(g_set72, sizeof(g_set72), 0.0, 40, 7.20, 0.4);
    card_add("SUPPL026.CSV", g_set72);
    suppl(g_bench, sizeof(g_bench), 0.0, 40, 7.40, 0.5);
    card_add("BENCH001.CSV", g_bench);
    {
        /* A supply run that a STOP ended: an `event` column, STOP on its
         * row 20. */
        size_t ev = (size_t)snprintf(g_event, sizeof(g_event), "%s",
                                     "time (s);set (V);voltage (V);"
                                     "limit (A);current (A);power (W);mode;"
                                     "charge (mAh);energy (Wh);source;"
                                     "event;info\n");
        for (int i = 0; i < 40 && ev < sizeof(g_event); ++i) {
            ev += (size_t)snprintf(g_event + ev, sizeof(g_event) - ev,
                                   "%.2f;7.40;7.400;2.00;0.800;1.0;CV;0.0;"
                                   "0.000;measured;%s;\n", 0.05 * i,
                                   i == 20 ? "STOP" : "");
        }
    }
    card_add("SUPPL030.CSV", g_event);
    suppl(g_bad, sizeof(g_bad), 0.0, 40, 7.40, 0.7);
    {
        /* One current cell that does not read: row 3's. */
        char *r3 = strstr(g_bad, "\n0.15;");
        char *cell = (r3 != NULL) ? strstr(r3, ";0.700;") : NULL;
        if (cell != NULL) {
            memcpy(cell + 1, "x.xxx", 5);
        }
    }
    card_add("SUPPL025.CSV", g_bad);
    limit(g_milli, sizeof(g_milli), 1000, 2000, 0.1, "");
    {
        /* The same run with its current in mA. */
        char *u = strstr(g_milli, "current (A)");
        memmove(u + 12, u + 11, strlen(u + 11) + 1);
        memcpy(u, "current (mA)", 12);
    }
    card_add("LIMIT014.CSV", g_milli);
}

/** @brief The screen fresh with @p name open in the graph. */
static inline void open_name(const char *name)
{
    fresh();
    log_viewer_set_io(&k_cmp_io);
    log_viewer_refresh();
    REQUIRE_ALLOC(log_viewer_show(LOG_TAB_USER, name, g_mounts)
                  == LOG_SHOW_OPEN ? (void *)1 : NULL);
    draw();
}

/** @brief MORE > COMPARE. */
static inline void open_panel(void)
{
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    tap(LV_MORE_ROW_CX, LV_MORE_COMPARE_CY);
    draw();
}

/** @brief The row of the open list that reads @p name, -1 for none. */
static inline int pick_index(const char *name)
{
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        if (strcmp(log_compare_pick_name(r), name) == 0) {
            return r;
        }
    }
    return -1;
}

/** @brief Scroll the open list so row @p r shows, then tap it. */
static inline void tap_pick(int r)
{
    const int shown = 7;
    if (r >= log_compare_pick_scroll() + shown) {
        /* Drag up: the list follows the finger, a row a 56px. */
        const int by = r - (shown - 1) - log_compare_pick_scroll();
        send(TOUCH_EVENT_DOWN, LV_CMP_PICK_CX, LV_CMP_PICK_CY(6));
        send(TOUCH_EVENT_MOVE, LV_CMP_PICK_CX, LV_CMP_PICK_CY(6) - by * 56);
        send(TOUCH_EVENT_UP, LV_CMP_PICK_CX, LV_CMP_PICK_CY(6) - by * 56);
    }
    tap(LV_CMP_PICK_CX, LV_CMP_PICK_CY(r - log_compare_pick_scroll()));
    draw();
}

/** @brief Put @p name in the panel's row @p f, the panel open. */
static inline bool choose(int f, const char *name)
{
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(f));
    draw();
    const int r = pick_index(name);
    if (r < 0) {
        return false;
    }
    tap_pick(r);
    return strcmp(log_compare_name(f), name) == 0;
}

/** @brief The card, @p name opened on its graph, COMPARE's panel open. */
static inline void start(const char *name)
{
    make_card();
    open_name(name);
    open_panel();
}

/** @brief DONE. */
static inline void done(void)
{
    tap(LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    draw();
}

/** @brief The pixel at (@p x, @p y) of the screen's frame. */
static inline gfx_color_t px(int x, int y)
{
    return s_fb[y * W + x];
}

/** @brief Pixels of colour @p col inside the plot. */
static inline int plot_count(gfx_color_t col)
{
    int n = 0;
    for (int y = PLOT_Y0; y <= PLOT_Y1; ++y) {
        for (int x = PLOT_X0; x <= PLOT_X1; ++x) {
            n += (px(x, y) == col);
        }
    }
    return n;
}

/** @brief Pixels of colour @p col in plot column @p x. */
static inline int column_count(int x, gfx_color_t col)
{
    int n = 0;
    for (int y = PLOT_Y0; y <= PLOT_Y1; ++y) {
        n += (px(x, y) == col);
    }
    return n;
}

/** @brief An allocator that refuses every block. */
static inline void *refuse(size_t n)
{
    (void)n;
    return NULL;
}

