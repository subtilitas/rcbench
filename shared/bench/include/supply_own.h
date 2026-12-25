/**
 * @file supply_own.h
 * @brief Who switched the supply on, and what is still to be sent to it: the
 *        output's owner, an ON on its way, an OFF owed after a leave, and
 *        the programming ports that hold the supply.
 *
 * A plain model: the struct is the whole state, zeroed is its start, and no
 * function draws, reads a clock or touches hardware.  The SUPPLY screen
 * holds the one instance (supply_screen.h) and hands every other screen's
 * word on.  One task calls it, the panel's UI task.
 *
 * The rules it keeps:
 * - An OFF outranks an ON: with an OFF not yet collected no ON is taken,
 *   and an OFF asked drops an ON not yet collected.
 * - No ON is taken while a programming port holds the supply.
 * - A stop drops an ON not collected (supply_own_stop()).
 * - The screen whose ON the output is switches it off when it is left.
 *   While a port holds the supply that OFF is owed, and goes when the port
 *   lets go and in the gap of a servo session's power cycle.
 * - An output on after a servo session is still its owner's.
 * - An output on that nobody owns -- the panel started again, or another
 *   hand than a screen's switched it on -- goes off as a screen of the
 *   supply is left, unless a port, a run or PASS-THROUGH holds it
 *   (supply_own_left_nobodys()).
 *
 * The 2s hold that comes before supply_own_ask_on() and the press that
 * calls supply_own_ask_off() are the screens'.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The screen whose ON the output is.  Leaving that screen switches the
 * output off (supply_own_left()); no other screen names a live output,
 * so none is left on behind one that is not shown.
 */
typedef enum {
    SUPPLY_BY_NONE = 0,     /**< off, or on and asked by nobody here        */
    SUPPLY_BY_SUPPLY,       /**< OUTPUT ON on SUPPLY                        */
    SUPPLY_BY_SERVO,        /**< SERVO: OUTPUT ON, a test, the programmer   */
    SUPPLY_BY_STICK,        /**< a stick run on ESC STICK                   */
    SUPPLY_BY_RECEIVER,     /**< RECEIVER's servo supply box                */
} supply_by_t;

/**
 * @brief Whose word says that a programming port holds the supply, a bit each.
 * Another servo programmer is one more bit here and in
 * SUPPLY_HOLD_SERVO.
 */
typedef enum {
    SUPPLY_HOLD_KST   = 1u << 0, /**< the KST programmer                     */
    SUPPLY_HOLD_HITEC = 1u << 1, /**< the Hitec programmer                   */
    SUPPLY_HOLD_PAGE  = 1u << 2, /**< the SUPPLY page (LINK_SP_PORT): a port
                                      of any programmer, an ESC's too        */
} supply_hold_t;

/** @brief The servo programmers' bits: the holds a LEAVE ends. */
#define SUPPLY_HOLD_SERVO \
    ((unsigned)SUPPLY_HOLD_KST | (unsigned)SUPPLY_HOLD_HITEC)

/**
 * @brief What the screen asks the application to do since the last poll.  Both an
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

/** @brief What a word on the hold changed (supply_own_hold()). */
typedef enum {
    SUPPLY_HOLD_SAME = 0,   /**< held or free as before                      */
    SUPPLY_HOLD_TAKEN,      /**< a port holds the supply from now on         */
    SUPPLY_HOLD_LET_GO,     /**< no port holds it any more                   */
} supply_hold_change_t;

/** @brief The model's state; zeroed is its start. */
typedef struct {
    bool         on;        /**< the output as last reported                */
    bool         on_asked;  /**< an ON asked for and not yet seen applied:
                                 the output counts as live from the ask     */
    supply_cmd_t pending;   /**< asked, and not yet collected               */
    supply_by_t  owner;     /**< whose ON the output is, while it is on or
                                 an ON is on its way                        */
    bool         off_owed;  /**< an OFF owed for a leave under a hold       */
    bool         off_cut;   /**< the OFF owed went out in the gap of a power
                                 cycle under this hold                      */
    bool         gave_up;   /**< the session's CONNECT was given up: the OFF
                                 owed waits for no gap                      */
    bool         for_good;  /**< the OFF owed is a stop's: no screen entered
                                 takes it back                              */
    bool         unsure;    /**< a port let go of an owned output that read
                                 off: a session's ON may not have been read
                                 yet                                        */
    bool         off_told;  /**< an OFF was asked under this ON: the output
                                 reads on until the supply has taken it     */
    uint32_t     off_count; /**< reported ON-to-OFF edges, modulo 2^32      */
    uint32_t     off_asks;  /**< OFFs asked, modulo 2^32                    */
    uint32_t     stops;     /**< stops seen, modulo 2^32                    */
    unsigned     held;      /**< who says a port holds the supply:
                                 supply_hold_t bits                         */
    bool         session;   /**< a servo programmer held the supply under
                                 this hold: its session counts until the
                                 last word lets go                          */
    unsigned     left;      /**< whose LEAVE ended since that word last
                                 changed: SUPPLY_HOLD_SERVO's bits          */
    bool         ports_own; /**< the programming ports run from their own
                                 supply: only SUPPLY_HOLD_PAGE holds        */
    bool         leave_end; /**< the last programmer's word to let go was a
                                 LEAVE's: the release arms the offer        */
    bool         offer;     /**< the operator's set points are offered back
                                 onto the output a port left on             */
    uint32_t     offer_stops; /**< `stops` as the offer was made            */
    uint32_t     offer_offs;  /**< `off_count` as the offer was made        */
} supply_own_t;

