/**
 * @file
 * @brief The log viewer's private seam between log_viewer_screen.c, the state,
 *        the card's listing and paging and the screen's interface,
 *        log_viewer_load.c, a file's analysis, data and plot traces,
 *        log_viewer_draw.c, the drawing, and log_viewer_events.c, the touch
 *        events: the layout the four work on, the state, the plot's traces and
 *        the functions one calls in another.  Nothing outside shared/ui
 *        includes this header; the screen's interface is log_viewer_screen.h.
 *
 * Included last: its layout macros have short names (FOOT_Y, PV_W) and it
 * names the state s, which no header included after it may meet.  What
 * one file calls or reads in another carries the prefix lv_.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "card_state.h"
#include "card_tree.h"
#include "gfx.h"
#include "log_preset.h"
#include "log_viewer_screen.h"
#include "logs_strip.h"
#include "touch_types.h"
#include "ui_cache.h"
#include "ui_footer.h"
#include "ui_screen.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief The screen's width, UI_PANEL_W px. */
#define SCREEN_W UI_PANEL_W
/* The router owns the band and hands this screen a sub-canvas of what is
 * left, so the screen's own height is the body rather than the panel. */
/** @brief The screen's height, UI_BODY_H px: the body under the band. */
#define SCREEN_H UI_BODY_H
/* ------------------------------------------------------------- browse ---- */

/**
 * @brief The faces of the 1024 x 600 type scale this screen draws in.
 *
 * LV_FONT_LABEL (10 x 20) for every label, button, row, value, warning and
 * the cursor line; LV_FONT_BODY (12 x 24) for prose read at a distance: the
 * empty list's lines, the DELETE question, the file messages in the footer
 * and the boxes that say why nothing shows; LV_FONT_FINE (8 x 16) for the
 * plot's data figures: the time axis and the series' ranges.
 */
#define LV_FONT_LABEL (&gfx_font_10x20)
#define LV_FONT_BODY  UI_FONT_BODY   /**< 12 x 24: prose. */
#define LV_FONT_FINE  UI_FONT_FINE   /**< 8 x 16: the plot's figures. */

/**
 * @brief The screen's columns: UI_MARGIN (8px) in from either edge, LV_W
 *        (1008px) between.
 */
#define LV_L  UI_MARGIN
#define LV_R  (SCREEN_W - UI_MARGIN)  /**< The right edge, x 1016. */
#define LV_W  (LV_R - LV_L)           /**< The width between, 1008px. */

/**
 * @brief Each view's footer row of buttons: FOOT_H (52px) tall, ending
 *        4px above the router's alert band.
 *
 * The alert band covers the bottom UI_ALERT_H (44) px of the 540px body
 * while an alert shows and takes the touches there: nothing that acts sits
 * under it.  The footer is body y 440 to 491; the band starts at 496.
 * FOOT_GAP is the room between what a view shows above the footer and the
 * footer.
 */
#define FOOT_H    52
/** @brief The footer's top. */
#define FOOT_Y    (SCREEN_H - UI_ALERT_H - 4 - FOOT_H)
#define FOOT_GAP  8   /**< Above the footer, px. */

/**
 * @brief The header row under the tile's strip (logs_strip.h), body y 52 to
 *        100: ROOT / USER / BENCH / PLANES, the folder and the card's name, and PREV
 *        and NEXT while the card holds more than one page.
 *
 * PREV and NEXT are 140 x 48px over DELETE and OPEN.  The tabs are 81 x
 * 40px, 4px apart, centered on the row; ui_tabs draws its trough 3px
 * round them.  The folder follows from BR_HEAD_X and the card's name ends
 * the row, right-aligned: at BR_HEAD_END with PREV and NEXT showing, at
 * BR_HEAD_FAR without them.  BR_HEAD_X to BR_HEAD_END is 352px, 35 cells
 * of the 10 x 20 face: an 11-character volume label and a 17-character
 * folder with the 16px between them.  In a plane's folder UP stands there,
 * the folder after it.
 */
#define BR_PG_Y     52
#define BR_PG_H     UI_TAP_MIN                /**< PREV and NEXT, 48px. */
#define BR_PG_W     140                       /**< Their width. */
#define BR_TAB_W    81                        /**< A folder tab's width. */
#define BR_TAB_H    40                        /**< Its height. */
/** @brief ROOT, USER, BENCH, PLANES. */
#define BR_TABS     gfx_rect_make(LV_L + 3, BR_PG_Y + 4, \
                                  4 * BR_TAB_W + 3 * 4, BR_TAB_H)
/** @brief What takes their press: the row's whole 48px. */
#define BR_TABS_HIT gfx_rect_make(LV_L + 3, BR_PG_Y, \
                                  4 * BR_TAB_W + 3 * 4, BR_PG_H)
#define BR_HEAD_X   368                       /**< The folder's left. */
/** @brief UP: from a plane's batches to the planes. */
#define BR_UP       gfx_rect_make(BR_HEAD_X, BR_PG_Y, 72, BR_PG_H)
#define BR_HEAD_TY  (BR_PG_Y + (BR_PG_H - 20) / 2)  /**< Its text's top. */
#define BR_PREV     gfx_rect_make(LV_R - 2 * BR_PG_W - 8, BR_PG_Y, BR_PG_W, \
                                  BR_PG_H)  /**< PREV, over DELETE. */
/** @brief NEXT, over OPEN. */
#define BR_NEXT     gfx_rect_make(LV_R - BR_PG_W, BR_PG_Y, BR_PG_W, BR_PG_H)
#define BR_HEAD_END (LV_R - 2 * BR_PG_W - 8 - 8)  /**< 8px short of PREV. */
#define BR_HEAD_FAR LV_R                      /**< The row's right end. */

