/**
 * @file
 * @brief PLANE (SCREEN_PLANE; MODELL on a German panel), from its tile on
 *        the SERVO hub: the planes on the card, a new plane, and the plane
 *        as a drawing whose servos are given an id and a port each and the
 *        angles of RUDDER AUTO per group of surfaces.
 *
 * Its pages (plane_page_t), each a level the home tag climbs one of:
 *
 * | Page | What it shows |
 * | --- | --- |
 * | LIST | the planes of the card, 5 a page, a damaged file by name with its reason and line; NEW PLANE |
 * | TYPE | the 6 types as tiles, each with its drawing |
 * | SETUP | the name of a new plane, the counts its type asks for, the target (the bench or a servo node), the drawing as it follows them |
 * | PLANE | the drawing with a dot and a label per servo; right, the chosen one: its id by SCAN, SELECT or TYPE, its port, its group's angles |
 * | ANGLES | a row per group: up, down, tolerance, reserve, length |
 *
 * | RUNS | a batch: RUDDER AUTO, LIMIT RUN or TEST, what cannot run and why, a new batch or the plane's |
 * | BATCH | the batch step by step (plane_batch.h): the drawing with the results; right, what to do now |
 *
 * BATCH alone drives outputs, through servo_run.h: CENTER and GO are 2s
 * holds, STOP and STOP RUN act on the press, and every way off the page ends
 * what runs, the bench SAFE.
 *
 * A change is in the panel's memory until SAVE writes the plane
 * (plane_ctl.h); a new plane is written by CREATE.  The home tag on PLANE
 * with unsaved changes asks: STAY, DISCARD, SAVE.  Any other way off the
 * screen keeps the plane and its changes, and the screen comes back to them.
 *
 * SCAN takes scanned lines for the plane in place of the active servo
 * (scan_flow.h) until END SCAN: a label's id goes to the chosen position and
 * the next position without a servo is chosen.  A label read twice within
 * SERVO_SCAN_REPEAT_MS counts once.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "plane.h"
#include "plane_store.h"
#include "ui_focus.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The pages. */
typedef enum {
    PLANE_PAGE_LIST = 0, /**< the planes on the card       */
    PLANE_PAGE_TYPE,     /**< a new plane's type           */
    PLANE_PAGE_SETUP,    /**< name, counts, target         */
    PLANE_PAGE_PLANE,    /**< the drawing and its servos   */
    PLANE_PAGE_ANGLES,   /**< the angles per group         */
    PLANE_PAGE_RUNS,     /**< a batch: which run           */
    PLANE_PAGE_BATCH,    /**< a batch, servo by servo      */
    PLANE_PAGE_SUMMARY,  /**< a batch off the card, read only */
} plane_page_t;

/** @brief What covers the page. */
typedef enum {
    PLANE_POP_NONE = 0,  /**< nothing                                    */
    PLANE_POP_PORTS,     /**< the ports of the target                    */
    PLANE_POP_SERVOS,    /**< the servos the card knows                  */
    PLANE_POP_TARGET,    /**< the bench and the servo nodes              */
    PLANE_POP_LEAVE,     /**< the question on unsaved changes            */
    PLANE_POP_CHANGED,   /**< the question on a file changed on the card */
    PLANE_POP_LOSE,      /**< the question on what a save leaves out     */
    PLANE_POP_UNPLUG,    /**< the question on the ports of another target */
    PLANE_POP_DELETE,    /**< the question on DELETE                     */
    PLANE_POP_UNSAVED,   /**< BATCH is left with a result not on the card */
    PLANE_POP_KEYS,      /**< the keyboard                               */
    PLANE_POP_PAD,       /**< the keypad                                 */
} plane_pop_t;

