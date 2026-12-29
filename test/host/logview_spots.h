/**
 * @file
 * @brief Where a finger lands on LOGS, in the screen's own coordinates (the
 *        body under the band), mirrored from log_viewer_int.h.
 *
 * If the layout moves these move with it.  Taken by logview_rig.h, the
 * screen's suites and render_screen.c.
 *
 *   - the LOGS tile's strip: LOGS, FILES 499 x 40px from x 11, y 5, 4px
 *     apart;
 *   - the header row y 52 to 100: ROOT, USER, BENCH 110 x 40px from x 11,
 *     4px apart; PREV x 728 and NEXT x 876, 140 x 48px;
 *   - the file list from y 108, 1008px wide: its rows under a 30px heading
 *     at a pitch of 48px, drawn 44px tall from x 16; the scroll bar
 *     x 952 to 1008, from y 138, 284px tall;
 *   - the footer y 440 to 492: RESCAN x 8, DELETE x 728, OPEN x 876,
 *     140px each, WI-FI x 156, 100px; the import's four buttons 246px from x 8, 8px apart; the plot's BACK x 8 (140px), < x 156, > x 260, - x 364, + x 468,
 *     FIT x 572 and CURSOR x 676 (96px), ANALYSIS x 780 (88px), MORE x 876 (140px); MORE's list 300 x 64px right-aligned from y 368, its row
 *     COLUMNS x 720 to 1012, y 372 to 428; on a SERVO run the list is
 *     300 x 176px from y 256, X AXIS: PULSE y 316 to 372 and X AXIS: TIME
 *     y 260 to 316 above COLUMNS;
 *   - the import's column list from x 416, y 44: its rows at a pitch of
 *     48px under a 30px heading;
 *   - the plot x 16 to 1008, y 88 to 404, with two cursors y 136 to 404;
 *   - the DELETE question's CANCEL x 186 and DELETE x 538, 300 x 56px
 *     from y 304;
 *   - the TEXT view's rows in the list's panel from x 24, y 90: 15 rows of
 *     92 cells of 10 x 20 at a pitch of 22px; BACK x 8, 140 x 52px.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_layout.h"

#define LV_HEAD_CY    76            /**< The header row's middle. */
/** @brief The middle of the header row's tab at position @p i: 0 ROOT,
 *  1 USER, 2 BENCH. */
#define LV_TAB_CX(i)  (11 + (i) * 85 + 40)
#define LV_TAB_X0     11            /**< The first tab's left edge. */
#define LV_TAB_PITCH  85            /**< One tab to the next. */
#define LV_PREV_CX    798           /**< PREV. */
#define LV_NEXT_CX    946           /**< NEXT. */
#define LV_HEAD_TOP   52            /**< The header row's top. */
#define LV_HEAD_BOT   100           /**< Its bottom. */
#define LV_HEAD_TEXT_X 368          /**< The folder's left edge. */
#define LV_HEAD_END   720           /**< The card's name ends here with
                                         PREV and NEXT showing, */
#define LV_HEAD_FAR   1016          /**< and here without them. */

#define LV_LIST_X     8             /**< The list's left edge. */
#define LV_LIST_Y     108           /**< Its top, where its tag starts. */
#define LV_ROW_PITCH  48            /**< One row to the next. */
#define LV_ROWS       5             /**< The rows it shows at once. */
/** @brief The middle of the list's row @p i on screen. */
#define LV_ROW_CY(i)  (LV_LIST_Y + 30 + (i) * LV_ROW_PITCH + 22)
#define LV_ROW_CX     400           /**< A point inside every row. */

#define LV_BAR_CX     980           /**< The scroll bar's middle. */
#define LV_BAR_TOP    (LV_LIST_Y + 30)          /**< Its track's top. */
#define LV_BAR_H      (LV_ROWS * LV_ROW_PITCH - 4)  /**< Its height. */

/** @brief The footer's top: 52px ending 4px above the alert band. */
#define LV_FOOT_Y     (UI_BODY_H - UI_ALERT_H - 4 - 52)
#define LV_FOOT_CY    (LV_FOOT_Y + 26)          /**< Its middle row. */
/** @brief The browse view's row of buttons over the screen's footer: body
 *         y 388 to 436, 48px tall. */
#define LV_BR_FOOT_Y  (UI_BODY_H - UI_ALERT_H - 4 - 48 - 8 - 48)
#define LV_BR_FOOT_CY (LV_BR_FOOT_Y + 24)       /**< Its middle row. */
/** @brief The footer's SETTINGS (ui_footer.h): x 686 to 1014, body y 444
 *         to 492. */
#define LV_SET_CX     850
#define LV_SET_CY     468
#define LV_RESCAN_CX  78            /**< RESCAN. */
#define LV_WIFI_CX    206           /**< WI-FI. */
#define LV_DELETE_CX  798           /**< DELETE. */
#define LV_OPEN_CX    946           /**< OPEN. */

/** @brief The middle of the import's footer button @p i: 0 SEP, 1 NUM,
 *  2 BACK, 3 PLOT. */