/**
 * @brief The browse view's row of buttons, BR_FOOT_H (48px) tall, ending
 *        on UI_FOOTER_FLOOR (body y 436) over the screen's footer
 *        (ui_footer.h): LOGS and SETTINGS, which opens SETUP > SD CARD.
 */
#define BR_FOOT_H UI_TAP_MIN
/** @brief The browse view's row's top: body y 388. */
#define BR_FOOT_Y (UI_FOOTER_FLOOR - BR_FOOT_H)

/**
 * @brief The file list under the header row, BR_ROWS rows at a pitch of
 *        BR_ROW_H under its 30px heading.
 *
 * A row is drawn BR_ROW_H - 4 (44) px tall; the pitch, 48px, is what a
 * finger hits, UI_TAP_MIN.  The list is 272px tall: five rows under the
 * heading take 270px of it.  A row shows the file's name, its date and,
 * right-aligned, its size.
 */
#define BR_LIST_Y 108
/** @brief The list's panel. */
#define BR_LIST   gfx_rect_make(LV_L, BR_LIST_Y, LV_W, \
                                BR_FOOT_Y - FOOT_GAP - BR_LIST_Y)
#define BR_ROW_H  48  /**< A row's pitch, UI_TAP_MIN. */
#define BR_ROWS   5        /**< The rows the list shows at once. */

/**
 * @brief The scroll bar along the list's right edge, BR_BAR_W px wide:
 *        8.4mm on the panel at the 0.150mm a pixel ui_layout.h assumes
 *        (not measured).
 *
 * The track runs the height of the rows, and the thumb's share of it is
 * the rows' share of the page.  A row runs from the list's left inset to
 * 8px short of the bar.
 */
#define BR_BAR_W  56
/** @brief The track. */
#define BR_BAR    gfx_rect_make(LV_R - 8 - BR_BAR_W, BR_LIST_Y + 30, \
                                BR_BAR_W, BR_ROWS * BR_ROW_H - 4)
#define BR_ROW_X  (LV_L + 8)                          /**< A row's left. */
#define BR_ROW_W  (LV_R - 8 - BR_BAR_W - 8 - BR_ROW_X) /**< Its width. */
/**
 * @brief A row's three columns of the 10 x 20 face, as offsets from the
 *        row's left: the name from 16px, the date in a box of 16 cells
 *        ("2026-10-26 09:41"), and the size right-aligned in a box of 10
 *        cells (LOG_DIR's) ending 16px short of the row's end.  16px stand
 *        between the columns, so the name takes 604px, LOG_VIEWER_NAME_CELLS
 *        (60) cells.
 */
#define BR_SIZE_W  100
#define BR_DATE_W  160                                    /**< 16 cells. */
#define BR_NAME_IN 16                                     /**< name's left */
#define BR_SIZE_IN (BR_ROW_W - 16 - BR_SIZE_W)            /**< size's left */
#define BR_DATE_IN (BR_SIZE_IN - 16 - BR_DATE_W)          /**< date's left */

/**
 * @brief The browse view's row's buttons, 48px tall, in the order
 *        browse_event() hit-tests them: RESCAN, DELETE and OPEN 140px wide,
 *        DELETE and OPEN under PREV and NEXT; WI-FI BR_WIFI_W (100px) wide
 *        after RESCAN.
 */
#define BR_RESCAN gfx_rect_make(LV_L, BR_FOOT_Y, BR_PG_W, BR_FOOT_H)
#define BR_WIFI_W 100  /**< WI-FI's width. */
/** @brief WI-FI. */
#define BR_WIFI   gfx_rect_make(LV_L + BR_PG_W + 8, BR_FOOT_Y, BR_WIFI_W, \
                                BR_FOOT_H)
/** @brief OPEN. */
#define BR_OPEN   gfx_rect_make(LV_R - BR_PG_W, BR_FOOT_Y, BR_PG_W, BR_FOOT_H)
#define BR_DELETE gfx_rect_make(LV_R - 2 * BR_PG_W - 8, BR_FOOT_Y, BR_PG_W, \
                                BR_FOOT_H)  /**< DELETE. */
/**
 * @brief A message's left edge in the row: two lines of 37 cells of the
 *        12 x 24 face from WI-FI to DELETE, room for the 28 a message about
 *        a file declares and the file's name.  BR_MSG_LH is a line's pitch.
 */
#define BR_MSG_X  (LV_L + BR_PG_W + 8 + BR_WIFI_W + 8 + 8)
#define BR_MSG_LH 24  /**< A line's pitch. */

/** @brief The box an empty list shows in its place: two lines of 64 cells
 *         of the 12 x 24 face inside 24px margins. */
#define BR_EMPTY  gfx_rect_make(104, 150, 816, 160)

#define BR_BAR_MIN 32  /**< the scroll bar thumb's least height, px */

/** @brief The browse view's press on the footer's SETTINGS: after RESCAN,
 *         OPEN, DELETE, WI-FI, PREV and NEXT, 0 to 5. */
#define LV_BTN_SETTINGS 6
#define LV_BTN_UP 7                    /**< UP, in a plane's folder */

/**
 * @brief The DELETE question, drawn in place of the list and the footer:
 *        a box of 700 x 280px, CANCEL and DELETE 300 x 56px at its foot.
 */
#define DQ_BOX    gfx_rect_make(162, 100, 700, 280)
#define DQ_CANCEL gfx_rect_make(186, 304, 300, 56)  /**< CANCEL. */
#define DQ_DELETE gfx_rect_make(538, 304, 300, 56)  /**< DELETE. */

