/**
 * @file
 * @brief The batch of the PLANE screen: its driver, plane_batch_run.c, which
 *        ties the steps (plane_batch.h) to the runs (servo_run.h);
 *        what a run needs, plane_batch_ready.c; FINE CENTER,
 *        plane_batch_fine.c; the card (plane_ctl.h),
 *        plane_batch_card.c; the reasons in words, plane_batch_why.c;
 *        its controls, plane_batch_parts.c; the drawing,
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
#include "plane_fine_int.h"
#include "plane_int.h"
#include "servo_run.h"

/** @brief The idle current of the servos plugged in that is named, mA:
 *         chosen, not measured. */
#define PB_IDLE_MA 200u
/** @brief READY rows at most. */
#define PB_ROWS 9
/** @brief A standard servo's highest supply, 0.1V: a TEST past it is named
 *         before the hold. */
#define PB_STD_DV 60u
/** @brief What every run but TEST feeds a servo with, 0.1V. */
#define PB_RUN_DV 50u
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
 *         plane_move_t: the run did not take the hinge line. */
#define PB_MOVE_NO_LINE ((uint8_t)PLANE_MOVE_ASKEW_NODE + 1u)

/** @brief The bytes of a READY row's reason with its end. */
#define PB_WHY_SIZE 160

/** @brief A READY row. */
typedef struct {
    const char *label;     /**< the label                               */
    char        value[32]; /**< the tag's text                          */
    char        why[PB_WHY_SIZE]; /**< the whole reason, "" for a row met */
    bool        bad;       /**< it keeps the hold back                  */
    bool        warn;      /**< to be looked at: amber                  */
    bool        live;      /**< its output is on: the value says so     */
    bool        waits;     /**< with bad: it ends by itself, named last */
    bool        level;     /**< the surface is too steep: LAY LEVEL     */
    bool        keep;      /**< it stays when the card is short of room */
} pb_check_t;

/** @brief The driver's state. */
typedef struct {
    bool          on;       /**< BATCH shows, its steps in @c b          */
    plane_batch_t b;        /**< the steps                               */
    uint8_t       run;      /**< RUNS' choice, a plane_run_t             */
    bool          writes;   /**< RUNS' choice for LIMIT RUN              */
    uint8_t       pulses;   /**< RUNS' choice, a plane_pulses_t; its COUNT
                                 while the last batch's are not known    */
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
    char          feed[32]; /**< what SUPPLY says of the voltages now    */
    char          held[32]; /**< and said as the hold began              */
    servo_run_status_t st;  /**< the run's state                         */
    bool          ask;      /**< @c asked waits for a person             */
    servo_run_ask_t asked;  /**< what it asks                            */
    uint8_t       move;     /**< a plane_move_t or PB_MOVE_NO_LINE that ended
                                 the run; PLANE_MOVE_OK for none         */
    bool          have;     /**< @c res is the step's                    */
    servo_run_result_t res; /**< the last end                            */
    bool          way_new;  /**< @c way is what a person said in the run
                                 now; the plane gets it with a PASS      */
    plane_learned_t way;    /**< it                                      */
    uint8_t       set_axis; /**< the node's axis the configuration reads,
                                 then the one next to the hinge line     */
    float         turn_deg; /**< the first move's turn about that line, ° */
    bool          line;     /**< the run reads the angle about the hinge
                                 line                                     */
    float         off_deg;  /**< that line off the node's axis, °        */
    float         steep_s;  /**< the node answered too far off level for an
                                 angle within the last second of the run:
                                 counts down, s                          */
    uint8_t       plug;     /**< PLUG's port; 0 none proposed yet        */
    bool          only;     /**< CENTER: the next dot tapped runs alone  */
    uint8_t       row_n;    /**< servos in CENTER's row as its hold ended */
    pb_check_t    row[PB_ROWS]; /**< READY's rows                        */
    uint8_t       rows;     /**< how many                                */
    /* the card */
    bool          owed;     /**< something is to be written              */
    uint32_t      owed_for; /**< the plane it is of, plane_ctl_held()    */
    bool          force;    /**< onto a card whose plane is another      */
    bool          tell;     /**< a result is among it: said once saved   */
    uint32_t      alert;    /**< the band's number of the last refusal, 0
                                 none                                    */
    bool          leave_after; /**< BATCH is left once it is saved       */
    uint8_t       saving;   /**< a pb_save_t                             */
    uint8_t       failed;   /**< plane_st_t of the last failure; OK none */
    plane_fine_view_t fine; /**< FINE CENTER's page over the step's      */
    bool          over;     /**< CENTERING or RUNNING: the run is over, its
                                 outputs go off or are and the port goes back;
                                 fine.power says how far                 */
} pb_t;

