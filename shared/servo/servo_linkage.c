/**
 * @file
 * @brief The linkage check: the travel used and the factor on a lever.  See
 *        servo_linkage.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_linkage.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/** @brief What a factor may lie past a tenth and still count as on it: the
 *         rounding of the float figures it comes from. */
#define TENTH_EPS 0.001
/** @brief Radians of a degree. */
#define RAD (3.14159265358979323846 / 180.0)

/**
 * @brief The sine of an angle of the surface, held to 90°: no lever turns it
 *        past that.
 * @param deg The angle, °, above 0.
 * @return its sine, above 0 and at most 1
 */
static double sine(double deg)
{
    return sin((deg < 90.0 ? deg : 90.0) * RAD);
}

/**
 * @brief A share as the result gives it.  A known share is never 0: that
 *        stands for none in PLANE's files.
 * @param ratio The share, above 0, 1.0 the whole travel.
 * @return it, %, rounded, 1 to SERVO_LINKAGE_PCT_MAX
 */
static uint16_t pct_of(double ratio)
{
    const double p = ratio * 100.0;
    if (p < 1.0) {
        return 1u;
    }
    return p < (double)SERVO_LINKAGE_PCT_MAX ? (uint16_t)lround(p)
                                             : (uint16_t)SERVO_LINKAGE_PCT_MAX;
}

/** @brief The two sides with their reserve. */
typedef struct {
    double want[2]; /**< the target, ° */
    double have[2]; /**< the angle at the full travel, ° */
} ends_t;

/**
 * @brief The travel used once the ratio of the levers changed.
 * @param e The sides.
 * @param k The factor on the ratio.
 * @return the larger side's share, %
 */
static uint16_t used_after(const ends_t *e, double k)
{
    double most = 0.0;
    for (unsigned i = 0u; i < 2u; ++i) {
        const double s = k * sine(e->have[i]);
        const double full = asin(s < 1.0 ? s : 1.0) / RAD;
        const double r = e->want[i] / full;
        most = r > most ? r : most;
    }
    return pct_of(most);
}

/**
 * @brief One lever's advice; none for a factor of 1.0, which changes nothing,
 *        and for one past SERVO_LINKAGE_X_MAX.
 * @param e   The sides.
 * @param x10 The factor, 0.1.
 * @param arm The servo arm's; else the rudder horn's.
 * @return the lever, 0 for no advice
 */
static servo_linkage_lever_t lever(const ends_t *e, unsigned x10, bool arm)
{
    servo_linkage_lever_t l = { 0u, 0u };
    if (x10 == 0u || x10 > SERVO_LINKAGE_X_MAX || x10 == 10u) {
        return l;
    }
    const double x = (double)x10 / 10.0;
    l.x10 = (uint16_t)x10;
    l.then_pct = used_after(e, arm ? x : 1.0 / x);
    return l;
}

/**
 * @brief A factor in tenths as a whole number.
 * @param x10 The factor, 0.1, whole, 0 or more.
 * @param top What a larger one reads as.
 * @return 0 to the top value
 */
static unsigned tenths(double x10, unsigned top)
{
    return x10 < (double)top ? (unsigned)x10 : top;
}

servo_linkage_verdict_t servo_linkage_verdict(uint16_t used_pct)
{
    return used_pct > 100u                     ? SERVO_LINKAGE_SHORT
           : used_pct < SERVO_LINKAGE_GOOD_PCT ? SERVO_LINKAGE_LITTLE
                                               : SERVO_LINKAGE_GOOD;
}

void servo_linkage_check(const servo_linkage_side_t side[2], uint16_t full,
                         uint8_t reserve_pct, servo_linkage_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (side == NULL) {
        return;
    }
    for (unsigned i = 0u; i < 2u; ++i) {
        /* As conditions that hold, so that no number fails them too. */
        if (!(side[i].target_deg > 0.0f && isfinite(side[i].target_deg)
              && side[i].got_deg > 0.0f && isfinite(side[i].got_deg))
            || (full != 0u && side[i].value == 0u)) {
            return;
        }
    }
    if (full != 0u) {
        full = side[0].value > full ? side[0].value : full;
        full = side[1].value > full ? side[1].value : full;
    }
    const double more = 1.0 + (double)reserve_pct / 100.0;
    ends_t e;
    double k = 0.0;
    for (unsigned i = 0u; i < 2u; ++i) {
        const double up = full != 0u ? (double)full / (double)side[i].value
                                     : 1.0;
        const double at_full = (double)side[i].got_deg * up;
        out->target_deg[i] = side[i].target_deg;
        out->full_deg[i] = (float)at_full;
        out->side_pct[i] = pct_of((double)side[i].target_deg / at_full);
        if (out->side_pct[i] > out->used_pct) {
            out->used_pct = out->side_pct[i];
        }
        e.want[i] = (double)side[i].target_deg * more;
        e.have[i] = at_full * more;
        const double ki = sine(e.want[i]) / sine(e.have[i]);
        k = ki > k ? ki : k;
    }
    out->known = true;
    out->full = full;
    if (out->used_pct >= SERVO_LINKAGE_GOOD_PCT && out->used_pct <= 100u) {
        return;
    }
    out->verdict = (uint8_t)(out->used_pct > 100u ? SERVO_LINKAGE_SHORT
                                                  : SERVO_LINKAGE_LITTLE);
    /* An arm longer than the largest factor is none to give; a horn longer
     * than it still helps with the largest. */
    out->arm = lever(&e, tenths(ceil(k * 10.0 - TENTH_EPS),
                                SERVO_LINKAGE_X_MAX + 1u), true);
    out->horn = lever(&e, tenths(floor(10.0 / k + TENTH_EPS),
                                 SERVO_LINKAGE_X_MAX), false);
}

void servo_linkage_word(const servo_linkage_t *l, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    buf[0] = '\0';
    if (l == NULL || !l->known) {
        return;
    }
    char arm[16] = "", horn[16] = "", full[16];
    if (l->arm.x10 != 0u) {
        snprintf(arm, sizeof(arm), " arm %u.%ux", (unsigned)l->arm.x10 / 10u,
                 (unsigned)l->arm.x10 % 10u);
    }
    if (l->horn.x10 != 0u) {
        snprintf(horn, sizeof(horn), " horn %u.%ux",
                 (unsigned)l->horn.x10 / 10u, (unsigned)l->horn.x10 % 10u);
    }
    if (l->full != 0u) {
        snprintf(full, sizeof(full), "%u", (unsigned)l->full);
    } else {
        snprintf(full, sizeof(full), "as read");
    }
    snprintf(buf, n, "linkage=%u%%%s%s full %s", (unsigned)l->used_pct, arm,
             horn, full);
}
