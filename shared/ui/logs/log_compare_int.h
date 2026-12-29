/**
 * @file
 * @brief LOGS' comparison of up to 4 files of one kind: the slots, the
 *        COMPARE panel and its choice list of files, and what
 *        log_compare.c (the slots, the loads, the scales and the touches)
 *        and log_compare_draw.c (the drawing) call in one another and the
 *        log viewer calls in them.
 *
 * Slot 0 is the file the graph shows (log_graph_int.h), the reference.
 * Slots 1 to 3 each hold one more file of the same folder and the same
 * kind, loaded with the reference's columns by name.  With a file in a
 * slot past 0 the graph is a comparison: one quantity at a time
 * (LC_QTY), a colour, a line pattern and a number a file, one y scale and
 * one x scale over all the files, the 4 chips the files' legend.
 *
 * | File | Colour | Line | Width |
 * | --- | --- | --- | --- |
 * | 1, the reference | UI_C_FILE_1 | solid | 2px |
 * | 2 | UI_C_FILE_2 | dashed, 8 on 4 off | 1px |
 * | 3 | UI_C_FILE_3 | dotted, 2 on 3 off | 1px |
 * | 4 | UI_C_FILE_4 | dash-dot, 8 on 3 off 2 on 3 off | 1px |
 *
 * The pattern runs along x: a pixel column is drawn or not.
 * tools/check_palette.py holds the 4 colours at least 28 apart (CIE76)
 * under protanopia, deuteranopia and tritanopia in both themes.
 *
 * An XY file (LIMIT, RUDDR) is drawn over its x column, a line a trace
 * (log_marks.h); a time file (ATEST, SERVO, MOTOR, SUPPL) over its time
 * from its first row, so the runs are aligned at their first rows, and a
 * step in time longer than the larger of 3 median row intervals and 0.5s
 * breaks its line.  The matched range, the part of x every file covers,
 * is a bar under the plot.
 *
 * Included after log_graph_int.h.  What one file calls in another carries
 * the prefix lc_.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "log_info.h"
#include "log_graph_int.h"

/** @brief The files a comparison holds, the reference included. */
#define LC_FILES 4

/** @brief lc_slot_t.differ: another meter than the reference's. */
#define LC_DIFF_METER 0x01u
#define LC_DIFF_ANGLE 0x02u  /**< Another angle source. */
#define LC_DIFF_VOLT  0x04u  /**< A set voltage more than 0.1V apart. */
/** @brief Set voltages further apart than this differ, mV. */
#define LC_VOLT_APART_MV 100L

/**
 * @brief The COMPARE panel over the chips and the plot, 8px above the
 *        footer: its title, 4 rows of 56px at a pitch of LC_ROW_P, DONE
 *        at its foot on the right and the refusal's line left of DONE.
 */
#define LC_PANEL   gfx_rect_make(LV_L, CHIP_Y, LV_W, FOOT_Y - 8 - CHIP_Y)
#define LC_ROW_P   64                        /**< A row's pitch. */
#define LC_ROW_H   UI_CHOICE_ROW_H           /**< A row's height, 56px. */
#define LC_ROW_Y0  (CHIP_Y + 40)             /**< The first row's top. */
/** @brief The panel's row @p i, 0 the reference. */
#define LC_ROW(i)  gfx_rect_make(LV_L + 8, LC_ROW_Y0 + (i) * LC_ROW_P, \
                                 LV_W - 16, LC_ROW_H)
/** @brief DONE's top: 52px tall, 8px inside the panel's foot. */
#define LC_DONE_Y  (FOOT_Y - 8 - 8 - FOOT_H)
/** @brief DONE: 140 x 52px at the panel's foot on the right. */
#define LC_DONE    gfx_rect_make(LV_R - 8 - 140, LC_DONE_Y, 140, FOOT_H)
/** @brief The refusal's line, 12 x 24, left of DONE. */
#define LC_MSG_X   (LV_L + 16)
#define LC_MSG_Y   (LC_DONE_Y + (FOOT_H - 24) / 2)  /**< Its top. */