/* ------------------------------------------------------------- import ---- */

/**
 * @brief The import: the file's name over two panels, DETECTED 400px wide
 *        and the column list 600px, and four footer buttons of 246px.
 *
 * DETECTED holds a 16-character key and a 20-cell value on one row of the
 * 10 x 20 face, and its warnings break into lines of 36 cells.  The column
 * list shows IM_ROWS rows at a pitch of IM_ROW_H, drawn 4px shorter.
 */
#define IM_TOP    44
/** @brief DETECTED. */
#define IM_LEFT   gfx_rect_make(LV_L, IM_TOP, 400, FOOT_Y - FOOT_GAP - IM_TOP)
/** @brief The column list. */
#define IM_RIGHT  gfx_rect_make(LV_L + 408, IM_TOP, LV_W - 408, \
                                FOOT_Y - FOOT_GAP - IM_TOP)
#define IM_ROW_H  48  /**< A column row's pitch. */
#define IM_ROWS   7        /**< (388 - 30) / 48: seven rows. */
#define IM_KEY_LH 24       /**< DETECTED's key rows' pitch. */
#define IM_WARN_LH 22      /**< A warning line's pitch. */
#define IM_BTN_Y  FOOT_Y  /**< The footer's top. */
#define IM_BTN_H  FOOT_H  /**< Its height. */
#define IM_BTN_W  ((LV_W - 3 * 8) / 4)   /**< 246px. */
/** @brief The import's footer button @p i: 0 SEP, 1 NUM, 2 BACK, 3 PLOT. */
#define IM_BTN(i) gfx_rect_make(LV_L + (i) * (IM_BTN_W + 8), IM_BTN_Y, \
                                IM_BTN_W, IM_BTN_H)
/** @brief The box a file that cannot be read shows: 74 cells of the
 *         12 x 24 face inside 24px margins. */
#define IM_FAIL   gfx_rect_make(44, 150, 936, 160)

/* --------------------------------------------------------------- plot ---- */

/**
 * @brief The plot: the summary line, the series' chips, the plot's panel
 *        and under it a 16px row of time labels 4px down, above the
 *        footer.
 *
 * The chips are CHIP_W x CHIP_H (240 x 44) px, CHIP_GAP apart, from y
 * CHIP_Y; with two cursors they are cards CARD_H (92) px tall
 * (log_cards.c), and the plot starts that much lower.  lv_layout() keeps
 * lv_s.chip_h, the height in force.  The plot is PV_W x PV_H (992 x 316,
 * with two cursors 992 x 268) px inside its panel; PV_BAND rows of it are
 * drawn at a time.
 */
#define PV_SUM_Y   4  /**< The summary line's top. */
#define CHIP_Y     28  /**< The chips' top. */
#define CHIP_H     44  /**< A chip's height. */
#define CARD_H     92  /**< Its height with two cursors: a name and 3 lines. */
#define CHIP_X     LV_L  /**< The first chip's left. */
#define CHIP_W     240  /**< A chip's width. */
#define CHIP_GAP   16  /**< Between two chips. */
#define PV_TOP     (CHIP_Y + lv_s.chip_h + 8)  /**< The plot's panel's top. */
#define PV_BOTTOM  (FOOT_Y - FOOT_GAP - 16 - 4)  /**< The panel's end. */
#define PV_PANEL_H (PV_BOTTOM - PV_TOP)  /**< Its height. */
/** @brief The panel. */
#define PV_PANEL   gfx_rect_make(LV_L, PV_TOP, LV_W, PV_PANEL_H)
#define PV_X       (LV_L + 8)  /**< The plot's left column. */
#define PV_Y       (PV_TOP + 8)  /**< Its top row. */
#define PV_W       (LV_W - 16)  /**< Its width, 992px. */
#define PV_H       (PV_PANEL_H - 16)  /**< Its height, 316px or 268px. */
/** @brief The plot's height under chips @p chip px tall. */
#define PV_H_UNDER(chip) (PV_BOTTOM - (CHIP_Y + (chip) + 8) - 16)
#define PV_BAND    10  /**< Rows drawn at a time. */
#define PV_DIV_X   6  /**< Grid columns. */
#define PV_DIV_Y   4  /**< Grid rows. */
/** @brief The bar under the plot that shows where a zoomed view sits. */
#define PV_POS_Y   (PV_BOTTOM - 8 + 2)
#define PV_POS_H   4  /**< Its height. */
/** @brief The narrowest window two fingers can zoom to, in samples. */
#define PV_MIN_WIN 8
/** @brief With SET_PLOT_PAN on, a finger that moves further than this many
 *         pixels from where it touched down pans the zoomed view instead of
 *         selecting. */
#define PV_PAN_SLOP 10
/** @brief A pixel column with no number in it: drawn as nothing. */
#define PV_EMPTY   (-1)
/**
 * @brief The plot's footer, 52px tall: BACK, < > - + FIT CURSOR, ANALYSIS
 *        and MORE.
 *
 * BACK and MORE take 140px, the six keys between 96px each, 8px apart
 * (log_graph_events.c), ANALYSIS 88px.  The cursors' line stands in the
 * label row under the plot, right-aligned (log_cursors.c).
 */