/** @brief The one instance, plane_batch_run.c's. */
extern pb_t pb;

/* ---------------------------------------------------- plane_batch_run.c */

/** @brief The batch's step.  @return A plane_step_t. */
plane_step_t pb_step(void);
/** @brief The row of the position the step is about.  @return It; the first
 *         one's for none. */
plane_row_t *pb_row_now(void);
/** @brief Whether CENTER's hold is for one servo: the step's own, or the row
 *         before the first servo with one left in it.
 *  @return true when CENTER's hold is for one servo */
bool pb_center_one(void);
/** @brief A servo whose values are back in it (servo_run_put_back()) is no
 *         longer to be restored.  @return whether a row changed */
bool pb_put_back(void);
/** @brief The configuration went under the run: an error's end. */
void pb_run_lost(void);
/** @brief Off the page: what runs ends, the bench SAFE. */
void pb_close(void);
/** @brief The frame.  @param dt_s Its time, s. */
void pb_tick(float dt_s);
/** @brief What the batch shows, as one number: a change repaints the page.
 *  @return the number; a new value means another picture */
uint32_t pb_signature(void);
/** @brief Whether the angle node's face is more than PLANE_TILT_DEG off
 *         level (servo_run_node_tilt()): no run starts.
 *  @return true when the angle node's face is more than PLANE_TILT_DEG off
 *          level (servo_run_node_tilt()) */
bool pb_steep(void);
/** @brief Whether a pulse is driven or on its way.
 *  @return true when a pulse is driven or on its way */
bool pb_driven(void);
/** @brief STOP RUN.  @return whether there was something to stop */
bool pb_stop(void);
/** @brief Touches were lost: the hold goes, and what runs ends. */
void pb_cancel(void);
/** @brief The DOWN on the hold: it begins, or its reason goes to the band.
 *  @return whether it began */
bool pb_press(void);
/** @brief Whether the hold may begin.  @return true when the hold may begin */
bool pb_ready(void);
/** @brief REPEAT. */
void pb_repeat(void);
/** @brief SKIP. */
void pb_skip(void);
/** @brief The step's one way on: NEXT, GO ON, PLUGGED IN, IT LIES. */
void pb_go_on(void);

/** @brief PLUG names a port: it is kept in the batch's file as one to look
 *         at, before anybody touches a plug.
 *  @param port The port, from 1. */
void pb_plug_choose(unsigned port);
/** @brief ONLY ONE SERVO: the next dot tapped runs alone; again, all. */
void pb_only(void);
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
/** @brief The direction of the position now: what a person said in the run,
 *         else the plane's.  @return It; not known for none. */
const plane_learned_t *pb_way_now(void);
/* --------------------------------------------------- plane_batch_fine.c */

/** @brief Which way a KST servo's center turns it; SERVO_FINE_KST_SIGN until
 *         this is called.  With SERVO_FINE_SIGN_NONE no batch has a FINE
 *         CENTER.  @param sign A servo_fine_sign_t. */
void pb_fine_sign(uint8_t sign);
/** @brief The positions that have a FINE CENTER still to come, to the
 *         steps. */
void pb_fine_want(void);
/** @brief Whether the step is FINE CENTER's.
 *  @return true when the step is FINE CENTER's */
bool pb_fine_step(void);
/** @brief FINE CENTER's part of a configuration.  @param c Receives it. */
void pb_fine_cfg(servo_run_cfg_t *c);
/** @brief Its hold has started it, or another step came: what the last run
 *         showed goes. */
void pb_fine_began(void);
/** @brief The frame: its page, a held key and the page's hold.
 *  @param dt_s The frame's time, s. */
void pb_fine_tick(float dt_s);
/** @brief Whether the row of CENTER goes on by itself: another servo of it
 *         comes after the one that is over.
 *  @return true when the row of CENTER goes on by itself */
bool pb_row_goes_on(void);
/** @brief A finger on the panel, anywhere: the time without one starts
 *         anew. */
