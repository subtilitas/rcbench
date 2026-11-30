/**
 * @file test_logview_compare.c
 * @brief LOGS' comparison of up to 4 files (log_compare.h): MORE > COMPARE
 *        and its panel of 4 rows; 1, 2, 3 and 4 files; a file switched off
 *        and on by its chip; QUANTITY; one scale over every file; the
 *        matched range and two files with disjoint pulse ranges; files with
 *        and without the `info` cell and the marks for another meter and
 *        another set voltage; the 49th file of the list on the folder's
 *        second page; a file of another kind refused; the fourth file's
 *        allocation refused while the others stay; a compared file deleted
 *        while shown and by LOGS' DELETE; time files aligned at their first
 *        rows; RUDDER AUTO's other picture; the cursor and each file's
 *        value at it; the home tag; and a steady frame that draws nothing.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include "gfx_work.h"
#include "log_compare.h"
#include "log_table.h"
#include "log_graph.h"
#include "log_preset.h"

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
static char g_a[8192];
static char g_b[8192];
static char g_c[8192];
static char g_d[8192];
static char g_lo[8192];
static char g_hi[8192];
static char g_many[8192];
static char g_suppl_a[8192];
static char g_suppl_b[8192];
static char g_ruddr_a[4096];
static char g_ruddr_b[4096];
static char g_notime_a[4096];
static char g_notime_b[4096];
static char g_gap[4096];
static char g_milli[8192];
static char g_steep[4096];
static char g_set73[8192];
static char g_set72[8192];
static char g_bad[8192];

/** @brief Put @p name on the card. */
static void card_add(const char *name, const char *text)
{
    REQUIRE_ALLOC(g_n < CARD_MAX ? (void *)1 : NULL);
    snprintf(g_card[g_n].name, sizeof(g_card[g_n].name), "%s", name);
    g_card[g_n].text = text;
    g_card[g_n].gone = false;
    ++g_n;
}

/** @brief The card's entry named @p name, or NULL. */
static card_file_t *card_find(const char *name)
{
    for (int i = 0; i < g_n; ++i) {
        if (strcmp(g_card[i].name, name) == 0 && !g_card[i].gone) {
            return &g_card[i];
        }
    }
    return NULL;
}

/** @brief List hook: the card's files a page at a time, newest first. */
static int cmp_list(log_viewer_file_t *out, int max_entries,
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
static bool cmp_open(const char *name, log_source_t *src, void *ctx)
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
static bool cmp_remove(const char *name, void *ctx)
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
static size_t side(char *buf, size_t cap, size_t at, int *row, int from,
                   int to, double amps, const char *info)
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
static void limit(char *buf, size_t cap, int lo, int hi, double amps,
                  const char *info)
{
    size_t at = (size_t)snprintf(buf, cap, "%s", k_limit_head);
    int row = 1;
    at = side(buf, cap, at, &row, 1500, lo, amps, info);
    (void)side(buf, cap, at, &row, 1500, hi, amps, "");
}

/** @brief A SUPPLY run of @p rows rows 0.05s apart from @p t0 at @p set V
 *         and @p amps. */
static void suppl(char *buf, size_t cap, double t0, int rows, double set,
                  double amps)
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
static void ruddr(char *buf, size_t cap, int ma)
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
static void suppl_no_time(char *buf, size_t cap, int rows, double amps)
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
static void suppl_step(char *buf, size_t cap)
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
static void suppl_steep(char *buf, size_t cap)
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
static void make_card(void)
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
static void open_name(const char *name)
{
    fresh();
    log_viewer_set_io(&k_cmp_io);
    log_viewer_refresh();
    REQUIRE_ALLOC(log_viewer_show(LOG_TAB_USER, name, g_mounts)
                  == LOG_SHOW_OPEN ? (void *)1 : NULL);
    draw();
}

/** @brief MORE > COMPARE. */
static void open_panel(void)
{
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    tap(LV_MORE_ROW_CX, LV_MORE_COMPARE_CY);
    draw();
}

/** @brief The row of the open list that reads @p name, -1 for none. */
static int pick_index(const char *name)
{
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        if (strcmp(log_compare_pick_name(r), name) == 0) {
            return r;
        }
    }
    return -1;
}

