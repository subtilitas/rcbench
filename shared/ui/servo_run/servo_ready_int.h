/**
 * @file
 * @brief The READY card of a SERVO function screen and its ARM + START
 *        sequence (servo_ready.c), the card's rows of RUDDER AUTO
 *        (servo_rudder_auto_ready.c) and of LIMIT RUN
 *        (servo_limit_ready.c): their state in the screen's one object,
 *        the card's places, and the calls the screen's files make of them.
 *
 * The READY card takes the output card's place on RUDDER AUTO, TEST and
 * LIMIT RUN, in the screen's coordinates x 636 to 1016, y 62 to 436:
 *
 *   - the first line, y 70 to 90 (ready_head()): READY, `1 MISSING: TAP
 *     METER` behind a cross, RUNNING or ARMED;
 *   - up to READY_ROWS_MAX rows of READY_ROW_H (30px) from y 96: its
 *     state's sign (ready_sign.h), the label and the state on a raised tag
 *     right, the tags of the card from one left edge (ready_tag_left()).
 *     A row has a cross if and only if it refuses the hold;
 *   - the rail line, y 404 to 424: the meter the function reads, its volts
 *     and amps.
 *
 * A tap on a row with a fix takes the fix (the PORT choice list, the
 * SETTINGS list on its row, the servo profile on RANGE, ZERO, SETUP >
 * SENSORS, SET A's keypad on the supply row); TEST's LOG switches USER
 * LOGS; a tap on any other row not met names it in the alert band.
 *
 * LIVE, SWEEP and RUDDER show their rows the same way over the output
 * card's controls (servo_drive_ready.c): the first line and 3 or 5 rows from
 * y 96, the SET row with SET V, SET A and the supply's plot, SPEED, the
 * type pill and the buttons under them, the rail line at y 412.  Their
 * footer's middle slot is ARM, which switches the supply on first through
 * the same sequence where a part reads off.
 *
 * The footer's middle slot is the function's one hold, HOLD 2s: ARM +
 * START.  It fires the sequence (servo_start_seq.h): PORT PWM, PROG 5V or
 * the PD mini, the read-back within 1000ms, ARM, ARMED within 500ms, the
 * run.  The svs_seq_* calls below are the screen's side of it, the same
 * for every function that starts a run this way: what the run needs, the
 * steps' asks done the way a finger does them, every output off on a
 * failure, and the lines that name the step.
 *
 * The header holds no helper that reads the state: servo_screen_int.h
 * includes it before the state is declared.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "order_target.h"
#include "ready_sign.h"
#include "servo_screen.h"
#include "servo_start_seq.h"
#include "servo_test.h"
#include "touch_types.h"
#include "ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rows a READY card holds at most. */
#define READY_ROWS_MAX 10
/** @brief A row's height and pitch, px. */
#define READY_ROW_H 30
/** @brief The card's title row, y in the body. */
#define READY_TITLE_Y 70
/** @brief The first row's top, y in the body. */
#define READY_ROW_Y 96
/** @brief The rail line's top, y in the body. */
#define READY_RAIL_Y 404
/** @brief The same on LIVE, SWEEP and RUDDER, under their buttons. */
#define DRV_RAIL_Y 412
/** @brief The label's column, px: 10 cells of 10px. */
#define READY_LABEL_W 100
/** @brief The state's column, px: 20 cells of 10px. */
#define READY_VALUE_W 204
/** @brief The cells a state shows, READY_VALUE_W in cells of 10px: a gate
 *         text longer shows its tag (ready_tag()). */
#define READY_VALUE_CELLS 20
/** @brief A state's tag: its height, px, centred on the row. */
#define READY_TAG_H 24
/** @brief The room left and right of the state's text in its tag, px. */
#define READY_TAG_PAD 9
/** @brief The tag's right end cut at 30 degrees from vertical: its bottom
 *         corner this many px left of its top one, round(24 * tan(30)). */
#define READY_TAG_SLANT 14
/** @brief The least room between the label's column and a tag, px. */
#define READY_TAG_GAP 6

/** @brief What a row's text names when a step of the sequence fails on
 *         it: the supply, the PD mini, PORT PWM, ARM, or the step under
 *         way. */
typedef enum {
    RDY_K_OTHER = 0, /**< the step under way                        */
    RDY_K_SUPPLY,    /**< PROG 5V or the PD mini, whichever the run needs */
    RDY_K_PD_MINI,   /**< the PD mini, whatever the hold switches   */
    RDY_K_PWM,       /**< PORT PWM                                  */
    RDY_K_ARM,       /**< ARM                                       */
} rdy_kind_t;

