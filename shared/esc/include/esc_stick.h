/**
 * @file
 * @brief Stick programming: an ESC (electronic speed controller) programmed
 *        through its throttle-stick menu, with the beeps counted from the
 *        phase tap or from an INA3221 channel in the ESC's supply line.
 *
 * The ESC is powered from the bench supply with a resistor load in place
 * of the motor, or a motor mounted solid with no propeller.  It sounds its
 * menu through the load or the windings.  A run counts each beep from one
 * source, chosen at its start and kept for the whole run
 * (esc_stick_src_t): the phase tap's beeps, each with its start and length
 * on the IOmcu's clock, or an INA3221 channel's 50ms windows, in which a
 * beep is a pulse in the current.  The supply's own readings decide only
 * whether the ESC is powered: the PD mini reads every 100 to 152ms, too
 * slowly for a beep of 128ms.  The engine drives the throttle to the
 * profile's positions, switches the supply, counts the beeps into groups
 * and moves the throttle on the group that names the wanted item or value.
 *
 * Pure C, no I/O (input/output): the caller hands over each supply reading,
 * each window or beep of the source, and the bench's state, and reads back
 * what the throttle, the arm and the supply are to be.  It sends nothing itself, so every move it asks for
 * goes through the same arming, output and supply paths an operator's
 * does, and a STOP or a disarm reaches the ESC without the engine.
 *
 * The defaults in esc_stick_timing_t are not measured.  A profile that
 * states its beep lengths replaces BEEP MIN, LONG and LONG MAX with values
 * taken from them (esc_stick_profile_timing()); see
 * docs/StickProgramming.md.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_ESC_STICK_H
#define RCBENCH_ESC_STICK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esc_profile.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The most selections one run makes.
 */
#define ESC_STICK_MAX_CHANGES 16u

/**
 * @brief The throttle at the entry position before the supply comes on, ms: the
 *        ESC has to see the signal when it starts.
 */
#define ESC_STICK_SIGNAL_MS 1000u
/**
 * @brief How long the bench is given to arm, and the supply to report its
 *        output on, ms.  A run on the servo node's outputs waits for the
 *        node's ARM card on the pair's own deadline (bench_pair.h,
 *        PAIR_CARD_MS); this budget counts from the card's answer.
 */
#define ESC_STICK_ARM_WAIT_MS   3000u
/** @brief Time the supply is given to report its output on, ms. */
#define ESC_STICK_POWER_WAIT_MS 3000u
/**
 * @brief No new reading for this long ends the run, ms.
 */
#define ESC_STICK_STALE_MS 1000u
/**
 * @brief Readings ignored for the floor after the output comes on: the ESC's
 *        input capacitors charging, ms.
 */
#define ESC_STICK_SETTLE_MS 500u
/**
 * @brief This many late readings in a row end the run: the supply reads too
 *        slowly for the beeps the timing describes.
 */
#define ESC_STICK_LATE_RUN 3u
/**
 * @brief A manual step not confirmed within this long ends the run, ms.
 *
 * No manual states how long an ESC waits for its jumper or button; this is the
 * operator's time to reach the ESC, not the ESC's.
 */
#define ESC_STICK_HAND_WAIT_MS 60000u
/**
 * @brief DONE counts only this long after its step is asked, ms, so one tap
 *        meant for the step before cannot confirm the next.
 */
#define ESC_STICK_HAND_MIN_MS 1000u
/**
 * @brief The output counts as off only once the supply itself reports it off
 *        and the current has stayed at or under ESC_STICK_OFF_MA for
 *        ESC_STICK_OFF_SETTLE_MS, in readings taken after the run asked it off:
 *        the panel's own OFF is a request, and the module answers it later.
 */
#define ESC_STICK_OFF_MA        20
/** @brief Time the current must stay at or under ESC_STICK_OFF_MA, ms. */
#define ESC_STICK_OFF_SETTLE_MS 200u

/**
 * @brief Throttle positions as the output's percentage of travel.
 */
#define ESC_STICK_PCT_MIN 0.0f
/** @brief Throttle middle, as the output's percentage of travel. */
#define ESC_STICK_PCT_MID 50.0f
/** @brief Throttle maximum, as the output's percentage of travel. */
#define ESC_STICK_PCT_MAX 100.0f

/**
 * @brief How the beeps are timed and told apart from the ESC's idle current.
 *
 * The defaults are not measured; they are settings, so a bench recording
 * can replace them without a build.  A profile's stated lengths replace the
 * values they fix (esc_stick_profile_timing()).
 */
typedef struct {
    uint32_t beep_min_ms;    /**< shortest beep the ESC sounds            */
    uint32_t gap_min_ms;     /**< shortest silence between two beeps      */
    uint32_t long_ms;        /**< a beep this long or longer is long      */
    uint32_t long_max_ms;    /**< a pulse longer than this is no beep     */
    uint32_t group_gap_ms;   /**< silence that ends a group               */
    uint32_t entry_ms;       /**< supply on to the first menu group       */
    uint32_t store_ms;       /**< held after the last selection           */
    uint32_t off_ms;         /**< supply off between two entries          */
    uint32_t silence_ms;     /**< no beep for this long ends the run      */
    uint32_t timeout_ms;     /**< the wanted group not heard in this long */
    uint32_t threshold_ma;   /**< above the idle floor: a beep            */
    uint32_t hysteresis_ma;  /**< below threshold less this: silence      */
} esc_stick_timing_t;

/**
 * @brief The defaults the settings start from.
 *
 * @param t  Receives the default timing.
 */
void esc_stick_timing_defaults(esc_stick_timing_t *t);

/**
 * @brief The longest interval between two readings the timing allows: the
 *        shorter of a beep and a gap, so every beep and every gap holds at
 *        least one reading.
 *
 * @param t  The timing.
 * @return The longest allowed interval between readings, ms.
 */
uint32_t esc_stick_read_max_ms(const esc_stick_timing_t *t);

/* ------------------------------------------------------- what can run */

/**
 * @brief Why the engine refuses a profile, an item, a change, a timing or a
 *        start.
 *
 * esc_stick_why_text() gives each its English words for a console or a log;
 * the ESC STICK screen gives each its text in the language showing
 * (esc_stick_panel_why_text()).  Both decide every value in a switch
 * without a default, so -Wswitch names a value added here and left out
 * there.
 */
