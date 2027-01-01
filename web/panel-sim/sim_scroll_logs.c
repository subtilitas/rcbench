/**
 * @file
 * @brief The browser simulator's wheel on LOGS (sim_scroll.h).
 *
 * The TABLE of a LIMIT, ATEST or SERVO file is left out: the example's card
 * holds no such file.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_scroll.h"

/* Last: they name the viewer's state s. */
#include "../../shared/ui/logs/log_compare_int.h"
#include "../../shared/ui/logs/log_viewer_int.h"

/**
 * @brief The list of the view on top, as lv_event() routes a touch.
 * @param x  the column
 * @param y  the line
 * @param px the step
 * @return as sim_scroll()
 */
static bool move_view(int x, int y, double px)
{
    switch (lv_s.view) {
    case VIEW_BROWSE:
        return lv_s.doomed[0] == '\0' && lv_s.listed == 1
               && sim_scroll_rows(&lv_s.scroll, lv_s.n_files, BR_ROWS, px,
                                  BR_ROW_H);
    case VIEW_IMPORT:
        return lv_s.have_analysis
               && sim_scroll_rows(&lv_s.col_scroll, lv_s.an.n_columns,
                                  IM_ROWS, px, IM_ROW_H);
    case VIEW_PLOT:
    default:
        break;
    }
    return !lv_s.more_open && lc.panel && lc.picking >= 0
           && gfx_rect_contains(lc_pick_box(), x, y)
           && sim_scroll_rows(&lc.pick_scroll, lc.n_pick, LC_PICK_ROWS, px,
                              UI_CHOICE_ROW_H);
}

bool sim_scroll_logs(int x, int y, double px)
{
    const bool moved = move_view(x, y, px);
    if (moved) {
        log_viewer_invalidate();
    }
    return moved;
}
