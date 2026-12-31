/**
 * @file
 * @brief The browser simulator's supply: the panel's own model of a supply
 *        feeding a servo-like load (supply_sim_t), switched and stepped as
 *        panel_supply.c does while the model is the supply.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cmd_judge.h"
#include "servo_source.h"
#include "supply.h"
#include "supply_own.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Samples a frame takes at most; the oldest goes when it is full. */
#define SIM_SUPPLY_Q 8

/** @brief Start with the output off, as control_setup() does.
 *  @param now_ms the clock, ms */
void sim_supply_init(uint32_t now_ms);

/**
 * @brief The set points and limits the SUPPLY screen holds, once a frame,
 *        as publish_supply_levels() (panel_render.c) publishes them.
 */
void sim_supply_levels(void);

/**
 * @brief A command of the SUPPLY screen with the counts of the frame that
 *        posted it; an ON is judged in the next pass.
 * @param c     the command
 * @param asked the counts it was asked under
 */
void sim_supply_cmd(const supply_cmd_t *c, const cmd_on_counts_t *asked);

/**
 * @brief One pass: a stop cuts the output, a queued ON or OFF is applied,
 *        and every 50ms the model takes a step.
 * @param now_ms the clock, ms
 * @param now    the counts now
 * @param held   an operator's STOP stands
 * @return the alert of the pass, or NULL
 */
const char *sim_supply_pass(uint32_t now_ms, const cmd_on_counts_t *now,
                            bool held);

/**
 * @brief The oldest sample not yet taken.
 * @param out     takes it
 * @param changes takes the meter's change count
 * @return false when none waits
 */
bool sim_supply_take(supply_state_t *out, uint32_t *changes);

/** @brief The servo rail's meter (servo_source.h).
 *  @return its id */
servo_source_id_t sim_supply_source(void);

/** @brief How often the servo rail's meter changed.
 *  @return the count */
uint32_t sim_supply_changes(void);

/** @brief The OFFs asked so far, as s_supply_offs.
 *  @return the count */
uint32_t sim_supply_offs(void);

/** @brief Whether the output is on.
 *  @return true while it is */
bool sim_supply_on(void);

/**
 * @brief The example's servo as the supply's load, in place of the model's
 *        resistance with its bursts.
 * @param on true for the example
 */
void sim_supply_example(bool on);

/**
 * @brief Where the example's horn is driven, deg; it travels there.
 * @param deg the commanded angle
 */
void sim_supply_horn(float deg);

/** @brief The output's current at the last step, A; 0 while it is off.
 *  @return the current */
float sim_supply_amps(void);

/** @brief The output's voltage at the last step, V; 0 while it is off.
 *  @return the voltage */
float sim_supply_volts(void);

#ifdef __cplusplus
}
#endif
