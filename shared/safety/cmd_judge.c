/**
 * @file
 * @brief Whether a screen's command that switches an output on is still
 *        valid when the panel's control task takes it.  See cmd_judge.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "cmd_judge.h"

#include <stddef.h>

#include "touch_loss.h"

/**
 * @brief Whether no touch was lost since a command was posted.
 * @param t The touch stream.
 * @return arm_watch_take_ok()'s answer.
 */
static bool touch_whole(const cmd_touch_t *t)
{
    return arm_watch_take_ok(t->asked_gen, t->now_gen, t->notice,
                             t->consumed);
}

cmd_on_verdict_t cmd_on_judge(const cmd_on_t *c)
{
    if (c == NULL) {
        return CMD_ON_STALE;
    }
    if (c->held) {
        return CMD_ON_HELD;
    }
    if (c->updating) {
        return CMD_ON_UPDATE;
    }
    if (c->pairing) {
        return CMD_ON_PAIRING;
    }
    if (c->low_mv != 0u) {
        return CMD_ON_INPUT_LOW;
    }
    if (c->port) {
        return CMD_ON_PORT;
    }
    if (c->asked.stops != c->now.stops || c->asked.resets != c->now.resets
        || c->asked.offs != c->now.offs || c->asked.edits != c->now.edits
        || c->asked.errors != c->now.errors) {
        return CMD_ON_STALE;
    }
    return touch_whole(&c->touch) ? CMD_ON_GO : CMD_ON_TOUCH;
}
