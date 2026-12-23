/**
 * @file supply_screen.h
 * @brief The SUPPLY screen: a programmable supply set, switched and
 *        watched.
 *
 * MOTOR & ESC's layout with a supply's controls: the plot of voltage, current
 * and power on the left, the readouts on the right, the two set points below
 * the plot and the output switch beside them.  The output comes on with a
 * hold, as ARM does, and goes off with a tap.
 *
 * A workbench (ui_workbench.h): the strip at the top shows LIVE, the plot
 * and the set points, and SETTINGS, the operator's limits in the same
 * column -- caps on the set points, the set points after a restart, the
 * trips and the questions -- kept in the settings model.  The menu's tile
 * opens LIVE; a tab switch is no navigation level.
 *
 * A set point is shown beside its reading everywhere: in brackets on the
 * rail's cards and dashed in the plot.  A tap on a card or on a set point's
 * value opens a keypad over the left column.  The right column stays live
 * on both tasks and under the keypad and the question, so OUTPUT OFF is
 * always a tap away.
 *
 * Owns no hardware and performs no I/O (input/output): it is handed a
 * supply_state_t and touch events, and commands are read back out.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "settings.h"
#include "supply.h"
#include "ui_keypad.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The screen whose ON the output is.  Leaving that screen switches the
 * output off (supply_screen_left()); no other screen names a live output,
 * so none is left on behind one that is not shown.
 */
typedef enum {
    SUPPLY_BY_NONE = 0,     /* off, or on and asked by nobody here */
    SUPPLY_BY_SUPPLY,       /* OUTPUT ON on SUPPLY                  */
    SUPPLY_BY_SERVO,        /* SERVO: OUTPUT ON, a test, the programmer */
    SUPPLY_BY_STICK,        /* a stick run on ESC STICK             */
    SUPPLY_BY_RECEIVER,     /* RECEIVER's servo supply box          */
} supply_by_t;

/** @brief LIVE's views of the readings: the plot or the table. */
typedef enum {
    SUPPLY_PANE_PLOT = 0,
    SUPPLY_PANE_TABLE,
    SUPPLY_PANE_COUNT
} supply_pane_t;

/**
 * What the screen asks the application to do since the last poll.  Both an
 * OFF and a RESET PEAKS can be pending at once.  An OFF outranks an ON: one
 * that is pending drops any ON asked after it.
 *
 * The set points are not in it.  They are a level, read with
 * supply_screen_set_v() and supply_screen_set_i(), so an application that
 * loses a command does not lose the voltage the screen shows.
 */
typedef struct {
    bool on;           /**< switch the output on                  */
    bool off;          /**< switch it off                         */
    bool reset;        /**< start the extremes again              */
    bool module_reset; /**< restart the PD mini                   */
} supply_cmd_t;

/**
 * @brief What shows.  A tile opens LIVE.
 * @return A ui_wb_task_t: UI_WB_SETTINGS while the SETTINGS list the footer
 *         opens covers the body, UI_WB_LIVE otherwise.
 */
int supply_screen_task(void);

/**
 * @brief One sample, for the readouts and, while the output is on, the plot.
 *
 * @param s the sample
 */
void supply_screen_push(const supply_state_t *s);

/**
 * @brief The newest sample supply_screen_push() took, as it took it: zeroed, so
 *  not online, before the first.
 *
 * @return the sample
 */
const supply_state_t *supply_screen_reading(void);

/**
 * @brief Whether the supply's output is on, as the supply reports it.  That bounds
 * a run: switching on clears the plot and starts it, switching off holds it.
 *
 * @param on true when the output is on
 */
void supply_screen_set_output(bool on);

/**
 * @brief What the set points may be; the sliders and steps follow it.
 *
 * @param caps the caps
 */
void supply_screen_set_caps(const supply_caps_t *caps);

/**
 * @brief Whether the numbers come from the panel's model rather than a
 *   supply.
 *
 * @param model true when the numbers are the model's
 */
void supply_screen_set_model(bool model);
/**
 * @brief Whether the numbers come from the panel's model.
 * @return True for the model, false for a supply.
 */
bool supply_screen_model(void);