typedef enum {
    ESC_STICK_WHY_NONE = 0,       /**< not refused */
    ESC_STICK_WHY_NO_PROFILE,     /**< no profile given */
    ESC_STICK_WHY_PERSON,         /**< assisted, with no manual steps listed */
    ESC_STICK_WHY_NO_PROCEDURE,   /**< not automatable */
    ESC_STICK_WHY_AFTER_POWER,    /**< the menu is entered after power-on */
    ESC_STICK_WHY_MELODY,         /**< a menu of melodies */
    ESC_STICK_WHY_YES_NO,         /**< a menu of yes/no questions */
    ESC_STICK_WHY_POSITION,       /**< a menu read by stick positions */
    ESC_STICK_WHY_OWN_KIND,       /**< a scheme of its own */
    ESC_STICK_WHY_PITCH,          /**< the beeps differ in pitch, not count */
    ESC_STICK_WHY_NO_ITEMS,       /**< the profile lists no items */
    ESC_STICK_WHY_NO_SELECT,      /**< no select move given */
    ESC_STICK_WHY_REST_ENTRY,     /**< a move to the rest, no entry time */
    ESC_STICK_WHY_STORE_TWO,      /**< a store move in a two-stage menu */
    ESC_STICK_WHY_TWO_MOVES,      /**< two moves, no value tones announced */
    ESC_STICK_WHY_SELECT_REST,    /**< the select move is the rest position */
    ESC_STICK_WHY_VALUE_SELECT,   /**< the value move is the select move */
    ESC_STICK_WHY_ONE_MOVE,       /**< item and value tones, one move */
    ESC_STICK_WHY_MANY_ONE,       /**< many changes an entry, one stage */
    ESC_STICK_WHY_COUNTED_ONE,    /**< several items counted, one stage */
    ESC_STICK_WHY_REPEAT,         /**< a value number twice, one stage */
    ESC_STICK_WHY_STORE_SELECT,   /**< the store move is the select move */
    ESC_STICK_WHY_NO_TIMING,      /**< no timing given */
    ESC_STICK_WHY_NOTHING,        /**< no change given */
    ESC_STICK_WHY_TOO_MANY,       /**< over ESC_STICK_MAX_CHANGES */
    ESC_STICK_WHY_NO_ITEM,        /**< an item not in the profile */
    ESC_STICK_WHY_ACTIONS,        /**< the item is keyed reset or exit */
    ESC_STICK_WHY_NO_VALUE,       /**< a value not in the item */
    ESC_STICK_WHY_ZERO,           /**< a value numbered 0 */
    ESC_STICK_WHY_ONE_PER_ITEM,   /**< two changes of one item */
    ESC_STICK_WHY_BEEP_GAP,       /**< BEEP MIN or GAP MIN is 0 */
    ESC_STICK_WHY_LONG,           /**< LONG at or under BEEP MIN */
    ESC_STICK_WHY_LONG_MAX,       /**< LONG MAX at or under LONG */
    ESC_STICK_WHY_GROUP_GAP,      /**< GROUP GAP at or under GAP MIN */
    ESC_STICK_WHY_THRESHOLD,      /**< THRESHOLD at or under HYSTERESIS */
    ESC_STICK_WHY_ENTRY,          /**< entry at or under ESC_STICK_SETTLE_MS */
    ESC_STICK_WHY_SELECT_WINDOW,  /**< too late for the select window */
    ESC_STICK_WHY_VALUE_WINDOW,   /**< too late for the value window */
    ESC_STICK_WHY_NO_RUN,         /**< no run or no bench state given */
    ESC_STICK_WHY_ONE_VALUE,      /**< the item has one value */
    ESC_STICK_WHY_HAND,           /**< a manual step the run cannot ask for */
    ESC_STICK_WHY_ENTRY_POS,      /**< one power-up, two positions asked */
    ESC_STICK_WHY_ENTRY_TIME,     /**< one power-up, two entry times asked */
    ESC_STICK_WHY_AFTER_TWO,      /**< moves after the value, two stages */
    ESC_STICK_WHY_AFTER_NONE,     /**< a move after the value stays put */
    ESC_STICK_WHY_MENU_REST,      /**< starts_menu, rest away from the entry */
    ESC_STICK_WHY_NO_SOURCE,      /**< the source is ESC_STICK_SRC_NONE */
} esc_stick_why_t;

/**
 * @brief A refusal's English words, for a console or a log.
 *
 * @param why  The refusal.
 * @return The words, static; "" for ESC_STICK_WHY_NONE, "?" for a value not
 *         in the list.
 */
const char *esc_stick_why_text(esc_stick_why_t why);

/**
 * @brief Menu kind the engine runs for a profile.
 */
typedef enum {
    ESC_STICK_KIND_NONE = 0,  /**< the engine does not run this profile   */
    ESC_STICK_KIND_TWO_STAGE, /**< select picks an item, value_select
                                   stores the value sounded               */
    ESC_STICK_KIND_ONE_STAGE, /**< the groups sound values; select stores */
} esc_stick_kind_t;

/**
 * @brief Which menu the engine runs for @p p, or ESC_STICK_KIND_NONE with the
 *        refusal in @p why (may be NULL), which is ESC_STICK_WHY_NONE when it
 *        runs.
 *
 * An assisted profile runs only through its manual steps (esc_profile_t's
 * manual), and only when each can be waited for: no step during the menu,
 * whose moment the run cannot know, and a hand at a powered ESC -- an
 * at_power_up or before_menu step -- only with the stick at MIN for the
 * entry.  Otherwise the refusal is ESC_STICK_WHY_HAND.
 *
 * @param p    The profile.
 * @param why  Receives the reason when the engine cannot run it, or NULL.
 * @return The menu kind, or ESC_STICK_KIND_NONE.
 */
esc_stick_kind_t esc_stick_kind(const esc_profile_t *p, esc_stick_why_t *why);

/**
 * @brief Where the stick rests while the menu sounds: the profile's listen
 *        move, else where the entry left it.
 *
 * @param p  The profile.
 * @return The throttle position to hold.
 */
esc_throttle_t esc_stick_listen(const esc_profile_t *p);

/**
 * @brief A throttle position as the output's percentage.
 *
 * @param pos  The throttle position.
 * @return The output percentage of @p pos.
 */
float esc_stick_pct(esc_throttle_t pos);

/**
 * @brief The supply voltage a profile asks for, mV: the lowest stated cell
 *        count among its models at 3800mV a LiPo cell or 1200mV a NiMH cell,
 *        which is above that model's cut-off and under every model's maximum.
 *        0
 *        when no model states a cell count.
 *
 * @param p  The profile.
 * @return The supply voltage, mV, or 0 when no model states a cell count.
 */
uint32_t esc_stick_profile_mv(const esc_profile_t *p);

/**
 * @brief The supply voltage for model @p model of @p p, mV: its own lowest cell
 *        count at the rates above, where it states one; else, and for -1, the
 *        family's (esc_stick_profile_mv()).
 *
 * @param p      The profile.
 * @param model  Index into the models, or -1 for the family.
 * @return The supply voltage, mV.
 */
uint32_t esc_stick_model_mv(const esc_profile_t *p, int model);

/**
 * @brief The highest supply voltage model @p model of @p p is rated for, mV:
 *        its v_max_mv.
 *
 * For -1, the lowest of every model's, the one every model takes.  0 where the
 * data does not state it -- for -1, where a model does not, or there is none.
 *
 * @param p      The profile.
 * @param model  Index into the models, or -1 for the family.
 * @return The rated voltage, mV, or 0 when not stated.
 */
