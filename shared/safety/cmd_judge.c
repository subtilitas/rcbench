/**
 * @file
 * @brief Whether a screen's command that switches an output on or drives it
 *        is still valid when the panel's control task takes it.  See
 *        cmd_judge.h.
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

void cmd_asked_step(cmd_asked_t *a, uint32_t now, bool held)
{
    if (!held) {
        a->asked = a->next;
    }
    a->next = now;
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

bool cmd_kind_arms(cmd_kind_t kind)
{
    return kind == CMD_KIND_ARM_MOTOR || kind == CMD_KIND_ARM_SERVO
           || kind == CMD_KIND_ARM_BANK;
}

/**
 * @brief An ARM against the bench, before the touch stream is asked.
 * @param f The ARM and the bench.
 * @return CMD_GO, or the first refusal that applies.
 */
static cmd_verdict_t arm_against_bench(const cmd_facts_t *f)
{
    if (f->held) {
        return CMD_HELD;
    }
    if (f->moved) {
        return CMD_MOVED;
    }
    if (f->node_off_late) {
        return CMD_NODE_OFF_LATE;
    }
    if (f->programming) {
        return CMD_PROGRAMMING;
    }
    if (f->kind == CMD_KIND_ARM_BANK && !f->pass_ok) {
        return CMD_PASS_OFF;
    }
    if (f->kind == CMD_KIND_ARM_SERVO && f->fed) {
        return CMD_FED;
    }
    if (f->updating) {
        return CMD_UPDATE;
    }
    if (f->pairing) {
        return CMD_PAIRING;
    }
    if (f->kind == CMD_KIND_ARM_MOTOR && f->no_meter) {
        return CMD_NO_METER;
    }
    return CMD_GO;
}

/**
 * @brief Whether a count moved since a command was asked.
 * @param asked The counts it was asked under.
 * @param now   The counts now.
 * @return true when one differs.
 */
static bool counts_moved(const cmd_counts_t *asked, const cmd_counts_t *now)
{
    return asked->stops != now->stops || asked->lets_go != now->lets_go
           || asked->resets != now->resets || asked->errors != now->errors;
}

cmd_verdict_t cmd_judge(const cmd_facts_t *f, const cmd_after_t *after)
{
    if (f == NULL) {
        return CMD_STALE;
    }
    if (f->kind == CMD_KIND_DISARM_BANK) {
        /* Another screen's arm is not the receiver's to end. */
        return f->owner == ARMING_OWNER_NONE
                       || f->owner == ARMING_OWNER_RECEIVER
                   ? CMD_GO : CMD_NOT_OWNER;
    }
    if (f->kind == CMD_KIND_OTHER) {
        return CMD_GO;
    }
    if (counts_moved(&f->asked, &f->now)) {
        return CMD_STALE;
    }
    if (!cmd_kind_arms(f->kind)) {
        return f->moved ? CMD_MOVED : CMD_GO;
    }
    const cmd_verdict_t v = arm_against_bench(f);
    if (v != CMD_GO) {
        return v;
    }
    if (after == NULL) {
        return CMD_PUMP;
    }
    if (counts_moved(&f->asked, &after->now)) {
        return CMD_STALE;
    }
    if (after->moved) {
        return CMD_MOVED;
    }
    if (!touch_whole(&after->touch)) {
        return CMD_TOUCH;
    }
    return f->kind == CMD_KIND_ARM_BANK && after->cancelled ? CMD_CANCELLED
                                                            : CMD_GO;
}