/** @brief One row as the card draws it. */
typedef struct {
    uint8_t     st;        /**< rdy_state_t                                */
    const char *label;     /**< the label, in the language showing         */
    const char *why;       /**< the gate's whole text for SEQ and BAD; NULL */
    char        value[64]; /**< the state on the right                     */
    bool        fix;       /**< a tap takes a fix; of a red row, one that
                                can mend it                                */
    bool        on;        /**< its output is on, or the bench ARMED: the
                                value says so, red or not (ready_say_on()) */
    bool        taps_off;  /**< KST's and HITEC's supply row: a tap
                                switches it off                            */
} rdy_row_t;

/* --- servo_ready.c: the card ---------------------------------------------- */

/* --- servo_ready.c: a row's tag -------------------------------------------- */

/** @brief Where a gate text of the tag table comes from. */
typedef enum {
    RDY_TXT_UI = 0, /**< a UI_TEXT entry, as TR() gives it            */
    RDY_TXT_SERVO,  /**< a servo text, as ui_servo_str() gives it     */
    RDY_TXT_LINE,   /**< a UI_TEXT format of %s and %u, known by its
                         words in whatever buffer holds the line      */
    RDY_TXT_FMT,    /**< a UI_TEXT format of two numbers, in a buffer
                         its owner keeps                               */
} rdy_txt_t;

/** @brief A gate text longer than a row's READY_VALUE_CELLS and the tag
 *         the row shows for it: the alert band and a tap keep the text. */
typedef struct {
    uint8_t      src;    /**< rdy_txt_t                                   */
    uint16_t     full;   /**< the text: a ui_text_id_t, a servo_str_t for
                              RDY_TXT_SERVO                               */
    ui_text_id_t tag;    /**< the tag; for RDY_TXT_FMT a format of the
                              text's two numbers                          */
    uint16_t     max[2]; /**< RDY_TXT_FMT: the largest each number takes */
    /** @brief RDY_TXT_FMT: whether @p why is the text, and its numbers. */
    bool (*nums)(const char *why, unsigned v[2]);
    /** @brief RDY_TXT_FMT: the tag of numbers @p v into @p buf, @p n bytes. */
    void (*fmt)(char *buf, size_t n, const unsigned v[2]);
} rdy_tag_t;

/** @brief The tag table: every gate text a READY row can show that is
 *         longer than READY_VALUE_CELLS in a language.
 *  @param n receives its count  @return the table */
const rdy_tag_t *ready_tags(size_t *n);
/**
 * @brief The state a row shows for gate text @p why: its tag from the
 *        table, else the text itself.  Texts compare by pointer, the
 *        table's entry for the language showing.
 * @param why the gate text, or NULL for ""
 * @param buf receives the state @param n its size
 * @return @p buf
 */
const char *ready_tag(const char *why, char *buf, size_t n);
/** @brief Row @p r's reason @p why: its whole text in `why`, its tag in
 *         `value`.  @param r the row @param why the gate text */
void ready_set_why(rdy_row_t *r, const char *why);
/**
 * @brief Row @p r's output is on, and its value says so first: `ON 2.00A`
 *        behind a bolt; a red row stays red, `ON: BELOW 4.8V`.  Called last,
 *        when the row has its state and its tag.
 * @param r the row
 * @param word what is on, in the language showing: ON, or ARMED
 * @param what what stands behind it on a row that is not red; NULL or ""
 *        for the word alone
 */
void ready_say_on(rdy_row_t *r, const char *word, const char *what);
/**
 * @brief The port line as a PORT row shows it: svs_port_line(), with the
 *        tag of a gate text longer than the row (PINS NOT READ).
 * @param b receives the state @param n its size
 * @return the line's whole text where it is a warning: the gate text
 *         where @p b holds its tag, else @p b; NULL for no warning
 */
const char *ready_port_line(char *b, size_t n);

/** @brief The card and the sequence at the screen's start. */
void ready_reset(void);
/** @brief ARM + START's steps, for reading.  @return the steps, to read */
const servo_seq_t *svs_seq(void);
/** @brief What the steps under way, or the last ones, need.
 *  @return the needs, to read */
const servo_seq_need_t *svs_seq_needs(void);
/** @brief Whether a finger is on a row of the card or on the type pill
 *         under it.  @return true while one is */
bool ready_pressed(void);
/** @brief Whether a finger is on the type pill.  @return true while one is */
bool ready_tag_pressed(void);
/** @brief A press on the type pill, unless one is held anywhere.
 *  @param evt the DOWN */
void ready_press_tag(const touch_event_t *evt);
/**
 * @brief Notes that buffer @p buf shows the card as @p sig (ready_sig()).
 * @param buf the buffer, 0 or 1
 * @param sig what the card shows now
 * @return whether it showed another
 */
bool ready_drawn(int buf, uint32_t sig);
/** @brief Whether the steps' failure names an error's site
 *         (svs_error_cause()).  @param site true when it does */
void svs_seq_stop_at_site(bool site);
/** @brief What svs_seq_stop_at_site() said last.
 *  @return true when the failure names a site */
bool svs_seq_stopped_at_site(void);
/** @brief Whether the function shown has a READY card in the output
 *         card's place.  @return true on RUDDER AUTO, TEST and LIMIT RUN */