uint32_t esc_stick_model_v_max(const esc_profile_t *p, int model);

/**
 * @brief The continuous current model @p model of @p p is rated for, mA: its
 *        current_a.
 *
 * For -1, the lowest stated among its models.  0 where none is stated.
 *
 * @param p      The profile.
 * @param model  Index into the models, or -1 for the family.
 * @return The rated current, mA, or 0 when not stated.
 */
uint32_t esc_stick_model_ma_max(const esc_profile_t *p, int model);

/**
 * @brief The lowest input model @p model of @p p takes, mV: its v_min_mv.
 *
 * For -1, the highest stated among its models.  0 where none is stated.
 *
 * @param p      The profile.
 * @param model  Index into the models, or -1 for the family.
 * @return The lowest input voltage, mV, or 0 when not stated.
 */
uint32_t esc_stick_model_v_min(const esc_profile_t *p, int model);

/**
 * @brief What a supply's set points break of the ESC's ratings.
 */
typedef enum {
    ESC_STICK_RATING_OK = 0,
    ESC_STICK_RATING_V_OVER,     /**< @p mv over the rated voltage        */
    ESC_STICK_RATING_V_UNDER,    /**< @p mv under the lowest input stated */
    ESC_STICK_RATING_I_OVER,     /**< @p ma over the rated current        */
} esc_stick_rating_t;

/**
 * @brief Whether @p mv and @p ma suit model @p model of @p p (-1: every model
 *        of the family).
 *
 * A voltage over the rated one (esc_stick_model_v_max()) is refused, set by
 * hand (@p by_hand) or taken from the cell count, and so is one under the
 * lowest input the model states (v_min_mv; for -1 the highest of its models').
 * A current over the rated one, where stated, is refused.  A rating the data
 * does not state refuses nothing: esc_stick_rating_unknown() says when the
 * operator is to be told.
 *
 * @param p        The profile.
 * @param model    Index into the models, or -1 for the family.
 * @param mv       Supply voltage, mV.
 * @param ma       Supply current limit, mA.
 * @param by_hand  Whether the voltage was set by hand.
 * @return The rating that the set points break, or ESC_STICK_RATING_OK.
 */
esc_stick_rating_t esc_stick_rating(const esc_profile_t *p, int model,
                                    uint32_t mv, uint32_t ma, bool by_hand);

/**
 * @brief Whether the data cannot vouch for @p mv on model @p model: the rated
 *        voltage is not stated, and the voltage is set by hand (@p by_hand) or
 *        is not the model's own cell count's -- the family's lowest standing in
 *        for a model that states none, or none at all.
 *
 * The run goes ahead; the screen says the ESC's rating is unknown.
 *
 * @param p        The profile.
 * @param model    Index into the models, or -1 for the family.
 * @param mv       Supply voltage, mV.
 * @param by_hand  Whether the voltage was set by hand.
 * @return true when the rating is unknown.
 */
bool esc_stick_rating_unknown(const esc_profile_t *p, int model, uint32_t mv,
                              bool by_hand);

/**
 * @brief Whether @p it is an action rather than a setting: keyed reset or exit.
 *
 * Selecting one makes the ESC act on the select move; it sounds no values, and
 * the engine does not offer it.
 *
 * @param it  The menu item.
 * @return true when the item is an action.
 */
bool esc_stick_is_action(const esc_item_t *it);

/**
 * @brief Why @p it is not offered as a change, or ESC_STICK_WHY_NONE when it
 *        is: an action, or an item with a single value, which is either the
 *        only setting there is or a rule written as a value ("N beeps = N
 *        cells") -- nothing to choose either way, and nothing the menu would
 *        sound in order.
 *
 * @param it  The menu item.
 * @return The refusal, or ESC_STICK_WHY_NONE when the item is offered.
 */
esc_stick_why_t esc_stick_not_offered(const esc_item_t *it);

/**
 * @brief One selection: the profile's item and value, as indices.
 */
typedef struct {
    uint8_t item;    /**< index into the profile's items                    */
    uint8_t value;   /**< index into the item's values                      */
} esc_stick_change_t;

/**
 * @brief The stick position change @p c is powered up from: its value's
 *        entry_throttle where the manual names one, else the profile's entry.
 *
 * A run moves the stick there with the supply off and seen off, holds it
 * ESC_STICK_SIGNAL_MS, and only then switches the supply on.
 *
 * @param p  The profile.
 * @param c  The change.
 * @return The throttle position at power-up.
 */
esc_throttle_t esc_stick_change_entry(const esc_profile_t *p,
                                      const esc_stick_change_t *c);

/**
 * @brief Whether a run of @p n changes under @p t can start on @p p; the reason
 *        in @p why when not.
 *
 * Refused, never adjusted: a timing that cannot fit the profile's select window
 * is a setting to change, not one to guess.
 *
 * @param p    The profile.
 * @param ch   The changes, in order.
 * @param n    Number of changes in @p ch.
 * @param t    The timing.
 * @param why  Receives the reason when refused, or NULL.
 * @return true when the run can start.
 */
bool esc_stick_check(const esc_profile_t *p, const esc_stick_change_t *ch,
                     size_t n, const esc_stick_timing_t *t,
                     esc_stick_why_t *why);

/**
 * @brief Whether @p p states the beep lengths a run takes BEEP MIN, LONG and
 *        LONG MAX from: beep_ms, and in a short_long profile long_ms as well.
 *
 * @param p  The profile, or NULL.
 * @return true when the profile's beep lengths replace those three settings.
 */
bool esc_stick_profile_beeps(const esc_profile_t *p);

/**
 * @brief The timing a run on @p p uses: @p t, the settings' timing, with every
 *        value the profile's stated lengths fix put in its place.
 *
 * Each value sits between the lengths it tells apart, with a factor of 2 or
 * half the distance to spare:
 *
 *   - beep lengths stated (esc_stick_profile_beeps()), short S and long L:
 *     BEEP MIN = S / 2, LONG = (S + L) / 2, LONG MAX = 2 x L.  In a profile
 *     without long beeps, LONG = 2 x S and LONG MAX = 4 x S.
 *   - gap_ms stated, G: GAP MIN = G / 2.  Not stated, with the beep
 *     lengths stated: GAP MIN = the setting or S / 2, the lower; no menu's
 *     gap is plausibly under half its short beep.
 *   - group_gap_ms stated, GG: GROUP GAP = (G + GG) / 2, with G as 0 where
 *     gap_ms is not stated.
 *
 * Values in ms, rounded down.  A value the profile does not fix keeps the
 * setting.  The result is not checked here: esc_stick_check() holds it to
 * the same rules as the settings.  Applying it twice gives the same timing.
 *
 * @param p  The profile, or NULL for none.
 * @param t  The settings' timing; receives the run's.
 * @return true when the profile fixed any value.
 */
