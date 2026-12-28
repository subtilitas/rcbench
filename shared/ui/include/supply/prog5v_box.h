/**
 * @file
 * @brief The PROG 5V box: the programming ports' own 5V on a board that
 *        switches it (the rbmod carrier's GPIO 21), its state, its live
 *        volts and amps, and its switch.
 *
 * One box shape, drawn by the screen that shows the ports' supply:
 * SUPPLY's LIVE task.  SERVO's function screens show no box: their READY
 * rows name PROG 5V, ARM and ARM + START switch it on, and KST's and
 * HITEC's supply row switches it off.  It is made of the controls those screens have: two lines of
 * text and a button with OUTPUT ON's 2s hold.
 *
 *   PROG PORTS 5V, GPIO 21: OFF          [ PROG 5V ON  ]
 *   5.02V  0.120A  0.60W  ~plot~
 *
 * - The first line names the pin it drives and the state the PROG_SUPPLY
 *   page reads: ON, OFF or NOT READ.
 * - The second line is the INA3221 channel that watches the ports' 5V
 *   (the carrier's 0x40 CH3), its last 50ms window: volts, amps and their
 *   product in watts; `--V  --A` without one.  While a programming port
 *   holds the supply it reads `HELD BY J1-n PROG PORT` instead.  Right of it,
 *   from 22 cells in, or 8px past a longer line, to 8px before the button,
 *   the box's plot of the same windows (prog5v_box_set_plot()), 20px tall:
 *   grid and traces, no labels; none where under 48px remain.
 * - The button: PROG 5V ON, a 2s hold (UI_HOLD_S), while the supply reads
 *   OFF and no port holds it; PROG 5V OFF, a tap, while it reads ON and no
 *   port holds it.  It takes no press otherwise and is drawn dimmed.
 *
 * The carrier's input supply: M7 makes the ports' 5V from the +15V net,
 * the USB-C input through the PD trigger M6, set to 15V on the carrier.
 * The PD mini on J8 runs from the same input and reports it.  While a
 * board with the switch has a PD mini reading under PROG5V_INPUT_MIN_MV
 * (prog5v_box_input_low_mv()), the box's second line reads
 * `INPUT 5.1V: NEEDS 15V` in red, PROG 5V ON takes no press and names the
 * input in the alert band (prog5v_box_input_why()), and the screens that
 * switch the 5V for a run or a session refuse the same way.  An input that
 * goes low under the hold ends it with the same text, prog5v_box_ask_on()
 * asks nothing while it is low, and the control task refuses an ON that
 * reaches it then (apply_prog5v_cmd()).  No PD mini reading, no warning.
 *
 * What the box asks goes out as a command (prog5v_box_poll_cmd()); the
 * control task judges an ON as it judges the PD mini's OUTPUT ON.  The box
 * remembers which screen switched the supply on: leaving that screen
 * switches it off (prog5v_box_left()), as leaving SUPPLY does for the PD
 * mini's output, unless a port holds it.  One that reads ON and that no
 * screen switched on goes off as any of them is left.
 *
 * The state, the pin, the holding port and the reading are written by the
 * control task's publisher and read by app_main: atomic words.  The boxes
 * and the command are app_main's.
 *
 * Pure C, no ESP-IDF.  Host-tested in test_prog5v_box.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PROG5V_BOX_H
#define RCBENCH_PROG5V_BOX_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"
#include "ui_plot.h"
#include "ui_text.h"     /* before ui_widgets.h: ui_theme.h names UI_TEXT */
#include "ui_widgets.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The box's height: one button, UI_TAP_MIN (48px). */
#define PROG5V_BOX_H     48
/** @brief The button's width, px: PROG 5V AUS is 11 cells of 10px. */
#define PROG5V_BOX_BTN_W 136
/** @brief The box's least width, px: the 8 x 16 lines' 27 cells, a gap
 *         and the button. */