/** @brief Scroll the open list so row @p r shows, then tap it. */
static void tap_pick(int r)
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
static bool choose(int f, const char *name)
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

/** @brief DONE. */
static void done(void)
{
    tap(LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    draw();
}

/** @brief The pixel at (@p x, @p y) of the screen's frame. */
static gfx_color_t px(int x, int y)
{
    return s_fb[y * W + x];
}

/** @brief Pixels of colour @p col inside the plot. */
static int plot_count(gfx_color_t col)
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
static int column_count(int x, gfx_color_t col)
{
    int n = 0;
    for (int y = PLOT_Y0; y <= PLOT_Y1; ++y) {
        n += (px(x, y) == col);
    }
    return n;
}

/** @brief An allocator that refuses every block. */
static void *refuse(size_t n)
{
    (void)n;
    return NULL;
}

/* ------------------------------------------------------------- the cases */

/* The colours and patterns: white solid, amber 8 on 4 off, cyan 2 on 3
 * off, red 8 on 3 off 2 on 3 off. */
TEST_CASE(each_file_has_its_colour_and_pattern)
{
    CHECK_EQ(log_compare_color(0), UI_TEXT);
    CHECK_EQ(log_compare_color(1), UI_VOLT);
    CHECK_EQ(log_compare_color(2), UI_POWER);
    CHECK_EQ(log_compare_color(3), UI_CURR);
    for (int x = 0; x < 48; ++x) {
        CHECK(log_compare_pattern_on(0, x));
        CHECK_EQ(log_compare_pattern_on(1, x), x % 12 < 8);
        CHECK_EQ(log_compare_pattern_on(2, x), x % 5 < 2);
        const int c = x % 16;
        CHECK_EQ(log_compare_pattern_on(3, x), c < 8 || c == 11 || c == 12);
    }
}

/* One file: the panel holds the reference alone, DONE leaves the graph
 * as it was, MORE's list holds COMPARE over COLUMNS. */
TEST_CASE(one_file_is_the_graph_as_it_was)
{
    make_card();
    open_name("LIMIT001.CSV");
    REQUIRE(log_graph_shown());
    open_panel();
    REQUIRE(log_compare_panel_open());
    CHECK_STR_EQ(log_compare_name(0), "LIMIT001.CSV");
    CHECK_EQ(log_compare_files(), 0);
    done();
    CHECK(!log_compare_panel_open());
    CHECK_EQ(log_compare_files(), 0);
    CHECK(log_graph_shown());
    char got[160];
    log_viewer_summary(got, sizeof(got));
    CHECK_STR_EQ(got, "LIMIT001.CSV   52 ROWS   LIMIT RUN");
    /* COLUMNS still opens the import view from the list's last row. */
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    tap(LV_MORE_ROW_CX, LV_MORE_ROW_CY);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_IMPORT);
}

/* 2, 3 and 4 files: each in its colour on one scale, the summary counts
 * them, the default quantity is current. */
TEST_CASE(two_three_and_four_files_share_one_scale)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    CHECK_EQ(log_compare_files(), 2);
    REQUIRE(choose(2, "LIMIT003.CSV"));
    CHECK_EQ(log_compare_files(), 3);
    REQUIRE(choose(3, "LIMIT004.CSV"));
    CHECK_EQ(log_compare_files(), 4);
    done();
    char got[160];
    log_viewer_summary(got, sizeof(got));
    CHECK_STR_EQ(got, "LIMIT001.CSV   4 FILES   LIMIT RUN");
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
    /* One scale: 0A on the foot (the pad stops at zero), the highest
     * current, file 4's 0.35A and its rows, under the top. */
    CHECK_EQ(log_compare_y_px(0.0f), PLOT_Y1);
    CHECK(log_compare_y_px(0.356f) > PLOT_Y0 + 8);
    CHECK(log_compare_y_px(0.356f) < log_compare_y_px(0.25f));
    /* The x scale is the union, 1000us to 2000us. */
    CHECK_EQ(log_compare_x_px(1000.0f), PLOT_X0);
    CHECK_EQ(log_compare_x_px(2000.0f), PLOT_X1);
    for (int f = 0; f < 4; ++f) {
        CHECK(plot_count(log_compare_color(f)) > 100);
    }
}

