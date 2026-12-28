/**
 * @file
 * @brief The test seam of node_motor.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "node_motor.h"

/**
 * @brief Clear: nothing written or taken.  @param p NULL does nothing.
 */
void nmot_poles_init(nmot_poles_t *p);

/**
 * @brief Clear the judgement.  @param g NULL does nothing.
 */
void nmot_gap_init(nmot_gap_t *g);

/**
 * @brief Start the bond's watch: no run, no error.
 * @param b The watch; NULL does nothing.
 */
void nmot_bond_init(nmot_bond_t *b);

/**
 * @brief One step of the bond's watch, each control pass: a run on the
 *        node that is ARMED on a link without its bond is one error, once
 *        a run.
 * @param b      The watch; NULL is no error.
 * @param armed  A run on the node holds the pair ARMED.
 * @param bonded The link to the node is bonded.
 * @return true on the step the error comes.
 */
bool nmot_bond_step(nmot_bond_t *b, bool armed, bool bonded);

/**
 * @brief One pass of the judgement.
 * @param g      The judgement; NULL is false.
 * @param drives The run drives (the pair ARMED for it).
 * @param have   A BENCH page is held.
 * @param age_ms Its age, ms.
 * @param now_ms The clock, ms.
 * @return true when this pass counts the run's error.
 */
bool nmot_gap_step(nmot_gap_t *g, bool drives, bool have, uint32_t age_ms,
                   uint32_t now_ms);

/** @brief Clear: no run.  @param r NULL does nothing. */
void nmot_run_init(nmot_run_t *r);