/**
 * @brief The PD mini's UART (universal asynchronous receiver-transmitter) rate in
 * baud, shown after ONLINE in the header ("ONLINE 38400"); 0 shows none.
 * Not shown for the model, nor while the module does not answer.
 *
 * @param baud the rate in baud; 0 for none
 */
void supply_screen_set_baud(uint32_t baud);

/**
 * @brief The PD mini's UART pins, IOmcu GPIO numbers, named in the header
 *        ("PD MINI TX GPIO 12 RX GPIO 13").
 *
 * With either pin not set, or both on one GPIO, the header says "PD MINI
 * NO PINS": the page holds no pins then.  Not shown for the model.
 *
 * @param tx  the TX pin; negative is not set
 * @param rx  the RX pin; negative is not set
 */
void supply_screen_set_pins(int tx, int rx);

/**
 * @brief The programming ports' own supply, on a board that switches one
 *        (link 4.32, PROG_SUPPLY; the rbmod carrier's GPIO 21): CONTROL
 *        shows it under OUTPUT as `PROG PORTS 5V, GPIO 21: ON`, `OFF` or
 *        `NOT READ`.  The KST and Hitec programmers switch it; SUPPLY
 *        offers no key for it.  Any task: held atomically.
 *
 * @param state prog_supply_state_t: 0 (none) shows no line
 * @param pin   the switching GPIO
 */
void supply_screen_set_prog_5v(uint8_t state, uint8_t pin);

/**
 * @brief The left text of the header strip: the supply and its pins, the
 *        answer and the rate ("PD MINI TX GPIO 12 RX GPIO 13   ONLINE
 *        38400"), 47 characters at most.  On the rbmod carrier with its
 *        input supply low (prog5v_box_input_low_mv()) the input in place of
 *        the answer and the rate: "PD MINI TX GPIO 7 RX GPIO 6   INPUT 5.1V
 *        < 15V", 50 characters at most.
 * @param out   takes the text
 * @param size  bytes at @p out
 */
void supply_screen_header_text(char *out, size_t size);

/**
 * @brief The SETTINGS list at the PD mini's heading, as a tap on the
 *        SIMULATED line opens it: the PD mini's enable, TX, RX and baud.
 *        With the output on it does not open, and the alert band says why.
 *        Nothing else changes, and nothing is sent.
 */
void supply_screen_open_pdmini(void);

/**
 * @brief The SETTINGS list at its top, as SERVO's caps button opens it:
 *        where the caps are set.  Called after the router's entry, which
 *        opens LIVE.  With the output on it does not open, and the alert
 *        band says why.  Nothing else changes, and nothing is sent.
 */
void supply_screen_open_limits(void);

/**
 * @brief GRAPH right of RESET PEAKS while it shows: a SUPPL log closed since
 *        power-on (graph_key.h), in the body's coordinates.
 * @return its rectangle; empty while hidden
 */
gfx_rect_t supply_screen_graph_rect(void);

/**
 * @brief The section of the SETTINGS list in view.
 * @return 0 the limits, 1 the PD mini's heading in the pane's top half or
 *         above it, -1 with the list closed
 */
int supply_screen_settings_tab(void);

/** @brief Whether the SETTINGS list the footer opens shows, over the body.
 *  @return true while it does */
bool supply_screen_settings_shown(void);

struct ui_setlist;
/** @brief The SETTINGS list, for a test to read its geometry and state.
 *  @return the list */
const struct ui_setlist *supply_settings_list(void);

/**
 * @brief The list row of setting @p id.
 * @param id the setting
 * @return the row, -1 for a setting the list does not hold
 */
int supply_settings_row(setting_id_t id);

/** @brief RESET PD MINI's list row: the last, on a PD mini.
 *  @return the row, -1 on the model */
int supply_settings_modreset_row(void);

/** @brief The setting the list's keypad is open for.
 *  @return the setting, -1 with no keypad open */
int supply_screen_keypad_setting(void);

/** @brief The SETTINGS list's keypad, for a test to find its keys.
 *  @return the keypad */
const ui_keypad_t *supply_settings_keypad(void);

/**
 * @brief The voltage set point as the screen holds it, snapped to the caps.
 *
 * @return the set point, V
 */
float supply_screen_set_v(void);
/**
 * @brief The current limit's set point as the screen holds it, snapped to
 *        the caps.
 * @return The set point, A.
 */