#define PROG5V_BOX_MIN_W (27 * 8 + 4 + PROG5V_BOX_BTN_W)
/** @brief The plot's left edge in the box: line 2's longest, 22 cells. */
#define PROG5V_BOX_PLOT_DX (22 * 8)
/** @brief The columns a PROG 5V plot and SERVO's rail plot span and scale
 *         over: the widest view of them, LIMIT RUN's 600px column, 30.0s
 *         at 20 points a second.  A narrower view shows the newest of
 *         them on the same scales. */
#define PROG5V_PLOT_COLS 600

/** @brief The carrier's input supply under this is low, mV.  The PD
 *         trigger M6 is set to 15V on the carrier; 13500mV is 15V less 10%,
 *         room for the PD mini's reading and the cable's drop under load.
 *         A source that gives 5V, 9V or 12V reads under it. */
#define PROG5V_INPUT_MIN_MV 13500u

/** @brief No port holds the supply. */
#define PROG5V_HELD_NONE 0xFFu
/** @brief A port holds it, and the panel does not know which. */
#define PROG5V_HELD_SOME 0xFEu

/** @brief The screen a box is on, and the one the supply is: its box, its
 *         steps or its programmer switched it on.  The owner stays over a
 *         programmer's power cycle and goes with an OFF asked, or read
 *         while no port holds the supply. */
typedef enum {
    PROG5V_BY_NONE = 0, /**< no screen: no box of the panel switched the
                             supply on, or no box is shown */
    PROG5V_BY_SERVO,   /**< SERVO's output card, the programmers' too */
    PROG5V_BY_SUPPLY,  /**< SUPPLY's LIVE task                        */
    PROG5V_BY_RECEIVER, /**< RECEIVER's receiver supply              */
} prog5v_by_t;

/** @brief SERVO's programmers whose session holds the ports' 5V. */
typedef enum {
    PROG5V_SES_KST = 0, /**< KST and Chaservo                          */
    PROG5V_SES_HITEC,   /**< Hitec, both series                        */
    PROG5V_SES_COUNT,
} prog5v_ses_t;

/** @brief What a box asked for, once (prog5v_box_poll_cmd()). */
typedef struct {
    bool        on;    /**< the hold completed: OUTPUT 1              */
    bool        off;   /**< a tap, or the screen that switched it on
                            was left: OUTPUT 0                        */
    prog5v_by_t by;    /**< the screen that asked                     */
    uint32_t    cuts;  /**< for an ON: the PROG_SUPPLY cuts published
                            as its hold began
                            (prog5v_box_publish_cuts()); an error or an
                            OFF since refuses it                      */
} prog5v_cmd_t;

/** @brief One box on one screen. */
typedef struct {
    gfx_rect_t  r;         /**< the box                                 */
    prog5v_by_t by;        /**< the screen it is on                     */
    ui_hold_t   hold;      /**< PROG 5V ON's hold                       */
    bool        pressed;   /**< a press is on the button                */
    bool        press_on;  /**< the supply read ON when it began        */
    bool        was_on;    /**< ON as last seen, for the hold's reach   */
    uint32_t    rev;       /**< moves with anything the box shows       */
    bool        was_stops; /**< prog5v_box_stops() at the last tick      */
    uint32_t    seen;      /**< the published state word, last seen     */
    uint32_t    seen_read; /**< the published reading word, last seen   */
    uint32_t    seen_in;   /**< the low input, last seen                */
    uint32_t    cuts;      /**< the cuts published as the press began   */
    ui_plot_t  *plot;      /**< the host's plot of the 5V, or NULL      */
    uint16_t    seen_win;  /**< the window @ref plot took its last point of */
} prog5v_box_t;

/* --------------------------------------------- from the control task */

/**
 * @brief Publish the supply as the PROG_SUPPLY page reads.
 * @param state     a prog_supply_state_t: 0 none (no box), 1 not read,
 *                  2 off, 3 on
 * @param pin       the switching GPIO
 * @param held_port the port a programmer session holds it with, 0 to 3;
 *                  PROG5V_HELD_SOME, PROG5V_HELD_NONE
 */
void prog5v_box_publish(uint8_t state, uint8_t pin, uint8_t held_port);

