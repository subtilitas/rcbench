/**
 * @file
 * @brief AUTO end points: the margin's pulse range, from the servo's NEUTRAL,
 *        in the KST's steps and in whole us, and the bench's range it widens;
 *        see servo_rudder_auto.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_rudder_auto_int.h"

#include <math.h>
#include <stddef.h>

/** @brief The end pulse of each side, us. */
static const uint16_t k_end_us[2] = { 1000u, 2000u };

/**
 * @brief The margin's range from NEUTRAL, exact, ns (0.001us): each side
 *        extends by margin % of its own span from N, with N and the ends
 *        in 0.1us (N - 10000) x p ns below 1000us and (20000 - N) x p ns
 *        above 2000us.
 * @param margin_pct  The margin, %; above SERVO_RAUTO_MARGIN_MAX as that.
 * @param neutral_dus NEUTRAL, 0.1us; 0 as SERVO_RAUTO_NEUTRAL_DUS, else
 *                    held to SERVO_RAUTO_NEUTRAL_MIN_DUS..MAX_DUS.
 * @param ns          Out: the lower and the upper end, ns.
 */
static void margin_ns(uint8_t margin_pct, uint16_t neutral_dus,
                      uint32_t ns[2])
{
    const uint32_t p = margin_pct > SERVO_RAUTO_MARGIN_MAX
                           ? SERVO_RAUTO_MARGIN_MAX : margin_pct;
    uint32_t n = neutral_dus == 0u ? SERVO_RAUTO_NEUTRAL_DUS : neutral_dus;
    n = n < SERVO_RAUTO_NEUTRAL_MIN_DUS ? SERVO_RAUTO_NEUTRAL_MIN_DUS
      : n > SERVO_RAUTO_NEUTRAL_MAX_DUS ? SERVO_RAUTO_NEUTRAL_MAX_DUS : n;
    const uint32_t lo_dus = 10u * k_end_us[0], hi_dus = 10u * k_end_us[1];
    ns[0] = 1000u * k_end_us[0] - (n - lo_dus) * p;
    ns[1] = 1000u * k_end_us[1] + (hi_dus - n) * p;
}

void servo_rauto_kst_pulses(uint8_t margin_pct, uint16_t neutral_dus,
                            uint16_t dus[2])
{
    if (dus == NULL) {
        return;
    }
    uint32_t ns[2];
    margin_ns(margin_pct, neutral_dus, ns);
    const uint32_t k = 100u * SERVO_RAUTO_KST_STEP_DUS;  /* ns */
    /* Toward the center: the servo's range inside the margin's. */
    dus[0] = (uint16_t)((ns[0] + k - 1u) / k * SERVO_RAUTO_KST_STEP_DUS);
    dus[1] = (uint16_t)(ns[1] / k * SERVO_RAUTO_KST_STEP_DUS);
}

void servo_rauto_pulse_range(uint8_t margin_pct, uint16_t neutral_dus,
                             uint16_t us[2])
{
    if (us == NULL) {
        return;
    }
    uint16_t dus[2];
    servo_rauto_kst_pulses(margin_pct, neutral_dus, dus);
    /* Outward: the range holds the servo's, by less than 1us an end. */
    us[0] = (uint16_t)(dus[0] / 10u);
    us[1] = (uint16_t)((dus[1] + 9u) / 10u);
}

/**
 * @brief The share of an end value that a pulse turns the servo by.
 * @param us    The pulse, us.
 * @param n     NEUTRAL, us.
 * @param end   The pulse range's two ends, us.
 * @param ratio The lower side's end value against the upper side's.
 * @return -ratio at and under the lower end, 1 at and over the upper one
 */
static float share_of(float us, float n, const float end[2], float ratio)
{
    const float d = us - n;
    const float span = d < 0.0f ? n - end[0] : end[1] - n;
    float k = span > 0.0f ? d / span : (d < 0.0f ? -1.0f : 1.0f);
    k = k > 1.0f ? 1.0f : k < -1.0f ? -1.0f : k;
    return k < 0.0f ? k * ratio : k;
}