bool esc_stick_profile_timing(const esc_profile_t *p, esc_stick_timing_t *t);

/* ---------------------------------------------------------- the beeps */

/**
 * @brief Event the beep detector reports for one reading.
 */
typedef enum {
    ESC_DET_NONE = 0,  /**< nothing ended with this reading */
    ESC_DET_PULSE,     /**< a pulse ended                                */
    ESC_DET_GROUP,     /**< a group ended: count and valid say what      */
    ESC_DET_STUCK,     /**< the current has stayed high past a beep      */
    ESC_DET_LATE,      /**< a tap beep belongs to a group already ended:
                            the group was ended early, as by a missed beep */
} esc_det_event_t;

/**
 * @brief The beep detector: hysteresis on the current above its idle floor,
 *        pulse and gap lengths judged in readings, groups split by silence.
 *
 * Lengths come from readings, so they are known to one reading interval.
 * A pulse or gap is judged short when it holds fewer readings than the
 * shortest beep or gap must hold at the longest interval seen; a pulse is
 * judged long from the time between its first and last reading, which is
 * never longer than the beep.  A group with any pulse or gap judged wrong,
 * or with a late reading inside it, is heard but not valid.
 *
 * Counting starts on a quiet line: after esc_det_count() no group opens
 * until GROUP GAP of quiet has passed, so the first group heard is a whole
 * one and not the tail of a group already under way.
 */
typedef struct {
    esc_stick_timing_t t; /**< the detector's timing */
    uint8_t  long_equals_short;  /**< 0: every beep is short             */

    bool     counting;           /**< else only the floor is tracked     */
    bool     tap;                /**< fed beeps (esc_det_beep()), not
                                      readings: the last beep's end counts
                                      toward the quiet while not counting */
    bool     seeded;                    /**< whether floor_x16 has its first reading */
    int32_t  floor_x16;          /**< the idle current, mA x 16          */
    bool     have_prev;                 /**< whether prev_ms holds a reading time */
    uint32_t prev_ms;                   /**< bench time of the previous reading, ms */
    uint32_t iv_max_ms;          /**< longest interval not late          */

    bool     high; /**< the line is high */
    uint32_t rise_ms /**< the pulse's first high reading, ms */,
             last_high_ms /**< its last high reading, ms */,
             before_rise_ms /**< the reading before the rise, ms */;
    uint32_t n_high; /**< high readings in the pulse */
    /** @brief A pulse held high for too long has been reported. */
    bool     stuck_told;
    bool     wait_quiet;         /**< no group opens until a quiet gap   */
    bool     quiet_known;               /**< whether quiet_from is set */
    uint32_t quiet_from;         /**< the quiet began here               */
    bool     busy;               /**< not quiet while waiting            */
    uint32_t busy_from;                 /**< when the line was last busy, ms */
    bool     fell;               /**< a pulse has ended (fall_ms is set) */
    uint32_t fall_ms;            /**< first low reading after a pulse    */
    uint32_t n_low;                     /**< consecutive low readings since the pulse ended */

    bool     group_open /**< a group of beeps is open */,
             group_bad /**< the open group is unusable */;
    uint8_t  shorts /**< short beeps of the open group */,
             longs /**< long beeps of the open group */;

    /* The last group that ended. */
    uint8_t  count; /**< the count of the group */
    bool     valid; /**< the group is usable */
} esc_det_t;

/**
 * @brief Set up the beep detector.
 *
 * @param d                  The detector.
 * @param t                  The timing.
 * @param long_equals_short  Count of short beeps that one long beep equals,
 *                           0 when every beep is short.
 */
void esc_det_init(esc_det_t *d, const esc_stick_timing_t *t,
                  uint8_t long_equals_short);

/**
 * @brief Pulses and groups from the next reading on; the floor is kept.
 *
 * @param d  The detector.
 */
void esc_det_count(esc_det_t *d);

/**
 * @brief One reading, at @p t_ms, of @p ma; @p late marks it as having come too
 *        long after the one before.
 *
 * @param d     The detector.
 * @param t_ms  Time of the reading, ms.
 * @param ma    Current, mA.
 * @param late  true when the reading came too long after the one before.
 * @return The event the reading caused.
 */
esc_det_event_t esc_det_reading(esc_det_t *d, uint32_t t_ms, int32_t ma,
                                bool late);

/**
 * @brief The idle floor, mA.
 *
 * @param d  The detector.
 * @return The idle floor, mA.
 */
int32_t esc_det_floor_ma(const esc_det_t *d);

/**
 * @brief One beep the phase tap heard, from @p start_ms for @p len_ms on the
 *        tap's clock, into the same groups as esc_det_reading()'s pulses.
 *
 * The length is measured, not estimated from readings: a beep shorter than
 * BEEP MIN or longer than LONG MAX, or a silence before it shorter than GAP
 * MIN, spoils its group.  LONG tells a long beep from a short one, as for a
 * pulse.  The caller first ends the group under way at the beep's start with
 * esc_det_quiet(), so a beep a GROUP GAP after the one before opens a group
 * of its own.  While no group may open (esc_det_count()) a beep that follows
 * less than GROUP GAP of quiet is the tail of a group already sounding and
 * opens none; one that follows a group esc_det_quiet() ended less than GROUP
 * GAP before is ESC_DET_LATE and opens none either.
 *
 * @param d         The detector.
 * @param start_ms  The beep's first rise, ms on the tap's clock.
 * @param len_ms    Its length, ms.
 * @return ESC_DET_PULSE for a beep counted, ESC_DET_LATE, or ESC_DET_NONE.
 */
esc_det_event_t esc_det_beep(esc_det_t *d, uint32_t start_ms, uint32_t len_ms);

/**
 * @brief Quiet on the tap until @p t_ms, on the tap's clock: the group under
 *        way ends once GROUP GAP has passed since its last beep ended.
 *
 * @param d     The detector.
 * @param t_ms  Time up to which no beep has begun, ms on the tap's clock.
 * @return ESC_DET_GROUP when a group ended, else ESC_DET_NONE.
 */
esc_det_event_t esc_det_quiet(esc_det_t *d, uint32_t t_ms);

/* ------------------------------------------------------------ the run */

/**
 * @brief Phase of a stick programming run.
 */
typedef enum {
    ESC_STICK_IDLE = 0,   /**< no run yet */
    ESC_STICK_ARMING,     /**< waiting for the bench to arm             */
    ESC_STICK_SIGNAL,     /**< throttle at entry, supply still off      */
    ESC_STICK_POWER,      /**< supply asked on, waiting for the output  */
    ESC_STICK_ENTRY,      /**< powered, waiting for the menu            */
    ESC_STICK_ITEMS,      /**< counting item groups                     */
    ESC_STICK_VALUES,     /**< counting value groups                    */
    ESC_STICK_STORE,      /**< held at the selection while it is stored */
    ESC_STICK_CYCLE,      /**< supply off before the next entry         */
    ESC_STICK_HAND_OFF,   /**< supply off, waiting for a manual step's
                               DONE before the power-up                 */
    ESC_STICK_HAND_ON,    /**< powered, waiting for a manual step's DONE
                               before the menu                          */
    ESC_STICK_HAND_END,   /**< powered, the stick where it stored,
                               waiting for a before_power_off step's
                               DONE before the supply goes off          */
    ESC_STICK_OFF,        /**< supply off, the stick where it stored    */
    ESC_STICK_DONE,       /**< ended as asked */
    ESC_STICK_ABORTED,    /**< ended early: the reason says why */
} esc_stick_phase_t;