bool ready_shown(void);
/** @brief The card's rows now.  @return the count, at most
 *         READY_ROWS_MAX */
int ready_count(void);
/** @brief Row @p i as drawn now.  @param i the row @param r receives it
 *  @return false past the last */
bool ready_row(int i, rdy_row_t *r);
/** @brief The first row, in the gate's order, that refuses the hold, and
 *         its text for the alert band.
 *  @param buf takes `LABEL: why` @param n its size
 *  @return @p buf; NULL when no row refuses */
const char *ready_refusal(char *buf, size_t n);
/** @brief Row @p i's place.  @param i the row @return its rectangle;
 *         empty past READY_ROWS_MAX */
gfx_rect_t ready_row_rect(int i);
/** @brief The left edge every tag on the card shares: the one the widest
 *         state shown needs, its text, READY_TAG_PAD each side and
 *         READY_TAG_SLANT left of the states' right edge.
 *  @return its x, px */
int ready_tag_left(void);
/** @brief Row @p i's tag, its drop shadow left out.  @param i the row
 *  @return its bounding rectangle, from ready_tag_left() to the states'
 *          right edge; empty past the last row */
gfx_rect_t ready_tag_rect(int i);
/** @brief The card's place: the output card's.  @return its rectangle */
gfx_rect_t ready_card_rect(void);
/** @brief The rail line's place.  @return its rectangle */
gfx_rect_t ready_rail_rect(void);
/** @brief The card drawn whole into @p c.  @param c the canvas */
void ready_render(gfx_canvas_t *c);
/** @brief A value's raised tag alone, READY_TAG_H high: for a card of
 *         another screen (PLANE's batch). */
void ready_draw_tag(gfx_canvas_t *c, int x, int r, int y, bool pressed);
/** @brief The rail line alone, as the meter's readings move.
 *  @param c the canvas */
void ready_render_rail(gfx_canvas_t *c);
/* --- servo_ready_line.c: the first line ------------------------------------ */

/** @brief What the card's first line says. */
typedef enum {
    READY_SAY_READY = 0, /**< START takes a press                          */
    READY_SAY_MISSING,   /**< it takes none: how many reasons, and one     */
    READY_SAY_RUNNING,   /**< what START began, or its steps, are under way */
    READY_SAY_ARMED,     /**< the bench is ARMED and nothing is missing    */
} ready_say_t;

/** @brief The first line's parts. */
typedef struct {
    uint8_t say;      /**< ready_say_t                                     */
    uint8_t missing;  /**< the red rows, and one for a reason of no row    */
    bool    tap;      /**< a tap on what @c name names can mend it         */
    char    name[24]; /**< the first a tap can mend, else the first        */
} ready_head_t;

/**
 * @brief Why the START of the function shown refuses a press now: ARM +
 *        START's gate, ARM's, or CONNECT's on KST and HITEC.
 * @return the reason; NULL where it takes one, and while a press stops what
 *         runs, disarms, or a session holds the port
 */
const char *ready_start_why(void);
/** @brief The card's rows, read once.  @param row receives them,
 *         READY_ROWS_MAX of them  @return how many there are */
int ready_rows(rdy_row_t *row);
/** @brief The first line for the rows as they were read.
 *  @param row the rows, ready_rows()  @param n how many
 *  @param h receives the line */
void ready_head(const rdy_row_t *row, int n, ready_head_t *h);
/** @brief The first line's text.  @param h the line @param buf receives it
 *  @param n its size  @return @p buf */
const char *ready_head_text(const ready_head_t *h, char *buf, size_t n);
/** @brief Whether the PORT list can mend a red PORT row: it opens, and
 *         another port ends the reason.  @param why the row's reason
 *  @return true when the PORT list can mend a red PORT row */
bool ready_port_fix(const char *why);

/** @brief One number for what the card shows but the rail line.
 *  @return the number */
uint32_t ready_sig(void);
/** @brief A DOWN on the card: a row's tap on its release.  Every DOWN on
 *         the card is the card's.  @param evt the DOWN
 *  @return whether it landed on the card */
bool ready_down(const touch_event_t *evt);
/** @brief The rest of the press ready_down() took.  @param evt the event
 *  @return whether it was that press's */
bool ready_rest(const touch_event_t *evt);
/** @brief A press under way dropped. */
void ready_cancel(void);
/** @brief The function's one hold, the footer's middle slot.
 *  @return its rectangle */
gfx_rect_t ready_hold_rect(void);
/** @brief Whether a press on the hold stops something now: the sequence
 *         under way, or the function's run.
 *  @return true when a press on the hold stops something now */
bool ready_hold_stops(void);
/** @brief A DOWN on the hold, the function's: it stops the sequence or the
 *         run, or begins the hold.  @param evt the DOWN
 *  @return whether it landed on the hold */
bool ready_hold_down(const touch_event_t *evt);
/** @brief The hold drawn: ARM + START, the step under way, or STOP RUN.
 *  @param c the canvas */
