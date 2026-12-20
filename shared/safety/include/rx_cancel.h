/**
 * @file
 * @brief The RECEIVER screen's cancellation of its ARMs: one number that only
 *        grows.
 *
 * The RECEIVER screen stamps every ARM it posts.  Each end of its own (OFF,
 * leaving, a lost touch, the 3s wait, a stop) raises the watermark to the
 * newest stamp posted, and nothing lowers it.  An ARM whose stamp is at or
 * below the watermark is never applied, wherever it waits (a queue that
 * dropped its oldest entry, a retry, the policy's settle), and an arm in
 * force whose stamp is at or below it is disarmed.  The watermark is not a
 * queue entry and not a flag a pass consumes, so no queue pressure and no
 * order of passes loses it.
 *
 * Any task may call every function.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief A RECEIVER ARM stamped @p ask is posted: the newest posted stamp
 *        only grows.
 * @param ask The stamp, non-zero.
 */
void rx_cancel_posted(uint32_t ask);

/**
 * @brief The RECEIVER screen ends: every ARM it has posted so far is
 *        cancelled.
 */
void rx_cancel_end(void);

/**
 * @brief The watermark: the highest stamp cancelled, 0 before any.
 * @return The stamp.
 */
uint32_t rx_cancel_upto(void);

/**
 * @brief Whether an ARM is cancelled.
 * @param ask The ARM's stamp.
 * @return true when @p ask is non-zero and at or below the watermark.
 */
bool rx_cancelled(uint32_t ask);

/** @brief Forget both numbers: the panel's start and the tests. */
void rx_cancel_reset(void);