/* A chip tap switches its file off: none of its colour on the plot; a
 * second tap brings it back.  The scale stays. */
TEST_CASE(a_chip_switches_its_file_off_and_on)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    const int top = log_compare_y_px(0.15f);
    REQUIRE(plot_count(UI_VOLT) > 100);
    tap(LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(log_compare_off(1));
    CHECK_EQ(plot_count(UI_VOLT), 0);
    CHECK_EQ(log_compare_y_px(0.15f), top);
    tap(LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    CHECK(plot_count(UI_VOLT) > 100);
    /* The reference switches off as well. */
    tap(LV_GR_CHIP_CX(0), LV_GR_CHIP_CY);
    draw();
    CHECK(log_compare_off(0));
    CHECK_EQ(plot_count(UI_TEXT), 0);
}

/* A file's dashes: on a flat stretch of file 2's line, its colour stands
 * in the columns its pattern draws and in none of the others. */
TEST_CASE(a_line_is_drawn_in_its_pattern)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    /* The cursor and the numbers off the stretch: the cursor on 1500us. */
    int on = 0;
    int off = 0;
    for (int x = log_compare_x_px(1200.0f); x < log_compare_x_px(1400.0f);
         ++x) {
        const bool drawn = column_count(x, UI_VOLT) > 0;
        if (log_compare_pattern_on(1, x - PLOT_X0)) {
            on += drawn ? 1 : 0;
        } else {
            off += drawn ? 1 : 0;
        }
    }
    CHECK(on > 50);
    CHECK_EQ(off, 0);
}

/* QUANTITY steps from current to angle and back; the scale follows. */
TEST_CASE(quantity_steps_through_the_columns)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
    tap(LV_CMP_QTY_CX, LV_FOOT_CY);
    draw();
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "angle");
    /* The angle runs -20° to 20°, padded 6% of its 40°. */
    CHECK_EQ(log_compare_y_px(0.0f), (PLOT_Y0 + PLOT_Y1) / 2);
    tap(LV_CMP_QTY_CX, LV_FOOT_CY);
    draw();
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
}

/* The matched range: the pulses every file covers; none for two files
 * whose pulses do not meet. */
TEST_CASE(the_matched_range_is_what_every_file_covers)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_compare_matched(&lo, &hi));
    CHECK_EQ((int)lo, 1200);
    CHECK_EQ((int)hi, 1900);
    /* The bar under the plot spans it. */
    const int bar_y = LV_PV_BOTTOM + 3;
    CHECK_EQ(px(log_compare_x_px(1500.0f), bar_y), UI_ACCENT);
    CHECK(px(log_compare_x_px(1100.0f), bar_y) != UI_ACCENT);

    open_name("LIMIT005.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT006.CSV"));
    done();
    CHECK_EQ(log_compare_files(), 2);
    CHECK(!log_compare_matched(&lo, &hi));
    CHECK_EQ(log_compare_x_px(1000.0f), PLOT_X0);
    CHECK_EQ(log_compare_x_px(2000.0f), PLOT_X1);
}

/* The `info` cell: a file of another meter is marked, a file without the
 * cell or without a meter is not. */