/** @brief Reason a run ended. */
typedef enum {
    ESC_STICK_R_NONE = 0,     /**< no run has ended early */
    ESC_STICK_R_STOP,         /**< STOP pressed                          */
    ESC_STICK_R_BENCH_STOP,   /**< a stop the bench raised itself: touch
                                   that stopped answering or was lost, the
                                   IOmcu's refusal or failsafe       */
    ESC_STICK_R_DISARMED,     /**< the bench disarmed under the run      */
    ESC_STICK_R_LINK,         /**< the IOmcu stopped answering     */
    ESC_STICK_R_SUPPLY_OFF,   /**< the output went off: a trip, a lost ON */
    ESC_STICK_R_SUPPLY_LOST,  /**< the supply stopped answering          */
    ESC_STICK_R_STALE,        /**< no new reading for ESC_STICK_STALE_MS */
    ESC_STICK_R_RATE,         /**< readings too far apart for the beeps  */
    ESC_STICK_R_NOT_ARMED,    /**< the bench did not arm                 */
    ESC_STICK_R_NO_POWER,     /**< the output did not come on            */
    ESC_STICK_R_SUPPLY_ON,    /**< the output did not go off when asked  */
    ESC_STICK_R_NO_BEEPS,     /**< no beep for silence_ms                */
    ESC_STICK_R_HIGH,         /**< the current stayed above the threshold */
    ESC_STICK_R_TIMEOUT,      /**< the wanted group not heard            */
    ESC_STICK_R_HAND,         /**< a manual step not confirmed in time   */
    ESC_STICK_R_TOUCH,        /**< touch lost before the arm was taken   */
    ESC_STICK_R_USER,         /**< ABORT pressed                         */
    ESC_STICK_R_LEFT,         /**< the screen was left                   */
    ESC_STICK_R_TAP_LOST,     /**< the phase tap lost a beep             */
    ESC_STICK_R_TAP_STOP,     /**< the phase tap's capture stopped       */
    ESC_STICK_R_METER,        /**< no INA3221 window for ESC_STICK_STALE_MS */
} esc_stick_reason_t;

/**
 * @brief A word or two for the screen.
 *
 * @param r  The reason.
 * @return A static text.
 */
const char *esc_stick_reason_text(esc_stick_reason_t r);

/**
 * @brief The end @p stops stops give, @p pressed of them pressed by an
 *        operator, both counted over the same span: STOP when every one was
 *        pressed, BENCH STOPPED when any was not, so a stop the bench raised is
 *        never hidden by a press that came with it.
 *
 * @param stops    Stops counted over the span.
 * @param pressed  Of those, the ones an operator pressed.
 * @return The end reason.
 */
esc_stick_reason_t esc_stick_stop_reason(uint32_t stops, uint32_t pressed);

/**
 * @brief Whether a run that ended for @p r ended because something was not as
 *        expected: a reading, the supply, the link, the arm, the ESC, or a stop
 *        the bench raised itself.
 *
 * False for the ends an operator chose (STOP pressed, ABORT, leaving the
 * screen) and for none.  The screen's red light.
 *
 * @param r  The end reason.
 * @return true for a fault.
 */
bool esc_stick_reason_is_fault(esc_stick_reason_t r);

/**
 * @brief Short text for a run phase.
 *
 * @param ph  The phase.
 * @return A static text.
 */
const char *esc_stick_phase_text(esc_stick_phase_t ph);

/** @brief The servo node's ARM card for a run on its outputs. */
typedef enum {
    ESC_STICK_NODE_NONE = 0, /**< no card waits, the node not ARMED */
    ESC_STICK_NODE_CARD,     /**< the node's card waits for its hold */
    ESC_STICK_NODE_ARMED,    /**< the node is ARMED */
} esc_stick_node_t;

/**
 * @brief What the bench is doing, each step.
 */
typedef struct {
    uint32_t now_ms;         /**< time of this step, ms                    */
    bool     armed;          /**< the bench is armed                       */
    uint32_t stops;          /**< every stop counted, by any means         */
    bool     link_up;        /**< the link to the IOmcu is up              */
    uint32_t pressed;        /**< of the stops, the ones an operator
                                  pressed, counted with the stop itself  */
    uint8_t  node;           /**< esc_stick_node_t                       */
} esc_stick_bench_t;

/**
 * @brief One supply sample.  @p seq is the supply's count of its own readings,
 *        modulo 65536 (supply_state_t's samples): it moves when the reading is
 *        new, and a step of more than one is a reading the panel never saw. @p
 *        at_ms is when the panel first had the reading (taken_ms), so a supply
 *        whose count stops is a supply whose readings stop, however often the
 *        panel reads its page.
 */
typedef struct {
    uint32_t seq; /**< the supply's count of its readings, modulo 65536 */
    uint32_t at_ms;          /**< when the reading was taken               */
    int32_t  ma;             /**< supply current, mA                       */
    bool     current_ok;     /**< the current was read                     */
    bool     output;         /**< the panel has the output on: its request */
    bool     reported_on;    /**< the supply itself reports it on: what
                                  the module read, not what was asked      */
    bool     online;         /**< the supply answers                       */
} esc_stick_sample_t;

/**
 * @brief Where a run counts the ESC's beeps from, chosen at its start and kept
 *        for the whole run.
 */
typedef enum {
    ESC_STICK_SRC_NONE = 0,   /**< none: esc_stick_start() refuses        */
    ESC_STICK_SRC_TAP,        /**< the phase tap's beeps: esc_stick_tap()
                                   and esc_stick_tap_beep()              */
    ESC_STICK_SRC_METER,      /**< an INA3221 channel in the ESC's supply
                                   line: esc_stick_meter()                */
} esc_stick_src_t;

/**
 * @brief One window of the INA3221 channel in the ESC's supply line.
 *
 * @p seq is the window's number, modulo 65536: a step of more than one is a
 * window the panel never saw.  @p at_ms is when it closed on the IOmcu's
 * clock, counted on by the caller across the number's wrap, so the beeps are
 * timed by the IOmcu and not by the panel's poll.
 */
typedef struct {
    uint32_t seq;            /**< the window's number                     */
    uint32_t at_ms;          /**< when it closed, ms on the IOmcu's clock */
    int32_t  ma;             /**< its highest current, mA                 */
    bool     current_ok;     /**< it holds current samples                */
    uint32_t rx_ms;          /**< the bench time the panel had it, ms     */
} esc_stick_meter_t;