void pb_fine_touch(void);
/** @brief A press on a control.  @param id The control. */
void pb_fine_press(uint8_t id);
/** @brief The finger slid off its control. */
void pb_fine_leave(void);
/** @brief A finger lifted.  @param p The control it was on.
 *  @param evt The event.  @return whether the control was one of the holds */
bool pb_fine_up(const plane_part_t *p, const touch_event_t *evt);
/** @brief A tap.  @param id The control.  @return false for another's */
bool pb_fine_act(uint8_t id);
/** @brief The run is over: its end to the steps, the row and the card.
 *  @param ended How. */
void pb_fine_over(plane_ended_t ended);

/* --------------------------------------------------- plane_batch_card.c */

/** @brief RUNS opens: the plane's last batch is read. */
void pb_open_runs(void);
/** @brief START A NEW BATCH. */
void pb_start(void);
/** @brief CONTINUE BATCH. */
void pb_continue(void);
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
/** @brief A result, a skip or a choice is to be on the card. */
void pb_owe_save(void);
/** @brief The next of the two files on its way, one at a time. */
void pb_save_tick(void);
/** @brief Whether the plane held has a result the card did not take.
 *  @return true when the plane held has a result the card did not take. */
bool pb_unsaved(void);
/** @brief SAVE of the plane: rows that are owed go first, with it.
 *  @param force Onto a card whose plane is not the one read.
 *  @return false without such rows: the plane alone is to be saved. */
bool pb_save_plane(bool force);
/** @brief The home tag and DONE: back to PLANE, or the question while a
 *         result is not on the card. */
void pb_leave(void);

/* -------------------------------------------------- plane_batch_ready.c */

/** @brief Whether the maker of the position's servo has to be asked.
 *  @return true while it is not known */
bool pb_asks_maker(void);
/** @brief Whether READY shows that question: not while LEAVE THAT PORT SO has
 *         its place.  @return true when READY shows that question */
bool pb_shows_maker(void);
/** @brief Ports in words: "P1 P2", "J1-1/2/4" for those of one connector of
 *         the carrier, "S1-S4 S6" of a node.
 *  @param ports Them, bit 0 port 1.
 *  @param b     Receives the text.  @param n Its size. */
void pb_ports_text(uint16_t ports, char *b, size_t n);
/** @brief Whether a kind of run cannot run on this bench.
 *  @param run The kind.  @return why; NULL when it can */
const char *pb_run_why(plane_run_t run);
/** @brief Whether the step has a run.  @param center Receives whether it is
 *         a CENTER.  @return false for one a person's hands are at. */
bool pb_wants(bool *center);
/** @brief The configuration goes; what it stands in for comes back in the
 *         next frames. */
void pb_drop_cfg(void);
/** @brief The step's configuration in force; another one's goes first. */
void pb_cfg_tick(void);
/** @brief The pulses of a batch.  @param pulses A plane_pulses_t.
 *  @return The profile; STANDARD PWM for one there is not. */
servo_run_profile_t pb_profile(uint8_t pulses);
/** @brief Whether a kind of run goes with these pulses: RUDDER AUTO drives
 *         1000 to 2000us, so not with narrower ones.
 *  @param run A plane_run_t.  @param pulses A plane_pulses_t.
 *  @return NULL when it does, else why not. */
const char *pb_pulse_why(uint8_t run, uint8_t pulses);
/** @brief Them as "1000/1500/2000us".  @param pulses A plane_pulses_t.
 *  @param buf Room for it.  @param n Its bytes.  @return @p buf. */
const char *pb_pulse_text(uint8_t pulses, char *buf, size_t n);
/** @brief READY's rows for the step now. */
void pb_rows_tick(void);

/* ---------------------------------------------------- plane_batch_why.c */

/** @brief What happened, for a number of the batch's file, 32 cells.
 *  @param code servo_run_code_t's or plane_why_t's.
 *  @return The text; "" for 0. */
const char *pb_why_what(uint16_t code);
/** @brief Where LIMIT RUN's question on an end shows: over the drawing of
 *         the plane (servo_end_ask.h).  @return The rectangle. */
static inline gfx_rect_t pb_ask_area(void)
{
    return gfx_rect_make(PL_X, PL_Y, PL_LW, PL_CH);
}
/** @brief A row's reason in words; an end a person left as it is by its name
 *         and its share.
 *  @param r The row.  @param buf Room for the words.  @param n Its size.
 *  @return The text, not always in @p buf; "" for no reason. */