TEST_CASE(files_with_and_without_the_info_cell)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    REQUIRE(choose(3, "LIMIT004.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x01u);
    CHECK_EQ(log_compare_differ(2), 0u);
    CHECK_EQ(log_compare_differ(3), 0u);
    done();
    /* The "!" tag on chip 2 only, in the warning colour. */
    int warn[4] = { 0, 0, 0, 0 };
    for (int f = 0; f < 4; ++f) {
        for (int y = 31; y < 49; ++y) {
            for (int x = LV_GR_CHIP_CX(f) + 100; x < LV_GR_CHIP_CX(f) + 120;
                 ++x) {
                warn[f] += (px(x, y) == UI_WARN);
            }
        }
    }
    CHECK_EQ(warn[0], 0);
    CHECK(warn[1] > 100);
    CHECK_EQ(warn[2], 0);
    CHECK_EQ(warn[3], 0);
}

/* Two SUPPLY runs: aligned at their first rows, so the second's 100.00s
 * start stands on the plot's left edge; the matched range runs to the
 * shorter run's end; the set voltages 0.2V apart are marked. */
TEST_CASE(time_files_align_at_their_first_rows)
{
    make_card();
    open_name("SUPPL010.CSV");
    REQUIRE(log_graph_time());
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x04u);
    done();
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_compare_matched(&lo, &hi));
    CHECK(fabsf(lo) < 1e-6f);
    CHECK(fabsf(hi - 1.95f) < 1e-3f);
    CHECK_EQ(log_compare_x_px(0.0f), PLOT_X0);
    CHECK_EQ(log_compare_x_px(2.95f), PLOT_X1);
    CHECK(plot_count(UI_VOLT) > 100);
    CHECK(plot_count(UI_TEXT) > 100);
    /* The values at the cursor: the reference's last row at 1.95s, the
     * other's row at the same time. */
    CHECK(fabsf(log_compare_value_at_cursor(0) - 0.5f) < 1e-4f);
    CHECK(fabsf(log_compare_value_at_cursor(1) - 0.8f) < 1e-4f);
}

/* A time file without a time column: its x is the row's number, and the
 * cursor's line names the row, not a time. */
TEST_CASE(a_time_file_without_a_time_column_runs_over_its_rows)
{
    char got[96];
    make_card();
    open_name("SUPPL020.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL021.CSV"));
    done();
    REQUIRE(log_compare_cursor_line(got, sizeof(got)));
    CHECK_STR_EQ(got, "row 40");
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_compare_matched(&lo, &hi));
    CHECK(fabsf(hi - 29.0f) < 1e-6f);
    open_name("SUPPL010.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    REQUIRE(log_compare_cursor_line(got, sizeof(got)));
    CHECK_STR_EQ(got, "time 1.95s");
}

/* A step of exactly the threshold, 0.70s to 1.20s at 0.1s rows, is no gap
 * in whole milliseconds: the reference's line runs on across it. */
TEST_CASE(a_step_of_the_threshold_does_not_break_a_line)
{
    make_card();
    open_name("SUPPL022.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    int drawn = 0;
    for (int x = log_compare_x_px(0.75f); x <= log_compare_x_px(1.15f);
         ++x) {
        drawn += column_count(x, UI_TEXT) > 0 ? 1 : 0;
    }
    CHECK_EQ(drawn, log_compare_x_px(1.15f) - log_compare_x_px(0.75f) + 1);
}

/* A rise steeper than its run: the columns between the two rows join one
 * another, so the line is a line and not a row of dots, as on the single
 * file's graph. */
TEST_CASE(a_steep_step_is_drawn_as_a_line)
{
    make_card();
    open_name("SUPPL023.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    const int x0 = log_compare_x_px(4.5f);
    const int x1 = log_compare_x_px(5.0f);
    const int rise = log_compare_y_px(0.1f) - log_compare_y_px(1.9f);
    REQUIRE(x1 - x0 > 20);
    REQUIRE(rise > 4 * (x1 - x0));
    /* Each column between the rows reaches the one before it. */
    int gapped = 0;
    for (int x = x0 + 2; x < x1 - 1; ++x) {
        gapped += column_count(x, UI_TEXT) < rise / (x1 - x0) ? 1 : 0;
    }
    CHECK_EQ(gapped, 0);
}

/* Set voltages exactly 0.1V apart are the same condition: compared in
 * whole millivolts, 7.30V and 7.20V are 100mV apart, not more (as floats
 * 0.1000004V); 7.30V and 7.60V are marked. */
TEST_CASE(set_voltages_0v1_apart_are_not_marked)
{
    make_card();
    open_name("SUPPL024.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL026.CSV"));
    CHECK_EQ(log_compare_differ(1), 0u);
    REQUIRE(choose(2, "SUPPL011.CSV"));
    CHECK_EQ(log_compare_differ(2), 0x04u);
}

/* A compared file with cells that do not read: the footer's second line
 * says so in the warning colour and names the file. */
TEST_CASE(unreadable_cells_stay_shown_and_name_their_file)
{
    char got[96];
    make_card();
    open_name("SUPPL010.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL025.CSV"));
    done();
    REQUIRE(log_compare_unreadable_line(got, sizeof(got)));
    CHECK_STR_EQ(got, "FILE 2: 1 CELLS UNREADABLE");
    int warn = 0;
    for (int y = LV_FOOT_Y + 26; y < LV_FOOT_Y + 52; ++y) {
        for (int x = 520; x < 860; ++x) {
            warn += (px(x, y) == UI_WARN);
        }
    }
    CHECK(warn > 100);
}