void ready_draw_hold(gfx_canvas_t *c);

/* --- servo_power_view.c: the plot of what feeds the servo ----------------- */

/** @brief A plot of what feeds the servo this tall or taller draws its
 *         legend in the label face and its plot's labels; a lower one the
 *         8 x 16 face, px. */
#define SVS_POWER_FULL_H 80

/**
 * @brief The plot of what feeds the servo in @p r, the same everywhere:
 *        its volts, amps and watts as the legend over it, each in its
 *        trace's colour, the meter's name left of them where the width
 *        takes both, the plot of the last r.w / 20 seconds under them.
 *        Under SVS_POWER_FULL_H the legend in the 8 x 16 face and the
 *        plot without labels.
 * @param c the canvas
 * @param r the place, legend included; nothing for an empty one
 */
void svs_power_view(gfx_canvas_t *c, gfx_rect_t r);
/**
 * @brief Where the screen shown draws svs_power_view(): LIVE's, SWEEP's
 *        and RUDDER's SET row, KST's and HITEC's READY card under the
 *        rows, TEST's caps card, LIMIT RUN's and RUDDER AUTO's left card
 *        under their lines.
 * @return the place; empty where none shows
 */
gfx_rect_t svs_power_rect(void);
/** @brief svs_power_view() in svs_power_rect().  @param c the canvas */
void svs_draw_power(gfx_canvas_t *c);

/** @brief LIMIT RUN's plot of what feeds the servo under its eight rows
 *         of state lines, 600 x 58px (servo_limit_card.c).
 *  @return its rectangle */
gfx_rect_t lim_power_rect(void);

/* --- servo_ready.c: the sequence -------------------------------------------- */

/** @brief What a run started now needs switched on: PORT PWM on a PROG
 *         PORT, the carrier's PROG 5V on its port, the PD mini's output
 *         where it feeds the servo.  @return the needs */
servo_seq_need_t svs_seq_need(void);
/** @brief The hold fired: the sequence begins.  @return false while one is
 *         under way */
bool svs_seq_begin(void);
/**
 * @brief The sequence's frame: what the bench reads in, the steps' asks
 *        done.  A failure switches every output off and names the step in
 *        the alert band.
 * @param refused the caller's first check that refuses the run now, NULL
 *        for none: a step fails on it
 * @return true on the frame the caller starts its run; it answers with
 *         svs_seq_started()
 */
bool svs_seq_frame(const char *refused);
/** @brief The caller's answer to svs_seq_frame()'s start.
 *  @param ok whether the run took it
 *  @param why the run's refusal, for the failure's line; NULL with @p ok */
void svs_seq_started(bool ok, const char *why);
/** @brief End a sequence under way: the bench's reason, as test_end_now()
 *         gets it.  A leave ends it as the leave switches the outputs.
 *  @param why the reason */
void svs_seq_end(servo_test_abort_t why);
/** @brief Whether a sequence is under way.  @return true while it is */
bool svs_seq_busy(void);
/** @brief Note the target as a start hold, its steps or a run begins; each
 *         frame, after the touch and before the ticks. */
void svs_order_follow(void);
/** @brief The target a command posted now is for: the one a hold, its steps
 *         or a run under way began on, else the one shown.
 *  @return The target. */
order_target_t svs_order_at(void);
/** @brief The step under way as the hold and the state line name it:
 *         `START, STEP 3 OF 5: READ-BACK`.
 *  @param buf takes it @param n its size  @return @p buf; "" when none */
const char *svs_seq_line(char *buf, size_t n);
/** @brief The step under way, short, for the hold: `READ-BACK ...`.
 *  @param buf takes it @param n its size  @return @p buf; "" when none */
const char *svs_seq_label(char *buf, size_t n);
/** @brief The last failure's line, `PROG 5V FAILED: NO READ-BACK IN
 *         1000ms`, until a hold begins a new one.  @return it, or NULL */
const char *svs_seq_failure(void);
/** @brief What svs_seq_end() stopped the last sequence with.
 *  @return a servo_test_abort_t */
servo_test_abort_t svs_seq_stop_why(void);
/**
 * @brief Whether @p why is the servo rail read low (SV_LIM_RAIL_LOW,
 *        SV_LIM_PROG_RAIL) while the sequence's READ-BACK still gives the
 *        supply it switched on its time to raise the rail
 *        (SERVO_SEQ_READBACK_MS): the READY card's row reads it amber, as
 *        a part the steps switch.
 * @param why a gate text, or NULL
 * @return true when @p why is the servo rail read low (SV_LIM_RAIL_LOW,
 *         SV_LIM_PROG_RAIL) while the sequence's READ-BACK still gives the
 *         supply it switched on its time to raise the rail
 *         (SERVO_SEQ_READBACK_MS)
 */
bool svs_seq_rail_waits(const char *why);