const char *pb_why_row(const plane_row_t *r, char *buf, size_t n);
/* --- plane_linkage.c ------------------------------------------------------ */

/** @brief A row's share of the servo's travel, "44% TOO LITTLE".
 *  @param r The row.  @param buf Room.  @param n Its bytes.
 *  @param ink Receives its color, a ui_color_id_t.
 *  @return false for a row without a linkage check. */
bool pb_used_text(const plane_row_t *r, char *buf, size_t n, int *ink);
/** @brief The same with TRAVEL USED before it.
 *  @param r The row.  @param buf Room.  @param n Its bytes.
 *  @param ink Receives its color, a ui_color_id_t.
 *  @return false for a row without a linkage check. */
bool pb_linkage_text(const plane_row_t *r, char *buf, size_t n, int *ink);
/** @brief The levers, one of which to change: "SERVO ARM 0.5x, SHORTER", then
 *         "OR RUDDER HORN 2.0x, LONGER"; the one that helps alone.
 *  @param r The row.  @param i The line, from 0.
 *  @param buf Room; left as it is past the last.  @param n Its bytes.
 *  @return How many lines there are, 0 to 2. */
int pb_lever_text(const plane_row_t *r, int i, char *buf, size_t n);

/** @brief What to check then, 84 cells.
 *  @param code See pb_why_what().  @return The text; "" for 0. */
const char *pb_why_check(uint16_t code);
/** @brief Whether a row's ends are of a servo that no programmer read: LIMIT
 *         RUN with SEARCH ONLY searches it over the batch's pulses.
 *  @param r The row.  @param kind The batch's plane_run_t.
 *  @return true when a row's ends are of a servo that no programmer read */
static inline bool pb_unread(const plane_row_t *r, uint8_t kind)
{
    return kind == (uint8_t)PLANE_RUN_LIMIT_RUN && r->ends && !r->ident.known;
}
/** @brief pb_why_check() for a servo on a port: on the carrier's J1 a servo
 *         that was not seen, that does not answer or that moved nothing is
 *         asked for by the port's slot first.
 *  @param code See pb_why_what().
 *  @param port The port, from 1; 0 not known.
 *  @param node It is a servo node's.
 *  @param buf  Room for the words.  @param n Its size, 128 at least.
 *  @return The text, not always in @p buf; "" for 0. */
const char *pb_why_check_at(uint16_t code, unsigned port, bool node, char *buf,
                            size_t n);

/* -------------------------------------------------- plane_batch_parts.c */

/** @brief The controls of RUNS and BATCH.
 *  @param out Receives them.  @param n Entries in it.  @param max Its room.
 *  @return Entries in it now. */
int pb_parts(plane_part_t *out, int n, int max);
/** @brief The place of READY row @p i.  @param i From 0.
 *  @return The row's rectangle. */
gfx_rect_t pb_check_rect(int i);
/** @brief The READY rows that go over the maker's buttons, or over the
 *         reason under them.  @param lines Lines of the reason.
 *  @return Their number. */
int pb_check_room(int lines);
/** @brief Rows of a column of the END's list. */
#define PB_END_ROWS 8
/** @brief The place of row @p i of the END's list.  A tap on it does
 *         nothing yet: its place is the servo's run.
 *  @param i From 0.  @return The row's rectangle. */
gfx_rect_t pb_end_row(int i);
/** @brief How many positions the batch's run takes that have a servo and no
 *         result.  @return The count, 0 when none is open. */
unsigned pb_still_open(void);
/** @brief A control tapped.  @param p It.  @return false for another's. */
bool pb_act(const plane_part_t *p);
/** @brief A control's words, for the drawing and the M5Stack Dial.
 *  @param id The control.  @param arg Its argument.
 *  @param buf Room for a text that is put together.  @param n Its bytes.
 *  @return The text; "" for another's. */
const char *pb_label(plane_ctl_id_t id, int arg, char *buf, size_t n);

/* --------------------------------------------------- plane_batch_draw.c */

/** @brief The colour of a position's result, for its sign and its word.
 *  @param state A plane_state_t.
 *  @param ink   Receives it.
 *  @return false for one without a result. */
bool pl_state_ink(uint8_t state, gfx_color_t *ink);
/** @brief A result's sign right of and above its dot's center, px each: its
 *         ground ends 2px or more before the port's text, J1-4 the widest. */