/* TABLE beside a comparison: one column a file, each in its row's place;
 * a row left empty keeps its column empty.  GRAPH brings the comparison
 * back. */
TEST_CASE(table_shows_the_compared_files_in_their_rows_columns)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    REQUIRE(log_compare_files() == 2);
    REQUIRE(log_table_tabs());
    tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    draw();
    REQUIRE(log_table_shown());
    const log_fig_table_t *ft = log_table_figures();
    REQUIRE(ft != NULL);
    CHECK_EQ(ft->n_files, 3);
    /* The empty row 2 takes no part in the range or the figures. */
    CHECK(ft->matched);
    char cell[48];
    CHECK_STR_EQ(log_table_cell(log_table_lines() - 1, 1, cell, sizeof(cell)),
                 "");
    CHECK(log_table_cell(log_table_lines() - 1, 2, cell, sizeof(cell))[0]
          != '\0');
    tap(LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    draw();
    CHECK(!log_table_shown());
    CHECK_EQ(log_compare_files(), 2);
}

/* A column of the reference's name in other units is refused: mA and A
 * do not share a scale. */
TEST_CASE(a_file_in_other_units_is_refused)
{
    char msg[160];
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    CHECK(!choose(1, "LIMIT014.CSV"));
    CHECK_STR_EQ(log_compare_name(1), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT014.CSV gives current in other units than file 1.");
}

/* The 49th file: the list holds the folder's first 48 entries and OLDER
 * FILES, which reads the second page with NEWER FILES at its top. */
TEST_CASE(the_49th_file_is_on_the_lists_second_page)
{
    g_n = 0;
    limit(g_many, sizeof(g_many), 1000, 2000, 0.1, "");
    char name[16];
    for (int r = 1; r <= 50; ++r) {
        snprintf(name, sizeof(name), "LIMIT%03d.CSV", r);
        card_add(name, g_many);
    }
    open_name("LIMIT050.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    REQUIRE(log_compare_picking() == 1);
    /* NONE, 47 files (the reference is not listed), OLDER FILES. */
    CHECK_EQ(log_compare_pick_count(), 49);
    CHECK_STR_EQ(log_compare_pick_name(0), "NONE");
    CHECK_STR_EQ(log_compare_pick_name(1), "LIMIT049.CSV");
    CHECK_STR_EQ(log_compare_pick_name(47), "LIMIT003.CSV");
    CHECK_STR_EQ(log_compare_pick_name(48), "OLDER FILES");
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    tap_pick(48);
    REQUIRE(log_compare_picking() == 1);
    CHECK_EQ(log_compare_pick_count(), 4);
    CHECK_STR_EQ(log_compare_pick_name(1), "NEWER FILES");
    CHECK_STR_EQ(log_compare_pick_name(2), "LIMIT002.CSV");
    CHECK_STR_EQ(log_compare_pick_name(3), "LIMIT001.CSV");
    tap_pick(2);
    CHECK_STR_EQ(log_compare_name(1), "LIMIT002.CSV");
    CHECK_EQ(log_compare_picking(), -1);
    /* NEWER FILES reads the first page again. */
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(2));
    tap_pick(48);
    tap_pick(1);
    CHECK_STR_EQ(log_compare_pick_name(1), "LIMIT049.CSV");
}

/* A file named as the kind whose header is another's is refused, and the
 * panel says why; a file already in a slot is not listed for another. */
TEST_CASE(a_file_of_another_kind_is_refused)
{
    char msg[160];
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(2));
    draw();
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    CHECK_EQ(pick_index("LIMIT001.CSV"), -1);
    CHECK_EQ(pick_index("SUPPL010.CSV"), -1);
    const int r = pick_index("LIMIT007.CSV");
    REQUIRE(r >= 0);
    tap_pick(r);
    CHECK_STR_EQ(log_compare_name(2), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT007.CSV holds another kind of run.");
    done();
    CHECK_EQ(log_compare_files(), 2);
}

/* The fourth file's blocks refused: it is not taken, the panel says why,
 * the three files stay drawn. */
TEST_CASE(the_fourth_files_allocation_is_refused)
{
    char msg[160];
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    log_set_allocator(refuse, free);
    const bool took = choose(3, "LIMIT004.CSV");
    log_set_allocator(malloc, free);
    CHECK(!took);
    CHECK_STR_EQ(log_compare_name(3), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "Too little memory for LIMIT004.CSV. The other files stay.");
    done();
    CHECK_EQ(log_compare_files(), 3);
    CHECK(plot_count(UI_POWER) > 100);
    /* With the memory back, the same file is taken. */
    open_panel();
    REQUIRE(choose(3, "LIMIT004.CSV"));
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)), "");
}