#define LV_IM_BTN_CX(i) (8 + (i) * 254 + 123)
/** @brief The middle of the import's column row @p i on screen. */
#define LV_IM_ROW_CY(i) (44 + 30 + (i) * 48 + 22)
#define LV_IM_ROW_CX  700           /**< A point inside every column row. */
/** @brief DETECTED's warning lines: 368px, 36 cells of 10 x 20. */
#define LV_WARN_W     368
#define LV_WARN_LH    22            /**< A warning line's pitch. */
/** @brief The first warning line's top: under the six key rows and the
 *  evidence line. */
#define LV_WARN_Y     258
#define LV_WARN_X0    16            /**< DETECTED's text, left. */
#define LV_WARN_X1    392           /**< And right. */
/** @brief A file message's line in the footer, FILES to DELETE: from x 380,
 *  336px, 28 cells of 12 x 24. */
#define LV_MSG_X      380
#define LV_MSG_W      336
#define LV_MSG_LH     24            /**< A message line's pitch. */

#define LV_PV_X0      16            /**< The plot's left column. */
#define LV_PV_COLS    992           /**< Its width in columns. */
#define LV_PV_TOP     88            /**< Its top row. */
#define LV_PV_BOTTOM  403           /**< Its bottom row. */
#define LV_PV_CX      400           /**< A point inside the plot. */
#define LV_PV_CY      200           /**< And its row. */
#define LV_PV_BACK_CX 78            /**< BACK under the plot. */
#define LV_PV_PREV_CX 204           /**< <. */
#define LV_PV_NEXT_CX 308           /**< >. */
#define LV_PV_OUT_CX  412           /**< -. */
#define LV_PV_IN_CX   516           /**< +. */
#define LV_PV_FIT_CX  620           /**< FIT. */
#define LV_PV_AB_CX   724           /**< CURSOR. */
#define LV_PV_ANA_CX  824           /**< ANALYSIS. */
/** @brief The plot's top row with two cursors, its chips 92px tall. */
#define LV_PV_TOP2    136
#define LV_PV_MORE_CX 946           /**< MORE. */
#define LV_MORE_ROW_CX 866          /**< MORE's list, its row COLUMNS. */
#define LV_MORE_ROW_CY 400          /**< And its row. */
/** @brief A SERVO run's rows of MORE's list above COLUMNS: X AXIS: PULSE
 *  and X AXIS: TIME, 56px apart. */
#define LV_MORE_PULSE_CY 344
#define LV_MORE_TIME_CY  288        /**< X AXIS: TIME. */
#define LV_MORE_COMPARE_SERVO_CY 232 /**< COMPARE over them. */

/** @brief The empty list's box: the reason's line from LV_EMPTY_WHY_Y, what
 *  the folder holds from LV_EMPTY_HINT_Y, both 24px tall, x LV_EMPTY_X0
 *  to LV_EMPTY_X1. */
#define LV_EMPTY_WHY_Y  202
#define LV_EMPTY_HINT_Y 242         /**< The second line's top. */
#define LV_EMPTY_X0   128           /**< The lines' left. */
#define LV_EMPTY_X1   896           /**< Their right. */

#define LV_DQ_CY      332           /**< The DELETE question's buttons. */
#define LV_DQ_CANCEL_CX 336         /**< CANCEL. */
#define LV_DQ_DELETE_CX 688         /**< DELETE. */

/* The graph of an XY file (log_graph_int.h): the series' chips in the
 * chips' row, 240 x 44px from x 8, y 28, 16px apart; RUDDR's two tabs in
 * the fourth slot, 115 x 38px from x 779, y 31, 4px apart. */
#define LV_GR_CHIP_CX(j) (8 + (j) * 256 + 120)  /**< Chip slot j. */
#define LV_GR_CHIP_CY    50                     /**< The chips' middle. */
#define LV_GR_TAB_CX(i)  (779 + (i) * 119 + 57) /**< SEARCH, STEPS. */

/* The comparison of up to 4 files (log_compare_int.h): MORE's two rows on
 * the graph, COMPARE x 720 to 1012, y 316 to 372, over COLUMNS; the
 * COMPARE panel's 4 rows 992 x 56px from x 16, y 68, at a pitch of 64px,
 * DONE x 868 to 1008, y 372 to 424; the choice list of files 720px wide
 * from x 296, y 32, up to 7 rows of 56px from y 36; QUANTITY x 364 to 504
 * in the footer. */
#define LV_MORE_COMPARE_CY 344                    /**< COMPARE's row. */
#define LV_CMP_ROW_CX      400                    /**< A panel row. */
#define LV_CMP_ROW_CY(i)   (68 + (i) * 64 + 28)   /**< Row i, 0 the open file. */
#define LV_CMP_DONE_CX     938                    /**< DONE. */
#define LV_CMP_DONE_CY     398                    /**< And its row. */
#define LV_CMP_PICK_CX     656                    /**< The choice list. */
#define LV_CMP_PICK_CY(i)  (36 + (i) * 56 + 28)   /**< Its row i on screen. */
#define LV_CMP_QTY_CX      434                    /**< QUANTITY. */

/* GRAPH | TABLE (log_table_int.h): 115 x 20px from x 779, y 3, 4px apart,
 * a press taken from y 0 to 27. */
#define LV_TT_TAB_CX(i)  (779 + (i) * 119 + 57) /**< GRAPH, TABLE. */
#define LV_TT_TAB_CY     13                     /**< Their middle. */