/**
 * @brief The choice list of files over the panel: up to LC_PICK_ROWS
 *        rows of UI_CHOICE_ROW_H, 4px in from its edges, LC_PICK_W px
 *        wide, right-aligned over the rows' chevrons, from LC_PICK_Y; as
 *        tall as its rows (lc_pick_box()).  A drag scrolls it; a tap picks
 *        the row; a press beside it closes it.
 */
#define LC_PICK_ROWS 7
#define LC_PICK_W    720                                  /**< Its width. */
#define LC_PICK_H    (LC_PICK_ROWS * UI_CHOICE_ROW_H + 8) /**< Its height. */
#define LC_PICK_X    (LV_R - LC_PICK_W)                    /**< Its left. */
#define LC_PICK_Y    (CHIP_Y + 4)                          /**< Its top. */
/** @brief The list's row @p i on screen. */
#define LC_PICK_ROW(i) gfx_rect_make(LC_PICK_X + 4, \
                                     LC_PICK_Y + 4 + (i) * UI_CHOICE_ROW_H, \
                                     LC_PICK_W - 8, UI_CHOICE_ROW_H)

/** @brief QUANTITY in the footer while a comparison shows: 200 x 52px in
 *         the place of - and +, which a comparison does not offer; the
 *         cursor's line stands in the label row (log_cursors.c). */
#define LC_QTY_X   (LV_L + 356)
#define LC_QTY     gfx_rect_make(LC_QTY_X, FOOT_Y, 200, FOOT_H)  /**< It. */

/** @brief The px a chip keeps free at its top right for the "!" tag or
 *         the guide's badge of 28px. */
#define LC_CHIP_FREE 34
/** @brief A file's number at its line's right end: 8 x 16 on a box. */
#define LC_NUM_W   12
#define LC_NUM_H   18  /**< Its height. */

_Static_assert(LC_ROW_Y0 + 3 * LC_ROW_P + LC_ROW_H + 8 <= LC_DONE_Y,
               "the panel's 4 rows end 8px above DONE");
_Static_assert(LC_DONE_Y + FOOT_H + 8 <= FOOT_Y,
               "DONE ends 8px above the footer");
_Static_assert(LC_PICK_Y + LC_PICK_H <= FOOT_Y - 8,
               "the choice list ends 8px above the footer");
_Static_assert(LC_ROW_H >= UI_TAP_MIN, "a panel row is a finger tall");
_Static_assert(LC_QTY_X == LV_L + 148 + 2 * 104
               && LC_QTY_X + 200 == LV_L + 148 + 3 * 104 + 96,
               "QUANTITY covers - and + exactly");

/** @brief One file of a comparison. */
typedef struct {
    bool used;                       /**< the slot holds a file          */
    bool off;                        /**< a chip tap switched it off     */
    char name[LOG_VIEWER_NAME_MAX];  /**< its name                       */
    char date[20];                   /**< its date as the list shows it  */
    log_info_t info;                 /**< its `info` cell (log_info.h)   */
    bool has_info;                   /**< the file has the cell          */
    double set_v;                    /**< its first `set (V)`            */
    bool has_set;                    /**< it has the column              */
    unsigned differ;                 /**< LC_DIFF_ bits against file 1   */
    /** @brief Slots 1 to 3: the build of the reference's columns, found
     *         by name; slot 0 uses the plot's own (s.data). */
    log_data_t data;
    /** @brief Per reference series k, this file's series, -1 without. */
    int map[LOG_MAX_SERIES];
    /** @brief Slots 1 to 3 of an XY file: per row, its trace byte
     *         (log_markset_t.row), from log_mem_alloc(); NULL otherwise. */
    uint8_t *row;
    log_trace_t trace[LOG_TRACES_MAX];  /**< its traces                  */
    float xmin;                      /**< its lowest x drawn             */
    float xmax;                      /**< its highest                    */
    bool any_x;                      /**< it draws a row                 */
} lc_slot_t;

