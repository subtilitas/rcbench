/**
 * @file order_stamp.h
 * @brief What every rig of the SERVO screen checks on each command it takes:
 *        in a run whose target nobody changes, the target the command was
 *        pressed for is SERVO's target as it is taken, so the judge
 *        (order_target_moved()) refuses none of them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "greatest.h"

#include "order_target.h"
#include "servo_cmd.h"
#include "servo_node_target.h"

/** @brief A case that moves the target itself: it judges order_last. */
static bool order_moves;
/** @brief The last command that names a target. */
static servo_cmd_t order_last;

/** @brief A command the screen handed over: its target has not moved. */
static inline void order_unmoved(const servo_cmd_t *c)
{
    if (servo_cmd_targets(c)) {
        order_last = *c;
    }
    if (order_moves) {
        return;
    }
    const order_target_t shown = servo_order_now(0u);
    CHECK(!servo_cmd_targets(c) || !order_target_moved(&c->at, &shown));
}