#define PV_BACK    gfx_rect_make(LV_L, FOOT_Y, 140, FOOT_H)
/** @brief The footer's key @p i, 0 for < to 5 for CURSOR. */
#define PV_KEY(i)  gfx_rect_make(LV_L + 148 + (i) * 104, FOOT_Y, 96, FOOT_H)
#define PV_PREV    PV_KEY(0)  /**< <. */
#define PV_NEXT    PV_KEY(1)  /**< >. */
#define PV_OUT     PV_KEY(2)  /**< -: twice the window. */
#define PV_IN      PV_KEY(3)  /**< +: half the window. */
#define PV_FIT     PV_KEY(4)  /**< FIT: the whole run. */
#define PV_AB      PV_KEY(5)  /**< CURSOR: sets cursor B or removes it. */
/** @brief ANALYSIS: the cards show the values at A and B or the figures
 *         between them. */
#define PV_ANA     gfx_rect_make(LV_L + 148 + 6 * 104, FOOT_Y, 88, FOOT_H)
/** @brief The label row's top: the x labels and the cursors' line. */
#define PV_LABEL_Y (PV_BOTTOM + 4)
/** @brief A press this near a cursor's line takes that cursor, px each
 *         side: 48px, a finger's width. */
#define PV_REACH   24
/** @brief A cursor taken stays on its row until the finger has gone this
 *         far, px. */
#define PV_GRAB_SLOP 6
/** @brief A cursor dragged this near the plot's edge moves a zoomed window
 *         on, px. */
#define PV_EDGE    12
/** @brief Rows between the cursors past which ANALYSIS waits for the
 *         finger to lift. */
#define PV_ANA_ROWS 8192
/** @brief The wired knob's steps a row of the cursor: 64 rows a turn. */
#define PV_KNOB_STEPS 256

/** @brief The cursors' lines: a colour no mark or event line takes
 *         (log_graph_draw.c), so a cursor on an event's row stays seen. */
#define LV_CURSOR_COL UI_TEXT
/** @brief MORE at the footer's right end, 140px: it opens the plot's
 *         choice list. */
#define PV_MORE    gfx_rect_make(LV_R - 140, FOOT_Y, 140, FOOT_H)
/**
 * @brief MORE's choice list, right-aligned over MORE and 8px above the
 *        footer: @p n rows of UI_CHOICE_ROW_H (56) px, 4px in from its
 *        edges, 300px wide.  It grows upwards: row 0, COLUMNS, which opens
 *        the import view's column list, stands nearest MORE whatever the
 *        file; a SERVO run adds X AXIS: PULSE (row 1) and X AXIS: TIME
 *        (row 2) above it, and the graph COMPARE on top, which opens the
 *        comparison's panel (log_compare_int.h; lg_more_rows()).
 */
#define PV_MORE_ROWS_MAX 4
#define PV_MORE_W    300                                  /**< Its width. */
/** @brief Its height with @p n rows. */
#define PV_MORE_H(n) ((n) * UI_CHOICE_ROW_H + 8)
/** @brief The list's box with @p n rows. */
#define PV_MORE_LIST(n) gfx_rect_make(LV_R - PV_MORE_W, \
                                      FOOT_Y - 8 - PV_MORE_H(n), PV_MORE_W, \
                                      PV_MORE_H(n))
/** @brief The list's row @p i, from the bottom. */
#define PV_MORE_ROW(i) gfx_rect_make(LV_R - PV_MORE_W + 4, \
                                     FOOT_Y - 8 - 4 \
                                         - ((i) + 1) * UI_CHOICE_ROW_H, \
                                     PV_MORE_W - 8, UI_CHOICE_ROW_H)
/** @brief The box the plot shows with nothing loaded: 64 cells of the
 *         12 x 24 face inside 24px margins. */
#define PV_NONE    gfx_rect_make(104, 150, 816, 120)

_Static_assert(FOOT_Y + FOOT_H + 4 <= SCREEN_H - UI_ALERT_H,
               "the footer ends 4px above the alert band");
_Static_assert(FOOT_H >= UI_TAP_MIN, "the footer's buttons are a finger tall");
_Static_assert(BR_ROW_H >= UI_TAP_MIN, "a file row is a finger tall");
_Static_assert(IM_ROW_H >= UI_TAP_MIN, "a column row is a finger tall");
_Static_assert(30 + BR_ROWS * BR_ROW_H <= FOOT_Y - FOOT_GAP - BR_LIST_Y,
               "the file list's rows fit its panel");
_Static_assert(BR_PG_Y + BR_PG_H + 8 <= BR_LIST_Y,
               "PREV and NEXT end 8px above the list");
_Static_assert(LV_L + 3 + 4 * BR_TAB_W + 3 * 4 + 3 + 16 <= BR_HEAD_X,
               "the tabs end before the header's text");
_Static_assert(BR_HEAD_X + (11 + 17) * 10 + 16 <= BR_HEAD_END,
               "the header's text ends at PREV");
_Static_assert(BR_MSG_X + 28 * 12 + 8 <= LV_R - 2 * BR_PG_W - 8,
               "a footer message's 28 cells stand between WI-FI and DELETE");
_Static_assert(BR_WIFI_W >= 5 * 10 + 2 * 8, "WI-FI holds its 5 cells of 10 x 20");
_Static_assert(LOGS_STRIP_FOOT + 4 <= BR_PG_Y,
               "the header row starts below the tile's strip");
_Static_assert(BR_SIZE_W >= 10 * 10,
               "a row's size box holds LOG_DIR's 10 cells");
_Static_assert(BR_DATE_W >= 16 * 10, "a row's date box holds 16 cells");
_Static_assert(BR_NAME_IN + LOG_VIEWER_NAME_CELLS * 10 + 16 <= BR_DATE_IN,
               "a row's name ends 16px before its date");