float supply_screen_set_i(void);

/**
 * The settings have been loaded: take the limits from them and start the
 * set points at the start values.  Called once after settings_init(); the
 * screen reads nothing from the settings before it.
 */
void supply_screen_settings_loaded(void);

/**
 * @brief The operator's limits as the screen last read them from the
 *   settings.
 *
 * @return the limits
 */
supply_limits_t supply_screen_limits(void);

/**
 * @brief The caps were changed in the settings from elsewhere: they are
 *        read again.  A start value they correct waits with that change
 *        for SAVE or DISCARD; no save is asked.
 */
void supply_screen_limits_changed(void);

/*
 * For another screen that sets the supply: SERVO, beside the servo the
 * supply feeds.  The set points and the output stay this screen's, one of
 * each; what SERVO types, switches on or puts back lands here as if it
 * were done here.
 */

/**
 * @brief The set points' range: the supply's caps narrowed by the operator's.
 *
 * @return the caps
 */
supply_caps_t supply_screen_caps(void);

/**
 * @brief Whether a set point typed now waits for a question before it
 *        reaches the supply: the output live or an ON on its way, and
 *        SETTINGS, CONFIRM WHILE ON, KEYPAD on.
 * @return true then
 */
bool supply_screen_typed_asks(void);

/**
 * @brief Both set points, typed elsewhere and confirmed where they needed it;
 *  snapped to the caps.
 *
 * @param v the voltage set point, V
 * @param i the current set point, A
 */
void supply_screen_put(float v, float i);

/** The output as the supply last reported it. */
/**
 * @brief Whether a servo programming port is out of PWM.  The IOmcu then
 * takes an OFF from the panel and no other command (supply_page.h), and
 * this screen offers the same: OUTPUT OFF and RESET PEAKS work, OUTPUT ON,
 * the sliders, the steps and the set points' keypads take no press and are
 * drawn dimmed, supply_screen_put() and supply_screen_ask_on() do nothing,
 * and the MODE card says who holds the supply.  What was under way when
 * the port left PWM -- a hold on OUTPUT ON, a drag, a keypad of a set
 * point, a question -- ends unanswered.
 *
 * @param held true when a port holds the supply
 */
void supply_screen_set_port_held(bool held);
/**
 * @brief The Hitec programmer's word on the same hold: the supply is held
 *        while either programmer says so.  supply_screen_set_port_held() is
 *        the KST programmer's.
 * @param held whether the Hitec programmer says a programming port holds
 *        the supply
 */
void supply_screen_set_hitec_held(bool held);
/**
 * @brief The SUPPLY page's own word on the same hold (LINK_SP_PORT): held
 *        while a port of either programmer holds the SUPPLY page.  It may
 *        let go after the programmer's word; the release then arms the
 *        restore offer as the programmer's end did.
 * @param held whether the SUPPLY page says a programming port holds it
 */
void supply_screen_set_page_held(bool held);
/**
 * @brief Whether the programming ports run from their own supply (the
 *        PROG_SUPPLY page, the rbmod carrier's 5V) and not from the PD
 *        mini.  The programmers' words then hold nothing here: the IOmcu
 *        never holds the SUPPLY page for a port on such a board, and the
 *        PD mini stays the operator's through a session.
 * @param own whether the ports' own supply is the programmers' supply
 *        (prog_supply_link_owns())
 */
void supply_screen_set_ports_own(bool own);
/**
 * @brief Whether the programming ports run from their own supply
 *        (supply_screen_set_ports_own()): the PD mini then feeds the servo
 *        outputs alone.
 * @return true on the rbmod carrier
 */
bool supply_screen_ports_own(void);
/**
 * @brief The KST programmer's LEAVE has ended with the port back in PWM
 *        (kst_prog_leaves() counted up).  The release of the hold on this
 *        screen arms the restore offer (supply_screen_restore_offer()) when
 *        the last programmer's word to let go before it was let go after
 *        that programmer's LEAVE; any other release arms nothing.
 */
void supply_screen_kst_leave_done(void);
/**
 * @brief The same for the Hitec programmer's LEAVE (hitec_prog_leaves()).
 */