/**
 * @brief Publish the PROG_SUPPLY link's cuts (prog_supply_link_cuts()): an
 *        ON carries them from the moment its hold begins, so an error
 *        during the hold refuses it as well.
 * @param cuts the count
 */
void prog5v_box_publish_cuts(uint32_t cuts);

/**
 * @brief The holding port to publish: the KST session's port, else the
 *        Hitec session's, else some port while either the panel or the
 *        page says one holds the supply.
 * @param kst_port   the KST session's port, 0 to 3; -1 without one
 * @param hitec_port the Hitec session's port, 0 to 3; -1 without one
 * @param some       a port holds it as the panel or the page has it
 * @return 0 to 3, PROG5V_HELD_SOME or PROG5V_HELD_NONE; a port past 3
 *         counts as none named
 */
uint8_t prog5v_box_held_port(int kst_port, int hitec_port, bool some);

/**
 * @brief Publish the last reading of the channel that watches the ports'
 *        5V.
 * @param ok     whether there is one
 * @param mv     its mean bus voltage, mV
 * @param ma     its mean current, mA, signed
 * @param window its window's number (the SENSE_WIN page's WINDOW
 *               register): a reading whose number moved is a new one,
 *               the same values or not
 */
void prog5v_box_reading(bool ok, uint16_t mv, int16_t ma, uint16_t window);

/**
 * @brief Publish the PD mini's input voltage as the SUPPLY page last read
 *        it (supply_link_input_mv()).
 * @param vin_mv the input, mV; 0 for none: no PD mini, or none online
 */
void prog5v_box_publish_input(uint16_t vin_mv);

/**
 * @brief The carrier's input supply when it is low: a board with the
 *        switch (prog5v_box_shown()) and a PD mini reading of its input
 *        under PROG5V_INPUT_MIN_MV.  Safe from either task: atomic words.
 * @return the input, mV; 0 while it is not low, without a reading and on a
 *         board without the switch
 */
uint16_t prog5v_box_input_low_mv(void);

/**
 * @brief The refusal and the warning for a low input, in the language
 *        showing: `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`.  One
 *        buffer, rewritten at each call, so the gates of the screens find
 *        it by its address (prog5v_box_input_is()).  app_main only.
 * @return the text; NULL while the input is not low
 */
const char *prog5v_box_input_why(void);

/**
 * @brief Whether @p why is prog5v_box_input_why()'s text.
 * @param why a gate's text, or NULL
 * @return true for that buffer's address
 */
bool prog5v_box_input_is(const char *why);

/**
 * @brief The short form for a READY card's tag and SUPPLY's head line:
 *        `INPUT 5.1V < 15V`.
 * @param buf where it goes
 * @param n   its size
 * @return @p buf; "" while the input is not low; "" for no buffer
 */
const char *prog5v_box_input_tag(char *buf, size_t n);

/* ---------------------------------------------------- for the screens */

/**
 * @brief Whether a box is shown at all: the board switches the ports' own
 *        supply and the page serves it.
 * @return true while the published state is not none
 */
bool prog5v_box_shown(void);

/**
 * @brief Whether the supply reads ON as published.
 * @return true for ON
 */
bool prog5v_box_on(void);

/**
 * @brief The application's word on an ON the box's poll gave it: on its
 *        way to the port and not reported yet, or no longer (reported,
 *        refused or dropped).  Each frame, after the poll.
 *        The owner is kept to the published state here, whichever screen
 *        is shown (prog5v_by_t).
 * @param coming true while an ON is on its way or the supply is live
 */
void prog5v_box_set_on_coming(bool coming);

/**
 * @brief Whether the button is PROG 5V OFF: the supply reads ON, or an ON
 *        is asked and not reported yet.  A press on it then asks OFF.
 * @return true while the button stops
 */
bool prog5v_box_stops(void);

