/**
 * @file
 * @brief A rig for the bench's one state across two IOmcus (bench_pair.h): the
 *         pair, the local bench, the node as its frames show it and the actions
 *         of the last call.
 *
 * setup() gives a node up and SAFE, frame() a new frame of the node and one
 * pass, arm_node() ARM NODE through its card. Header-only, for the tests of
 * shared/safety/bench_pair.c.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "bench_pair.h"
#include "link_pages_control.h"

/** @brief The clock at setup(); a case may start before the wrap. */
static uint32_t T0 = 1000u;

static bench_pair_t p; /**< the pair */
static pair_local_t L; /**< the local bench */
static pair_node_t N;  /**< the node as its last frame shows it */
static pair_act_t A;   /**< the last call's actions */

/**
 * @brief A node up: linked, its stream at 10ms, its IOmcu board 4, SAFE.
 * @param t0 The clock.
 */
static void setup(uint32_t t0)
{
    T0 = t0;
    bench_pair_init(&p);
    memset(&L, 0, sizeof L);
    memset(&N, 0, sizeof N);
    N.up = true;
    N.win_on = true;
    N.win_steps = 1u;
    N.win_age_ms = 10u;
    N.frames = 1u;
    N.panel = PAIR_NPANEL_LINKED;
    N.arm = PAIR_NARM_SAFE;
    N.iomcu = true;
    N.accepted = true;
    N.board = 4u;
    N.pw_state = PAIR_PW_STATE_NONE;
    N.set_mv = 6000u;
    bench_pair_step(&p, &L, &N, T0, &A);
}

/**
 * @brief One pass.
 * @param ms Its time after T0.
 */
static void step(uint32_t ms)
{
    bench_pair_step(&p, &L, &N, T0 + ms, &A);
}

/**
 * @brief A new frame, then one pass.
 * @param arm The frame's arm field.
 * @param ms  The pass's time after T0.
 */
static void frame(uint8_t arm, uint32_t ms)
{
    N.arm = arm;
    ++N.frames;
    step(ms);
}

/** @brief ARM NODE: every role, no local arm, no power. */
static const pair_need_t k_node = { .node_roles = LINK_ARM_ALL };

/**
 * @brief ARM NODE through the card, to ARMED 2200ms later.
 * @param ms The ARM's time after T0.
 */
static void arm_node(uint32_t ms)
{
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + ms, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, ms + 100u);
    frame(PAIR_NARM_ARMED, ms + 2200u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
}