/**
 * @brief Whether a programming port holds the supply.  The page's word
 *        counts on every board, the programmers' where their ports run from
 *        this supply.
 * @param o the model
 * @return true while one does
 */
bool supply_own_port_held(const supply_own_t *o);

/**
 * @brief The output on, or an ON asked for and still on its way.
 * @param o the model
 * @return true while it is
 */
bool supply_own_live(const supply_own_t *o);

/**
 * @brief An ON is asked, unless an OFF waits to be collected or a port
 *        holds the supply.  The output is @p by's from then on.
 * @param o  the model
 * @param by the screen whose ON it is
 * @return true when the ON was taken
 */
bool supply_own_ask_on(supply_own_t *o, supply_by_t by);

/**
 * @brief An OFF is asked.  An ON not collected is dropped, and with the
 *        output's owner everything that waited for an OFF ends: what is
 *        owed, and an offer onto the live output.
 * @param o the model
 */
void supply_own_ask_off(supply_own_t *o);

/**
 * @brief RESET PEAKS is asked.
 * @param o the model
 */
void supply_own_ask_reset(supply_own_t *o);

/**
 * @brief RESET PD MINI is asked: the module restarted, its output off.  Its
 *        list closes while the output is live, so the OFF ends no run: it
 *        is not counted in `off_asks` and leaves owner and offer as they
 *        are.  Nothing is asked while a programming port holds the supply:
 *        the module restarted in a port's session cuts the servo's power.
 * @param o the model
 */
void supply_own_ask_module_reset(supply_own_t *o);

/**
 * @brief Hands over what was asked since the last call, and clears it.
 * @param o    the model
 * @param wait an ON waits, for the failsafe's CLEAR (on_clear.h): it stays
 * @param out  takes the command; may be NULL
 * @return true when a command was handed over
 */
bool supply_own_poll(supply_own_t *o, bool wait, supply_cmd_t *out);

/**
 * @brief Drops an ON not collected.  supply_own_settle() follows at the
 *        caller's.
 * @param o the model
 * @return true when there was one
 */
bool supply_own_drop_on(supply_own_t *o);

/**
 * @brief Whether an ON collected can still be on its way.  false: one that
 *        was dropped, stale or lost to a full queue, stops counting as
 *        live.  An ON not yet collected still counts.
 * @param o      the model
 * @param coming whether one can
 * @return true when an ON stopped counting
 */
bool supply_own_on_coming(supply_own_t *o, bool coming);

/**
 * @brief The output as the supply reports it.
 * @param o  the model
 * @param on whether it is on
 * @return true when that changed
 */
bool supply_own_reported(supply_own_t *o, bool on);

/**
 * @brief A stop: no ON is waiting any more, collected or not.  It asks no
 *        OFF: the stop's own path switches every output off.
 * @param o the model
 * @return true when an ON not collected was dropped
 */
bool supply_own_stop(supply_own_t *o);

/**
 * @brief The owner goes with the output: off and no ON on its way, nobody
 *        owns it and no OFF is owed.
 *
 * Not while a servo programmer's session holds the supply, whose power
 * cycle follows its OFF with an ON.  The session counts until the last word
 * lets go: the programmer's ends 5ms to 20ms after its CLOSE, the page's up
 * to 100ms after it, and the output may read off that long though the
 * cycle's ON has gone out.
 *
 * An OFF owed goes out as soon as the output reads off in that gap; under a
 * CONNECT given up it goes with the output on too, where nothing but reads
 * has run.  It goes once per hold and stays owed, and once more as the port
 * lets go.  The reading is up to 150ms old, so the OFF reaches the IOmcu
 * before the cycle's ON or after it.  Before it, a PD mini's page of link
 * 4.31 and later refuses the ON until the port lets go (supply_page.h), as
 * the ports' own 5V does; after it, the OFF switches the output off.  An
 * older IOmcu gets the OFF as the port lets go (supply_link_ask_off()).
 * @param o the model
 */