/**
 * @brief The last reading of the channel that watches the ports' 5V, as
 *        published: SERVO's plot of the PROG 5V on the rbmod carrier's
 *        programming port takes a point each time @p window moves.
 * @param mv     receives its mean bus voltage, mV; may be NULL
 * @param ma     receives its mean current, mA, signed; may be NULL
 * @param window receives its window's number; may be NULL
 * @return whether there is one; the outputs are 0 without
 */
bool prog5v_box_last(uint16_t *mv, int16_t *ma, uint16_t *window);

/**
 * @brief Set a box up on a screen, nothing pressed.
 * @param b  the box; nothing for NULL
 * @param r  where it is drawn, PROG5V_BOX_H tall and PROG5V_BOX_MIN_W wide
 *           at least
 * @param by the screen
 */
void prog5v_box_init(prog5v_box_t *b, gfx_rect_t r, prog5v_by_t by);

/**
 * @brief The volts, amps and watts series, one time base and floors of
 *        5V, 0.5A and 5W: SERVO's rail plot and every PROG 5V plot, so
 *        both draw on the same scales.  The plot starts empty and running.
 * @param p the plot; nothing for NULL
 */
void prog5v_box_plot_init(ui_plot_t *p);

/**
 * @brief Give a box the host's plot of the ports' 5V: prog5v_box_tick()
 *        adds a point of each new window to it, and prog5v_box_render()
 *        draws it right of the second line.
 * @param b the box
 * @param p the plot, made by prog5v_box_plot_init(); NULL for none
 */
void prog5v_box_set_plot(prog5v_box_t *b, ui_plot_t *p);

/**
 * @brief Add a point of the channel's newest window to @p p unless the
 *        window is the one @p seen names.
 * @param p    the plot; nothing for NULL
 * @param seen the window last taken, updated
 * @return true when a new window arrived, a point added or not
 */
bool prog5v_box_follow(ui_plot_t *p, uint16_t *seen);

/**
 * @brief The button's rect: the box's right end.
 * @param b the box
 * @return the rect; empty for NULL
 */
gfx_rect_t prog5v_box_button(const prog5v_box_t *b);

/**
 * @brief Whether the button takes a press now: shown, read ON or OFF, and
 *        no port holding the supply.
 * @return true when the button takes a press now
 */
bool prog5v_box_live(void);

/**
 * @brief Why the button takes no press while prog5v_box_live() is false.
 * @return P5_LOCKED's text while a port holds the supply, P5_NOT_READ's
 *         while the IOmcu's report of it is missing; the table's own string
 */
const char *prog5v_box_locked_why(void);

/**
 * @brief Why the button does nothing now: its one reason, which the draw
 *        greys it by and the press names.  The lock
 *        (prog5v_box_locked_why()), and for PROG 5V ON alone an input under
 *        the 15V M7 needs (prog5v_box_input_why()); PROG 5V OFF is a stop
 *        and an input refuses it never.
 * @return the text; NULL while the button acts
 */
const char *prog5v_box_on_why(void);

/**
 * @brief A contact came down on the button (the screen routed it here):
 *        while the supply reads ON the press asks OFF at once, while it
 *        reads OFF the hold begins.
 * @param b the box
 * @return true when the box took the press; false while the button takes
 *         none, and the press is the screen's to drop
 */
bool prog5v_box_press(prog5v_box_t *b);

/**
 * @brief The press moved: off the button, a hold not yet complete is
 *        abandoned.
 * @param b the box
 * @param x where the contact is, px
 * @param y where the contact is, px
 * @return true when the press ended here
 */
bool prog5v_box_drag(prog5v_box_t *b, int x, int y);

/**
 * @brief The press lifted: a press on PROG 5V OFF asked OFF as it came
 *        down and its release asks nothing; a hold that completed asks
 *        nothing more; a hold let go before UI_HOLD_S shows
 *        HOLD_HINT_PROG5V on the band (ui_hold_end()).
 * @param b  the box
 * @param up the UP that ended the press, in screen coordinates; NULL for a
 *           press dropped without one, which asks nothing
 */
void prog5v_box_release(prog5v_box_t *b, const touch_event_t *up);

