/**
 * @file
 * @brief The batch of the PLANE screen: its driver, plane_batch_run.c, which
 *        ties the steps (plane_batch.h) to the runs (servo_run.h) and to the
 *        card (plane_ctl.h); its controls, plane_batch_parts.c; the drawing,
 *        plane_batch_draw.c.  Private to shared/ui/plane.
 *
 * The driver's frame (pb_tick()) does one thing at a time: it puts the
 * configuration the step needs in force, watches the run and its asks, takes
 * the result, and hands both files to the card.  It starts nothing: a start is
 * pb_press() and the completed hold, and CENTER's next port, which
 * servo_run_center_next() allows on the first port's hold.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "plane_batch.h"
#include "plane_batch_file.h"
#include "plane_int.h"
#include "servo_run.h"

/** @brief The idle current of the servos plugged in that is named, mA:
 *         chosen, not measured. */
#define PB_IDLE_MA 200u
/** @brief READY rows at most. */
#define PB_ROWS 7
/** @brief Bytes of a reason kept for the list at the END. */
#define PB_SAID 64
/** @brief How long a row's port waits to be ready before the hold is asked
 *         again, ms. */
#define PB_NEXT_MS 2500

/** @brief How the batch's file stands, for RUNS. */
typedef enum {
    PB_FILE_NONE = 0,  /**< the plane has no batch                       */
    PB_FILE_READING,   /**< asked                                        */
    PB_FILE_READY,     /**< read                                         */
    PB_FILE_MISSING,   /**< not on the card: the plane's results stand   */
    PB_FILE_BAD,       /**< refused, or the card does not read           */
} pb_file_t;

/** @brief What is on its way to the card. */
typedef enum {
    PB_SAVE_NONE = 0,  /**< nothing                 */
    PB_SAVE_ROWS,      /**< the batch's file        */
    PB_SAVE_PLANE,     /**< the plane's             */
} pb_save_t;

/** @brief Why a position's run was kept back on its first move, beside
 *         plane_move_t: the node's axis is known since. */
#define PB_MOVE_TURNED ((uint8_t)PLANE_MOVE_DIRECTION + 1u)

/** @brief A READY row. */
typedef struct {
    const char *label;     /**< the label                               */
    char        value[32]; /**< the tag's text                          */
    char        why[128];  /**< the whole reason, "" for a row met      */
    bool        bad;       /**< it keeps the hold back                  */
    bool        warn;      /**< to be looked at                         */
} pb_check_t;

/** @brief The driver's state. */
typedef struct {
    bool          on;       /**< BATCH shows, its steps in @c b          */
    plane_batch_t b;        /**< the steps                               */
    uint8_t       run;      /**< RUNS' choice, a plane_run_t             */
    bool          writes;   /**< RUNS' choice for LIMIT RUN              */
    uint8_t       file;     /**< a pb_file_t                             */
    plane_file_res_t bad;   /**< PB_FILE_BAD: why                        */
    uint8_t       bad_st;   /**< and how the card answered, plane_st_t   */
    bool          starting; /**< a new batch is on its way to the card   */
    /* the run */
    bool          set;      /**< the configuration below is in force     */
    plane_key_t   set_key;  /**< its position                            */
    uint8_t       set_kind; /**< its servo_run_kind_t                    */
    uint8_t       set_err;  /**< servo_run_cfg_err_t of the last refusal */
    bool          chain;    /**< CENTERING's next port waits to start    */
    float         chain_s;  /**< since, s                                */
    uint32_t      beat;     /**< counts 0.2s while something is driven: the
                                 plot and the angle are drawn anew       */
    float         beat_s;   /**< to the next, s                          */
    bool          ran;      /**< the step's run was started              */
    ui_hold_t     hold;     /**< CENTER's and GO's hold                  */
    servo_run_status_t st;  /**< the run's state                         */
    bool          ask;      /**< @c asked waits for a person             */
    servo_run_ask_t asked;  /**< what it asks                            */
    uint8_t       move;     /**< a plane_move_t or PB_MOVE_TURNED that ended
                                 the run; PLANE_MOVE_OK for none         */
    bool          up_neg;   /**< the run's angle is negative for up      */
    bool          have;     /**< @c res is the step's                    */
    servo_run_result_t res; /**< the last end                            */
    uint8_t       plug;     /**< PLUG's port; 0 none proposed yet        */
    char          said[PLANE_KEYS][PB_SAID]; /**< why each position's last run
                                 ended, in the language of then; "" for none
                                 and one of before this visit            */
    pb_check_t    row[PB_ROWS]; /**< READY's rows                        */
    uint8_t       rows;     /**< how many                                */
    /* the card */
    bool          owed;     /**< something is to be written              */
    uint8_t       saving;   /**< a pb_save_t                             */
    uint8_t       failed;   /**< plane_st_t of the last failure; OK none */
} pb_t;