_Static_assert(LOG_VIEWER_NAME_CELLS < LOG_VIEWER_NAME_MAX,
               "a name of LOG_VIEWER_NAME_CELLS fits its array");
_Static_assert(BR_ROWS * BR_ROW_H - 4 - BR_BAR_MIN >= 4 * BR_ROW_H,
               "a full page's thumb, held to BR_BAR_MIN, leaves the track "
               "four rows of travel");
_Static_assert(30 + IM_ROWS * IM_ROW_H <= FOOT_Y - FOOT_GAP - IM_TOP,
               "the column list's rows fit its panel");
_Static_assert(PV_POS_Y + PV_POS_H <= PV_BOTTOM,
               "the position bar is inside the plot's panel");
_Static_assert(CHIP_X + 4 * CHIP_W + 3 * CHIP_GAP <= LV_R,
               "the four chips stand in the screen's width");
_Static_assert(LV_L + 148 + 6 * 104 + 88 + 8 <= LV_R - 140,
               "ANALYSIS ends 8px short of MORE");
_Static_assert(PV_LABEL_Y + 16 <= FOOT_Y,
               "the label row's 8 x 16 face ends above the footer");
_Static_assert(UI_CHOICE_ROW_H >= UI_TAP_MIN, "a choice row is a finger tall");
_Static_assert(CARD_H >= 20 + 3 * 22 + 4 && CARD_H >= 22 + 4 * 16 + 4,
               "a card holds its name and 3 lines of 10 x 20 or 4 of 8 x 16");
_Static_assert(FOOT_Y - 8 - PV_MORE_H(PV_MORE_ROWS_MAX) >= CHIP_Y + CARD_H,
               "MORE's list ends under the chips");

/** @brief The view on screen. */
typedef enum {
    VIEW_BROWSE = 0, /**< the list of files */
    VIEW_IMPORT,     /**< the columns of a foreign CSV file */
    VIEW_PLOT        /**< a log's graph */
} view_t;

/** @brief The plot footer's buttons, s.press_btn on the plot. */
enum {
    PV_B_BACK = 0,  /**< BACK                  */
    PV_B_PREV,      /**< <                     */
    PV_B_NEXT,      /**< >                     */
    PV_B_MORE,      /**< MORE                  */
    PV_B_OUT,       /**< -                     */
    PV_B_IN,        /**< +                     */
    PV_B_FIT,       /**< FIT                   */
    PV_B_AB,        /**< CURSOR                */
    PV_B_ANA,       /**< ANALYSIS              */
    PV_BUTTONS      /**< the count             */
};

/** @brief The footer message's longest text, bytes with its NUL: a text
 *         of the table with a LOG_VIEWER_NAME_MAX name in it. */
#define LV_MSG_MAX 160

/** @brief What the footer message holds. */
typedef enum {
    LV_MSG_NONE = 0,      /**< nothing                              */
    LV_MSG_TEXT,          /**< a text of the table: msg_id          */
    LV_MSG_ERR            /**< the reader's verdict: msg_err        */
} lv_msg_kind_t;

/**
 * @brief The log viewer's state: the browse list and its page of the card,
 *        the footer message, the DELETE question, the import's analysis,
 *        the plot's samples, window and cursor, and the touches tracked.
 */
