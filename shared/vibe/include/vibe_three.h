/**
 * @file
 * @brief The three-run method for a two-blade propeller without an index:
 *        magnitudes only, a strip of tape as the trial mass.
 *
 * Runs.  Run 1 is the bare rotor: the 1x magnitude V0.  Run 2 has a strip
 * on blade A (any blade the operator picks): V1.  Run 3 has the same strip
 * on blade B, the other blade: V2.  All three run at one rpm.
 *
 * Model.  The 1x vibration is a vector A (the rotor's unbalance through
 * the influence coefficient).  The strip adds a vector of length t along
 * the blade axis, +t on blade A and -t on blade B, because the two blades
 * sit 180deg apart:
 *
 *     V0^2 = |A|^2
 *     V1^2 = |A|^2 + t^2 + 2 t a_par
 *     V2^2 = |A|^2 + t^2 - 2 t a_par
 *
 * where a_par is the part of A along the blade axis, positive towards
 * blade A.  Then
 *
 *     t^2   = (V1^2 + V2^2) / 2 - V0^2
 *     a_par = (V1^2 - V2^2) / (4 t)
 *     a_perp = sqrt(V0^2 - a_par^2)
 *
 * The correction goes on the blade whose run was quieter: on blade B when
 * V1 > V2, on blade A otherwise, |a_par| / t times the strip's mass.
 * a_perp is the part a mass on a blade does not reach: a mass at the hub
 * or on a blade's leading or trailing edge does.  The sign of a_perp is
 * not known from magnitudes, and does not need to be.
 *
 * Noise.  Each magnitude comes with the standard error of its mean (the
 * spread of the reports a capture averaged, over the root of their
 * count).  The errors are carried to t^2, a_par and the ratio to first
 * order.  A strip whose effect lies within VIBE_THREE_SIGMAS standard
 * errors of nothing is too light (VIBE_THREE_WEAK); runs that no rotor
 * explains beyond VIBE_THREE_SIGMAS standard errors are inconsistent.
 *
 * Arithmetic in float; no double.  Pure C, no SDK.  Host-tested in
 * test_vibe_three.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Standard errors a result must clear: the strip's effect against
 *         nothing, a_par against the baseline. */
#define VIBE_THREE_SIGMAS 3.0f

/** @brief How a three-run solution came out. */
typedef enum {
    VIBE_THREE_OK = 0,         /**< a correction on one blade */
    VIBE_THREE_BELOW_TARGET,   /**< the bare rotor is at or below the target: nothing to correct */
    VIBE_THREE_WEAK,           /**< the strip's effect is within the noise: a heavier strip is needed */
    VIBE_THREE_INCONSISTENT,   /**< no rotor gives these three magnitudes: repeat the runs */
    VIBE_THREE_BAD_INPUT       /**< a negative, non-finite or missing input */
} vibe_three_status_t;

/** @brief A run's mean magnitude and the standard error of that mean. */
typedef struct {
    float mag;  /**< the mean 1x magnitude, any unit (the node's g) */
    float se;   /**< its standard error, the same unit, >= 0 */
} vibe_mag_t;

/** @brief The blade the correction goes on. */
enum {
    VIBE_THREE_BLADE_A = 0, /**< the blade run 2's strip sat on */
    VIBE_THREE_BLADE_B = 1  /**< the other blade, run 3's */
};

/** @brief A three-run solution. */
typedef struct {
    vibe_three_status_t status; /**< how it came out */
    uint8_t blade;    /**< VIBE_THREE_BLADE_A or _B: where the correction goes */
    float ratio;      /**< correction mass over the strip's mass */
    float ratio_se;   /**< the ratio's standard error */
    float mass;       /**< ratio x the strip's mass; 0 when the strip's mass is not given */
    float t;          /**< the strip's effect, the magnitudes' unit */
    float a_par;      /**< the unbalance along the blade axis, + towards blade A */
    float a_perp;     /**< the unbalance across it: what a blade mass does not reach */
    float effect;     /**< t / V0 */
} vibe_three_t;

/**
 * @brief Solves the three runs.
 *
 * @param v0          Run 1, the bare rotor.
 * @param v1          Run 2, the strip on blade A.
 * @param v2          Run 3, the strip on blade B.
 * @param strip_mass  The strip's mass, > 0; 0 when not known (the ratio
 *                    holds, mass stays 0).
 * @param target      The magnitude at or below which the bare rotor needs
 *                    no correction; 0 for none.
 * @param out         The solution; may be NULL.
 * @return            The status.
 */
vibe_three_status_t vibe_three_solve(vibe_mag_t v0, vibe_mag_t v1, vibe_mag_t v2,
                                     float strip_mass, float target,
                                     vibe_three_t *out);

#ifdef __cplusplus
}
#endif