/* --- servo_run_gate.c: rows LIMIT RUN, RUDDER AUTO and TEST share -------- */

/** @brief The PD mini answers with its output on.
 *  @return true while its output is on */
bool svs_pd_output_on(void);
/**
 * @brief The supply row where its output is on, red, met or waiting on PORT:
 *        ready_say_on() with the voltage it is on at, 5.0V once START has set
 *        it, and SET A.
 * @param r the row, filled in
 */
void svs_row_supply_on(rdy_row_t *r);
/** @brief The PORT PWM row while the port's pulse runs, and the ARM row while
 *         the bench is ARMED: ready_say_on() for a row that is red or waits.
 *  @param r the row, filled in  @param arm the ARM row */
void svs_row_bench_on(rdy_row_t *r, bool arm);

/* --- servo_rudder_auto_ready.c: RUDDER AUTO's rows ------------------------- */

/** @brief RUDDER AUTO's rows, in the card's order. */
typedef enum {
    RAR_PORT = 0,  /**< a PROG PORT the tester drives                  */
    RAR_SERVO,     /**< the family the run programs                    */
    RAR_METER,     /**< the INA3221 channel the run reads              */
    RAR_ANGLE,     /**< the angle source                               */
    RAR_ZERO,      /**< ZERO taken                                     */
    RAR_RANGE,     /**< PULSE MIN to MAX hold 1000 to 2000us           */
    RAR_PROG,      /**< the programmer free                            */
    RAR_SUPPLY,    /**< PROG 5V, the PD mini or the rail               */
    RAR_PWM,       /**< the port's pulse                               */
    RAR_ARM,       /**< ARMED, or a run or a report in the way         */
    RAR_COUNT      /**< the count                                      */
} rauto_row_t;

/** @brief RUDDER AUTO's row @p i.  @param i the row @param r receives it
 *  @return false past the last */
bool rauto_ready_row(int i, rdy_row_t *r);
/** @brief The row of RUDDER AUTO's card a gate text belongs to.
 *  @param why a text rauto_blocked() returns
 *  @return the row; RAR_COUNT for a text of none */
rauto_row_t rauto_row_of(const char *why);
/** @brief Whether the hold may fix @p why itself: a SAFE bench and a part
 *         it switches.  @param why a gate text @return true for amber */
bool rauto_seq_fixes(const char *why);
/** @brief The first gate check that refuses the hold, as rauto_blocked()
 *         orders them, less those the hold does itself.
 *  @param row receives its row; may be NULL
 *  @return the text; NULL when the hold may begin */
const char *rauto_hold_blocked(rauto_row_t *row);
/** @brief A tap on RUDDER AUTO's row @p i: its fix, or its reason in the
 *         alert band.  @param i the row */
void rauto_ready_tap(int i);

/* --- servo_test_ready.c: TEST's rows and its hold ------------------------ */

/** @brief TEST's rows, in the card's order. */
typedef enum {
    TRR_PORT = 0,  /**< OUTPUTS, or a PROG PORT off the carrier, its pulse */
    TRR_METER,     /**< the meter the run reads                           */
    TRR_ANGLE,     /**< the angle source the run reads; never a refusal   */
    TRR_PD,        /**< the PD mini the steps set                         */
    TRR_STEPS,     /**< the steps chosen and inside the caps              */
    TRR_RANGE,     /**< the ends either side of PULSE CENTER              */
    TRR_ARM,       /**< ARMED, or a run or a report in the way            */
    TRR_LOG,       /**< USER LOGS ON or OFF, a tap switches it; never a
                        refusal                                          */
    TRR_COUNT      /**< the count                                         */
} test_row_t;

/** @brief TEST's row @p i.  @param i the row @param r receives it
 *  @return false past the last */
bool test_ready_row(int i, rdy_row_t *r);
/** @brief The row of TEST's card a gate text belongs to.
 *  @param why a text test_why() returns
 *  @return the row; TRR_COUNT for a text of none */
test_row_t test_row_of(const char *why);
/** @brief The first gate check that refuses ARM + START, less those the
 *         steps do themselves.  @param row receives its row; may be NULL
 *  @return the text; NULL when the hold may begin */
const char *test_hold_blocked(test_row_t *row);
/** @brief A tap on TEST's row @p i: its fix, or its reason in the alert
 *         band.  @param i the row */
void test_ready_tap(int i);
/** @brief A DOWN on TEST's ARM + START.  @param evt the DOWN
 *  @return whether it was on the hold */
bool test_hold_down(const touch_event_t *evt);
/** @brief ARM + START's 2s completed, on the footer or on the HV warning:
 *         the settings read, the steps begun. */
void test_hold_fired(void);
/** @brief TEST's frame: the hold, the steps, the run.
 *  @param dt_s the frame's time, s */
void test_frame(float dt_s);
/** @brief TEST's ARM + START in the footer.  @param c the canvas */
void test_draw_hold(gfx_canvas_t *c);
/** @brief The plot of what feeds the servo under TEST's caps button,
 *         svs_power_view()'s.  @param c the canvas */
