/**
 * @file
 * @brief The three-run method (vibe_three.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "vibe_three.h"

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

/**
 * @brief Whether a run is a finite magnitude with a finite, non-negative
 *        standard error.
 *
 * @param v  The run.
 * @return   true when a run is a finite magnitude with a finite, non-negative
 *         standard error.
 */
static bool good_run(vibe_mag_t v)
{
    return isfinite(v.mag) && v.mag >= 0.0f && isfinite(v.se) && v.se >= 0.0f;
}

/**
 * @brief The root of a sum of three squared terms.
 *
 * @param a  The first term.
 * @param b  The second.
 * @param c  The third.
 * @return   sqrt(a^2 + b^2 + c^2).
 */
static float rss3(float a, float b, float c)
{
    return sqrtf(a * a + b * b + c * c);
}

/**
 * @brief Writes the solution out and returns its status.
 *
 * @param s    The solution.
 * @param out  Where it goes; may be NULL.
 * @return     s->status.
 */
static vibe_three_status_t done(const vibe_three_t *s, vibe_three_t *out)
{
    if (out != NULL) {
        *out = *s;
    }
    return s->status;
}

vibe_three_status_t vibe_three_solve(vibe_mag_t v0, vibe_mag_t v1, vibe_mag_t v2,
                                     float strip_mass, float target,
                                     vibe_three_t *out)
{
    vibe_three_t s;
    memset(&s, 0, sizeof(s));
    s.status = VIBE_THREE_BAD_INPUT;
    if (!good_run(v0) || !good_run(v1) || !good_run(v2) || !isfinite(strip_mass)
            || strip_mass < 0.0f || !isfinite(target) || target < 0.0f) {
        return done(&s, out);
    }
    if (target > 0.0f && v0.mag <= target) {
        s.status = VIBE_THREE_BELOW_TARGET;
        return done(&s, out);
    }

    /* t^2 and its standard error. */
    const float m0 = v0.mag;
    const float m1 = v1.mag;
    const float m2 = v2.mag;
    const float tt = 0.5f * (m1 * m1 + m2 * m2) - m0 * m0;
    const float tt_se = rss3(m1 * v1.se, m2 * v2.se, 2.0f * m0 * v0.se);
    if (tt < -VIBE_THREE_SIGMAS * tt_se) {
        s.status = VIBE_THREE_INCONSISTENT;
        return done(&s, out);
    }
    /* A strip of no effect beside an exact measurement is too light too. */
    const float big = fmaxf(m0, fmaxf(m1, m2));
    if (!(tt > VIBE_THREE_SIGMAS * tt_se) || !(tt > 1e-12f * big * big)) {
        s.status = VIBE_THREE_WEAK;
        return done(&s, out);
    }
    const float t = sqrtf(tt);
    const float d = m1 * m1 - m2 * m2;
    s.t = t;
    s.a_par = d / (4.0f * t);
    s.effect = (m0 > 0.0f) ? t / m0 : INFINITY;

    /* |a_par| against V0: beyond the noise, no rotor fits. */
    const float t3 = t * tt;
    const float da_d1 = m1 / (2.0f * t) - d * m1 / (8.0f * t3);
    const float da_d2 = -m2 / (2.0f * t) - d * m2 / (8.0f * t3);
    const float da_d0 = d * m0 / (4.0f * t3);
    const float sg = (s.a_par < 0.0f) ? -1.0f : 1.0f;
    const float q_se = rss3(sg * da_d1 * v1.se, sg * da_d2 * v2.se,
                            (sg * da_d0 - 1.0f) * v0.se);
    const float apar = fabsf(s.a_par);
    /* Single precision: a_par carries the rounding of V1^2 - V2^2 and of
     * t, about FLT_EPSILON x big^2 / t; an exact |a_par| = V0 must pass. */
    const float round_tol = 16.0f * FLT_EPSILON * big * big / t;
    if (apar - m0 > VIBE_THREE_SIGMAS * q_se + round_tol) {
        s.status = VIBE_THREE_INCONSISTENT;
        return done(&s, out);
    }
    const float perp2 = m0 * m0 - apar * apar;
    s.a_perp = (perp2 > 0.0f) ? sqrtf(perp2) : 0.0f;

    /* ratio = |d| / (4 t^2) and its standard error. */
    const float t4 = tt * tt;
    const float dr_d1 = m1 * (2.0f * tt - d) / (4.0f * t4);
    const float dr_d2 = -m2 * (2.0f * tt + d) / (4.0f * t4);
    const float dr_d0 = d * m0 / (2.0f * t4);
    s.ratio = apar / t;
    s.ratio_se = rss3(dr_d1 * v1.se, dr_d2 * v2.se, dr_d0 * v0.se);
    s.mass = s.ratio * strip_mass;
    /* The quieter run's blade: the strip there took unbalance away. */
    s.blade = (m1 > m2) ? VIBE_THREE_BLADE_B : VIBE_THREE_BLADE_A;
    s.status = VIBE_THREE_OK;
    return done(&s, out);
}
