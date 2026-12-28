/**
 * @file
 * @brief The plot footer's keys < > - + FIT A|B, their repeat while held,
 *        and a turn of the knob or the Dial on the plot.  See
 *        log_cursors.h; log_viewer_events.c hands the keys' presses here.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>

#include "log_cursors.h"
#include "log_cursors_test.h"
#include "log_span.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_graph_int.h"
#include "log_table_int.h"
#include "log_compare_int.h"

/**
 * @brief Each footer button's rect, in PV_B_ order.
 * @param i the button, PV_B_*
 * @return its box; A|B's for any other value
 */
static gfx_rect_t button_rect(int i)
{
    switch (i) {
    case PV_B_BACK: return PV_BACK;
    case PV_B_PREV: return PV_PREV;
    case PV_B_NEXT: return PV_NEXT;
    case PV_B_MORE: return PV_MORE;
    case PV_B_OUT:  return PV_OUT;
    case PV_B_IN:   return PV_IN;
    case PV_B_FIT:  return PV_FIT;
    default:        return PV_AB;
    }
}

gfx_rect_t lv_button_rect(int i)
{
    return button_rect(i);
}

/**
 * @brief Whether the plot's window can be zoomed and fitted: data of more
 *        than one row, not an XY graph, which shows the whole file.
 * @return true where `-`, `+` and FIT act.
 */
static bool zoomable(void)
{
    return s.have_data && s.data.count > 1 && !(lg_on() && !lg.time);
}

/**
 * @brief Whether the plot shows less than the whole run: fewer rows, or
 *        on a time graph a range of time inside the run's.
 * @return true where `-` and FIT widen the window.
 */
static bool zoomed(void)
{
    if (s.win_n < s.data.count) {
        return true;
    }
    return lg_time_gestures()
           && (lg.t0 > s.data.time[0]
               || lg.t1 < s.data.time[s.data.count - 1]);
}

/**
 * @brief The narrowest window `+` leaves.
 * @return PV_MIN_WIN rows, or the file's rows when it holds fewer.
 */
static int min_win(void)
{
    return (s.data.count < PV_MIN_WIN) ? s.data.count : PV_MIN_WIN;
}

bool lv_button_enabled(int i)
{
    if (lt_shown() && i != PV_B_PREV && i != PV_B_NEXT) {
        /* The table: < and > scroll it a page; no window, no cursor. */
        return i == PV_B_BACK || i == PV_B_MORE;
    }
    if (lc_shown() && !lt_shown()
        && (i == PV_B_OUT || i == PV_B_IN || i == PV_B_FIT || i == PV_B_AB)) {
        /* A comparison spans every file and has one cursor. */
        return false;
    }
    switch (i) {
    case PV_B_PREV:
    case PV_B_NEXT:
    case PV_B_AB:
        return s.have_data;
    case PV_B_OUT:
    case PV_B_FIT:
        return zoomable() && zoomed();
    case PV_B_IN:
        return zoomable() && s.win_n > min_win();
    default:
        return true;
    }
}

int lv_button_at(int x, int y)
{
    for (int i = 0; i < PV_BUTTONS; ++i) {
        if (gfx_rect_contains(button_rect(i), x, y)) {
            return i;
        }
    }
    return -1;
}

bool lv_button_repeats(int i)
{
    return i == PV_B_PREV || i == PV_B_NEXT || i == PV_B_OUT || i == PV_B_IN;
}

void lv_follow(void)
{
    if (lg_time_follow()) {
        /* A time file: the range of time follows (log_graph_time.c). */
        return;
    }
    if (s.cursor < 0 || s.cursor >= s.data.count || (lg_on() && !lg.time)) {
        return;
    }
    if (s.cursor < s.win0) {
        s.win0 = s.cursor;
        lv_compute_spans();
    } else if (s.cursor >= s.win0 + s.win_n) {
        s.win0 = s.cursor - s.win_n + 1;
        lv_compute_spans();
    }
}

/**
 * @brief One step of the cursor without the window following it.
 * @param dir  -1 or +1.
 * @return true when the cursor moved a row and the window may have to
 *         follow; false when the table scrolled, the XY graph stepped or
 *         the cursor stands at the file's end.
 */
static bool cursor_move(int dir)
{
    if (!s.have_data || lt_step(dir) || lg_step(dir)) {
        /* The table scrolls a page, or the graph steps to the next row it
         * draws. */
        return false;
    }
    if (dir < 0 && s.cursor > 0) {
        s.cursor--;
        return true;
    }
    if (dir > 0 && s.cursor < s.data.count - 1) {
        s.cursor++;
        return true;
    }
    return false;
}