/** @brief The controls.  Those with an argument name it. */
typedef enum {
    PLANE_C_NONE = 0,   /**< no control; the id of a press on none        */
    PLANE_C_ROW,        /**< LIST: a plane, by its row on the page        */
    PLANE_C_NEW,        /**< LIST: NEW PLANE                              */
    PLANE_C_PREV,       /**< LIST: the page before                        */
    PLANE_C_NEXT,       /**< LIST: the page after                         */
    PLANE_C_TYPE,       /**< TYPE: a type, by plane_type_t                */
    PLANE_C_CANCEL,     /**< TYPE, SETUP: no new plane                    */
    PLANE_C_NAME,       /**< SETUP: the new plane's name                  */
    PLANE_C_COUNT,      /**< SETUP: a count's value, plane_count_arg()    */
    PLANE_C_TARGET,     /**< SETUP: the target                            */
    PLANE_C_RENAME,     /**< SETUP: a saved plane's new name              */
    PLANE_C_DELETE,     /**< SETUP: a saved plane off the card            */
    PLANE_C_CREATE,     /**< SETUP: CREATE, or DONE on a saved plane      */
    PLANE_C_DOT,        /**< PLANE: a position, by plane_key_t            */
    PLANE_C_SURFACES,   /**< PLANE: back to SETUP                         */
    PLANE_C_SCAN,       /**< PLANE: SCAN                                  */
    PLANE_C_SELECT,     /**< PLANE: SELECT                                */
    PLANE_C_TYPE_ID,    /**< PLANE: TYPE                                  */
    PLANE_C_PORT,       /**< PLANE: the port                              */
    PLANE_C_ANGLES,     /**< PLANE: the group's angles                    */
    PLANE_C_POS_NAME,   /**< PLANE: a name for a servo without a surface  */
    PLANE_C_NEXT_OPEN,  /**< PLANE: the next position with something open */
    PLANE_C_SCAN_END,   /**< PLANE: END SCAN                              */
    PLANE_C_SAVE,       /**< PLANE, ANGLES: SAVE                          */
    PLANE_C_GOAL,       /**< ANGLES: a cell, plane_goal_arg()             */
    PLANE_C_DONE,       /**< ANGLES: back to the drawing                  */
    PLANE_C_POP_ROW,    /**< a list: its row on the page                  */
    PLANE_C_POP_PREV,   /**< a list: the page before                      */
    PLANE_C_POP_NEXT,   /**< a list: the page after                       */
    PLANE_C_POP_CLOSE,  /**< a list: CANCEL                               */
    PLANE_C_STAY,       /**< a question: STAY, or BACK                    */
    PLANE_C_DISCARD,    /**< a question: DISCARD, or READ AGAIN           */
    PLANE_C_KEEP,       /**< a question: SAVE, OVERWRITE and DELETE behind
                             a hold, SAVE WITHOUT THEM, or CLEAR THE PORTS */
    PLANE_C_BATCH,      /**< PLANE: BATCH                                 */
    PLANE_C_RUN,        /**< RUNS: a kind of run, by plane_run_t          */
    PLANE_C_WRITES,     /**< RUNS: LIMIT RUN's mode, 0 SEARCH, 1 SEARCH+PROG */
    PLANE_C_START,      /**< RUNS: a new batch                            */
    PLANE_C_CONTINUE,   /**< RUNS: the plane's batch goes on              */
    PLANE_C_HOLD,       /**< BATCH: the 2s hold, STOP RUN while it runs   */
    PLANE_C_AGAIN,      /**< the END: a position's REPEAT, by its key    */
    PLANE_C_REPEAT,     /**< BATCH: this servo again                      */
    PLANE_C_SKIP,       /**< BATCH: skip this position                    */
    PLANE_C_GO_ON,      /**< BATCH: the next step: NEXT, GO ON, PLUGGED IN */
    PLANE_C_PLUG,       /**< BATCH: a port to plug into, from 1           */
    PLANE_C_WAY,        /**< BATCH: which way it moved, 0 up, 1 down      */
    PLANE_C_MAKER,      /**< BATCH: the servo's maker, by plane_maker_t   */
    PLANE_C_TAKE,       /**< BATCH: another servo: go on with it          */
    PLANE_C_END_RUN,    /**< BATCH: another servo: end the run            */
    PLANE_C_PULSES,     /**< RUNS: the batch's pulses, a plane_pulses_t   */
    PLANE_C_FORGET,     /**< BATCH: ask again which way it moves          */
    PLANE_C_SAVE_AGAIN, /**< BATCH: the result to the card once more      */
    PLANE_C_CHECK,      /**< BATCH: a READY row, from 0                   */
    PLANE_C_ONLY,       /**< BATCH: run one servo alone, or all again     */
    PLANE_C_ACCEPT,     /**< BATCH: the node's own card once more         */
    PLANE_C_USE_NODE,   /**< RUNS: the plane goes to the bound node       */
    PLANE_C_LEAVE_PORT, /**< BATCH: a node's port stays as a run set it   */
    PLANE_C_SUMMARY,    /**< RUNS: the last batch's SUMMARY               */
    PLANE_C_VIEW,       /**< the END: 0 SUMMARY, 1 LIST                   */
    PLANE_C_SUM_ROW,    /**< SUMMARY: a row, from 0                       */
    PLANE_C_SUM_BACK,   /**< a row of SUMMARY: back to all of them        */
    PLANE_C_FINE_DOWN,  /**< FINE CENTER: `-`                             */
    PLANE_C_FINE_UP,    /**< FINE CENTER: `+`                             */
    PLANE_C_FINE_OK,    /**< FINE CENTER: STANDS STRAIGHT                 */
    PLANE_C_FINE_WRITE, /**< FINE CENTER: the 2s hold that writes         */
    PLANE_C_FINE_ZERO,  /**< FINE CENTER: back to 0 by the same steps     */
    PLANE_C_FINE_ADJUST, /**< FINE CENTER: `-` and `+` again after a write */
    PLANE_C_FINE_BACK,  /**< FINE CENTER: the 2s hold for the old center  */
    PLANE_C_OPEN_RUN,   /**< a row of SUMMARY: a position's run in LOGS, by
                             its key                                      */
} plane_ctl_id_t;

