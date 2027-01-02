/**
 * @file
 * @brief The hint that the pack current is measured backwards: an INA228
 *        board whose load current flows from IN- to IN+, with its current
 *        direction at NORMAL.
 *
 * Regenerative braking is a real current into the pack, so the sign alone
 * says nothing.  The hint is due once the motor is driven -- ARMED, the
 * throttle above 0% and not falling -- and the current reads -0.5A or less
 * (bench_state_current_rev()) in every sample for BENCH_REV_MS.  It is given
 * once per ARM.  It switches nothing off and changes no setting.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long the current reads backwards before the hint, ms. */
#define BENCH_REV_MS 1000u

/** @brief The hint's state; zero it before the first step. */
typedef struct {
    bool     timing;    /**< the current reads backwards since since_ms */
    bool     told;      /**< the hint is given for this ARM             */
    uint32_t since_ms;  /**< when that began, ms                        */
    float    throttle;  /**< the last sample's throttle, %              */
} bench_rev_t;

/**
 * @brief One sample of the bench.
 *
 * @param t      The state.
 * @param b      The sample, its throttle with it.
 * @param armed  The bench is ARMED.
 * @param now_ms The time, ms.
 * @return true for the one sample the hint is due at.
 */
bool bench_rev_step(bench_rev_t *t, const bench_state_t *b, bool armed,
                    uint32_t now_ms);

#ifdef __cplusplus
}
#endif