#define PLANE_DOT_SIGN 21
/** @brief A result's sign as on the READY card, so it reads without its
 *         colour: a check, a cross on a disc, a triangle, else a dash.
 *  @param c   The canvas.
 *  @param cx  Its center.
 *  @param cy  Its center.
 *  @param ink The colour of the result's word, which names the sign. */
void pl_state_sign(gfx_canvas_t *c, int cx, int cy, gfx_color_t ink);
/** @brief The plane, its surfaces and its dots, without labels.
 *  @param c The canvas.  @param box Where; scaled to fit, centered. */
void pl_draw_small(gfx_canvas_t *c, gfx_rect_t box);
/** @brief RUNS.  @param c The canvas of the body. */
void pb_draw_runs(gfx_canvas_t *c);
/** @brief BATCH.  @param c The canvas of the body. */
void pb_draw_batch(gfx_canvas_t *c);
/** @brief The drawing's card, shared with PLANE (plane_draw.c): the plane,
 *         its dots and labels.
 *  @param c The canvas.  @param chosen The marked position. */
void pl_draw_art(gfx_canvas_t *c, plane_key_t chosen);
/* ------------------------------------------ the node, plane_batch_node.c */

/** @brief Whether the plane is on a servo node.
 *  @return true when the plane is on a servo node */
bool pb_on_node(void);
/** @brief What of the plane's node keeps every start back: none bound,
 *         another one, or one whose firmware has no channel stream.
 *  @return the line, valid until the next call; NULL for nothing */
const char *pb_node_why(void);
/** @brief Whether USE THIS NODE is offered: another node is bound than the
 *         plane's.  @return true when USE THIS NODE is offered */
bool pb_node_offers(void);
/** @brief The plane goes over to the bound node: every port is to be looked
 *         at before it is driven. */
void pb_node_use(void);
/** @brief Whether a node's port waits to go back, or a note of one does not
 *         read: LEAVE THAT PORT SO shows.
 *  @return true when a node's port waits to go back, or a note of one does not
 *          read */
bool pb_node_owes(void);
/** @brief Whether the step waits for ACCEPT on the node's own screen: a new
 *         link, or after a STOP.
 *  @return true when the step waits for ACCEPT on the node's own screen */
bool pb_node_accept(void);
/** @brief Whether the batch or the plane is on its way to the card.
 *  @return true when the batch or the plane is on its way to the card */
bool pb_node_saving(void);
/** @brief READY's rows of the node: why it cannot be, or what the hold
 *         switches on.  @param center the step is CENTER
 *  @return false when it cannot: the run's own reasons say the same */
bool pb_node_rows(bool center);
/** @brief The step ACCEPT, with a picture of what the node shows.
 *  @param c the canvas */
void pb_draw_accept(gfx_canvas_t *c);

/** @brief A READY row more.  @param label its label  @param why its reason,
 *         NULL none  @param bad it keeps the hold back  @return the row */
pb_check_t *pb_check(const char *label, const char *why, bool bad);
/** @brief A button over the card's foot, or half of one.
 *  @param row 0 the lowest, 1 the one over it
 *  @param half 0 the whole width, 1 its left half, 2 its right one
 *  @return its place */
gfx_rect_t pb_low(int row, int half);
/** @brief The step's head: its place in the batch, the position, one line.
 *  @param c the canvas  @param what the line  @param ink its colour */
void pb_draw_head(gfx_canvas_t *c, const char *what, gfx_color_t ink);
/** @brief The step's rows, as READY has them, from pb_check_rect(0) on.
 *  @param c the canvas  @param y the first row's top */
void pb_draw_checks(gfx_canvas_t *c, int y);
/** @brief One line of text in a box.  @param c the canvas  @param x left
 *  @param y top  @param w width  @param t the text  @param f the face
 *  @param ink its colour */
void pb_line(gfx_canvas_t *c, int x, int y, int w, const char *t,
             const gfx_font_t *f, gfx_color_t ink);
/** @brief Text broken at spaces, 22px a row in the label face.
 *  @param c the canvas  @param x left  @param y top  @param w width
 *  @param rows at most  @param t the text  @param ink its colour
 *  @return the y under it */
int pb_para(gfx_canvas_t *c, int x, int y, int w, int rows, const char *t,
            gfx_color_t ink);

