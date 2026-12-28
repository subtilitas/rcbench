/**
 * @file
 * @brief The colour and the dash of LOGS' series (log_series.c): the
 *        quantity's colour whatever the column's place, a step for a second
 *        series of a quantity, commands dashed among readings, on a band and
 *        on a chip's mark.
 *
 * The failures under test: a colour by the column's place, so rpm is drawn in
 * the colour of amperes; two series alike; a dash that restarts at a band, or
 * a steep column drawn whole; a stroke past the plot's right edge.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <stdio.h>
#include <string.h>

#include "log_fields.h"
#include "log_graph_int.h"
#include "log_viewer_int.h"
#include "log_viewer_screen.h"
#include "ui_theme.h"
#include "../../shared/ui/logs/log_viewer_screen_test.h"

/** @brief A band of the plot, 20 rows. */
#define ROWS 20
static gfx_color_t g_px[PV_W * ROWS];
static gfx_canvas_t g_cv;

/** @brief A plot of @p n series with these units, dark or light. */
static void plot_of(ui_theme_id_t th, int n, const char *const *unit)
{
    ui_theme_set(th);
    lg_drop();
    memset(&lv_s.data, 0, sizeof(lv_s.data));
    lv_s.preset = LOG_PRESET_NONE;
    lv_s.data.n_fields = n;
    for (int k = 0; k < n; ++k) {
        snprintf(lv_s.data.field[k].unit, sizeof(lv_s.data.field[k].unit),
                 "%s", unit[k]);
    }
}

/** @brief Series @p k's column is named @p name. */
static void named(int k, const char *name)
{
    snprintf(lv_s.data.field[k].name, sizeof(lv_s.data.field[k].name), "%s",
             name);
}

/** @brief The band cleared to the plot's ground. */
static void clear(void)
{
    gfx_canvas_init(&g_cv, g_px, PV_W, ROWS, 0);
    gfx_clear(&g_cv, UI_PANEL_SUNK);
}

/** @brief How many pixels of row @p y hold @p col in @p n columns from
 *         @p x. */
static int in_row(int y, int x, int n, gfx_color_t col)
{
    int hit = 0;
    for (int i = 0; i < n; ++i) {
        hit += (g_px[y * PV_W + x + i] == col);
    }
    return hit;
}

TEST_CASE(a_series_has_the_colour_of_its_quantity_in_any_place)
{
    static const struct {
        const char   *unit;
        ui_color_id_t col;
    } k[] = {
        { "V", UI_C_VOLT },   { "mV", UI_C_VOLT },  { "A", UI_C_CURR },
        { "mA", UI_C_CURR },  { "W", UI_C_POWER },  { "rpm", UI_C_RPM },
        { "1/min", UI_C_RPM }, { "\xC2\xB0" "C", UI_C_TEMP },
        { "us", UI_C_ACCENT }, { "deg", UI_C_ACCENT }, { "%", UI_C_ACCENT },
        { "mm", UI_C_ACCENT },
    };
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            for (int at = 0; at < LOG_MAX_SERIES; ++at) {
                const char *unit[LOG_MAX_SERIES] = { "g", "g", "g", "g" };
                unit[at] = k[i].unit;
                plot_of((ui_theme_id_t)th, LOG_MAX_SERIES, unit);
                CHECK_EQ(log_viewer_series_color(at),
                         ui_theme_color(k[i].col));
            }
        }
    }
    CHECK_EQ(log_viewer_series_color(-1), 0);
    CHECK_EQ(log_viewer_series_color(LOG_MAX_SERIES), 0);
    CHECK_EQ(lv_series_col(-1), UI_TEXT);
}