/* A compared file deleted while shown: its rows stay drawn from memory,
 * the list no longer offers it; DELETE on LOGS' list empties its slot. */
TEST_CASE(a_compared_file_deleted_while_shown)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    card_find("LIMIT002.CSV")->gone = true;
    draw();
    CHECK_EQ(log_compare_files(), 3);
    CHECK(plot_count(UI_VOLT) > 100);
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    CHECK(screen()->back());
    CHECK(screen()->back());
    CHECK(!log_compare_panel_open());
}

/* LOGS' DELETE on a compared file empties its slot. */
TEST_CASE(deleting_a_compared_file_empties_its_slot)
{
    g_n = 0;
    limit(g_a, sizeof(g_a), 1000, 2000, 0.050, "");
    limit(g_b, sizeof(g_b), 1100, 1900, 0.150, "");
    card_add("LIMIT001.CSV", g_a);
    card_add("LIMIT002.CSV", g_b);
    card_add("LIMIT003.CSV", g_b);
    fresh();
    log_viewer_set_io(&k_cmp_io);
    log_viewer_set_tab(LOG_TAB_USER);
    /* Newest first: LIMIT003, LIMIT002, LIMIT001; a tap chooses the
     * row, a second opens it. */
    tap(LV_ROW_CX, LV_ROW_CY(2));
    tap(LV_ROW_CX, LV_ROW_CY(2));
    REQUIRE(log_graph_shown());
    REQUIRE(strcmp(log_viewer_open_name(), "LIMIT001.CSV") == 0);
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    tap(LV_PV_BACK_CX, LV_FOOT_CY);
    REQUIRE(log_viewer_view() == LOG_VIEW_BROWSE);
    /* Row 1, LIMIT002, chosen, then DELETE and the question's DELETE. */
    tap(LV_ROW_CX, LV_ROW_CY(1));
    tap(LV_DELETE_CX, LV_BR_FOOT_CY);
    tap(LV_DQ_DELETE_CX, LV_DQ_CY);
    CHECK(card_find("LIMIT002.CSV") == NULL);
    CHECK_STR_EQ(log_compare_name(1), "");
    CHECK_STR_EQ(log_compare_name(2), "LIMIT003.CSV");
}

/* The home tag closes the choice list, then the panel, then leaves the
 * graph for the list. */
TEST_CASE(the_home_tag_closes_the_list_then_the_panel)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    REQUIRE(log_compare_picking() == 1);
    CHECK(screen()->back());
    CHECK_EQ(log_compare_picking(), -1);
    CHECK(log_compare_panel_open());
    CHECK(screen()->back());
    CHECK(!log_compare_panel_open());
    CHECK_EQ(log_viewer_view(), LOG_VIEW_PLOT);
    CHECK(screen()->back());
    CHECK_EQ(log_viewer_view(), LOG_VIEW_BROWSE);
    /* A press beside the list closes it and presses no row beneath. */
    open_name("LIMIT001.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    send(TOUCH_EVENT_DOWN, 60, LV_CMP_ROW_CY(2));
    CHECK_EQ(log_compare_picking(), -1);
    send(TOUCH_EVENT_UP, 60, LV_CMP_ROW_CY(2));
    CHECK_EQ(log_compare_picking(), -1);
    CHECK(log_compare_panel_open());
    /* NONE empties a slot. */
    REQUIRE(choose(1, "LIMIT002.CSV"));
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    tap_pick(0);
    CHECK_STR_EQ(log_compare_name(1), "");
}

