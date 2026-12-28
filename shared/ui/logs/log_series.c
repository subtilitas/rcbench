/**
 * @file
 * @brief The colour and the line of a series on LOGS' plots: by the quantity
 *        its column holds, the one a reading of it has on every screen
 *        (ui_theme.h), not by its place in the list.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "log_fields.h"
#include "log_graph_int.h"
#include "log_viewer_int.h"

/** @brief What a unit measures. */
typedef struct {
    const char   *unit;  /**< as the file has it */
    ui_color_id_t col;   /**< the quantity's colour */
} unit_look_t;

/** @brief The units with a colour (tools/gen_log_presets.py reads them for
 *         the log viewer). */
static const unit_look_t k_unit[] = {
    { "V", UI_C_VOLT },    { "mV", UI_C_VOLT },   { "A", UI_C_CURR },
    { "mA", UI_C_CURR },   { "W", UI_C_POWER },   { "mW", UI_C_POWER },
    { "rpm", UI_C_RPM },   { "RPM", UI_C_RPM },   { "1/min", UI_C_RPM },
    { "eRPM", UI_C_RPM },  { "C", UI_C_TEMP },    { "\xC2\xB0" "C", UI_C_TEMP },
    { "degC", UI_C_TEMP }, { "us", UI_C_ACCENT }, { "deg", UI_C_ACCENT },
    { "\xC2\xB0", UI_C_ACCENT }, { "mm", UI_C_ACCENT }, { "%", UI_C_ACCENT },
};

/** @brief The colours of series of no known quantity, by their place: none is
 *         a quantity's. */
static const ui_color_id_t k_rest[LOG_MAX_SERIES] = {
    UI_C_LILAC, UI_C_TEAL, UI_C_TEXT_DIM, UI_C_FILE_4,
};

/**
 * @brief A unit's colour.
 * @param u The unit, as the file has it.
 * @return the role; UI_C_COUNT for a quantity without one
 */
static ui_color_id_t unit_color(const char *u)
{
    for (size_t i = 0u; i < sizeof(k_unit) / sizeof(k_unit[0]); ++i) {
        if (strcmp(u, k_unit[i].unit) == 0) {
            return k_unit[i].col;
        }
    }
    return UI_C_COUNT;
}

/** @brief What the colour of a series follows from. */
typedef struct {
    const char *name;  /**< the column's name */
    const char *unit;  /**< its unit */
} col_ref_t;

/** @brief Plotted series @p k.  @param k The series.
 *  @return its name and unit */
static col_ref_t field_of(int k)
{
    return (col_ref_t){ s.data.field[k].name, s.data.field[k].unit };
}

/** @brief The column picked as series @p k, before the file is read for the
 *         plot.  @param k The series.  @return its name and unit */
static col_ref_t pick_of(int k)
{
    const log_column_t *c = &s.an.columns[s.picked[k]];
    return (col_ref_t){ c->name, c->unit };
}

/**
 * @brief The role of a series: its quantity's, and of positions the one
 *        measured apart from the one commanded.
 * @param r Its name and unit.
 * @return the role; UI_C_COUNT for a quantity without one
 */
static ui_color_id_t role_of(col_ref_t r)
{
    const ui_color_id_t id = unit_color(r.unit);
    return (id == UI_C_ACCENT && log_field_measured(r.name)) ? UI_C_MEASURED
                                                             : id;
}

/**
 * @brief A series' colour: its role's; a second series of a role a step
 *        towards the text's, of measured positions towards the ground, and
 *        one of no known quantity by its place.
 * @param col   Gives each series' name and unit.
 * @param first The first series a chip stands for.
 * @param k     The series.
 * @return the colour
 */
static gfx_color_t color_of(col_ref_t (*col)(int), int first, int k)
{
    if (k < 0 || k >= LOG_MAX_SERIES) {
        return UI_TEXT;
    }
    const ui_color_id_t id = role_of(col(k));
    if (id == UI_C_COUNT) {
        return ui_theme_color(k_rest[k]);
    }
    int same = 0;
    for (int i = first; i < k; ++i) {
        same += (role_of(col(i)) == id) ? 1 : 0;
    }
    return id == UI_C_MEASURED
               ? gfx_lerp(UI_MEASURED, UI_PANEL_SUNK, (uint8_t)(same * 60))
               : gfx_lerp(ui_theme_color(id), UI_TEXT, (uint8_t)(same * 85));
}

/** @brief The first series a chip stands for.  @return 1 on an XY plot,
 *         whose series 0 is the x column, else 0 */
static int first_series(void) { return lg_on() ? lg_k0() : 0; }

gfx_color_t lv_series_col(int k)
{
    return color_of(field_of, first_series(), k);
}