TEST_CASE(no_two_series_of_a_plot_look_alike)
{
    static const char *const k_u[][LOG_MAX_SERIES] = {
        { "V", "V", "V", "V" }, { "g", "", "s", "K" }, { "us", "%", "V", "V" },
        { "A", "g", "A", "g" },
    };
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        for (size_t i = 0u; i < sizeof(k_u) / sizeof(k_u[0]); ++i) {
            plot_of((ui_theme_id_t)th, LOG_MAX_SERIES, k_u[i]);
            for (int a = 0; a < LOG_MAX_SERIES; ++a) {
                CHECK(lv_series_col(a) != UI_PANEL_SUNK);
                for (int b = a + 1; b < LOG_MAX_SERIES; ++b) {
                    CHECK(lv_series_col(a) != lv_series_col(b));
                }
            }
        }
    }
}

TEST_CASE(the_columns_picked_have_the_colours_they_are_plotted_in)
{
    static const char *const k_u[] = { "rpm", "V" };
    plot_of(UI_THEME_DARK, 2, k_u);
    lv_s.an.columns[3] = (log_column_t){ .unit = "V" };
    lv_s.an.columns[5] = (log_column_t){ .unit = "rpm" };
    lv_s.picked[0] = 5;
    lv_s.picked[1] = 3;
    CHECK_EQ(lv_pick_col(0), lv_series_col(0));
    CHECK_EQ(lv_pick_col(1), UI_VOLT);
}

TEST_CASE(a_position_is_dashed_where_it_shares_the_plot_with_readings)
{
    static const char *const k_run[] = { "%", "A", "us", "V" };
    plot_of(UI_THEME_DARK, 4, k_run);
    CHECK_EQ(lv_series_dash(0), LV_DASH_1);
    CHECK_EQ(lv_series_dash(1), 0);
    CHECK_EQ(lv_series_dash(2), LV_DASH_2);
    CHECK_EQ(lv_series_dash(4), 0);
    CHECK_EQ(lv_series_dash(-1), 0);
    lv_s.preset = LOG_PRESET_LIMIT;      /* its dashes are its searches' */
    CHECK_EQ(lv_series_dash(0), 0);
    static const char *const k_alone[] = { "us", "%", "s" };
    plot_of(UI_THEME_DARK, 3, k_alone);
    CHECK_EQ(lv_series_dash(0), 0);
    CHECK_EQ(lv_series_dash(1), 0);
}

/* A servo run's point is how the angle follows the pulse: the angle has a
 * colour of its own, is solid and lies on top; the pulse is dashed beside it
 * without another reading.  The next angle differs from the first. */
TEST_CASE(a_measured_position_stands_apart_from_its_command)
{
    static const char *const k_u[] = { "deg", "us", "deg", "A" };
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        for (int n = 2; n <= 4; ++n) {
            plot_of((ui_theme_id_t)th, n, k_u);
            named(0, "Angle");
            named(1, "pulse");
            named(2, "measured");
            named(3, "current");
            CHECK_EQ(lv_series_col(0), UI_MEASURED);
            CHECK_EQ(lv_series_col(1), UI_ACCENT);
            CHECK_EQ(lv_series_dash(0), 0);
            CHECK_EQ(lv_series_dash(1), LV_DASH_1);
            CHECK(lv_series_measured(0) && !lv_series_measured(1));
            if (n > 2) {
                CHECK(lv_series_col(2) != lv_series_col(0));
                CHECK(lv_series_col(2) != UI_PANEL_SUNK);
                CHECK_EQ(lv_series_dash(2), 0);
            }
            bool drawn[4] = { false, false, false, false };
            for (int i = 0; i < n; ++i) {
                const int k = lv_series_drawn(i);
                CHECK(k >= 0 && k < n && !drawn[k]);
                /* No command after a measurement. */
                CHECK(lv_series_measured(k) || !(drawn[0] || drawn[2]));
                drawn[k] = true;
            }
            CHECK_EQ(lv_series_drawn(n), -1);
        }
    }
    CHECK(!lv_series_measured(-1) && !lv_series_measured(LOG_MAX_SERIES));
    CHECK(!log_field_measured(NULL) && !log_field_measured("angle source"));
    /* An angle is in degrees; a column of that name in volts is volts. */
    static const char *const k_v[] = { "V" };
    plot_of(UI_THEME_DARK, 1, k_v);
    named(0, "angle");
    CHECK_EQ(lv_series_col(0), UI_VOLT);
}

