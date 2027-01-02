/**
 * @file
 * @brief The limit while balancing: the throttle of a finished BASELINE run
 *        is the ceiling of the runs after it, so a trial never turns the
 *        rotor with more throttle than the run it is compared with.
 *
 * The output is the smaller of the throttle asked (the slider, the knob,
 * the Dial) and the ceiling.  The throttle asked stays as it is: the limit
 * only lowers what is sent, and it arms, stops and delays nothing.
 *
 * - The ceiling starts at the throttle that was sent as the BASELINE run
 *   ended, so the motor does not change its speed when it comes into force.
 *   A run that ended with no throttle sent, a motor the bench does not
 *   drive, sets none.
 * - While ARMED the ceiling only falls: another BASELINE run taken under it
 *   lowers it, and a BASELINE run cleared, a run that failed or the option
 *   switched off leaves it, so the motor never jumps up to the slider.
 * - On a SAFE bench, where the throttle is 0, the ceiling is the BASELINE
 *   run's as it stands: none once it was cleared or the option is OFF.
 *
 * rpm_limit_step() runs in each pass of the control task and once more for
 * each throttle command, before anything is sent.  Its two stages are apart:
 * the bound that holds for the run, and the output under it.  What lowers
 * the output further acts between the two and never raises it over the
 * bound.
 *
 * Pure: no clock, no SDK (software development kit), the state is the
 * caller's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A finished BASELINE run, as the screen's task hands it over. */
typedef struct {
    uint32_t seq;       /**< which run, counted from 1; 0 none stands */
    uint16_t throttle;  /**< the throttle sent as it ended, 0.01% */
    uint16_t rpm;       /**< its mean rpm */
} rpm_limit_ref_t;

/** @brief The limit's state; the control task's. */
typedef struct {
    rpm_limit_ref_t ref;  /**< the run the ceiling is of, seq 0 none */
} rpm_limit_t;

/** @brief One pass. */
typedef struct {
    bool            on;     /**< the option is ON */
    bool            armed;  /**< the bench is ARMED */
    bool            whole;  /**< the throttle asked takes its whole travel:
                                 ESC STICK's positions */
    uint16_t        asked;  /**< the throttle asked, 0.01% */
    rpm_limit_ref_t ref;    /**< the BASELINE run that stands now */
} rpm_limit_in_t;

/** @brief What a pass sends, and what the screen shows of it. */
typedef struct {
    uint16_t out;      /**< the throttle to send, 0.01%: never over asked */
    uint16_t ceiling;  /**< the limit in force, 0.01%; 0 none */
    uint16_t rpm;      /**< the mean rpm of the run it is of */
    bool     limited;  /**< out is lower than asked */
} rpm_limit_out_t;

/**
 * @brief No ceiling.
 * @param l The state; NULL does nothing.
 */
void rpm_limit_init(rpm_limit_t *l);

/**
 * @brief One pass: the ceiling follows the BASELINE run, then the output.
 * @param l   The state.
 * @param in  The pass.
 * @param out Receives what to send.
 */
void rpm_limit_step(rpm_limit_t *l, const rpm_limit_in_t *in,
                    rpm_limit_out_t *out);

#ifdef __cplusplus
}
#endif
