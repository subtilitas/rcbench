/**
 * @file
 * @brief The multi-series plot on one time base.  See ui_plot.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_plot.h"
#include "ui_plot_test.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief Samples a scale stays above its target before it shrinks: 3s at 20Hz.
 * A shorter hold makes a single spike rescale the plot twice. */
#define SHRINK_HOLD 60

/** @brief Headroom above the peak, so the trace does not ride the top edge. */
#define HEADROOM 1.12f

float ui_plot_nice_ceil(float v)
{
    if (!(v > 0.0f)) {
        return 1.0f;
    }
    static const float steps[] = {
        1.0f, 1.2f, 1.5f, 2.0f, 2.5f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 10.0f
    };
    /* cppcheck-suppress invalidFunctionArg
     * v is positive here: the guard above returns for anything that is not,
     * NaN (not a number) included, which is why it is written !(v > 0) and
     * not (v <= 0). */
    const float mag = powf(10.0f, floorf(log10f(v)));
    const float n = v / mag;
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i) {
        if (n <= steps[i] + 1e-4f) {
            return steps[i] * mag;
        }
    }
    return 10.0f * mag;
}

/**
 * @brief The series whose scale @p k is drawn on: its leader's, or its own.  A
 * follower of a follower, or of nothing, keeps its own.
 * @param p the plot
 * @param k the series
 * @return the series' index
 */
static int leader_of(const ui_plot_t *p, int k)
{
    const int f = (int)p->series[k].follows - 1;
    if (f >= 0 && f < p->count && f != k && p->series[f].follows == 0u) {
        return f;
    }
    return k;
}

void ui_plot_init(ui_plot_t *p, const ui_plot_series_t *series, int count,
                  float span_s)
{
    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof(*p));
    if (count > UI_PLOT_MAX_SERIES) {
        count = UI_PLOT_MAX_SERIES;
    }
    p->count   = count;
    p->span_s  = span_s;
    p->focus   = -1;
    p->running = true;
    for (int i = 0; i < count; ++i) {
        p->series[i]      = series[i];
        p->scale[i]       = series[i].floor > 0.0f ? series[i].floor : 1.0f;
        p->shrink_hold[i] = SHRINK_HOLD;
    }
}

void ui_plot_push(ui_plot_t *p, const float *values)
{
    if (p == NULL || values == NULL) {
        return;
    }
    /* Counted before the sample is taken or dropped: the numbers beside a
     * plot are live whether or not the trace is, and a caller that skips them
     * on a stopped plot would freeze the readouts with it. */
    ++p->pushes;
    if (!p->running) {
        return;
    }
    for (int k = 0; k < p->count; ++k) {
        /* A non-finite reading is a gap: kept as not-a-number, left out of
         * the autorange, and not drawn, so the trace breaks there.  A zero
         * would read as a measurement of zero. */
        const float v = values[k];
        p->ring[k][p->head] = isfinite(v) ? v : NAN;
    }
    p->head = (p->head + 1) % UI_PLOT_HISTORY;
    if (p->filled < UI_PLOT_HISTORY) {
        ++p->filled;
    }
    ++p->revision;
}

void ui_plot_set_running(ui_plot_t *p, bool running)
{
    if (p == NULL || p->running == running) {
        return;
    }
    p->running = running;
    /* The state is drawn, so a change of it is a change of the picture. */
    ++p->revision;
}

void ui_plot_clear(ui_plot_t *p)
{
    if (p == NULL) {
        return;
    }
    /*
     * The ring is left as it is.  Every reader is bounded by `filled` --
     * ui_plot_sample(), the render loop and ui_plot_update_scales() -- so
     * zeroing 19,200 bytes buys nothing, on a frame that is also sending an
     * arm command.
     */
    p->head   = 0;
    p->filled = 0;
    for (int k = 0; k < p->count; ++k) {
        p->scale[k]       = p->series[k].floor > 0.0f ? p->series[k].floor
                                                      : 1.0f;
        p->shrink_hold[k] = SHRINK_HOLD;
    }
    ++p->revision;
}