void test_draw_plot(gfx_canvas_t *c);

/* --- servo_limit_ready.c: LIMIT RUN's gate and rows ------------------------ */

/** @brief LIMIT RUN's rows, in the card's order. */
typedef enum {
    LRR_PORT = 0,  /**< an output the tester drives                    */
    LRR_SERVO,     /**< the family a run on a PROG PORT reads          */
    LRR_METER,     /**< the INA3221 channel the run reads              */
    LRR_ANGLE,     /**< the angle source the run reads; never a refusal */
    LRR_RAIL,      /**< the servo rail, 3.0V or more                   */
    LRR_RANGE,     /**< PULSE MIN, CENTER and MAX                      */
    LRR_PROG,      /**< the programmer free                            */
    LRR_SUPPLY,    /**< PROG 5V, the PD mini or the rail               */
    LRR_PWM,       /**< the port's pulse                               */
    LRR_ARM,       /**< ARMED, or a run or a report in the way         */
    LRR_COUNT      /**< the count                                      */
} limrun_row_t;

/** @brief LIMIT RUN's row @p i.  @param i the row @param r receives it
 *  @return false past the last */
bool lim_ready_row(int i, rdy_row_t *r);
/** @brief The row of LIMIT RUN's card a gate text belongs to.
 *  @param why a text lim_blocked() returns
 *  @return the row; LRR_COUNT for a text of none */
limrun_row_t lim_row_of(const char *why);
/** @brief What a failed step names for @p why.  @param why a gate text
 *  @return its kind */
rdy_kind_t lim_kind_of(const char *why);
/** @brief Whether the hold may fix @p why itself: RUDDER AUTO's parts, and
 *         a dead rail the supply the hold switches feeds.
 *  @param why a gate text @return true for amber */
bool lim_seq_fixes(const char *why);
/** @brief The first gate check that refuses the hold, as lim_blocked()
 *         orders them, less those the hold does itself.
 *  @param row receives its row; may be NULL
 *  @return the text; NULL when the hold may begin */
const char *lim_hold_blocked(limrun_row_t *row);
/** @brief A tap on LIMIT RUN's row @p i: its fix, or its reason in the
 *         alert band.  @param i the row */
void lim_ready_tap(int i);
/** @brief lim_write_why() less the PROG 5V the hold switches on: why a run
 *         started by the hold writes nothing.  @return the line, or NULL */
const char *lim_write_why_held(void);
/** @brief lim_write_why_held() as LIMIT RUN's card says it: without a PD mini
 *         the screen's own hold runs the search, so its line says that only
 *         the programming is left out.  A run another screen configured is
 *         refused there and keeps the reason.
 *  @return the line, NULL while the run can write */
const char *lim_write_note(void);
/** @brief Whether @p why is the gate's Hitec range text, PULSE MIN and MAX
 *         short of the model's travel, and the two pulses it names.
 *  @param why a gate text  @param v receives the pulses, us
 *  @return true when @p why is the gate's Hitec range text, PULSE MIN and MAX
 *          short of the model's travel */
bool lim_hitec_nums(const char *why, unsigned v[2]);
/** @brief Whether @p why is RUDDER AUTO's frame-rate text, the profile's rate
 *         past the highest that leaves its pause after the widest pulse
 *         the search's commands carry, and that rate.
 *  @param why a gate text  @param v receives the rate, Hz, and 0
 *  @return true when @p why is RUDDER AUTO's frame-rate text */
bool rauto_rate_nums(const char *why, unsigned v[2]);

/* --- servo_drive_ready.c: LIVE's, SWEEP's and RUDDER's rows -------------- */

/** @brief The rows of LIVE, SWEEP and RUDDER; LIVE and SWEEP show PORT,
 *         SUPPLY and ARM. */
typedef enum {
    DRR_PORT = 0, /**< what the tester drives                         */
    DRR_ANGLE,    /**< the angle source: RUDDER only                  */
    DRR_ZERO,     /**< ZERO taken: RUDDER only                        */
    DRR_SUPPLY,   /**< PROG 5V, the PD mini or a supply off the bench */
    DRR_ARM,      /**< ARMED, or what keeps ARM from the bench        */
    DRR_COUNT     /**< the count                                      */
} drive_row_t;

/** @brief Whether the function shown is LIVE, SWEEP or RUDDER: the READY
 *         rows over its output card and ARM that switches the supply.
 *  @return true when the function shown is LIVE, SWEEP or RUDDER */
bool drive_shown(void);
/** @brief The rows shown.  @return 3 on LIVE and SWEEP, 5 on RUDDER, 0
 *         elsewhere */
int drive_ready_count(void);
/** @brief Card row @p i as drawn now.  @param i the row
 *  @param r receives it  @return false past the last */