/* One finger on the plot puts the cursor on the reference's nearest row;
 * each file's value at the cursor is its row's at the nearest pulse. */
TEST_CASE(the_cursor_reads_each_file_at_its_x)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    tap(log_compare_x_px(1300.0f), LV_PV_CY);
    draw();
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK(fabsf(d->value[0][log_viewer_cursor()] - 1300.0f) < 0.5f);
    /* LIMIT001 row 11 at 1300us, LIMIT002 row 11 as well. */
    CHECK(fabsf(log_compare_value_at_cursor(0) - 0.0511f) < 1e-4f);
    CHECK(fabsf(log_compare_value_at_cursor(1) - 0.1511f) < 1e-4f);
    /* A second finger does not move it. */
    send_id(TOUCH_EVENT_DOWN, 1, log_compare_x_px(1300.0f), LV_PV_CY);
    send_id(TOUCH_EVENT_DOWN, 2, log_compare_x_px(1700.0f), LV_PV_CY);
    send_id(TOUCH_EVENT_UP, 2, log_compare_x_px(1700.0f), LV_PV_CY);
    send_id(TOUCH_EVENT_UP, 1, log_compare_x_px(1300.0f), LV_PV_CY);
    CHECK(fabsf(d->value[0][log_viewer_cursor()] - 1300.0f) < 0.5f);
    /* < steps to the next row the reference draws. */
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK(fabsf(d->value[0][log_viewer_cursor()] - 1320.0f) < 0.5f);
}

/* RUDDER AUTO: up to 3 files, its tabs in the fourth chip's place; the
 * comparison stays across SEARCH and STEPS, each file loaded again with
 * the picture's columns. */
TEST_CASE(rudder_autos_other_picture_keeps_the_comparison)
{
    make_card();
    open_name("RUDDR012.CSV");
    open_panel();
    REQUIRE(choose(1, "RUDDR013.CSV"));
    /* Row 4 takes no tap: the tabs stand where its chip would. */
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(3));
    CHECK_EQ(log_compare_picking(), -1);
    done();
    CHECK_EQ(log_compare_files(), 2);
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
    tap(LV_GR_TAB_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_RUDDR_STEPS);
    CHECK_EQ(log_compare_files(), 2);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "measured");
    CHECK(plot_count(UI_VOLT) > 0);
}

/* A press held on a chip while another finger turns RUDDER AUTO's tab:
 * the picture is loaded again, the press ends with it, and its release
 * switches nothing. */
