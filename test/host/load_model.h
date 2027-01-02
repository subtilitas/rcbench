/**
 * @file
 * @brief A servo's supply current under a load, for LOAD RUN's suites.
 *
 * The model is fitted to the fixture load/mg90s.csv: with t the torque the
 * motor gives, in grams on a 40mm arm, the supply draws
 *
 *     4mA + 0.165 t + 0.00246 t^2,  t = 28g + friction -/+ the load's pull
 *
 * and 4mA where the load turns the servo by itself (t at or under 0).  It
 * gives 10.6, 17.6, 31.9 and 65.4mA on the way up with 0, 20, 50 and 100g,
 * measured 10.6, 17.1, 31.9 and 65.5mA; on the way down it is up to 2.1mA
 * under the measurement.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief A load, grams on a 40mm arm. */
typedef struct {
    float weight;    /**< pulls toward shorter pulses; negative toward longer */
    float friction;  /**< against each way */
    float spring;    /**< pulls toward 1500us: this much at 500us from it */
} load_model_t;

/**
 * @brief The current.
 * @param l       The load.
 * @param rising  The way.
 * @param us      The pulse, us.
 * @return it, mA
 */
static inline float load_model_ma(const load_model_t *l, int rising, float us)
{
    const float pull = l->weight + l->spring * (us - 1500.0f) / 500.0f;
    const float t = 28.0f + l->friction + (rising ? pull : -pull);
    return 4.0f + (t > 0.0f ? 0.165f * t + 0.00246f * t * t : 0.0f);
}
