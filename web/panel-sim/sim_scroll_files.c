/**
 * @file
 * @brief The browser simulator's wheel on FILES (sim_scroll.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_scroll.h"

#include "text_view.h"

/* Last: it names the screen's state s. */
#include "../../shared/ui/files/files_int.h"

/** @brief The text viewer's step for a row, px: NORMAL's pitch. */
#define TEXT_PX 24

bool sim_scroll_files(int x, double px)
{
    bool moved = false;
    if (fs_s.view == FILES_VIEW_PANES) {
        const int i = (x < FS_PANE_X(1)) ? 0 : 1;
        moved = fs_s.read[i]
                && sim_scroll_rows(&fs_s.scroll[i], fs_s.pane[i].held,
                                   FS_ROWS, px, FS_ROW_H);
    } else if (fs_s.view == FILES_VIEW_TEXT
               && text_view_ask() == TEXT_VIEW_ASK_NONE
               && !(text_view_at_start() && text_view_at_end())) {
        text_view_scroll(sim_scroll_units(&fs_s.view, px, TEXT_PX));
        moved = true;
    }
    if (moved) {
        files_screen_invalidate();
    }
    return moved;
}
