/**
 * @file
 * @brief The band's words for an ON or an ARM the control task did not take.
 *        See cmd_say.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "cmd_say.h"

#include <stddef.h>

/**
 * @brief The text for an ON that something overtook, the act that weighs
 *        most first.
 * @param c      The ON.
 * @param prog5v The ports' 5V, not the PD mini.
 * @return The text; TX_COUNT for an error, whose own alert stands.
 */
static ui_text_id_t on_overtaken(const cmd_on_t *c, bool prog5v)
{
    if (c->asked.errors != c->now.errors) {
        return TX_COUNT;
    }
    if (c->asked.stops != c->now.stops || c->asked.resets != c->now.resets) {
        return TX_ALERT_ON_AFTER_STOP;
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
 * @param f   The ARM and the bench before the drain.
 * @param now The counts it was refused on.
 * @return The text; TX_COUNT for an error, whose own alert stands.
 */
static ui_text_id_t arm_overtaken(const cmd_facts_t *f,
                                  const cmd_counts_t *now)
{
    if (f->asked.errors != now->errors) {
        return TX_COUNT;
    }
    if (f->held) {
        return TX_ALERT_STOP_HELD;
    }
    if (f->asked.stops != now->stops || f->asked.resets != now->resets) {
        return TX_ALERT_ARM_AFTER_STOP;
    }
    return TX_ALERT_ARM_AFTER_DISARM;
}

ui_text_id_t cmd_say_arm(cmd_verdict_t v, const cmd_facts_t *f,
                         const cmd_after_t *after)
{
    if (f == NULL || !cmd_kind_arms(f->kind)) {
        return TX_COUNT;
    }
    switch (v) {
    case CMD_STALE:
        return arm_overtaken(f, after != NULL ? &after->now : &f->now);
    case CMD_TOUCH:
        return TX_ALERT_TOUCH_LOST_ARMING;
    case CMD_CANCELLED:
        return TX_ALERT_ARM_CANCELLED;
    case CMD_GO:
    case CMD_PUMP:
    case CMD_HELD:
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