typedef struct {
    view_t view;                        /**< the view on screen */
    log_viewer_io_t io;                 /**< the I/O the screen reads the card through */

    /* The folder the browse view lists, its tabs, and the plane whose
     * folder PLANES lists. */
    char plane[CARD_PLANE_DIR_MAX];     /**< its folder, "" for the planes */
    log_viewer_tab_t tab;               /**< folder tab the browse view lists */
    ui_tabs_t tabs;                     /**< the folder tabs */
    /* The tab of the file s.name names: the plot and the import read it
     * again from there whatever the tabs show since. */
    log_viewer_tab_t open_tab;          /**< tab of the file named by name */
    /* The folder s.name was opened from, kept: a folder setting changed
     * since moves the tab, not the open file. */
    char open_dir[CARD_PLANE_DIR_MAX];  /**< folder of the file named by name:
                                             a servo's `Servos/<id>` and a
                                             plane's too */
    /* A recorded folder log_viewer_show_in() lists s.tab from, for the
     * one call; NULL otherwise. */
    const char *pin;                    /**< folder the tab reads for one show */
    /* The logger's count of files created, as this screen last saw it. */
    unsigned written_seen;              /**< the logger's count of files created, as last seen */

    log_viewer_file_t files[LOG_VIEWER_MAX_FILES];  /**< the page of the card's entries */
    int n_files;                        /**< rows on the page, at most LOG_VIEWER_MAX_FILES */
    int n_card;                         /**< entries the volume holds; above n_files when paged */
    int first;                          /**< entries ahead of the page, in log_name_rank() order */
    int listed;                         /**< -1 no volume, 0 not read, 1 read */
    card_state_t card;                  /**< what the slot holds while listed is -1 */
    int sel;                            /**< highlighted file, -1 for none */
    int scroll;                         /**< first row shown */
    /* The card's name when the page was read: another name on RESCAN is
     * another card, and it opens on its first page. */
    char volume[LOG_VIEWER_NAME_MAX];   /**< the card's name when the page was read */
    unsigned mounts;                    /**< the I/O's mount number when the page was read */
    unsigned open_mounts;               /**< the mount number when the open file's page was read */
    bool to_viewer;                     /**< the open report went to the text viewer: the list
                                             selects it again on the way back */
    bool back_leaves;                   /**< the open file came from a result card's GRAPH:
                                             the home tag on its graph leaves the screen
                                             (log_viewer_back_leaves()) */

    /* A finger on the scroll bar: the thumb follows it, held where it took
     * the thumb, grab px below the thumb's top. */
    bool bar_drag;                      /**< whether a finger holds the scroll bar's thumb */
    int bar_grab;                       /**< px below the thumb's top where the finger took it */

    char name[LOG_VIEWER_NAME_MAX];     /**< the open file's name */
    /* The footer message, kept as its text's ID and name, not as words,
     * so lv_message() words it in the language showing when it is drawn. */
    lv_msg_kind_t msg_kind;           /**< what the message holds        */
    ui_text_id_t msg_id;              /**< LV_MSG_TEXT: the text          */
    log_err_t msg_err;                /**< LV_MSG_ERR: the verdict        */
    char msg_name[LOG_VIEWER_NAME_MAX]; /**< the name it formats, or ""   */
    /** @brief Whether the message reports a result rather than a failure */
    bool message_ok;

    /*
     * The file DELETE asked about, or "" while no question is open.  A copy
     * of the name rather than an index into the list: the question has to
     * delete the file it named, whatever happens to the list behind it.
     */
    /**
     * @brief Name of the file DELETE asked about; "" while no question is open
     */
    char doomed[LOG_VIEWER_NAME_MAX];
    uint64_t doomed_size;               /**< its size, bytes */
    /* The one contact whose press on the question counts: the panel reports
     * up to five, and a second finger lifting off DELETE did not press it. */
    /** @brief Whether the contact that counts is down on the question */
    bool q_down;
    uint8_t q_id;                       /**< touch id of that contact */
    bool gate_shut;                     /**< lv_delete_shut() as DELETE was last drawn */

    log_analysis_t an;                  /**< the import's analysis of the open file */
    bool have_analysis;                 /**< whether an holds an analysis */
    int delim_index;                    /**< -1 auto, else index into log_csv_delimiters */
    log_conv_t conv;                    /**< number convention; LOG_CONV_AUTO respects the file */
    int picked[LOG_MAX_SERIES];         /**< column indices picked as series */
    int n_picked;                       /**< number of picked columns */
    int col_scroll;                     /**< first column row shown on the import view */
    /** @brief The preset the open file matched (log_preset.h), or
     *         LOG_PRESET_NONE: OPEN on a matched file goes to the plot. */
    log_preset_id_t preset;
    bool plot_from_import;              /**< the import's PLOT opened the plot:
                                             BACK returns there, not to the list */
    bool more_open;                     /**< MORE's choice list is open on the plot */
    bool more_hold;                     /**< the press that closed the list is down:
                                             its release presses nothing */

    log_data_t data;                    /**< the plot's samples */
    bool have_data;                     /**< whether data is loaded */
    int cursor;                         /**< cursor sample index, -1 for none */

    /*
     * The samples the plot shows: [win0, win0 + win_n).  The whole file
     * until two fingers zoom in, and it stays where they leave it.
     */
    int win0;                           /**< first sample shown */
    int win_n;                          /**< samples shown */
    /** @brief lv_compute_spans() runs since the screen's reset. */
    unsigned span_runs;

    /*
     * Two fingers on the plot: spreading or pinching zooms, moving both
     * together pans.  The sample under the fingers' midpoint at the start
     * stays under the midpoint as they move.
     */
    bool pinch;                         /**< whether two fingers are on the plot */
    uint8_t pinch_id[2];                /**< touch ids of the two fingers */
    int16_t pinch_x[2];                 /**< their x at the start, px */
    float pinch_d0;                     /**< distance at the start, px */
    float pinch_s0;                     /**< sample under the start midpoint */
    float pinch_n0;                     /**< window width at the start, samples */

    /*
     * One finger panning a zoomed view (SET_PLOT_PAN).  Until the finger has
     * moved PV_PAN_SLOP px it is a tap: the cursor follows it.  Past that it
     * pans, the cursor goes back to where it was before the touch, and the
     * sample under the finger stays under it.
     */
    bool panning;                       /**< whether one finger pans the zoomed view */
    int16_t pan_x0;                     /**< finger x where the pan began, px */
    int pan_win0;                       /**< window start where the pan began */
    int pan_cursor0;                    /**< cursor before the touch */
    float pan_t0;                       /**< a time graph: the window's first
                                             time where the pan began, s */
    float pan_span;                     /**< and its length, s */

    /* press tracking, shared by the list views */
    bool pressing;                      /**< whether a press is on a list row or button */
    int press_row;                      /**< row pressed */
    int press_y0;                       /**< y where the press began, px */
    int press_scroll0;                  /**< scroll where the press began */
    bool dragged;                       /**< whether the press moved far enough to be a drag */
    int press_btn;                      /**< button pressed */
    uint8_t press_id;                   /**< the finger that holds the plot cursor */
    int16_t press_x;                    /**< x of the press, px */

    /* The contact that holds a press on a button or a row, where it came
     * down, and whether it has been further than the slop from there: its
     * release is asked whether it is a tap (tap_on()). */
    bool tap_have;                      /**< whether a contact holds a press on a button or row */
    bool tap_moved;                     /**< whether it has moved further than the slop */
    uint8_t tap_id;                     /**< touch id of that contact */
    int16_t tap_x0,                         /**< x where it came down, px */
            tap_y0;                         /**< y where it came down, px */

    /* The second cursor and the footer's keys (log_graph_events.c,
     * log_cursors.c, log_grab.c).  s.cursor is the cursor the finger, < and
     * > move. */
    int cursor_alt;                     /**< the other cursor's row, -1 with one */
    bool cursor_b;                      /**< s.cursor is B, cursor_alt A */
    float key_held_s;                   /**< how long the key pressed is held, s */
    bool key_repeated;                  /**< it has repeated: its release steps nothing */
    int knob_acc;                       /**< the wired knob's steps short of a row */
    int chip_h;                         /**< the chips' height in force, px (lv_layout()) */
    bool analysis;                      /**< the cards show the figures between A and B */

    /* The press on the plot (log_grab.c). */
    bool grab;                          /**< it took a cursor where that stands */
    bool slid;                          /**< it has gone further than PV_GRAB_SLOP */
    int16_t down_x;                     /**< its column where it came down, px */
    int16_t grab_dx;                    /**< from the cursor's line to the finger, px */
    int down_cursor;                    /**< the cursor moved before it */
    int down_alt;                       /**< the other cursor before it */
    bool down_b;                        /**< B was the cursor moved before it */
    float edge_s;                       /**< how long it holds at the plot's edge, s */

    ui_cache_t drawn;                   /**< the picture */
} lv_state_t;