bool servo_rauto_reach(const servo_rauto_t *r, float reach[2])
{
    const servo_move_seen_t *m = &r->ask.seen;
    float n = 1500.0f;
    float range[2] = { (float)k_end_us[0], (float)k_end_us[1] };
    if (r->cfg.family == SERVO_RAUTO_FAM_KST) {
        n = (float)r->servo.pulse_dus[0] / 10.0f;
        range[0] = (float)r->servo.pulse_dus[1] / 10.0f;
        range[1] = (float)r->servo.pulse_dus[2] / 10.0f;
    }
    const float a = (float)r->servo.value[0], b = (float)r->servo.value[1];
    const float ratio[2] = { (a > 0.0f && b > 0.0f) ? a / b : 1.0f,
                             (a > 0.0f && b > 0.0f) ? b / a : 1.0f };
    float most[2] = { 0.0f, 0.0f };
    for (unsigned i = 0u; i < 2u; ++i) {
        const float at = share_of((float)m->from_us, n, range, ratio[i]);
        const float went = share_of((float)m->to_us, n, range, ratio[i]) - at;
        if (!(went > 0.0f)) {
            return false;
        }
        const float full = m->deg / went;   /* the upper end value, ° */
        const float end[2] = { full * (-ratio[i] - at), full * (1.0f - at) };
        for (unsigned k = 0u; k < 2u; ++k) {
            most[k] = fabsf(end[k]) > fabsf(most[k]) ? end[k] : most[k];
        }
    }
    reach[0] = most[0];
    reach[1] = most[1];
    return true;
}

bool servo_rauto_widen(const servo_rauto_t *r, uint16_t prof_us[2])
{
    if (r == NULL || !r->pulses_held) {
        return false;
    }
    uint16_t us[2];
    servo_rauto_pulse_range(r->cfg.margin_pct, r->servo.pulse_dus[0], us);
    /* Each side only where the bench's is narrower. */
    const bool wide_lo = us[0] < r->cfg.min_us;
    const bool wide_hi = us[1] > r->cfg.max_us;
    if (prof_us != NULL) {
        prof_us[0] = wide_lo ? us[0] : r->cfg.min_us;
        prof_us[1] = wide_hi ? us[1] : r->cfg.max_us;
    }
    return wide_lo || wide_hi;
}

/**
 * @brief The end value a side's first measure was taken with.
 * @param r Run state, the servo read.
 * @param s The side.
 * @return its register's, or the larger of the two while none is known to
 *         move it
 */
static uint16_t value_before(const servo_rauto_t *r, uint8_t s)
{
    for (unsigned g = 0u; g < 2u; ++g) {
        if (r->reg_side[g] == (int8_t)s) {
            return r->servo.value[g];
        }
    }
    return r->servo.value[0] > r->servo.value[1] ? r->servo.value[0]
                                                 : r->servo.value[1];
}

void servo_rauto_linkage(const servo_rauto_t *r, uint16_t full,
                         servo_linkage_t *out)
{
    const bool have = r != NULL && r->state == SERVO_RAUTO_DONE
                      && r->have_first[0] && r->have_first[1]
                      && r->sign[0] != 0 && r->sign[0] == -r->sign[1];
    if (!have) {
        servo_linkage_check(NULL, 0u, 0u, out);
        return;
    }
    servo_linkage_side_t side[2];
    for (uint8_t s = 0u; s < 2u; ++s) {
        side[s] = (servo_linkage_side_t){ r->cfg.target_deg[s],
                                          r->first_deg[s],
                                          value_before(r, s) };
    }
    servo_linkage_check(side,
                        r->cfg.family == (uint8_t)SERVO_RAUTO_FAM_KST ? full
                                                                      : 0u,
                        r->cfg.margin_pct, out);
}