/** @brief The phase tap's window, ms: the IOmcu closes one every 8ms. */
#define ESC_STICK_TAP_WINDOW_MS 8u

/**
 * @brief The phase tap's state, as the panel last read it.
 *
 * @p quiet, @p window and @p head are one status read's: the capture saw no
 * beep under way and no tone in its last closed window, numbered @p window,
 * and held beeps up to @p head.  Silence is known up to the end of that
 * window, on the tap's clock, once every beep up to @p head has reached the
 * run.
 */
typedef struct {
    bool     running;        /**< the capture runs, by a fresh status read */
    uint32_t lost;           /**< beeps lost so far: the IOmcu's count, the
                                  panel's missed count, and 1 for an
                                  overrun of the capture                  */
    uint16_t newest;         /**< the newest beep the panel has read, 0
                                  for none: the run's base               */
    bool     quiet;          /**< no run of bursts under way (FLAGS bit 3)
                                  and the last window silent (bit 4)     */
    uint16_t window;         /**< the last closed window's number, modulo
                                  65536, ESC_STICK_TAP_WINDOW_MS each    */
    uint16_t head;           /**< the newest beep's number the IOmcu holds,
                                  0 for none                              */
} esc_stick_tap_t;

/**
 * @brief One beep the phase tap heard.
 */
typedef struct {
    uint16_t seq;            /**< its number, 1 to 65535, then 1 again    */
    uint32_t start_ms;       /**< its first rise, ms since the capture
                                  started, on the IOmcu's clock          */
    uint32_t len_ms;         /**< its length, ms                          */
} esc_stick_beep_t;

/**
 * @brief What the bench is to do, after a step.
 */
typedef struct {
    bool     arm;            /**< arm the bench                            */
    float    throttle_pct;   /**< throttle, percent of travel              */
    bool     supply_on;      /**< supply output on                         */
    uint32_t supply_mv;      /**< supply set point, mV                     */
    uint32_t supply_ma;      /**< supply current limit, mA                 */
} esc_stick_out_t;

/** @brief State of one stick programming run. */
typedef struct {
    const esc_profile_t *p; /**< the profile the run follows */
    /** @brief How the profile programs: one stage or two. */
    esc_stick_kind_t     kind;
    esc_stick_timing_t   t; /**< the timing of the run */
    /** @brief The changes asked for. */
    esc_stick_change_t   ch[ESC_STICK_MAX_CHANGES];
    uint8_t              n; /**< how many changes ch holds */
    /** @brief The change was made. */
    bool                 done[ESC_STICK_MAX_CHANGES];
    uint8_t              active;        /**< the change being made       */

    esc_stick_phase_t    phase; /**< where the run stands */
    esc_stick_reason_t   reason; /**< why the run ended */
    uint32_t             phase_ms;      /**< when this phase began       */
    uint32_t             now_ms;        /**< the bench time of the newest step, ms */

    uint32_t             stops0; /**< the bench's stop count at the start */
    /** @brief The stops an operator pressed, at the start. */
    uint32_t             pressed0;
    bool                 link0; /**< the link was up at the start */
    bool                 link_seen;     /**< the link was up at some time */
    bool                 off_seen;      /**< the output is off: reported,
                                             and settled                 */
    bool                 reported_on;   /**< the newest sample's          */
    uint32_t             off_asked_ms;  /**< when the run asked it off   */
    uint32_t             off_seq;       /**< the reading count then      */
    uint32_t             off_since_ms;  /**< reported off from here      */
    bool                 off_since_known;  /**< whether off_since_ms is set */
    uint8_t              store_step;    /**< moves made after the
                                             selection (esc_stick_store_
                                             move())                      */
    bool                 cycle_moved;   /**< the stick is at the entry   */
    bool                 sig_moved;     /**< the first power-up's: the
                                             stick at the entry, the supply
                                             read off                     */
    bool                 armed_seen;    /**< whether the bench has been seen ARMED during ARMING */
    bool                 card_seen;     /**< the node's ARM card was seen waiting during ARMING */

    esc_stick_out_t      out; /**< what the bench is to do after the step */

    /* The supply as the newest sample had it. */
    bool                 have_sample; /**< a sample has come in */
    uint32_t             seq; /**< the newest sample's count */
    uint32_t             read_ms;       /**< the newest reading's time   */
    bool                 have_reading;  /**< one since this power-up     */
    bool                 output; /**< the panel has the output on */
    bool                 online; /**< the supply answers */
    bool                 current_ok; /**< the current was read */
    /** @brief The supply current of the newest reading, mA. */
    int32_t              ma;
    uint32_t             on_ms;         /**< when the output came on     */
    uint32_t             late_run; /**< late readings in a row */
    uint32_t             iv_ms;         /**< the last reading interval   */

    esc_det_t            det; /**< the beep detector */
    uint32_t             heard_ms;      /**< the last pulse, or the
                                             listening's start           */
    /* The groups of this phase, for the sequence check. */
    uint8_t              prev;          /**< 0: no group to follow       */
    bool                 prev_trusted;  /**< prev was reached in order   */
    uint8_t              run;           /**< groups of prev in a row     */
    bool                 marker_passed; /**< the item loop's marker
                                             (loop_marker) let pass
                                             after prev                  */
    /** @brief The loop's lowest and highest item numbers. */
    uint8_t              lo, hi;        /**< the loop's lowest, highest  */
    uint32_t             groups;        /**< groups heard this run       */
    uint8_t              last_count; /**< the newest group's count */
    bool                 last_valid; /**< the newest group was usable */
    bool                 last_in_order; /**< the last group followed its
                                             predecessor                 */
    bool                 last_trusted;  /**< and so did that one: the
                                             last group could be acted on */
    uint8_t              entries;       /**< power-ups this run          */
    esc_throttle_t       entry;         /**< this power-up's position    */
    uint32_t             entry_wait;    /**< this power-up's power-on to
                                             the menu, ms, kept after its
                                             change is made               */
    uint8_t              hand;          /**< the manual step asked, an
                                             index into p->manual        */
    bool                 hand_done;     /**< DONE taken, for the next
                                             step to act on               */
    bool                 hand_menu;     /**< the menu is counted while the
                                             action that starts it is
                                             asked for                    */
    uint32_t             hand_ms;       /**< when the step was asked      */
    bool                 end_open;      /**< the value is selected and
                                             the profile has a
                                             before_power_off step not yet
                                             confirmed: an end now switches
                                             the supply off under the
                                             ESC's store or confirmation  */
    uint32_t             pulses;        /**< pulses begun this run: the
                                             detector's rises            */

    esc_stick_src_t      src;           /**< where the beeps come from   */
    /* The meter (ESC_STICK_SRC_METER) as its newest window had it. */
    bool                 have_meter;    /**< a window since the start    */
    uint32_t             m_seq;         /**< its number                  */
    uint32_t             m_at_ms;       /**< its time, the IOmcu's clock */
    uint32_t             m_rx_ms;       /**< the bench time it came in   */
    bool                 m_have;        /**< one since this power-up     */
    /* The phase tap (ESC_STICK_SRC_TAP). */
    bool                 tap_base;      /**< tap_lost0 and tap_seq set   */
    uint32_t             tap_lost0;     /**< its lost count at the start */
    uint16_t             tap_seq;       /**< the last beep's number      */
    uint32_t             tap_ok_ms;     /**< the last status that ran    */
    bool                 tap_rx;        /**< a beep has come in          */
    uint32_t             tap_end;       /**< its end, the tap's clock    */
} esc_stick_t;