/** @brief What a press on the comparison is on. */
typedef enum {
    LC_PRESS_NONE = 0,  /**< no press                              */
    LC_PRESS_CHIP,      /**< a file's chip: lc.press_at             */
    LC_PRESS_PLOT,      /**< the plot: the cursor follows           */
    LC_PRESS_QTY,       /**< QUANTITY                               */
    LC_PRESS_ROW,       /**< a row of the panel: lc.press_at        */
    LC_PRESS_DONE,      /**< DONE                                   */
    LC_PRESS_PICK,      /**< the choice list: a row or a drag       */
    LC_PRESS_SHUT       /**< the press that closed a list or panel  */
} lc_press_t;

/** @brief The most rows the choice list holds: NONE, NEWER FILES, a page
 *         of the folder and OLDER FILES. */
#define LC_PICK_MAX (LOG_VIEWER_MAX_FILES + 3)

/** @brief What a row of the choice list does. */
typedef enum {
    LC_PICK_NONE = 0,  /**< empties the slot                   */
    LC_PICK_NEWER,     /**< reads the page before              */
    LC_PICK_OLDER,     /**< reads the page after               */
    LC_PICK_FILE       /**< loads the file: lc.files[index]    */
} lc_pick_kind_t;

/** @brief One row of the choice list. */
typedef struct {
    lc_pick_kind_t kind;  /**< what it does                     */
    int index;            /**< LC_PICK_FILE: its entry          */
} lc_pick_t;

/** @brief The comparison's state. */
typedef struct {
    lc_slot_t slot[LC_FILES];        /**< the files; 0 the reference     */
    int qty;                         /**< the quantity: a series of the
                                          reference, lg_k0() on         */
    bool panel;                      /**< the COMPARE panel is open      */
    int picking;                     /**< the slot whose list is open,
                                          -1 none                       */
    /* The choice list's page of the folder. */
    log_viewer_file_t files[LOG_VIEWER_MAX_FILES];  /**< the page        */
    int n_files;                     /**< entries on it                  */
    int n_card;                      /**< entries the folder holds       */
    int ahead;                       /**< entries ahead of the page      */
    lc_pick_t pick[LC_PICK_MAX];     /**< the list's rows                */
    int n_pick;                      /**< how many                       */
    int pick_scroll;                 /**< the first row shown            */
    /* The press. */
    lc_press_t press;                /**< what it is on                  */
    int press_at;                    /**< its chip, row or list row      */
    uint8_t press_id;                /**< the contact that holds it      */
    int16_t press_y0;                /**< where it came down, y          */
    int press_scroll0;               /**< the list's scroll then         */
    bool dragged;                    /**< it scrolled the list           */
    /* The refusal the panel shows: a text, a file's name. */
    ui_text_id_t msg;                /**< the text, TX_COUNT for none    */
    char msg_name[LOG_VIEWER_NAME_MAX];  /**< the name it formats        */
    char msg_col[LOG_NAME_MAX];      /**< the column a unit refusal names */
    /* The scales. */
    float xlo;                       /**< x's left end                   */
    float xhi;                       /**< x's right end                  */
    float ylo;                       /**< the quantity's foot            */
    float yhi;                       /**< its top                        */
    bool matched;                    /**< every file covers some x       */
    float mlo;                       /**< the matched range's left end   */
    float mhi;                       /**< its right end                  */
} lc_state_t;

/** @brief The comparison's state, in log_compare.c. */
extern lc_state_t lc;

/* --- log_compare.c ------------------------------------------------------ */

/**
 * @brief The files the comparison takes: 4; 3 on RUDDER AUTO's file, whose
 *        SEARCH and STEPS tabs keep the fourth chip's place.
 * @return 3 or 4.
 */
int lc_files(void);