/** @brief The one instance, plane_batch_run.c's. */
extern pb_t pb;

/* ---------------------------------------------------- plane_batch_run.c */

/** @brief RUNS opens: the plane's last batch is read. */
void pb_open_runs(void);
/** @brief START A NEW BATCH. */
void pb_start(void);
/** @brief CONTINUE BATCH. */
void pb_continue(void);
/** @brief Off the page: what runs ends, the bench SAFE. */
void pb_close(void);
/** @brief The frame.  @param dt_s Its time, s. */
void pb_tick(float dt_s);
/** @brief What the batch shows, as one number: a change repaints the page.
 *  @return it */
uint32_t pb_signature(void);
/** @brief Whether a pulse is driven or on its way.  @return true then */
bool pb_driven(void);
/** @brief STOP RUN.  @return whether there was something to stop */
bool pb_stop(void);
/** @brief Touches were lost: the hold goes, and what runs ends. */
void pb_cancel(void);
/** @brief The DOWN on the hold: it begins, or its reason goes to the band.
 *  @return whether it began */
bool pb_press(void);
/** @brief Whether the hold may begin.  @return true then */
bool pb_ready(void);
/** @brief REPEAT. */
void pb_repeat(void);
/** @brief SKIP. */
void pb_skip(void);
/** @brief The step's one way on: NEXT, GO ON, PLUGGED IN, IT LIES. */
void pb_go_on(void);
/** @brief A dot tapped.  @param key The position. */
void pb_to(plane_key_t key);
/** @brief UP or DOWN tapped.  @param went PLANE_THROW_UP or _DOWN. */
void pb_way(unsigned went);
/** @brief The question on another servo.  @param take Go on with it. */
void pb_other(bool take);
/** @brief The maker chosen.  @param maker A plane_maker_t. */
void pb_maker(uint8_t maker);
/** @brief The direction is asked anew at the next run. */
void pb_forget(void);
/** @brief SAVE AGAIN. */
void pb_save_again(void);
/**
 * @brief The driver's answer, offered to the batch first.
 * @param op   The request.
 * @param st   How the card answered.
 * @param file How the file read; NULL without one.
 * @return true when it was the batch's.
 */
bool pb_answer(plane_req_op_t op, plane_st_t st, const plane_file_res_t *file);
/** @brief Whether the maker of the position's servo has to be asked.
 *  @return true while it is not known */
bool pb_asks_maker(void);
/** @brief Whether a kind of run cannot run on this bench.
 *  @param run The kind.  @return why; NULL when it can */
const char *pb_run_why(plane_run_t run);

/* -------------------------------------------------- plane_batch_parts.c */

/** @brief The controls of RUNS and BATCH.
 *  @param out Receives them.  @param n Entries in it.  @param max Its room.
 *  @return Entries in it now. */
int pb_parts(plane_part_t *out, int n, int max);
/** @brief The place of READY row @p i.  @param i From 0.  @return It. */
gfx_rect_t pb_check_rect(int i);
/** @brief A control tapped.  @param p It.  @return false for another's. */
bool pb_act(const plane_part_t *p);
/** @brief A control's words, for the drawing and the M5Stack Dial.
 *  @param id The control.  @param arg Its argument.
 *  @param buf Room for a text that is put together.  @param n Its bytes.
 *  @return The text; "" for another's. */
const char *pb_label(plane_ctl_id_t id, int arg, char *buf, size_t n);

/* --------------------------------------------------- plane_batch_draw.c */

/** @brief Why a run was kept back on its first move, short.
 *  @param move @c pb_t.move.  @return The text; "" for OK. */
const char *pb_move_text(uint8_t move);

/** @brief RUNS.  @param c The canvas of the body. */
void pb_draw_runs(gfx_canvas_t *c);
/** @brief BATCH.  @param c The canvas of the body. */
void pb_draw_batch(gfx_canvas_t *c);
/** @brief The drawing's card, shared with PLANE (plane_draw.c): the plane,
 *         its dots and labels.
 *  @param c The canvas.  @param chosen The marked position. */
void pl_draw_art(gfx_canvas_t *c, plane_key_t chosen);