/**
 * @brief Start a run.  @p mv and @p ma are the supply's set points, already
 *        held to the caps by the caller.
 *
 * The run uses @p t with the values the profile's stated lengths fix in
 * their place (esc_stick_profile_timing()): where the profile states them,
 * they win over the settings.  Refused with @p why when esc_stick_check()
 * refuses that timing or @p src is ESC_STICK_SRC_NONE, and the run stays
 * idle.  The beeps are counted from @p src for the whole run.
 *
 * @param e   The run to start.
 * @param p   The profile.
 * @param ch  The changes to make, in order.
 * @param n   Number of changes in @p ch.
 * @param t   The settings' timing.
 * @param mv  Supply set point, mV.
 * @param ma  Supply current limit, mA.
 * @param src Where the beeps are counted from.
 * @param b   The bench state at the start.
 * @param why Receives the reason when refused, or NULL.
 * @return true when the run started.
 */
bool esc_stick_start(esc_stick_t *e, const esc_profile_t *p,
                     const esc_stick_change_t *ch, size_t n,
                     const esc_stick_timing_t *t, uint32_t mv, uint32_t ma,
                     esc_stick_src_t src, const esc_stick_bench_t *b,
                     esc_stick_why_t *why);

/**
 * @brief One supply sample, as it arrives: whether the output is on, off or
 *        gone, for the power rules.  No beep is counted from it.
 *
 * @param e  The run.
 * @param s  The sample.
 */
void esc_stick_sample(esc_stick_t *e, const esc_stick_sample_t *s);

/**
 * @brief One window of the INA3221 channel in the ESC's supply line, as it
 *        arrives: the beeps of a run counting from the meter.
 *
 * Ignored by a run counting from the tap.  A window later than the shorter of
 * BEEP MIN and GAP MIN after the one before, one the panel never saw, or one
 * without current samples is late, and ESC_STICK_LATE_RUN late windows in a
 * row end the run with ESC_STICK_R_RATE.  No new window for ESC_STICK_STALE_MS
 * while the ESC is powered, or before it is, ends it with ESC_STICK_R_METER.
 *
 * @param e  The run.
 * @param m  The window.
 */
void esc_stick_meter(esc_stick_t *e, const esc_stick_meter_t *m);

/**
 * @brief The phase tap's state, every frame: a run counting from the tap ends
 *        with ESC_STICK_R_TAP_STOP when the capture does not run, or no state
 *        has said it runs for ESC_STICK_STALE_MS, and with
 *        ESC_STICK_R_TAP_LOST when the lost count moves.
 *
 * The first call after esc_stick_start() takes the lost count and the newest
 * beep's number as the run's base.  Ignored by a run counting from the meter.
 *
 * The state is the run's only evidence of silence on the tap: the tap reports
 * a beep once it has ended, so the time since the last one came in says
 * nothing about one sounding now.  While the menu is counted, a group ends
 * only on a state that is @p quiet, whose @p head is the last beep the run
 * has taken, and whose window ends GROUP GAP or more after that beep's end,
 * on the tap's clock.
 *
 * @param e   The run.
 * @param st  The tap's state.
 */
void esc_stick_tap(esc_stick_t *e, const esc_stick_tap_t *st);

/**
 * @brief One beep the phase tap heard, in the order of its numbers.
 *
 * A number other than the one after the last beep taken ends the run with
 * ESC_STICK_R_TAP_LOST: a beep that never reached the run.  The group
 * under way ends at the beep only when it began GROUP GAP or more after the
 * last one ended and no quiet state (esc_stick_tap()) has ended it before: a
 * move then would come after the next group has begun, so that group is
 * judged unclear and not acted on.  Ignored by a run counting from the meter,
 * and before the first esc_stick_tap().
 *
 * @param e  The run.
 * @param b  The beep.
 */
void esc_stick_tap_beep(esc_stick_t *e, const esc_stick_beep_t *b);

/**
 * @brief Advance to @p b->now_ms and judge the bench.
 *
 * @param e  The run.
 * @param b  The bench state.
 */
void esc_stick_step(esc_stick_t *e, const esc_stick_bench_t *b);

/**
 * @brief End the run now, for @p why: throttle to its rest, supply off,
 *        disarmed.
 *
 * A run already over is left as it ended.
 *
 * @param e    The run.
 * @param why  The end reason.
 */
void esc_stick_abort(esc_stick_t *e, esc_stick_reason_t why);

/**
 * @brief Whether the run is under way: started and neither done nor aborted.
 *
 * @param e  The run.
 * @return true while the run is under way.
 */
bool esc_stick_running(const esc_stick_t *e);

/**
 * @brief What the bench is to do now.
 *
 * @param e  The run.
 * @return The bench's output for this step.
 */
const esc_stick_out_t *esc_stick_out(const esc_stick_t *e);

/**
 * @brief The manual step the run waits for, or NULL when it waits for none.
 *
 * A run stops for a step a person does at the ESC where the profile says
 * it is due, and goes on only on esc_stick_confirm():
 *
 *   - before the supply comes on (ESC_STICK_HAND_OFF): each at_power_up
 *     step, and from the second power-up on each before_power step too --
 *     the first power-up's are on the warning a run starts from.  The
 *     supply is off and the stick at the entry position; DONE switches the
 *     supply on.  Such a step is asked only once the supply itself reads
 *     off (ESC_STICK_OFF_MA for ESC_STICK_OFF_SETTLE_MS, in readings taken
 *     since the run asked it off); a reading with the output on or the
 *     current up while it is asked ends the run with SUPPLY STAYS ON, and
 *     readings that stop end it with NO READINGS.
 *   - once the entry has had its time: each before_menu step, with the
 *     ESC powered and the stick at the power-up position (MIN, or MID
 *     where the value names it).  One marked starts_menu is the action
 *     that starts the menu, and the run counts groups from the moment it
 *     asks for it (phase ITEMS or VALUES, the step still returned here):
 *     the first group in order with the one before it, or DONE, takes it
 *     as done.  Any other, or one whose menu rests elsewhere, waits in
 *     ESC_STICK_HAND_ON for DONE, which goes on to the next step or the
 *     menu.
 *   - after the last move of a store, before the supply goes off: each
 *     before_power_off step (ESC_STICK_HAND_END).  The ESC stays powered
 *     and the stick where the store left it; nobody touches the ESC, the
 *     operator watches it confirm the value (tones, LED) and taps DONE.
 *     DONE switches the supply off.  An end while such a step is asked is
 *     told by esc_stick_cut_short(): the value may not be stored.  Where
 *     the step marks locks -- a Kontronik ESC that takes the programming
 *     as broken off and locks itself -- esc_stick_lock_risk() says so.
 *
 * STOP, ABORT, a disarm and every supply rule end a waiting run as any
 * other: throttle to MIN, supply off, disarmed.  No DONE within
 * ESC_STICK_HAND_WAIT_MS ends it with ESC_STICK_R_HAND.
 *
 * @param e  The run.
 * @return The step asked, or NULL.
 */