/**
 * @brief The choice list's box: as tall as its rows, LC_PICK_ROWS at most.
 * @return the box.
 */
gfx_rect_t lc_pick_box(void);

/**
 * @brief Whether the graph shows a comparison: the graph is on and a slot
 *        past 0 holds a file.
 * @return true while it does.
 */
bool lc_shown(void);
/**
 * @brief Whether a chip of the comparison takes a press in chip slot
 *        @p slot.
 * @param slot The slot, 0 to 3.
 * @return true when a file's chip stands there.
 */
bool lc_slot_pressed(int slot);

/** @brief Every slot emptied and freed, the panel and the list shut. */
void lc_clear(void);

/**
 * @brief The preset a file of @p id compares with: RUDDR's two pictures
 *        are one file, and a SERVO run over its pulse is a SERVO run.
 * @param id  The preset.
 * @return the preset, RUDDR's SEARCH for both of RUDDR's, SERVO for both
 *         of SERVO's.
 */
log_preset_id_t lc_family(log_preset_id_t id);

/**
 * @brief Whether two set voltages are one condition: at most
 *        LC_VOLT_APART_MV apart in whole millivolts.  The rule of P6c's
 *        log_fig_same_set(), which this branch does not hold yet.
 * @param a  One, V.
 * @param b  The other, V.
 * @return true when they are the same condition.
 */
bool lc_same_set(double a, double b);

/**
 * @brief Row @p i's markset bits in file @p f: its trace and its turn
 *        (log_markset_t.row), for the link rule (log_link_step()).
 * @param f  The file.
 * @param i  The row.
 * @return the bits; trace 0 on a time graph, LOG_TRACE_NONE past the rows.
 */
unsigned lc_row_bits(int f, int i);

/**
 * @brief Free what slot @p sl holds and empty it.
 * @param sl  The slot; slot 0's data is the plot's and not freed.
 */
void lc_slot_free(lc_slot_t *sl);

/**
 * @brief How many slots past 0 hold a file.
 * @return 0 to LC_FILES - 1.
 */
int lc_others(void);

/** @brief The scales over every file in a slot, switched off or not: x
 *         unpadded from the lowest x drawn to the highest, the quantity
 *         padded 6% each way and never across zero; the matched range. */
void lc_scale(void);

/**
 * @brief The quantity shown first: the reference's `current`, else its
 *        first series.
 * @return the series.
 */
int lc_first_qty(void);

/**
 * @brief Put @p name in slot @p f: loaded first, then the slot's file
 *        freed and replaced.  A refused file leaves every slot as it was
 *        and the panel says why.
 * @param f     The slot, 1 to LC_FILES - 1.
 * @param name  The file.
 * @param ent   Its entry in the list, for the date; or NULL.
 * @return true when it took the slot.
 */
bool lc_place(int f, const char *name, const log_viewer_file_t *ent);

/** @brief Slot 0 takes the open file: its name, date, `info` cell and
 *         first `set (V)`, read from the card. */
void lc_take_reference(void);

/** @brief After the plot loaded the reference again (RUDDR's other
 *         picture, MORE > COLUMNS' PLOT): a press held is cancelled, the
 *         slots loaded again with its columns, or emptied when the graph
 *         is off. */
void lc_sync(void);

/**
 * @brief A file of the open file's folder was deleted: the slot that holds
 *        it is emptied.
 * @param dir   The folder.
 * @param name  The file.
 */
void lc_forget(const char *dir, const char *name);

/** @brief MORE > COMPARE: the panel opens, the reference's own `info`
 *         cell read. */
void lc_open_panel(void);

/**
 * @brief Take a touch for the comparison: the panel and its list while
 *        open, else the chips, the plot and QUANTITY while a comparison
 *        shows.
 * @param e  The event.
 * @return true when the comparison took it.
 */
bool lc_event(const touch_event_t *e);

/** @brief A press under way is abandoned. */
void lc_cancel(void);