bool drive_ready_row(int i, rdy_row_t *r);
/** @brief The row a text the card shows as a row's state belongs to.
 *  @param why a text drive_ready_row() puts in a row's `why`
 *  @return the row; DRR_COUNT for a text of none, or one whose row shows
 *          its own state */
drive_row_t drive_row_of(const char *why);
/** @brief The first row that refuses ARM, and its text.
 *  @param row receives its card row; may be NULL
 *  @return the text; NULL when ARM may be held */
const char *drive_hold_blocked(int *row);
/** @brief The step a refusal names, for the sequence's failure.
 *  @param why a text drive_hold_blocked() returned
 *  @return servo_seq_part_t: PROG 5V, PD MINI or ARM; NONE otherwise */
servo_seq_part_t drive_part_of(const char *why);
/** @brief What ARM switches on: PORT PWM on a PROG PORT, PROG 5V on the
 *         carrier's port, the PD mini where it feeds the servo and the
 *         rail does not read fed from elsewhere.  @return the needs */
servo_seq_need_t drive_seq_need(void);
/** @brief A tap on card row @p i: its fix, or its reason in the alert
 *         band.  @param i the row */
void drive_ready_tap(int i);
/** @brief ENC CENTER: the AS5600's live count as its center, with ANGLE
 *         SOURCE AS5600 and a reading from the current link on show.
 *  @return whether it was taken */
bool drive_enc_center_take(void);
/** @brief Whether LIVE's ZERO reads SET: the IMU's own zero taken with
 *         ANGLE SOURCE IMU; with the AS5600 an ENC CENTER other than 0,
 *         or one taken since boot.  @return true when LIVE's ZERO reads SET */
bool drive_zero_set(void);
/** @brief The output card's controls laid out for the function shown:
 *         SPEED, CENTER, SWEEP and RELEASE where it has them. */
void drive_layout(void);
/** @brief The screen's start: the SET row drawn for no feed, no ENC CENTER
 *         taken. */
void drive_reset(void);
/** @brief The button left of RELEASE: CENTER on LIVE, SWEEP on SWEEP.
 *  @param fn the function whose button it is, SERVO_FN_LIVE or
 *            SERVO_FN_SWEEP
 *  @return it; empty while another function shows */
gfx_rect_t drive_act_rect(servo_fn_t fn);
/** @brief RELEASE on LIVE and SWEEP.  @return it; empty elsewhere */
gfx_rect_t drive_release_rect(void);
/** @brief A DOWN on ARM or DISARM on LIVE, SWEEP or RUDDER: DISARM and
 *         every output off, a stop of the steps, a refusal named, or the
 *         hold begun.  @param evt the DOWN  @return false on any other
 *         screen */
bool drive_arm_press(const touch_event_t *evt);
/** @brief ARM's hold fired on LIVE, SWEEP or RUDDER: the steps where a
 *         part reads off, else ARM.  @return false on any other screen */
bool drive_arm_fired(void);
/** @brief The frame: a hold dropped as a row turns red, the steps.
 *  @param dt_s the frame, s */
void drive_frame(float dt_s);
/** @brief Whether ARM's hold switches a part on first.  @return true
 *         while a part ARM needs reads off */
bool drive_switches(void);
/** @brief The output card on LIVE, SWEEP and RUDDER: the READY rows,
 *         SPEED, the type pill, the buttons and the rail line.
 *  @param c the canvas */
void drive_render_card(gfx_canvas_t *c);

/** @brief ARM, DISARM or the step under way in the footer's middle slot
 *         on LIVE, SWEEP and RUDDER.  @param c the canvas */
void drive_draw_arm(gfx_canvas_t *c);
/** @brief SPEED's track on LIVE and SWEEP.  @return it; empty elsewhere */
gfx_rect_t drive_speed_rect(void);
/** @brief The type pill under the rows.  @return its rectangle */
gfx_rect_t drive_tag_rect(void);
/** @brief SET V (@p k 0) or SET A (@p k 1) on the SET row of LIVE, SWEEP
 *         and RUDDER: a tap opens the keypad.  @param k the value
 *  @return its box; empty off those screens and on the rbmod carrier's
 *          programming port, whose 5V is fixed */
gfx_rect_t drive_set_rect(int k);
/** @brief The SET row less its plot: SET V and SET A, or the fixed 5V.
 *  @return its rectangle; empty off LIVE, SWEEP and RUDDER */
gfx_rect_t drive_set_row_rect(void);
/** @brief The plot on the SET row's right.  @return its rectangle; empty
 *         off LIVE, SWEEP and RUDDER */
gfx_rect_t drive_plot_rect(void);
/** @brief A DOWN on SET V or SET A: the press, whose release on the same
 *         box opens the keypad (ov_rest()); or the refusal in the alert
 *         band while a programming port holds the supply.
 *  @param evt the DOWN  @return whether it landed on either box */