/** @brief The cells of a group's row. */
typedef enum {
    PLANE_CELL_UP = 0,   /**< the throw up, on a rudder to the left     */
    PLANE_CELL_DOWN,     /**< the throw down, on a rudder to the right  */
    PLANE_CELL_TOL,      /**< the tolerance                             */
    PLANE_CELL_RESERVE,  /**< the reserve                               */
    PLANE_CELL_LENGTH,   /**< the surface's length                      */
    PLANE_CELLS          /**< number of cells; not a cell               */
} plane_cell_t;

/** @brief PLANE_C_COUNT's argument. @param ask The count. @param value Its
 *         value. @return The argument. */
static inline int plane_count_arg(plane_ask_t ask, unsigned value)
{
    return (int)ask * 8 + (int)value;
}

/** @brief PLANE_C_GOAL's argument. @param g The group. @param cell The cell.
 *         @return The argument. */
static inline int plane_goal_arg(plane_group_t g, plane_cell_t cell)
{
    return (int)g * 8 + (int)cell;
}

/** @brief The screen, for the router. @return The screen, never NULL. */
const ui_screen_t *plane_screen(void);

/** @brief Its name in the language showing: PLANE, MODELL.
 *  @return The name, static text. */
const char *plane_screen_name(void);

/**
 * @brief Show a plane of the card, or one of its batches: LOGS' OPEN.  The
 *        screen is on top already.  Another plane that is held with unsaved
 *        changes is asked about first (LEAVE); STAY and the home tag drop the
 *        wish.
 * @param name  The plane, its folder's name.
 * @param batch The batch's number, for its SUMMARY; under 0 the plane alone.
 */
void plane_screen_show(const char *name, int batch);

/** @brief Repaint it on the next frame. */
void plane_screen_invalidate(void);

/** @brief The page showing. @return A plane_page_t. */
plane_page_t plane_screen_page(void);

/** @brief What covers it.
 *  @return A plane_pop_t, the one for none while nothing does. */
plane_pop_t plane_screen_pop(void);

/** @brief The position chosen on PLANE. @return It; PLANE_K_NONE without. */
plane_key_t plane_screen_chosen(void);

/**
 * @brief Whether a batch works off a hold: CENTERING over its ports, the
 *        wait between two of them included, or a run.  Every ON and ARM
 *        asked meanwhile goes back to that hold.
 * @return true from the hold to the last port's end
 */
bool plane_screen_batch_driven(void);

/** @brief Whether SCAN waits for labels. @return true until END SCAN. */
bool plane_screen_scanning(void);

/**
 * @brief Where a control that shows now is.
 * @param id  The control.
 * @param arg Its argument; 0 for one without.
 * @return Its rectangle in the body; empty for one that does not show.
 */
gfx_rect_t plane_screen_part(plane_ctl_id_t id, int arg);

/**
 * @brief A scanned line, offered to the screen before the scan flow runs it.
 * @param line     The line.
 * @param too_long The scanner cut it.
 * @param now_ms   The millisecond clock.
 * @return true when SCAN waited and the line was the screen's.
 */
bool plane_screen_scan(const char *line, bool too_long, uint32_t now_ms);

/**
 * @brief The driver's answer to a read, a save, a rename or a deletion
 *        (plane_ctl.h).
 * @param op   PLANE_REQ_READ, _SAVE, _RENAME or _DELETE.
 * @param st   How the card answered.
 * @param file How the file read; NULL without one.
 */
void plane_screen_answer(plane_req_op_t op, plane_st_t st,
                         const plane_file_res_t *file);

/**
 * @brief The driver's answer to plane_ctl_ask_look().
 * @param st   How the card answered.
 * @param file How the file read; NULL without one.
 */
void plane_screen_looked(plane_st_t st, const plane_file_res_t *file);

/**
 * @brief The driver's answer to plane_ctl_ask_new_id(): the servo that asked
 *        for it takes the id.
 * @param st How the card answered.
 * @param id The id, its folder made; read with PLANE_ST_OK alone.
 */
void plane_screen_new_id(plane_st_t st, const char *id);

/** @brief A list was read (plane_ctl.h): a press on a row of the one before
 *         is off, so its release takes no other row. */
void plane_screen_listed(void);

/** @brief The card is gone or another is in: the driver's lists are empty. */
void plane_screen_card_changed(void);

/**
 * @brief The screen's items for the M5Stack Dial.
 * @param out Receives them.
 * @return false while the keyboard shows.
 */
bool plane_screen_focus(ui_focus_list_t *out);

#ifdef __cplusplus
}
#endif