/* Defined in log_viewer_screen.c. */
/** @brief The viewer's state, in log_viewer_screen.c. */
extern lv_state_t lv_s;
/** @brief Short name for lv_s inside the viewer's files. */
#define s lv_s

/* --- log_viewer_screen.c: the series' colours, the plot's traces, the
 *     tabs, the card's listing and paging -------------------------------- */

/** @brief A dashed series' period, px. */
#define LV_DASH_P 12
/** @brief What is drawn of a period on a plot's first position or command. */
#define LV_DASH_1 8
/** @brief What is drawn of a period on the others. */
#define LV_DASH_2 4

/**
 * @brief Plotted series @p k's colour: its quantity's (ui_theme.h), a
 *        measured position's own, a second series of either a step paler or
 *        darker (log_series.c).
 * @param k The series.
 * @return the colour
 */
gfx_color_t lv_series_col(int k);

/**
 * @brief The colour the column picked as series @p k is plotted in.
 * @param k The series.
 * @return the colour
 */
gfx_color_t lv_pick_col(int k);

/**
 * @brief Whether series @p k is a measured position (log_field_measured()):
 *        solid, and drawn after the others.
 * @param k The series.
 * @return true for one
 */
bool lv_series_measured(int k);

/**
 * @brief The series drawn @p i-th on a graph: the first series over the
 *        others, a measured position over its command.
 * @param i From 0, the lowest.
 * @return the series; -1 past the last
 */
int lv_series_drawn(int i);

/**
 * @brief The drawn part of each LV_DASH_P px of series @p k's line: a
 *        command is dashed where it shares the plot with readings or with
 *        the position measured.  LIMIT's dashes are its searches'.
 * @param k The series.
 * @return px; 0 for a solid line
 */
int lv_series_dash(int k);

/**
 * @brief Series @p k's trace on a band of the plot, a pixel column a line,
 *        dashed where the series is.
 * @param band    The band's own canvas.
 * @param k       The series.
 * @param band_y0 The plot's row the band starts at.
 * @param rows    The band's height, px.
 * @param wide    The line's width, px.
 * @param col     The colour.
 */
void lv_trace_band(gfx_canvas_t *band, int k, int band_y0, int rows, int wide,
                   gfx_color_t col);

/**
 * @brief The mark at a chip's left: 5px in the series' colour, dashed as its
 *        line is.
 * @param c    The canvas.
 * @param chip The chip.
 * @param k    The series.
 * @param col  The colour.
 */
void lv_series_mark(gfx_canvas_t *c, gfx_rect_t chip, int k, gfx_color_t col);

/**
 * @brief The plot's traces, filled by lv_compute_spans()
 *        (log_viewer_load.c).  The screen's reset leaves them.
 */
typedef struct {
    /** @brief Per series and pixel column, the plot's minimum and maximum
     *         row */
    int16_t     span[LOG_MAX_SERIES][PV_W][2];
    /** @brief One band of PV_BAND rows of the plot, drawn at a time */
    gfx_color_t band[PV_W * PV_BAND];
    float       lo[LOG_MAX_SERIES]; /**< per series, the lowest value in the window */
    float       hi[LOG_MAX_SERIES]; /**< per series, the highest value in the window */
} lv_plot_t;

/** @brief The plot's traces. */
extern lv_plot_t lv_plot;
/** @brief Folder tab shown for each tab index. */
extern const log_viewer_tab_t lv_tab_at[LOG_TAB_COUNT];

/**
 * @brief Points the I/O at the folder of @p tab, for the call that follows.
 * @param tab the folder tab
 */
void lv_point(log_viewer_tab_t tab);
/** @brief UP: from a plane's folder to the planes, that one chosen.
 *  @return false where no plane's folder is listed */
bool lv_plane_up(void);
/**
 * @brief Points the I/O at the folder of the open file (s.open_dir).
 */
void lv_point_open(void);
/**
 * @brief The folder @p tab lists now: a pinned folder during
 *        log_viewer_show_in(), the tab's folder otherwise.
 * @param tab the folder tab
 * @return the folder's path
 */
const char *lv_dir(log_viewer_tab_t tab);
/**
 * @brief Returns the card's name as the I/O reports it now.
 * @return the name, "" when there is none
 */
const char *lv_volume_now(void);
/**
 * @brief Returns the I/O's mount number now.
 * @return the mount number, 0 without one
 */
unsigned lv_mounts_now(void);
/**
 * @brief Returns the entry on the page that log_name_rank() puts first or
 *        last: the edges PREV, NEXT and RESCAN name.
 * @param sign 1 for the first entry, -1 for the last
 * @return the entry's name, "" with an empty page
 */