void supply_own_settle(supply_own_t *o);

/**
 * @brief An output on that nobody owns, with no OFF waiting, becomes
 *        @p by's.
 * @param o  the model
 * @param by the screen
 */
void supply_own_claim(supply_own_t *o, supply_by_t by);

/**
 * @brief Screen @p by is shown again: the OFF owed for leaving it is taken
 *        back, unless it is a stop's.
 * @param o  the model
 * @param by the screen
 */
void supply_own_entered(supply_own_t *o, supply_by_t by);

/**
 * @brief Screen @p by is left: an output it owns, on or on its way, is
 *        switched off; under a hold that OFF is owed.  Left by SERVO under
 *        a servo session, an output nobody owns is SERVO's.
 * @param o  the model
 * @param by the screen
 */
void supply_own_left(supply_own_t *o, supply_by_t by);

/** @brief A supply as a screen of it is left, for supply_own_nobodys(). */
typedef struct {
    bool on;    /**< it reads on                                         */
    bool owned; /**< a screen's ON                                       */
    bool held;  /**< a programming port holds it                         */
    bool busy;  /**< a run or PASS-THROUGH uses it                       */
    bool told;  /**< an OFF asked before is on its way                   */
} supply_left_t;

/**
 * @brief The one rule for a supply on that nobody owns, the PD mini's output
 *        and the programming ports' own 5V alike: it goes off as a screen of
 *        it is left.
 * @param l how the supply stands
 * @return true when its OFF is to be asked
 */
bool supply_own_nobodys(const supply_left_t *l);

/**
 * @brief A screen of the supply is left, after supply_own_left(): an output on
 *        that nobody owns and no port holds is switched off.
 * @param o    the model
 * @param busy a run or PASS-THROUGH uses the output: it stays
 * @return true when the OFF was asked; false where the output stays, or an
 *         OFF asked before is on its way (the link keeps it until written)
 */
bool supply_own_left_nobodys(supply_own_t *o, bool busy);

/**
 * @brief supply_own_left(), and an OFF owed is not taken back by
 *        supply_own_entered(): a stop's OFF.
 * @param o  the model
 * @param by the screen
 */
void supply_own_off_for_good(supply_own_t *o, supply_by_t by);

/**
 * @brief The session's CONNECT is given up: an OFF owed goes at the next
 *        supply_own_settle(), the output on or off.
 * @param o the model
 */
void supply_own_give_up(supply_own_t *o);

/**
 * @brief @p who's word on the hold.  Taken, an ON not collected is dropped
 *        and an offer ends; one collected stays asked, and its owner with
 *        it, until it lands or supply_own_on_coming() ends it.  Let go, an
 *        OFF owed is asked.
 * @param o    the model
 * @param who  whose word
 * @param held whether a port holds the supply
 * @return what it changed
 */
supply_hold_change_t supply_own_hold(supply_own_t *o, supply_hold_t who,
                                     bool held);

/**
 * @brief Whether the programming ports run from their own supply.  Turning
 *        to it is no LEAVE: the release arms no offer.
 * @param o   the model
 * @param own whether they do
 * @return what it changed about the hold
 */
supply_hold_change_t supply_own_ports_own(supply_own_t *o, bool own);

/**
 * @brief @p who's LEAVE has ended with the port back in PWM, told before the
 *        word that lets go.
 * @param o   the model
 * @param who the programmer, one of SUPPLY_HOLD_SERVO's bits
 */
void supply_own_leave_done(supply_own_t *o, supply_hold_t who);

/**
 * @brief The port let go: the operator's set points are offered back onto
 *        the output, when a LEAVE ended the hold, the output is on with no
 *        OFF waiting or owed, and @p fits.  Called after every
 *        SUPPLY_HOLD_LET_GO.
 * @param o    the model
 * @param fits the set points are the port's, and the operator's differ
 */
void supply_own_offer_arm(supply_own_t *o, bool fits);

/**
 * @brief Whether the offer stands: for the run the port left on only.  An
 *        OFF, a stop, a new hold or a set point changed since ends it for
 *        good.
 * @param o    the model
 * @param fits the set points are the port's, and the operator's differ
 * @return true while it stands
 */
bool supply_own_offer_stands(supply_own_t *o, bool fits);

/**
 * @brief The offer ends, asked or overtaken.
 * @param o the model
 */
void supply_own_offer_end(supply_own_t *o);

#ifdef __cplusplus
}
#endif