/**
 * @brief Every gesture dropped (a touch loss): a hold not complete asks
 *        nothing, and an ON this box's hold asked that no poll has
 *        collected yet is withdrawn; an OFF asked stays.
 * @param b the box
 */
void prog5v_box_cancel(prog5v_box_t *b);

/**
 * @brief Time passed: a hold of UI_HOLD_S on PROG 5V ON asks ON once; the
 *        published state followed.
 * @param b    the box
 * @param dt_s the time, s
 */
void prog5v_box_tick(prog5v_box_t *b, float dt_s);

/**
 * @brief A line of the box, in the language showing.
 * @param line 0: `PROG PORTS 5V, GPIO 21: OFF`; 1: `5.02V  0.120A`,
 *             `--V  --A` without a reading, `HELD BY PROG PORT 1` while a
 *             port holds the supply
 * @param buf  where it goes
 * @param n    the size of @p buf, bytes
 * @return @p buf; "" while no box is shown, for no buffer
 */
const char *prog5v_box_text(int line, char *buf, size_t n);

/**
 * @brief Draw the box: its ground, its two lines and its button.
 * @param b the box
 * @param c the canvas
 */
void prog5v_box_render(const prog5v_box_t *b, gfx_canvas_t *c);

/**
 * @brief A programmer of SERVO has a port, from CONNECT to the end of its
 *        LEAVE, or no longer.  A supply that reads ON under a session and
 *        is nobody's is SERVO's: CONNECT switched it on.
 * @param ses  the programmer
 * @param held whether its session has a port of this bench
 */
void prog5v_box_set_session(prog5v_ses_t ses, bool held);

/**
 * @brief The screen @p by is shown: an OFF owed for leaving it is taken
 *        back.
 * @param by the screen
 */
void prog5v_box_entered(prog5v_by_t by);

/**
 * @brief The screen @p by was left: an OFF when the supply is its, read ON
 *        yet or still on its way.  While a port holds the supply the OFF is
 *        owed: it goes when the port lets go, or as soon as the supply
 *        reads OFF under the hold, in a power cycle, so that the cycle's ON
 *        is refused; prog5v_box_entered() takes it back.  A supply that
 *        reads ON and is nobody's, as after a restart of the panel alone,
 *        goes off too by the rule of the PD mini's output
 *        (supply_own_nobodys()), and the band says so (nobodys_off.h).
 * @param by the screen
 */
void prog5v_box_left(prog5v_by_t by);

/**
 * @brief SERVO was left with a CONNECT on its way, which is aborted: the
 *        OFF owed (prog5v_box_left(), before this) goes as soon as the port
 *        holds the supply, read ON or not.
 */
void prog5v_box_give_up(void);

/**
 * @brief An OFF asked by the bench, not by a box: a limit run on the rbmod
 *        carrier's programming port that ended in an abort.  Posted
 *        whoever switched the supply on and whatever holds it; it stands
 *        over an ON in the same poll.
 * @param by the screen that asks
 */
void prog5v_box_ask_off(prog5v_by_t by);

/**
 * @brief An ON asked by the bench, not by a box: ARM + START's step that
 *        switches the ports' 5V on (servo_start_seq.h).  The supply is
 *        then @p by's, as after its box's hold: leaving that screen
 *        switches it off.  Taken under the cuts published now; an OFF
 *        asked in the same poll stands over it.
 * @param by the screen that asks
 */
void prog5v_box_ask_on(prog5v_by_t by);

/**
 * @brief What the boxes asked, once.
 * @param out receives it; NULL drops it
 * @return true when there was something
 */
bool prog5v_box_poll_cmd(prog5v_cmd_t *out);

/**
 * @brief Whether an ON is asked and not collected, one that waits for the
 *        failsafe's CLEAR among them (on_clear.h).
 * @return true while it is.
 */
bool prog5v_box_on_waits(void);

/** @brief Drop an ON not collected: the button reads ON again. */
void prog5v_box_on_drop(void);

/**
 * @brief Forget the command and the owner: a fresh start (tests, a
 *        restart of the screens).
 */
void prog5v_box_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PROG5V_BOX_H */