void lv_step(int dir)
{
    if (cursor_move(dir)) {
        lv_follow();
    }
}

/**
 * @brief `+` (@p dir 1) or `-` (@p dir -1): the window halved or doubled
 *        around the cursor; in time on a time graph, in rows otherwise.
 * @param dir  1 or -1.
 */
static void zoom(int dir)
{
    if (!lv_button_enabled(dir > 0 ? PV_B_IN : PV_B_OUT)) {
        return;
    }
    if (lg_time_gestures()) {
        /* The cursor's time where the plot draws its row, else the
         * range's middle. */
        const float at = (s.cursor >= 0 && s.cursor < s.data.count
                          && lg_time_col(s.cursor) >= 0)
                             ? s.data.time[s.cursor] : NAN;
        float lo = 0.0f;
        float hi = 0.0f;
        log_zoom_time(lg.t0, lg.t1, at, dir, &lo, &hi);
        lg_time_window(lo, hi);
        return;
    }
    int w0 = 0;
    int wn = 0;
    if (log_zoom_rows(s.data.count, s.win0, s.win_n, s.cursor, dir,
                      PV_MIN_WIN, &w0, &wn)) {
        s.win0 = w0;
        s.win_n = wn;
        lv_compute_spans();
    }
}

/** @brief FIT: the whole run across the plot. */
static void fit(void)
{
    if (!lv_button_enabled(PV_B_FIT)) {
        return;
    }
    s.win0 = 0;
    s.win_n = s.data.count;
    lg.req = false;
    lv_compute_spans();
}

/**
 * @brief A|B: the first tap sets B on A's row and moves B from then on;
 *        each further tap moves the other cursor, brought into the window.
 */
static void swap_cursors(void)
{
    if (!s.have_data || s.cursor < 0) {
        return;
    }
    if (s.cursor_alt < 0) {
        s.cursor_alt = s.cursor;
        s.cursor_b = true;
        return;
    }
    const int t = s.cursor;
    s.cursor = s.cursor_alt;
    s.cursor_alt = t;
    s.cursor_b = !s.cursor_b;
    lv_follow();
}

void lv_button_act(int i)
{
    switch (i) {
    case PV_B_PREV: lv_step(-1);     break;
    case PV_B_NEXT: lv_step(1);      break;
    case PV_B_OUT:  zoom(-1);        break;
    case PV_B_IN:   zoom(1);         break;
    case PV_B_FIT:  fit();           break;
    case PV_B_AB:   swap_cursors();  break;
    default:                         break;
    }
}

void lv_button_down(void)
{
    s.key_held_s = 0.0f;
    s.key_repeated = false;
}

void lv_keys_tick(float dt_s)
{
    if (s.view != VIEW_PLOT || !s.tap_have || s.tap_moved
        || !lv_button_repeats(s.press_btn) || s.more_open) {
        return;
    }
    const int n = ui_key_repeat(&s.key_held_s, dt_s);
    for (int r = 0; r < n; ++r) {
        lv_button_act(s.press_btn);
        s.key_repeated = true;
    }
    if (n > 0) {
        log_viewer_invalidate();
    }
}

bool log_viewer_key_enabled(int x, int y)
{
    const int i = lv_button_at(x, y);
    return s.view == VIEW_PLOT && i > PV_B_BACK && i != PV_B_MORE
           && lv_button_enabled(i);
}

bool log_viewer_turn(int knob_steps, int detents)
{
    if (s.view != VIEW_PLOT || !s.have_data || s.more_open) {
        s.knob_acc = 0;
        return false;
    }
    long rows = (long)detents
                + log_knob_rows(&s.knob_acc, knob_steps, PV_KNOB_STEPS);
    if (rows == 0) {
        return false;
    }
    const int dir = (rows > 0) ? 1 : -1;
    rows = (rows > 0) ? rows : -rows;
    /* More rows than the file holds take the cursor to its end. */
    rows = (rows > s.data.count) ? s.data.count : rows;
    const int was = s.cursor;
    /* All the rows first, then the window follows once: a window computed
     * per row costs a 64-row turn 64 computations on the render loop. */
    bool moved = false;
    for (long r = 0; r < rows; ++r) {
        moved = cursor_move(dir) || moved;
    }
    if (moved) {
        lv_follow();
    }
    log_viewer_invalidate();
    /* The table scrolls and leaves the cursor where it is. */
    return lt_shown() || s.cursor != was;
}