gfx_color_t lv_pick_col(int k) { return color_of(pick_of, 0, k); }

bool lv_series_measured(int k)
{
    return k >= 0 && k < s.data.n_fields
           && role_of(field_of(k)) == UI_C_MEASURED;
}

int lv_series_drawn(int i)
{
    const int n = s.data.n_fields;
    for (int pass = 0; pass < 2; ++pass) {
        for (int k = n - 1; k >= 0; --k) {
            if (lv_series_measured(k) == (pass == 1) && i-- == 0) {
                return k;
            }
        }
    }
    return -1;
}

int lv_series_dash(int k)
{
    /* LIMIT's dashes tell its searches apart (log_marks.h). */
    if (k < 0 || k >= s.data.n_fields || s.preset == LOG_PRESET_LIMIT
        || role_of(field_of(k)) != UI_C_ACCENT) {
        return 0;
    }
    int  before = 0;
    bool shared = false;
    for (int i = first_series(); i < s.data.n_fields; ++i) {
        const ui_color_id_t id = role_of(field_of(i));
        shared = shared || (id != UI_C_ACCENT && id != UI_C_COUNT);
        before += (i < k && id == UI_C_ACCENT) ? 1 : 0;
    }
    return !shared ? 0 : (before == 0) ? LV_DASH_1 : LV_DASH_2;
}

/**
 * @brief A vertical stroke @p wide px wide, cut at the plot's right edge.
 * @param band The band's canvas.
 * @param x    Its left column.
 * @param y    Its top on the band.
 * @param h    Its height, px.
 * @param wide Its width, px.
 * @param col  Its colour.
 */
static void stroke(gfx_canvas_t *band, int x, int y, int h, int wide,
                   gfx_color_t col)
{
    for (int t = 0; t < wide && x + t < PV_W; ++t) {
        gfx_vline(band, x + t, y, h, col);
    }
}

/** @brief What a band of a series' trace is drawn with. */
typedef struct {
    int         y0;    /**< the plot's row the band starts at */
    int         rows;  /**< the band's height, px */
    int         wide;  /**< the line's width, px */
    int         on;    /**< lv_series_dash() */
    gfx_color_t col;   /**< the line's colour */
} trace_t;

/**
 * @brief One pixel column of series @p k's trace, dashed where the series is.
 * @param band The band's canvas.
 * @param k    The series.
 * @param x    The column.
 * @param t    What it is drawn with.
 */
static void trace_column(gfx_canvas_t *band, int k, int x, const trace_t *t)
{
    const int band_y0 = t->y0;
    const int rows = t->rows;
    const int on = t->on;
    const int y0 = lv_plot.span[k][x][0];
    const int end = lv_plot.span[k][x][1];
    /* A flat column is the line's width tall, a steep one as wide. */
    const bool steep = end - y0 >= t->wide;
    const int y1 = steep ? end : end + t->wide - 1;
    const int wide = steep ? t->wide : 1;
    if (y0 == PV_EMPTY || y1 < band_y0 || y0 >= band_y0 + rows) {
        return;
    }
    const int a = (y0 < band_y0) ? band_y0 : y0;
    const int b = (y1 >= band_y0 + rows) ? band_y0 + rows - 1 : y1;
    /* The dash runs along x, and down a steep column along y. */
    if (on == 0 || y1 - y0 < LV_DASH_P) {
        if (on == 0 || x % LV_DASH_P < on) {
            stroke(band, x, a - band_y0, b - a + 1, wide, t->col);
        }
        return;
    }
    for (int y = a - a % LV_DASH_P; y <= b; y += LV_DASH_P) {
        const int from = (y < a) ? a : y;
        const int to = (y + on - 1 > b) ? b : y + on - 1;
        if (to >= from) {
            stroke(band, x, from - band_y0, to - from + 1, wide, t->col);
        }
    }
}

void lv_trace_band(gfx_canvas_t *band, int k, int band_y0, int rows, int wide,
                   gfx_color_t col)
{
    const trace_t t = { band_y0, rows, wide, lv_series_dash(k), col };
    for (int x = 0; x < PV_W; ++x) {
        trace_column(band, k, x, &t);
    }
}

void lv_series_mark(gfx_canvas_t *c, gfx_rect_t chip, int k, gfx_color_t col)
{
    const int on = lv_series_dash(k);
    if (on == 0) {
        gfx_fill_rect(c, chip.x, chip.y, 5, chip.h, col);
        return;
    }
    for (int y = 0; y < chip.h; y += LV_DASH_P) {
        gfx_fill_rect(c, chip.x, chip.y + y, 5,
                      (y + on > chip.h) ? chip.h - y : on, col);
    }
}