const char *lv_page_edge(int sign);
void lv_read_page(log_page_dir_t dir, const char *key);
/**
 * @brief Reads the page on screen again: the first page from the top, any
 *        other from its first entry; another card's name reads from its first
 *        page.
 */
void lv_rescan(void);
/**
 * @brief Returns whether the card holds more than the page shows, either side
 *        of it.
 * @return true when the list is paged
 */
bool lv_paged(void);
/**
 * @brief Returns whether a page precedes this one.
 * @return true when PREV is enabled
 */
bool lv_can_prev(void);
/**
 * @brief Returns whether a page follows this one.
 * @return true when NEXT is enabled
 */
bool lv_can_next(void);
/** @brief Frees the plot's samples and clears the cursor. */
void lv_drop_data(void);
/**
 * @brief Returns whether the write gate is shut for DELETE: the bench is
 *        ARMED, or the logger has a file open (log_viewer_io_t logging()).
 *        FILES refuses the same delete (fm_gate()).
 * @param why  takes FM_GATE_ARMED or FM_GATE_LOGGING when shut; may be NULL
 * @return true while DELETE is refused
 */
bool lv_delete_shut(ui_text_id_t *why);

/**
 * @brief Returns whether DELETE has a file to ask about: the I/O can delete
 *        and a file is selected.
 * @return true with a file selected and a remove hook
 */
bool lv_delete_target(void);

/**
 * @brief Returns whether DELETE is offered: lv_delete_target() and the
 *        write gate open (lv_delete_shut()).
 * @return true while DELETE takes a tap
 */
bool lv_can_delete(void);
void lv_bar_thumb(int *y, int *h);
int lv_bar_scroll_at(int top);

/**
 * @brief The thumb of a scroll bar on BR_BAR: the whole track while every
 *        row shows.
 *
 * @param total    Rows of the list.
 * @param visible  Rows on screen.
 * @param scroll   The first row on screen.
 * @param y        Takes the thumb's top.
 * @param h        Takes its height, BR_BAR_MIN px at least.
 */
void lv_bar_thumb_of(int total, int visible, int scroll, int *y, int *h);

/**
 * @brief The scroll that puts a thumb's top on BR_BAR nearest @p top.
 *
 * @param total    Rows of the list.
 * @param visible  Rows on screen.
 * @param top      The thumb's top the finger asks for.
 * @return The first row on screen, 0 to @p total - @p visible.
 */
int lv_bar_scroll_of(int total, int visible, int top);

/* --- help_logs.c -------------------------------------------------------- */

struct ui_help_page;

/**
 * @brief The screen guide's pages of LOGS in the view on top.
 * @return 2 on the list, the import view and the plot, 0 while the
 *         DELETE question is open.
 */
int lv_help_count(void);

/**
 * @brief Page @p i of LOGS' guide.
 * @param i   The page, from 0.
 * @param out The page, filled.
 * @return False past the last page.
 */
bool lv_help_page(int i, struct ui_help_page *out);

/* --- log_viewer_load.c -------------------------------------------------- */

/**
 * @brief The footer message says @p id, a refusal or a failure.
 *
 * The message keeps the ID and the name, and lv_message() words it in the
 * language showing, so a change of SET_LANGUAGE rewords it.
 *
 * @param id    the text: LOG_CANNOT_OPEN, LOG_IS_FOLDER, LOG_TOO_BIG,
 *              LOG_CANNOT_DELETE and LOG_DELETED format @p name; any other
 *              is shown as it is
 * @param name  the file's name, or NULL
 */
void lv_say(ui_text_id_t id, const char *name);

/**
 * @brief The footer message says the reader's verdict @p err, a failure.
 * @param err  the verdict of log_csv_analyse() or log_csv_build()
 */
void lv_say_err(log_err_t err);

/** @brief The footer message says nothing. */
void lv_quiet(void);

/**
 * @brief The footer message in the language showing.
 * @param buf  takes the message; never NULL
 * @param n    bytes at @p buf, 1 or more, LV_MSG_MAX for the longest
 * @return @p buf, "" for no message
 */
const char *lv_message(char *buf, size_t n);
/**
 * @brief Returns a delimiter's name in the language showing.
 * @param delimiter ';', ',', tab or '|'
 * @return the name, "?" for any other
 */
const char *lv_delim_text(char delimiter);
/**
 * @brief Analyses the open file with the chosen delimiter and number
 *        convention, keeping the picked columns by name.
 */
void lv_run_analysis(void);
/**
 * @brief Reduces the window's samples to a minimum and maximum row per pixel
 *        column and series, and the series' ranges.
 */
void lv_compute_spans(void);
/**
 * @brief Loads the picked columns of the open file into the plot's samples.
 */
void lv_load_data(void);
/**
 * @brief Opens the selected row: a CSV file a preset matches
 *        (log_preset.h) to the plot with the preset's columns, any other CSV
 *        file to the import view, a report to the text viewer FILES hosts
 *        (files_screen_open_text()); a folder or an oversized file is
 *        refused with a message.
 */
void lv_open_selected(void);

/* --- log_viewer_draw.c -------------------------------------------------- */

/**
 * @brief Draws the view on screen into frame buffer @p buffer_index.
 * @param c canvas drawn on
 * @param buffer_index the frame buffer, 0 or 1
 */
void lv_render(gfx_canvas_t *c, int buffer_index);

/* --- log_viewer_events.c ------------------------------------------------ */

/**
 * @brief Takes a touch event for the view on screen.
 * @param e the event
 */
void lv_event(const touch_event_t *e);