void supply_screen_hitec_leave_done(void);
/**
 * @brief Whether a programming port holds the supply
 *        (supply_screen_set_port_held()).
 * @return True while it holds it.
 */
bool supply_screen_port_held(void);

/**
 * @brief The set points a programming port gave the supply, onto the screen:
 *        supply_screen_put() for the one caller that reports and does not
 *        ask.  The set points it replaces are kept as the operator's for
 *        supply_screen_port_done(), unless they are the last port's
 *        unchanged.
 * @param v the port's voltage set point, V
 * @param i the port's current limit, A
 */
void supply_screen_adopt(float v, float i);

/**
 * @brief The operator's set points back once the port is done with the
 *        supply: when @p free_off, no programming port holds the screen,
 *        the screen has no output on or asked, and OUTPUT ON is not being
 *        held (supply_screen_output_held()).  They come back only where
 *        the set points are still the port's; a change since, by the
 *        operator, a cap or another screen, stands.  Either way the
 *        operator's are then forgotten.  A live output is given them only
 *        through SERVO's question (supply_screen_restore_offer()): after a
 *        LEAVE that leaves the output on, and an answer NO, they wait for
 *        its OFF.
 * @param free_off the last read of the supply showed no programming port
 *        holding it and its output asked off and read off
 *        (supply_link_port_free_off()), and no other screen holds its
 *        OUTPUT ON (servo_screen_output_held())
 */
void supply_screen_port_done(bool free_off);

/**
 * @brief The operator's set points offered back onto a live output: a KST
 *        or Hitec LEAVE ended the hold of a programming port on the supply
 *        (supply_screen_kst_leave_done(), supply_screen_hitec_leave_done())
 *        with the output reported on at the port's set points, no OFF on
 *        its way or owed, and the operator's
 *        from before the port (supply_screen_adopt()) differ from them
 *        under the caps.  The offer stands while no port holds the supply
 *        again, the set points stay the port's and the output stays on: an
 *        OFF reported, a stop (supply_screen_cancel_on()) or an OFF asked
 *        ends it for good.  Any other end of the hold offers nothing:
 *        RELEASE PORT, a STOP, an error, a lost link, a restart of the
 *        panel or the IOmcu, a port the IOmcu gives back without a LEAVE,
 *        and the ports turning to their own supply
 *        (supply_screen_set_ports_own()).  SERVO asks the operator with it
 *        and ends it with supply_screen_restore_taken().
 * @param v takes the operator's voltage set point under the caps, V;
 *        nothing is written with @p v or @p i NULL
 * @param i takes the operator's current limit under the caps, A
 * @return true while the offer stands
 */
bool supply_screen_restore_offer(float *v, float *i);

/**
 * @brief The offer of supply_screen_restore_offer() has been asked: it
 *        ends, whatever the answer.  While the port's set points stand,
 *        the operator's still come back at the output's next OFF
 *        (supply_screen_port_done()).
 */
void supply_screen_restore_taken(void);

/**
 * @brief Whether the output is on as this screen believes it: what the
 *        supply reported, with an OFF this screen asked for and has not
 *        yet seen answered counted as off.
 * @return True for on.
 */
bool supply_screen_output_on(void);

/**
 * @brief The output on, or an ON asked for and still on its way: what a set
 *  point change is asked about.
 *
 * @return true while it is
 */
bool supply_screen_output_live(void);

/**
 * @brief How many times the output has been reported going off.  A question
 *  about a live output records it and stands only while it is unchanged:
 *  an OFF and a new ON between two frames end the run it was about.
 *
 * @return the count
 */
uint32_t supply_screen_off_count(void);

/**
 * @brief How many OFFs this screen has posted, from any screen, counted
 *        from the moment each is asked and not when the supply reports it.
 *        SERVO's restore question records it and stands only while it is
 *        unchanged: an OFF asked ends it before the output reads off.
 * @return The count, modulo 2^32.
 */
uint32_t supply_screen_off_asks(void);

/**
 * @brief OUTPUT ON's hold completed elsewhere, as it does here: an ON is posted
 *  unless an OFF already is, and the output is @p by's from then on.
 *
 * @param by the screen whose ON it is
 */
void supply_screen_ask_on(supply_by_t by);