float ui_plot_sample(const ui_plot_t *p, int series, int back)
{
    if (p == NULL || series < 0 || series >= p->count
        || back < 0 || back >= p->filled) {
        return 0.0f;
    }
    int idx = p->head - 1 - back;
    while (idx < 0) {
        idx += UI_PLOT_HISTORY;
    }
    return p->ring[series][idx];
}

void ui_plot_update_scales(ui_plot_t *p, int visible_samples)
{
    /*
     * A stopped plot keeps its scales as well as its samples.  The shrink
     * hold counts calls, not samples, so a caller that stopped pushing but
     * kept calling this would reshape a frozen trace SHRINK_HOLD calls
     * later -- the axis moving under a picture that cannot change.  Held
     * here rather than at the caller, where every caller would have to
     * remember it.
     */
    if (p == NULL || !p->running) {
        return;
    }
    int n = (p->filled < visible_samples) ? p->filled : visible_samples;
    if (n < 0) {
        n = 0;
    }
    for (int k = 0; k < p->count; ++k) {
        if (leader_of(p, k) != k) {
            continue;   /* a follower is drawn on its leader's scale */
        }
        float mx = 0.0f;
        for (int j = 0; j < p->count; ++j) {
            if (leader_of(p, j) != k) {
                continue;
            }
            for (int i = 0; i < n; ++i) {
                const float v = ui_plot_sample(p, j, i);
                if (v > mx) {
                    mx = v;
                }
            }
        }
        float target = ui_plot_nice_ceil(mx * HEADROOM);
        if (target < p->series[k].floor) {
            target = p->series[k].floor;
        }

        if (target > p->scale[k]) {
            p->scale[k] = target;                 /* grow at once */
            p->shrink_hold[k] = SHRINK_HOLD;
        } else if (target < p->scale[k]) {
            if (--p->shrink_hold[k] <= 0) {
                p->scale[k] = target;             /* shrink after the hold */
                p->shrink_hold[k] = SHRINK_HOLD;
            }
        } else {
            p->shrink_hold[k] = SHRINK_HOLD;
        }
    }
}

void ui_plot_touch_series(ui_plot_t *p, int series)
{
    if (p == NULL || series < 0 || series >= p->count
        || leader_of(p, series) != series) {
        return;
    }
    if (p->hidden[series]) {
        p->hidden[series] = false;   /* bring it back first */
        p->focus = series;
        return;
    }
    if (p->focus == series) {
        p->hidden[series] = true;    /* focused already: the next tap hides */
        p->focus = -1;
        return;
    }
    p->focus = series;
}

int ui_plot_map_y(const ui_plot_t *p, int series, float value, int y0, int h)
{
    if (p == NULL || series < 0 || series >= p->count || h <= 1) {
        return y0;
    }
    const int lead = leader_of(p, series);
    const float scale = p->scale[lead] > 0.0f ? p->scale[lead] : 1.0f;
    float frac = value / scale;
    if (frac < 0.0f) { frac = 0.0f; }
    if (frac > 1.0f) { frac = 1.0f; }
    return y0 + (int)((1.0f - frac) * (float)(h - 1) + 0.5f);
}

/* ----------------------------------------------------------------- drawing */

#define TICKS      8  /**< the horizontal grid lines make this many divisions */

/*
 * The channel legend: a swatch, a name, and the full scale of that channel.
 * Each series has its own scale, so the legend is where the range of each
 * trace is stated.
 */