bool drive_set_down(const touch_event_t *evt);
/** @brief The SET row repainted alone.  @param c the canvas */
void drive_draw_set(gfx_canvas_t *c);
/** @brief The plot repainted alone.  @param c the canvas */
void drive_draw_plot(gfx_canvas_t *c);
/** @brief svs_ready_t's pressed for a press on the type pill: past every
 *         row. */
#define READY_PRESS_TAG READY_ROWS_MAX
/** @brief A DOWN on the type pill on LIVE, SWEEP or RUDDER: its tap, on
 *         the release, opens the profile on TYPE.  @param evt the DOWN
 *  @return whether it landed on the pill */
bool drive_tag_down(const touch_event_t *evt);
/** @brief The type pill's tap: the profile on TYPE, or why it stays shut
 *         in the alert band. */
void drive_tag_tap(void);
/** @brief The profile in force, its frame rate and pulse range, in the
 *         danger colour for one that can destroy a servo not made for it
 *         (servo_screen_draw.c).  @param c the canvas @param r the pill */
void svs_draw_tag(gfx_canvas_t *c, gfx_rect_t r);

/** @brief Every output the bench drives off and the bench to SAFE:
 *         DISARM, the carrier's PROG 5V, the PD mini's output. */
void svs_all_off(void);
/** @brief svs_all_off() without the DISARM: the carrier's PROG 5V and the
 *         PD mini's output off, for a run's failed end that leaves the
 *         DISARM to its own step (lim_safe_follow()). */
void svs_supplies_off(void);

/* --- servo_prog_ready.c: KST's and HITEC's rows and WRITE ------------------ */

/** @brief KST's and HITEC's rows, in KST's card order; HITEC shows
 *  SERIES under PORT (prog_ready_at()). */
typedef enum {
    PRR_PORT = 0, /**< a PROG PORT the tester drives                  */
    PRR_SUPPLY,   /**< the supply the session's CONNECT switches      */
    PRR_SERVO,    /**< the servo read                                 */
    PRR_SERIES,   /**< HITEC only: D SERIES or CLASSIC, chosen here   */
    PRR_COUNT     /**< the count of the kinds                         */
} prog_ready_row_t;

/** @brief The rows the programmer's card shows: 3 on KST, 4 on HITEC.
 *  @return the count, 0 on another screen */
int prog_ready_count(void);
/** @brief Where row @p kind stands on the card shown.
 *  @param kind a prog_ready_row_t
 *  @return its index from 0, -1 where the card has no such row */
int prog_ready_at(prog_ready_row_t kind);

/** @brief Whether the screen shown is a programmer's, KST or HITEC.
 *  @return true there */
bool prog_ready_shown(void);
/** @brief KST's or HITEC's row @p i.  @param i the row @param r receives
 *  it  @return false past the last or on another screen */
bool prog_ready_row(int i, rdy_row_t *r);
/** @brief Why CONNECT starts nothing on the screen shown (prog_session_t).
 *  @return the reason; NULL where it takes a press or holds the port */
const char *prog_ready_why(void);
/** @brief Whether the session's CONNECT, read, write or LEAVE is on its
 *         way.
 *  @return true when the session's CONNECT, read, write or LEAVE is on its way */
bool prog_ready_busy(void);
/** @brief A tap on row @p i: PORT's list, SERIES' list, the supply off
 *         while its row reads ON, or the row's reason in the alert band.
 *         @param i the row */
void prog_ready_tap(int i);
/** @brief Whether a press at (@p x, @p y) lands on the supply row while it
 *         reads ON: a tap there switches an output off (svs_safe_at()).
 *  @param x the body's x @param y its y
 *  @return true when a press at (@p x, @p y) lands on the supply row while it
 *          reads ON */
bool prog_ready_stops_at(int x, int y);
/** @brief The footer's WRITE n VALUES in the middle slot.
 *  @param c the canvas */
void prog_draw_write(gfx_canvas_t *c);
/** @brief One number for what the footer's WRITE shows.
 *  @return the number; 0 on another screen */
uint32_t prog_write_sig(void);
/** @brief Whether a contact is on the footer's WRITE.
 *  @return true when a contact is on the footer's WRITE */
bool prog_write_pressed(void);
/** @brief A DOWN on the footer's middle slot on KST or HITEC.
 *  @param evt the DOWN  @return whether it landed there */
bool prog_write_down(const touch_event_t *evt);
/** @brief The rest of the press prog_write_down() took: a release before
 *         the 2s hold completes shows the hold's hint; a tap on WRITE
 *         while the session takes no write names why.
 *  @param evt the event  @return whether it was that press's */
bool prog_write_rest(const touch_event_t *evt);
/** @brief A frame of the footer's WRITE: its 2s hold writes as it
 *         completes, as the session's own WRITE n VALUES does, and its
 *         flash runs.
 *  @param dt_s the frame's time, s */
void prog_write_tick(float dt_s);
/** @brief A press on WRITE dropped. */
void prog_ready_reset(void);

#ifdef __cplusplus
}
#endif