/**
 * @brief The screen whose ON the output is, or SUPPLY_BY_NONE: off, no ON on
 *  its way, or an OFF asked since.
 *
 * @return the screen
 */
supply_by_t supply_screen_owner(void);

/**
 * @brief An output reported on that nobody here asked for becomes @p by's: the
 * servo programmer's CONNECT, which switches a PD mini on through the
 * IOmcu and not through this screen.  An owned output keeps its
 * owner.
 *
 * @param by the screen it becomes
 */
void supply_screen_claim(supply_by_t by);

/**
 * @brief Screen @p by is left.  An output it owns -- on, or an ON on its way --
 * is switched off.  While a servo programming port holds the supply
 * (supply_screen_set_port_held()) an OFF would end the port's session and
 * cut a write on the wire: the OFF is owed instead, and sent when the port
 * lets go, or as soon as the output reads off in the power cycle of a servo
 * programmer's session, so that the cycle's ON is refused, unless
 * supply_screen_entered() came first.  Left by SERVO under such a session,
 * an output nobody owns is SERVO's: a CONNECT's ON may still come.  An output another
 * screen owns, or none, stays as it is.
 *
 * @param by the screen left
 */
void supply_screen_left(supply_by_t by);

/**
 * @brief SERVO is left with a CONNECT on its way, which is aborted: the OFF
 *        owed for the leave goes in the next frame, the output on or off.
 */
void supply_screen_give_up(void);

/**
 * @brief supply_screen_left(), but an OFF owed under a port's hold is not
 *        taken back by supply_screen_entered(): a stop's OFF.
 *
 * @param by the screen whose output it is
 */
void supply_screen_off_for_good(supply_by_t by);

/**
 * @brief Screen @p by is shown again: an OFF owed for leaving it is dropped.
 *
 * @param by the screen shown
 */
void supply_screen_entered(supply_by_t by);

/**
 * @brief Whether an OFF is owed for a screen left while a port held the
 *   supply.
 *
 * @return true when one is
 */
bool supply_screen_off_owed(void);

/** OUTPUT OFF tapped elsewhere: an OFF is posted, and any ON dropped. */
void supply_screen_ask_off(void);

/**
 * @brief Whether OUTPUT ON is being held on this screen: a press on the switch
 *  that began with the output off.
 *
 * @return true while it is
 */
bool supply_screen_output_held(void);

/**
 * @brief Whether an OFF is posted and not yet taken by
 *   supply_screen_poll_cmd().
 *
 * @return true while it is
 */
bool supply_screen_off_pending(void);

/** A hold under way is abandoned and a pending ON dropped: STOP. */
void supply_screen_cancel_on(void);

/**
 * @brief How many times supply_screen_cancel_on() has run: a hold on another
 *        screen's supply control ends when the count moves.
 * @return the count, modulo 2^32
 */
uint32_t supply_screen_stops(void);

/**
 * @brief Whether an ON this screen asked for can still be on its way: false once
 * the application has taken every ON it sent and the output is not on, so
 * an ON it dropped -- stale, or lost to a full queue -- stops counting as
 * live.  An ON this screen holds and has not handed over still counts.
 *
 * @param coming true when an ON can still be on its way
 */
void supply_screen_set_on_coming(bool coming);

/**
 * @brief True when anything was asked; clears it.
 *
 * @param out receives the command
 * @return true when a command was taken
 */
bool supply_screen_poll_cmd(supply_cmd_t *out);

/**
 * @brief Whether an ON is asked and not collected, one that waits for the
 *        failsafe's CLEAR among them (on_clear.h).
 * @return true while it is.
 */
bool supply_screen_on_waits(void);

/** @brief Drop an ON not collected: the button reads ON again. */
void supply_screen_on_drop(void);

/** @brief Everything SUPPLY draws is drawn again on its next frame. */
void supply_invalidate(void);
/**
 * @brief The SUPPLY screen as the router drives it.
 * @return The screen; never NULL.
 */
const ui_screen_t *supply_screen(void);

/**
 * @brief The keypad of the set points and of SETTINGS' rows, open or
 *        closed, for a test to read what it opened with and where its
 *        keys are.
 * @return The keypad; never NULL.
 */
const ui_keypad_t *supply_screen_keypad(void);

#ifdef __cplusplus
}
#endif