void ui_plot_render_legend(const ui_plot_t *p, gfx_canvas_t *c, gfx_rect_t r)
{
    if (p == NULL || c == NULL || p->count <= 0) {
        return;
    }
    int leaders = 0;
    for (int k = 0; k < p->count; ++k) {
        leaders += (leader_of(p, k) == k) ? 1 : 0;
    }
    if (leaders <= 0) {
        return;   /* a follower always has a leader; nothing to name without */
    }
    const int slot = r.w / leaders;
    int at = 0;
    for (int k = 0; k < p->count; ++k) {
        if (leader_of(p, k) != k) {
            continue;   /* a follower is named by its leader's entry */
        }
        const bool off = p->hidden[k];
        const gfx_color_t col = off ? ui_theme_color(UI_C_TEXT_FAINT)
                                    : p->series[k].color;
        const int x = r.x + (at++) * slot;
        const int cy = r.y + r.h / 2;

        gfx_fill_rect(c, x, cy - 1, 12, 3, col);

        int tx = x + 18;
        tx += gfx_text(c, tx, cy - 8, p->series[k].name, UI_FONT_LABEL,
                       off ? ui_theme_color(UI_C_TEXT_FAINT)
                           : ui_theme_color(UI_C_TEXT_DIM), 1);

        /* The full scale, which the trace's height is drawn against. */
        char top[24];
        ui_fmt(top, sizeof(top), p->scale[k], p->series[k].decimals);
        char full[32];
        snprintf(full, sizeof(full), " %s%s", top, p->series[k].unit);
        gfx_text(c, tx, cy - 8, full, UI_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT_FAINT), 1);
    }
}

/**
 * @brief A label of the time axis at (@p x, @p y) in the faint text colour,
 *        on a box of the plot's background 2px larger each way.
 * @param c The canvas.
 * @param x The label's left edge.
 * @param y Its top.
 * @param s The label.
 */
static void axis_label(gfx_canvas_t *c, int x, int y, const char *s)
{
    const int w = gfx_text_width(&gfx_font_8x16, s, 1);
    gfx_fill_rect(c, x - 2, y - 2, w + 4, gfx_text_height(&gfx_font_8x16, 1)
                  + 4, ui_theme_color(UI_C_PANEL_SUNK));
    gfx_text(c, x, y, s, &gfx_font_8x16, ui_theme_color(UI_C_TEXT_FAINT), 1);
}

/**
 * @brief A trace's column from @p lo to @p hi, @p thick px tall at least and,
 *        where it is steep, @p thick px wide, inside the plot.
 * @param c     The canvas.
 * @param r     The plot.
 * @param x     The column.
 * @param lo    Its first row.
 * @param hi    Its last row.
 * @param thick The line's width, px.
 * @param col   Its colour.
 */
static void trace(gfx_canvas_t *c, gfx_rect_t r, int x, int lo, int hi,
                  int thick, gfx_color_t col)
{
    const int w = (hi - lo < thick) ? 1 : thick;
    const int h = hi - lo + ((w == 1) ? thick : 1);
    const int y = (lo + h > r.y + r.h) ? r.y + r.h - h : lo;
    gfx_fill_rect(c, x, y, (x + w > r.x + r.w) ? r.x + r.w - x : w, h, col);
}

void ui_plot_line(gfx_canvas_t *c, int x0, int y0, int x1, int y1, int thick,
                  gfx_color_t col)
{
    const bool steep = abs(y1 - y0) > abs(x1 - x0);
    for (int t = 0; t < thick; ++t) {
        gfx_line(c, x0 + (steep ? t : 0), y0 + (steep ? 0 : t),
                 x1 + (steep ? t : 0), y1 + (steep ? 0 : t), col);
    }
}