/**
 * @brief The home tag over the panel: the list closes, else the panel.
 * @return true when it closed one.
 */
bool lc_back(void);

/**
 * @brief The file's colour.
 * @param f  The file, 0 to LC_FILES - 1.
 * @return the colour.
 */
gfx_color_t lc_color(int f);

/**
 * @brief Whether file @p f's line is drawn in pixel column @p x.
 * @param f  The file.
 * @param x  The column, from the plot's left.
 * @return true where its pattern is on.
 */
bool lc_pattern_on(int f, int x);

/**
 * @brief File @p f's data: slot 0's the plot's own.
 * @param f  The file.
 * @return its data; NULL for an empty slot.
 */
const log_data_t *lc_data(int f);

/**
 * @brief File @p f's x of row @p i: the x column on an XY file, the time
 *        from its first row on a time file, the row's number without a
 *        time column.
 * @param f  The file.
 * @param i  The row.
 * @return the x.
 */
float lc_x(int f, int i);

/**
 * @brief Whether file @p f draws row @p i: in a trace on an XY file, every
 *        row on a time file.
 * @param f  The file.
 * @param i  The row.
 * @return true when drawn.
 */
bool lc_drawn(int f, int i);

/**
 * @brief File @p f's trace of row @p i on an XY file.
 * @param f  The file.
 * @param i  The row.
 * @return the trace, LOG_TRACE_NONE for none; 0 on a time file.
 */
int lc_trace_of(int f, int i);

/**
 * @brief File @p f's value of the quantity shown at row @p i.
 * @param f  The file.
 * @param i  The row.
 * @return the value; NAN where it has none.
 */
float lc_value(int f, int i);

/**
 * @brief As lc_value(), of a cell that is a number only: the value at the
 *        cursor.
 * @param f  The file.
 * @param i  The row.
 * @return the value; NAN where the trace holds the value before it.
 */
float lc_measured(int f, int i);

/**
 * @brief The row of file @p f whose x stands nearest @p x, of its rows
 *        drawn; the first in the file's order of equals.
 * @param f  The file.
 * @param x  The x.
 * @return the row, -1 for none.
 */
int lc_row_near(int f, float x);

/**
 * @brief The pixel column of @p x on the comparison's x scale.
 * @param x  The x.
 * @return the column, PV_X to PV_X + PV_W - 1.
 */
int lc_x_px(float x);

/**
 * @brief The pixel row of @p v on the comparison's y scale.
 * @param v  The value.
 * @return the row, PV_Y to PV_Y + PV_H - 1.
 */
int lc_y_px(float v);

/**
 * @brief The x at the cursor: the reference's row s.cursor.
 * @return the x.
 */
float lc_cursor_x(void);

/* --- log_compare_draw.c ------------------------------------------------- */

/**
 * @brief Draw the comparison between the summary line and the footer:
 *        the files' chips, the plot with each file's line and number, the
 *        cursor, the matched range and the labels.
 * @param c  The canvas.
 */
void lc_render(gfx_canvas_t *c);

/**
 * @brief The cursor's line of the footer: the x column's name and value on
 *        an XY file, the time on a time file, the row's number on a time
 *        file without a time column (log_has_time()).
 * @param line  Takes the line.
 * @param n     Bytes at @p line.
 */
void lc_cursor_text(char *line, size_t n);

/**
 * @brief The footer's second line: the first file whose cells did not all
 *        read, and how many did not.
 * @param line  Takes the line.
 * @param n     Bytes at @p line.
 * @return false when every file's cells read.
 */
bool lc_unreadable_text(char *line, size_t n);

/**
 * @brief Draw QUANTITY into the footer, where - and + stand.
 * @param c  The canvas.
 */
void lc_render_footer(gfx_canvas_t *c);

/**
 * @brief Draw the COMPARE panel and its choice list while open.
 * @param c  The canvas.
 */
void lc_render_panel(gfx_canvas_t *c);