TEST_CASE(a_flat_line_is_dashed_along_x_and_a_steep_one_down_its_column)
{
    static const char *const k_u[] = { "%", "V" };
    plot_of(UI_THEME_DARK, 2, k_u);
    const gfx_color_t col = lv_series_col(0);
    for (int x = 0; x < PV_W; ++x) {
        lv_plot.span[0][x][0] = lv_plot.span[0][x][1] = 104;
        lv_plot.span[1][x][0] = lv_plot.span[1][x][1] = 110;
    }
    clear();
    lv_trace_band(&g_cv, 0, 100, ROWS, 1, col);
    lv_trace_band(&g_cv, 1, 100, ROWS, 2, UI_VOLT);
    CHECK_EQ(in_row(4, 0, 10 * LV_DASH_P, col), 10 * LV_DASH_1);
    CHECK_EQ(in_row(10, 0, PV_W, UI_VOLT), PV_W);     /* solid */
    /* A column of 40 rows across two bands: the same rows on in both. */
    for (int x = 0; x < PV_W; ++x) {
        lv_plot.span[0][x][0] = PV_EMPTY;
    }
    lv_plot.span[0][7][0] = 95;
    lv_plot.span[0][7][1] = 135;
    int on = 0;
    for (int y0 = 90; y0 < 140; y0 += ROWS) {
        clear();
        lv_trace_band(&g_cv, 0, y0, ROWS, 1, col);
        for (int y = 0; y < ROWS; ++y) {
            const int at = y0 + y;
            const bool want = at >= 95 && at <= 135
                              && at % LV_DASH_P < LV_DASH_1;
            CHECK_EQ(g_px[y * PV_W + 7] == col, want);
            on += want;
        }
    }
    CHECK(on > 20);
}

TEST_CASE(a_wide_stroke_ends_at_the_plots_edge)
{
    static const char *const k_u[] = { "V" };
    plot_of(UI_THEME_DARK, 1, k_u);
    for (int x = 0; x < PV_W; ++x) {
        lv_plot.span[0][x][0] = PV_EMPTY;
    }
    lv_plot.span[0][PV_W - 1][0] = 3;
    lv_plot.span[0][PV_W - 1][1] = 3;
    clear();
    lv_trace_band(&g_cv, 0, 0, ROWS, 2, UI_VOLT);
    CHECK_EQ(g_px[3 * PV_W + PV_W - 1], UI_VOLT);
    CHECK_EQ(g_px[4 * PV_W], UI_PANEL_SUNK);
}

TEST_CASE(a_chips_mark_has_the_dash_of_its_line)
{
    static const char *const k_u[] = { "%", "V" };
    plot_of(UI_THEME_DARK, 2, k_u);
    clear();
    lv_series_mark(&g_cv, gfx_rect_make(0, 0, 100, ROWS), 0, UI_ACCENT);
    lv_series_mark(&g_cv, gfx_rect_make(100, 0, 100, ROWS), 1, UI_VOLT);
    int dash = 0, solid = 0;
    for (int y = 0; y < ROWS; ++y) {
        dash += in_row(y, 0, 5, UI_ACCENT) == 5;
        solid += in_row(y, 100, 5, UI_VOLT) == 5;
    }
    CHECK_EQ(dash, 2 * LV_DASH_1);
    CHECK_EQ(solid, ROWS);
}

int main(void)
{
    RUN(a_series_has_the_colour_of_its_quantity_in_any_place);
    RUN(no_two_series_of_a_plot_look_alike);
    RUN(the_columns_picked_have_the_colours_they_are_plotted_in);
    RUN(a_position_is_dashed_where_it_shares_the_plot_with_readings);
    RUN(a_measured_position_stands_apart_from_its_command);
    RUN(a_flat_line_is_dashed_along_x_and_a_steep_one_down_its_column);
    RUN(a_wide_stroke_ends_at_the_plots_edge);
    RUN(a_chips_mark_has_the_dash_of_its_line);
    return test_summary("log_series");
}