void ui_plot_render(const ui_plot_t *p, gfx_canvas_t *c, gfx_rect_t r)
{
    if (p == NULL || c == NULL || r.w <= 2 || r.h <= 2) {
        return;
    }

    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_PANEL_SUNK));

    /* Horizontal grid lines only.  A full-height vertical line costs about
     * 480 cache-line fills on this panel (17 lines measure 8,160) and the
     * same pixels drawn horizontally cost none, so the time axis is labelled
     * rather than ruled. */
    for (int t = 1; t < TICKS; ++t) {
        const int y = r.y + (r.h - 1) * t / TICKS;
        gfx_fill_rect(c, r.x, y, r.w, 1, ui_theme_color(UI_C_GRID));
    }

    /*
     * A held trace is framed, drawn under the traces rather than over them.
     * The newest column sits at r.x + r.w - 1 and a clipped peak rides r.y,
     * and those are the pixels a held plot exists to show.
     *
     * Inside r, because this function clears only r: a frame drawn one pixel
     * outside would survive the next clear and mark a running plot as held.
     */
    if (!p->running && p->filled > 0) {
        gfx_draw_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_ACCENT));
    }

    const int cols = (r.w < UI_PLOT_HISTORY) ? r.w : UI_PLOT_HISTORY;

    for (int k = 0; k < p->count; ++k) {
        const int lead = leader_of(p, k);
        if (p->hidden[k] || p->hidden[lead]) {
            continue;
        }
        const bool follower = (lead != k);
        const int thick = (p->focus == k) ? UI_PLOT_FOCUS_W : UI_PLOT_LINE_W;
        const gfx_color_t col = p->series[k].color;

        int prev_y = -1;
        for (int i = 0; i < cols; ++i) {
            const int back = cols - 1 - i;
            /* A follower is dashed, 4px drawn and 4px left out.  The
             * pattern is fixed to the screen's columns and the trace scrolls
             * through it, so a level set point reads as a steady dash. */
            if (back >= p->filled || (follower && ((back >> 2) & 1) != 0)) {
                prev_y = -1;
                continue;
            }
            const float sample = ui_plot_sample(p, k, back);
            if (!isfinite(sample)) {
                prev_y = -1;          /* a gap: the trace breaks here */
                continue;
            }
            const int x = r.x + i;
            const int y = ui_plot_map_y(p, k, sample, r.y, r.h);
            if (prev_y >= 0) {
                /* Join to the previous column so a fast edge is a line
                 * rather than two unrelated dots. */
                const int lo = (prev_y < y) ? prev_y : y;
                const int hi = (prev_y < y) ? y : prev_y;
                trace(c, r, x, lo, hi, thick, col);
            } else {
                trace(c, r, x, y, y, thick, col);
            }
            prev_y = y;
        }
    }

    /* The labels need their rows: a plot under them is grid and traces. */
    if (r.h < UI_PLOT_LABELS_MIN_H) {
        return;
    }
    if (p->focus >= 0 && p->focus < p->count && !p->hidden[p->focus]) {
        char top[24];
        snprintf(top, sizeof(top), "%.*f%s",
                 p->series[p->focus].decimals,
                 (double)p->scale[p->focus], p->series[p->focus].unit);
        gfx_text(c, r.x + 4, r.y + 3, top, &gfx_font_8x16,
                 p->series[p->focus].color, 1);
        /* Above the axis row at r.h - 19, so the zero label and the time
         * base do not overlap. */
        gfx_text(c, r.x + 4, r.y + r.h - 38, "0", &gfx_font_8x16,
                 p->series[p->focus].color, 1);
    }

    /* The time axis's two labels sit on the plot's own background, 2px
     * round each: a trace through the bottom row runs under them, not over
     * them. */
    char axis[24];
    snprintf(axis, sizeof(axis), "-%.0fs", (double)p->span_s);
    axis_label(c, r.x + 4, r.y + r.h - 19, axis);
    /* NOW while the trace advances, END where a held one stopped.  Nothing at
     * all on a plot with no samples: there is no edge to name. */
    const char *right = p->running ? TR(PLOT_NOW)
                                   : (p->filled > 0 ? TR(PLOT_END) : NULL);
    if (right != NULL) {
        axis_label(c, r.x + r.w - 4 - gfx_text_width(&gfx_font_8x16, right, 1),
                   r.y + r.h - 19, right);
    }
}
