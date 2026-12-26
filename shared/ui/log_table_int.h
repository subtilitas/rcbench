/**
 * @file log_table_int.h
 * @brief LOGS' TABLE: the GRAPH | TABLE tabs at the summary row's right
 *        end and the table of figures under them, and what the log viewer
 *        and the graph (log_graph.c) call in log_table.c.
 *
 * The tabs show on a LIMIT, ATEST or SERVO file's graph.  TABLE replaces
 * the chips and the plot with one column a file and one line a figure
 * (log_fig.h): first the conditions any file's `info` cell names (NAME,
 * NOTE, DATE, FIRMWARE, SERVO, METER, ANGLE SOURCE), then the figures of
 * the kind.  LT_ROWS lines show at a time; a drag on the table scrolls it
 * a line per LT_ROW_H px, and < and > in the footer scroll it a page.
 * Column 1 holds the reference's values, columns 2 to 4 the value and the
 * difference to the reference.  The table judges nothing.
 *
 * Included after log_viewer_int.h, whose layout it uses.  What one file
 * calls in another carries the prefix lt_.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "log_fig.h"
#include "log_viewer_int.h"

/** @brief The tabs' row's width: 2 tabs of 115px 4px apart. */
#define LT_TABS_W  234
/** @brief The tabs' row at the summary row's right end, their trough 3px
 *         around them inside the 28px above the chips. */
#define LT_TABS    gfx_rect_make(LV_R - 3 - LT_TABS_W, 3, LT_TABS_W, \
                                 CHIP_Y - 8)
/** @brief The part of the body a press on the tabs lands in: 48px from the
 *         body's top, over the free end of the chips' row.  Where a chip
 *         stands there (lt_tabs_tap()) the summary row alone, 28px. */
#define LT_TABS_HIT gfx_rect_make(LV_R - 6 - LT_TABS_W, 0, LT_TABS_W + 6, \
                                  UI_TAP_MIN)
/** @brief The summary line's width beside the tabs. */
#define LT_SUM_W   (LV_W - 8 - LT_TABS_W - 16)

/** @brief The head row: each file's number, colour and name, 10 x 20. */
#define LT_HEAD_Y  CHIP_Y
#define LT_HEAD_H  28  /**< Its height. */
/** @brief A line's pitch, px. */
#define LT_ROW_H   24
/** @brief The lines on screen at a time. */
#define LT_ROWS    14
/** @brief The table's panel's top, 2px under the head row. */
#define LT_PANEL_Y (LT_HEAD_Y + LT_HEAD_H + 2)
/** @brief The table's panel: LT_ROWS lines and 4px above and under. */
#define LT_PANEL   gfx_rect_make(LV_L, LT_PANEL_Y, LV_W, \
                                 LT_ROWS * LT_ROW_H + 8)
/** @brief Line @p i's top on screen. */
#define LT_ROW_Y(i) (LT_PANEL_Y + 4 + (i) * LT_ROW_H)
/** @brief The labels' column: 25 cells of the 10 x 20 face and 6px. */
#define LT_LABEL_X (LV_L + 8)
#define LT_LABEL_W 256  /**< Its width. */
/** @brief A file's column's width: 18 cells of the 10 x 20 face and 4px. */
#define LT_COL_W   184
/** @brief File @p f's column's left. */
#define LT_COL_X(f) (LT_LABEL_X + LT_LABEL_W + (f) * LT_COL_W)
/** @brief The width a value and its difference to file 1 share: 16 cells and
 *         8px, so that the difference ends 16px, over a cell, before the next
 *         file's value. */
#define LT_CELL_W  (LT_COL_W - 16)
/** @brief The line under the table: the matched range, 10 x 20. */
#define LT_FOOT_Y  (LT_PANEL_Y + LT_ROWS * LT_ROW_H + 8 + 4)
_Static_assert(LT_COL_X(LOG_FIG_FILES) <= LV_R,
               "4 files' columns end inside the body");
_Static_assert(LT_LABEL_W >= 25 * 10 + 6 && LT_COL_W >= 18 * 10 + 4,
               "a label of 25 cells and a cell of 18 fit their columns");
_Static_assert(LT_FOOT_Y + 20 <= FOOT_Y - FOOT_GAP,
               "the range's line ends above the footer's gap");
_Static_assert(LT_TABS_W / 2 - 2 >= 7 * 8 + 2 * 6,
               "a tab holds 7 cells of the 8 x 16 face");

/**
 * @brief Whether the graph shows the tabs.
 * @return true on a LIMIT, ATEST or SERVO file's graph.
 */
bool lt_tabs_on(void);

/**
 * @brief Whether the table shows.
 * @return true while TABLE is selected on a graph with the tabs.
 */
bool lt_shown(void);

/**
 * @brief What takes the tabs' press now: LT_TABS_HIT, or its 28px above the
 *        chips while a fourth chip or another control stands under it.
 * @return The rectangle.
 */
gfx_rect_t lt_tabs_tap(void);

/** @brief A file opened in the graph: GRAPH selected, the table to be
 *         built again. */
void lt_reset(void);

/** @brief The files the table was built from changed: built again when
 *         next shown. */
void lt_stale(void);

/** @brief The plot's data is dropped: the table's rows are freed. */
void lt_drop(void);

/**
 * @brief Take a touch: the tabs, and while the table shows every press
 *        between the summary row and the footer.
 * @param e  The event.
 * @return true when the table took it.
 */
bool lt_event(const touch_event_t *e);

/** @brief A press under way is abandoned. */
void lt_cancel(void);

/**
 * @brief < or > while the table shows: a page up or down.
 * @param dir  -1 or 1.
 * @return true when the table took the key.
 */
bool lt_step(int dir);

/**
 * @brief The footer's line while the table shows: the lines on screen.
 * @param out  Takes the line.
 * @param n    Bytes at @p out.
 * @return true when the table shows and wrote it.
 */
bool lt_footer_line(char *out, size_t n);

/**
 * @brief Draw the tabs.
 * @param c  The canvas.
 */
void lt_render_tabs(gfx_canvas_t *c);

/**
 * @brief Draw the table between the summary row and the footer.
 * @param c  The canvas.
 */
void lt_render(gfx_canvas_t *c);
