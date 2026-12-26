/**
 * @file
 * @brief The band's words for an ON or an ARM the control task did not take.
 *        See cmd_say.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "cmd_say.h"

#include <stddef.h>

/** @brief What overtook a command, as far as the band's words go. */
typedef enum {
    BY_OTHER = 0, /**< no stop and no error                                 */
    BY_OPERATOR,  /**< a pressed STOP, or its reset                         */
    BY_BENCH,     /**< an error, or a stop the bench made itself: the link,
                       a refused ARM write, a render loop or a touch
                       controller that stopped.  Its own alert stands       */
} by_t;

/**
 * @brief What overtook a command.
 * @param error  An error came after it.
 * @param op     A pressed STOP or a reset came after it.
 * @param stop   A stop of any kind came after it.
 * @return It, the one whose words count.
 */
static by_t overtaken_by(bool error, bool op, bool stop)
{
    if (error || (stop && !op)) {
        return BY_BENCH;
    }
    return op ? BY_OPERATOR : BY_OTHER;
}

/**
 * @brief What overtook an ON.
 * @param c The ON.
 * @return It, the one whose words count; BY_OTHER also for nothing.
 */
static by_t on_overtaken_by(const cmd_on_t *c)
{
    return overtaken_by(c->asked.errors != c->now.errors,
                        c->asked.pressed != c->now.pressed
                            || c->asked.resets != c->now.resets,
                        c->asked.stops != c->now.stops);
}

/**
 * @brief The text for an ON that something overtook, the act that weighs
 *        most first.
 * @param c      The ON.
 * @param prog5v The ports' 5V, not the PD mini.
 * @return The text; TX_COUNT where another alert stands.
 */
static ui_text_id_t on_overtaken(const cmd_on_t *c, bool prog5v)
{
    switch (on_overtaken_by(c)) {
    case BY_BENCH:
        return TX_COUNT;
    case BY_OPERATOR:
        return TX_ALERT_ON_AFTER_STOP;
    case BY_OTHER:
    default:
        break;
    }
    if (c->asked.edits != c->now.edits) {
        return TX_ALERT_ON_AFTER_EDIT;
    }
    return prog5v ? TX_ALERT_P5_AFTER_OFF : TX_ALERT_ON_AFTER_OFF;
}

ui_text_id_t cmd_say_on(cmd_on_verdict_t v, const cmd_on_t *c, bool prog5v,
                        bool esc)
{
    switch (v) {
    case CMD_ON_PORT:
        /* An error or the bench's own stop came under the session. */
        if (c != NULL && on_overtaken_by(c) == BY_BENCH) {
            return TX_COUNT;
        }
        if (prog5v) {
            return TX_ALERT_P5_HELD;
        }
        return esc ? TX_SUP_HELD_REFUSED_ESC : TX_SUP_HELD_REFUSED;
    case CMD_ON_STALE:
        return c != NULL ? on_overtaken(c, prog5v) : TX_COUNT;
    case CMD_ON_TOUCH:
        return prog5v ? TX_ALERT_P5_TOUCH : TX_ALERT_TOUCH_SWITCH_ON;
    case CMD_ON_GO:
    case CMD_ON_HELD:
    case CMD_ON_UPDATE:
    case CMD_ON_PAIRING:
    case CMD_ON_INPUT_LOW:
    default:
        return TX_COUNT;
    }
}

/**
 * @brief The text for an ARM that something overtook.
 * @param asked The counts it was asked under.
 * @param now   The counts it was refused on.
 * @param held  A pressed STOP stands, read with @p now.
 * @return The text; TX_COUNT where another alert stands.
 */
static ui_text_id_t arm_overtaken(const cmd_counts_t *asked,
                                  const cmd_counts_t *now, bool held)
{
    switch (overtaken_by(asked->errors != now->errors,
                         asked->pressed != now->pressed
                             || asked->resets != now->resets,
                         asked->stops != now->stops)) {
    case BY_BENCH:
        return TX_COUNT;
    case BY_OPERATOR:
        return held ? TX_ALERT_STOP_HELD : TX_ALERT_ARM_AFTER_STOP;
    case BY_OTHER:
    default:
        return held ? TX_ALERT_STOP_HELD : TX_ALERT_ARM_AFTER_DISARM;
    }
}

ui_text_id_t cmd_say_arm(cmd_verdict_t v, const cmd_facts_t *f,
                         const cmd_after_t *after)
{
    if (f == NULL || !cmd_kind_arms(f->kind)) {
        return TX_COUNT;
    }
    switch (v) {
    case CMD_STALE:
        return after != NULL
                   ? arm_overtaken(&f->asked, &after->now, after->held)
                   : arm_overtaken(&f->asked, &f->now, f->held);
    case CMD_TOUCH:
        return TX_ALERT_TOUCH_LOST_ARMING;
    case CMD_CANCELLED:
        return TX_ALERT_ARM_CANCELLED;
    case CMD_GO:
    case CMD_PUMP:
    case CMD_HELD:
    case CMD_MOVED:             /* the panel names the port, panel_arm.c */
    case CMD_NODE_OFF_LATE:
    case CMD_PROGRAMMING:
    case CMD_PASS_OFF:
    case CMD_FED:
    case CMD_UPDATE:
    case CMD_PAIRING:
    case CMD_NO_METER:
    case CMD_NOT_OWNER:
    default:
        return TX_COUNT;
    }
}