TEST_CASE(a_press_held_across_a_tab_change_is_cancelled)
{
    make_card();
    open_name("RUDDR012.CSV");
    open_panel();
    REQUIRE(choose(1, "RUDDR013.CSV"));
    done();
    send_id(TOUCH_EVENT_DOWN, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_GR_TAB_CX(1), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_GR_TAB_CX(1), LV_GR_CHIP_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_RUDDR_STEPS);
    send_id(TOUCH_EVENT_UP, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    /* A finger on the plot across the change moves no cursor after it. */
    send_id(TOUCH_EVENT_DOWN, 1, PLOT_X0 + 2, LV_PV_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_GR_TAB_CX(0), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_GR_TAB_CX(0), LV_GR_CHIP_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_RUDDR_SEARCH);
    const int after_tab = log_viewer_cursor();
    send_id(TOUCH_EVENT_MOVE, 1, PLOT_X1 - 2, LV_PV_CY);
    CHECK_EQ(log_viewer_cursor(), after_tab);
    send_id(TOUCH_EVENT_UP, 1, PLOT_X1 - 2, LV_PV_CY);
}

/* A finger held on a chip or on QUANTITY while a second finger switches to
 * TABLE and back presses nothing when it lifts. */
TEST_CASE(a_press_held_across_graph_and_table_is_cancelled)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    REQUIRE(log_table_tabs());
    send_id(TOUCH_EVENT_DOWN, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    REQUIRE(log_table_shown());
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    REQUIRE(!log_table_shown());
    send_id(TOUCH_EVENT_UP, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    const int qty = log_compare_quantity();
    send_id(TOUCH_EVENT_DOWN, 1, LV_CMP_QTY_CX, LV_FOOT_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 1, LV_CMP_QTY_CX, LV_FOOT_CY);
    draw();
    CHECK_EQ(log_compare_quantity(), qty);
}

/* Opening another file ends the comparison. */
TEST_CASE(another_file_ends_the_comparison)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    REQUIRE(log_compare_files() == 2);
    REQUIRE(log_viewer_show(LOG_TAB_USER, "LIMIT003.CSV", g_mounts)
            == LOG_SHOW_OPEN);
    CHECK_EQ(log_compare_files(), 0);
    CHECK_STR_EQ(log_compare_name(1), "");
}

/* A steady frame draws nothing; a cursor step repaints the whole view. */
TEST_CASE(a_steady_frame_draws_nothing)
{
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    REQUIRE(choose(3, "LIMIT004.CSV"));
    done();
    screen()->render(&s_c, 0);
    screen()->render(&s_c, 1);
    const unsigned long before = gfx_work();
    screen()->render(&s_c, 0);
    screen()->render(&s_c, 1);
    CHECK_EQ(gfx_work() - before, 0ul);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    const unsigned long moved = gfx_work();
    screen()->render(&s_c, 0);
    const unsigned long whole = gfx_work() - moved;
    CHECK(whole > (unsigned long)(W * (H - 60)));
    CHECK(whole < 3ul * (unsigned long)W * (unsigned long)H);
}

/* German: the summary and the refusal. */
TEST_CASE(the_comparison_speaks_german)
{
    char got[160];
    make_card();
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    ui_text_set_language(UI_LANG_DE);
    log_viewer_summary(got, sizeof(got));
    CHECK_STR_EQ(got, "LIMIT001.CSV   2 DATEIEN   LIMIT RUN");
    draw();
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(each_file_has_its_colour_and_pattern);
    RUN(one_file_is_the_graph_as_it_was);
    RUN(two_three_and_four_files_share_one_scale);
    RUN(a_chip_switches_its_file_off_and_on);
    RUN(a_line_is_drawn_in_its_pattern);
    RUN(quantity_steps_through_the_columns);
    RUN(the_matched_range_is_what_every_file_covers);
    RUN(files_with_and_without_the_info_cell);
    RUN(time_files_align_at_their_first_rows);
    RUN(a_time_file_without_a_time_column_runs_over_its_rows);
    RUN(a_step_of_the_threshold_does_not_break_a_line);
    RUN(a_file_in_other_units_is_refused);
    RUN(a_steep_step_is_drawn_as_a_line);
    RUN(set_voltages_0v1_apart_are_not_marked);
    RUN(table_shows_the_compared_files_in_their_rows_columns);
    RUN(unreadable_cells_stay_shown_and_name_their_file);
    RUN(the_49th_file_is_on_the_lists_second_page);
    RUN(a_file_of_another_kind_is_refused);
    RUN(the_fourth_files_allocation_is_refused);
    RUN(a_compared_file_deleted_while_shown);
    RUN(deleting_a_compared_file_empties_its_slot);
    RUN(the_home_tag_closes_the_list_then_the_panel);
    RUN(the_cursor_reads_each_file_at_its_x);
    RUN(rudder_autos_other_picture_keeps_the_comparison);
    RUN(a_press_held_across_a_tab_change_is_cancelled);
    RUN(a_press_held_across_graph_and_table_is_cancelled);
    RUN(another_file_ends_the_comparison);
    RUN(a_steady_frame_draws_nothing);
    RUN(the_comparison_speaks_german);
    return test_summary("logview_compare");
}
