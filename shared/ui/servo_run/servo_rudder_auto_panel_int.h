/**
 * @file
 * @brief RUDDER AUTO's box (servo_rudder_auto_panel.c): its state in the
 *        screen's one object, its controls' places, and the calls the
 *        screen's files make of it.
 *
 * RUDDER AUTO runs servo_rudder_auto.h on the servo the output card
 * names.  The box takes the place of LENGTH, the drive buttons and the
 * state lines; the readout, the ZERO row, RUDDER's side view of the
 * surface and the output card stay.  The box, in the screen's
 * coordinates, every control inside x 18 to 518:
 *
 *   - TARGET 1000us and TARGET 2000us, y 168 to 216, 245px each;
 *   - MARGIN and TOLERANCE, y 228 to 276, 245px each;
 *   - (the ZERO row, y 288 to 336: ZERO, RESET MAX, MANUAL);
 *   - HOLD 2s TO START, y 348 to 396, x 18 to 418: STOP RUN while it runs;
 *   - three lines, x 18 to 418, y 404 to 492: the step or why a START is
 *     refused, the last result, the report.  Each wraps at a space; all
 *     three in the 10 x 20 face, 20px a row, or in the 8 x 16 face, 16px a
 *     row, where the first takes more than the 88px.
 *   - (the side view, x 428 to 618, y 340 to 492, with AUTO's targets.)
 *
 * Its run moves the servo, switches the bench and asks the programmer the
 * way the limit run does (servo_limit_panel.c), through the screen's own
 * command path: post(), release() and the supply's OFF.  A STOP reaches it
 * through test_end_now() (servo_screen_cancel_arm()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "servo_rudder_auto.h"
#include "servo_screen.h"
#include "touch_types.h"
#include "ui_widgets.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The box's controls. */
typedef enum {
    RA_C_NONE = 0,  /**< no control                        */
    RA_C_LO,        /**< TARGET 1000us: its keypad         */
    RA_C_HI,        /**< TARGET 2000us                     */
    RA_C_MARGIN,    /**< MARGIN                            */
    RA_C_TOL,       /**< TOLERANCE                         */
    RA_C_START,     /**< HOLD 2s TO START, STOP RUN        */
    RA_C_COUNT      /**< the count, RA_C_NONE included     */
} rauto_ctl_t;

/** @brief What is pressed while a finger is on RUDDER AUTO's GRAPH
 *         (servo_graph_key.c): a press of the box, on no row of it. */
#define RA_C_GRAPH ((uint8_t)RA_C_COUNT)

/** @brief The lines the box draws: the step or the pulse range, the result,
 *         the servo or the report, the limit search's two ends, and the
 *         verify pass after programming. */
#define RA_LINES 6
/** @brief The line that says whether the servo still has power. */
#define RA_LINE_POWER 5

/** @brief The run, for reading.  @return the run, to read */
const servo_rauto_t *svs_rauto(void);
/** @brief Whether the run goes on.  @return true while it does */
bool svs_rauto_running(void);
/** @brief The next line of the run's outbox.  @param text receives it
 *  @return the kind waiting, SERVO_TEST_OUT_NONE for none */
servo_test_out_t rauto_outbox_peek(const char **text);
/** @brief The line last peeked has been taken. */
void rauto_outbox_pop(void);
/** @brief A window of the run's meter, the bench's or the node port's.
 *  @param w the window */
void rauto_feed_window(const servo_test_win_t *w);

/* The run's state is static in servo_rudder_auto_run.c: what the others
 * read of it and hand to it. */
/** @brief The screen's start: no run. */
void rauto_reset(void);
/** @brief The ended run's LEAVE is on its way.  @return true while it is */
bool rauto_leaving(void);
/** @brief The programmer's run ends once the LEAVE has.
 *  @return true while it is owed */
bool rauto_end_owed(void);
/** @brief Why the last START was refused.  @return the line, or NULL */
const char *rauto_note(void);
/** @brief That line is shown no more. */
void rauto_note_clear(void);
/** @brief The angle's still time at its last reading.  @return it, ms */
uint16_t rauto_still_ms(void);
/** @brief The range the run's own commands carry
 *         (servo_rauto_drive_range()): cmd_range() takes it in beside PULSE
 *         MIN and PULSE MAX, which stay as they are.
 *  @param us receives its ends, us  @return false while there is none */
bool rauto_drives(uint16_t us[2]);
/** @brief The run took its hinge line (servo_run_about_line()).
 *  @return true once it has */
bool rauto_lined(void);
/**
 * @brief The run measures about the hinge line its first move showed.
 * @param axis       the node's axis, 0 X or 1 Y
 * @param off_deg    the line from the node's X axis, °
 * @param turned_deg what the first move turned about it, °
 * @param room       the room of each side about it, °
 */
void rauto_line_taken(uint8_t axis, float off_deg, float turned_deg,
                      const float room[2]);
/** @brief New targets for the run that waits after its first move.
 *  @param goal_deg them, °  @return whether the run took them */
bool rauto_retarget(const float goal_deg[2]);

/* The box's state is static in servo_rudder_auto_panel.c. */
/** @brief The box at the screen's start: MANUAL, no press. */
void rauto_box_reset(void);
/** @brief RUDDER shows the box.  @return true for AUTO, false for MANUAL */
bool rauto_viewed(void);
/** @brief A finger is on a control of the box, GRAPH among them.
 *  @return true while one is */