const esc_manual_t *esc_stick_hand(const esc_stick_t *e);

/**
 * @brief Power-on to the menu for change @p c, ms, as the run waits it: its
 *        value's entry_hold_ms where the manual gives one (Kontronik SUN PLUS
 *        modes 4 to 6, 5s), else @p t's entry, and no less than the longest
 *        hold of the profile's at_power_up steps.  @p c NULL: the entry's.
 *
 * @param p  The profile.
 * @param c  The change, or NULL for the entry.
 * @param t  The timing.
 * @return The power-on to menu time, ms.
 */
uint32_t esc_stick_change_entry_ms(const esc_profile_t *p,
                                   const esc_stick_change_t *c,
                                   const esc_stick_timing_t *t);

/**
 * @brief Power-on to the menu at this power-up, ms: esc_stick_change_entry_ms()
 *        of the change it makes.
 *
 * @param e  The run.
 * @return The power-on to menu time, ms.
 */
uint32_t esc_stick_entry_ms(const esc_stick_t *e);

/**
 * @brief Whether the run ended between a selection and the DONE of the
 *        profile's before_power_off steps, or before the last of the moves that
 *        store the value (esc_stick_store_move()) -- while the ESC stored or
 *        confirmed: the value may not be stored.
 *
 * False while the run is under way, and for a value stored by its selection on
 * a profile without such a step.
 *
 * @param e  The run.
 * @return true when the value may not be stored.
 */
bool esc_stick_cut_short(const esc_stick_t *e);

/**
 * @brief Whether a before_power_off step of the run's profile marks locks: a
 *        cut before every such step is confirmed may lock the ESC, whichever
 *        step is asked.
 *
 * @param e  The run.
 * @return true when a cut may lock the ESC.
 */
bool esc_stick_end_locks(const esc_stick_t *e);

/**
 * @brief esc_stick_cut_short() and esc_stick_end_locks(): the ESC may have
 *        locked itself.
 *
 * @param e  The run.
 * @return true when the ESC may have locked itself.
 */
bool esc_stick_lock_risk(const esc_stick_t *e);

/**
 * @brief Whether DONE would count now: ESC_STICK_HAND_MIN_MS after the step was
 *        asked.
 *
 * @param e  The run.
 * @return true when DONE counts.
 */
bool esc_stick_hand_ready(const esc_stick_t *e);

/**
 * @brief The time left to confirm the step asked, ms; 0 when none is.
 *
 * @param e  The run.
 * @return The time left, ms; 0 when no step is asked.
 */
uint32_t esc_stick_hand_left_ms(const esc_stick_t *e);

/**
 * @brief DONE: the step asked is done.
 *
 * The run asks the next step due at the same point, or goes on.  Ignored,
 * returning false, when no step is asked or the step was asked less than
 * ESC_STICK_HAND_MIN_MS ago.
 *
 * @param e  The run.
 * @return true when the step was confirmed.
 */
bool esc_stick_confirm(esc_stick_t *e);

/**
 * @brief The @p k-th move after a selection, from 0, or ESC_THR_NONE past the
 *        last: the profile's store move, then the moves the stored value asks
 *        for (esc_value_t's after: Kontronik's car modes go to the brake after
 *        full throttle).
 *
 * The run makes each STORE after the one before, then switches the supply off.
 *
 * @param e  The run.
 * @param k  Index of the move, from 0.
 * @return The throttle position of that move, or ESC_THR_NONE.
 */
esc_throttle_t esc_stick_store_move(const esc_stick_t *e, unsigned k);

/**
 * @brief How many selections have been made.
 *
 * @param e  The run.
 * @return The number of selections made.
 */
unsigned esc_stick_done_count(const esc_stick_t *e);

/**
 * @brief Whether change @p i was selected, but the run was cut short before the
 *        ESC stored or confirmed it (esc_stick_cut_short()): the selection
 *        being stored when the run ended.
 *
 * @param e  The run.
 * @param i  Index of the change.
 * @return true when the change is unsure.
 */
bool esc_stick_unsure(const esc_stick_t *e, unsigned i);

/**
 * @brief The selections made for certain: esc_stick_done_count() less the one
 *        esc_stick_unsure() names.
 *
 * @param e  The run.
 * @return The number of certain selections.
 */
unsigned esc_stick_made_count(const esc_stick_t *e);

/**
 * @brief The beeps of the group under way.
 *
 * @param e  The run.
 * @return The number of beeps.
 */
unsigned esc_stick_beeps(const esc_stick_t *e);

/**
 * @brief A beep shown for less than this would fall between two frames, ms: the
 *        green light stays on at least this long from the frame that first sees
 *        the pulse.
 */
#define ESC_STICK_BEEP_LIGHT_MS 150u

/**
 * @brief The green light: on while the detector holds a pulse, from the reading
 *        that rose above the threshold to the one that fell below the release,
 *        and for at least ESC_STICK_BEEP_LIGHT_MS from the first look that sees
 *        a pulse begun, so a pulse that rises and falls between two looks still
 *        shows.
 *
 * Every pulse lights it, trusted group or not.  Off while the supply is not on
 * for the menu (outside ENTRY, HAND_ON, ITEMS, VALUES and STORE) and while no
 * run is under way.
 */
typedef struct {
    uint32_t pulses;    /**< the run's count at the last look */
    uint32_t from_ms;   /**< when that look saw a new pulse   */
    bool     held;      /**< the minimum time is running      */
} esc_stick_light_t;

/**
 * @brief Start watching @p e: pulses already counted do not light it.
 *
 * @param l  The light state.
 * @param e  The run.
 */
void esc_stick_light_reset(esc_stick_light_t *l, const esc_stick_t *e);

/**
 * @brief Whether the green light is on at @p now_ms.
 *
 * @param l       The light state.
 * @param e       The run.
 * @param now_ms  Time of the look, ms.
 * @return true when the green light is on at @p now_ms.
 */
bool esc_stick_light_green(esc_stick_light_t *l, const esc_stick_t *e,
                           uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_ESC_STICK_H */