bool rauto_pressed(void);
/** @brief A finger is on ARM + START and its hold stands.
 *  @return true while the finger is down */
bool rauto_hold_is_down(void);
/** @brief The hold fired and its press is spent; the flash runs on. */
void rauto_hold_spend(void);
/** @brief The hold's frame: dropped by a red row, it fires the start; and
 *         its flash.  @param dt_s the frame, s */
void rauto_hold_step(float dt_s);
/** @brief A DOWN on RUDDER AUTO's GRAPH, one press at a time.
 *  @param evt the DOWN */
void rauto_graph_press(const touch_event_t *evt);
/** @brief The rest of GRAPH's press.  @param evt the event
 *  @return whether it was that press's */
bool rauto_graph_rest(const touch_event_t *evt);
/** @brief Whether AUTO's box is in sight and takes presses.
 *  @return true on RUDDER with the box shown and nothing over it */
bool rauto_shown(void);
/** @brief Show the box, or MANUAL's controls.  Refused while a run runs.
 *  @param on true for the box */
void rauto_view(bool on);
/** @brief A control's place.  @param k the control
 *  @return its rectangle; empty for RA_C_NONE and RA_C_COUNT */
gfx_rect_t rauto_rect(rauto_ctl_t k);
/** @brief The lines' place.  @return their rectangle */
gfx_rect_t rauto_lines_rect(void);
/** @brief Line @p i of the box as drawn now.
 *  @param i the line, from 0  @param buf where it goes
 *  @param n its size  @return @p buf */
const char *rauto_line(int i, char *buf, size_t n);
/** @brief Why a START cannot run now, or NULL.  @return the line */
const char *rauto_blocked(void);
/** @brief A DOWN on the box: a row's keypad on its release, START's hold,
 *         STOP RUN at once.  @param evt the DOWN
 *  @return whether a control of the box took it */
bool rauto_down(const touch_event_t *evt);
/** @brief The moves and the release of the press rauto_down() took.
 *  @param evt the event  @return whether it was that press's */
bool rauto_rest(const touch_event_t *evt);
/** @brief A press under way dropped, START's hold with it. */
void rauto_cancel(void);
/** @brief The box drawn into @p c, the plot of what feeds the servo
 *         right of ZERO and RESET MAX.  @param c the canvas */
void rauto_render(gfx_canvas_t *c);
/** @brief The plot of what feeds the servo on ZERO's row, right of ZERO
 *         and RESET MAX, 260 x 48px.
 *  @return its rectangle */
gfx_rect_t rauto_power_rect(void);
/** @brief HOLD 2s: ARM + START in the footer's middle slot: green while
 *         no READY row refuses it, amber with the step while the sequence
 *         runs, STOP RUN in red while the run does; grey otherwise.
 *  @param c the canvas */
void rauto_draw_hold(gfx_canvas_t *c);
/**
 * @brief The face the box's lines are drawn in: the 10 x 20 face while
 *        the lines, each wrapped at a space to 400px and 4px apart, fit
 *        the 136px down to the card's floor, else the 8 x 16 face while they fit
 *        there.
 * @param t the three lines, "" for one not drawn
 * @param pitch receives the face's row pitch, px; may be NULL
 * @return the face; NULL when neither fits, or for NULL @p t
 */
const gfx_font_t *rauto_lines_face(const char *const t[RA_LINES], int *pitch);
/**
 * @brief AUTO's two targets as the side view draws them: TARGET 1000us
 *        and TARGET 2000us, signed by the side's direction the last run
 *        measured, else 1000us negative and 2000us positive.
 * @param deg receives them, degrees: [0] 1000us, [1] 2000us
 * @return false for NULL
 */
bool rauto_targets(float deg[2]);
/**
 * @brief The margin a run started now takes: MARGIN (`rud_margin`) with
 *        SERVO at KST/CHASERVO, 0 on a Hitec servo, which has no pulse
 *        registers.  The setting itself stays as it is.
 * @return the margin, %
 */
uint8_t rauto_margin_now(void);
/** @brief One number for what the box shows.  @return the number */
uint32_t rauto_sig(void);
/** @brief START's hold against the clock and the run every frame.
 *  @param dt_s the frame's time, s */
void rauto_frame(float dt_s);
/** @brief The ended run's LEAVE, whichever screen is up. */
void rauto_leave_follow(void);
/** @brief End the run now as @p why and do what that asks.  A disarm while
 *         the run switches the bench is its own and ends nothing.
 *  @param why the reason */
void rauto_end_now(servo_test_abort_t why);
/** @brief The meter changed under the run.
 *  @param id the meter now  @param changes its change count */
void rauto_meter_follow(servo_source_id_t id, uint32_t changes);
/** @brief A reading of the angle source, for the run's gaps and its still
 *         time.  @param e the reading */
void rauto_angle(const servo_test_enc_t *e);
/** @brief The supply's reading, held to what it was at the start outside
 *         the programmer's sessions.  @param r the reading */
void rauto_supply(const servo_test_reading_t *r);

#ifdef __cplusplus
}
#endif
