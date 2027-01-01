/**
 * @file
 * @brief The balance node's session in pure C: readings, captures,
 *        solution and CSV row (nb_core.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "nb_core.h"
#include "nb_core_test.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/** @brief Degrees to radians. */
#define NB_RAD (3.14159265358979f / 180.0f)

#define NB_GOOD_PCT 90u  /**< GOOD from this quality, % */
#define NB_FAIR_PCT 70u  /**< FAIR from this quality, % */

nb_quality_t nb_quality(uint16_t flags, uint8_t quality)
{
    if ((flags & RCNODE_BF_DC_OK) == 0u) {
        return NB_Q_SENSOR;
    }
    if ((flags & RCNODE_BF_CLIPPED) != 0u) {
        return NB_Q_CLIPPED;
    }
    if ((flags & RCNODE_BF_RPM_RANGE) != 0u) {
        return NB_Q_RPM_RANGE;
    }
    if ((flags & RCNODE_BF_INDEX_LOST) != 0u) {
        return NB_Q_INDEX_LOST;
    }
    if ((flags & RCNODE_BF_AMBIG) != 0u) {
        return NB_Q_RPM_NEEDED;
    }
    if ((flags & RCNODE_BF_VALID) == 0u) {
        return (flags & RCNODE_BF_NO_INDEX) != 0u ? NB_Q_NO_INDEX
                                                  : NB_Q_NO_REV;
    }
    if ((flags & RCNODE_BF_QUALITY) == 0u) {
        return NB_Q_SETTLING;
    }
    if ((flags & RCNODE_BF_NO_INDEX) != 0u) {
        return NB_Q_NO_PHASE;
    }
    if (quality >= NB_GOOD_PCT) {
        return NB_Q_GOOD;
    }
    return quality >= NB_FAIR_PCT ? NB_Q_FAIR : NB_Q_POOR;
}

/**
 * @brief Whether a report is fresh: within NB_STALE_MS of its arrival.
 * @param present Whether a node is on and bound.
 * @param r       The report, NULL none.
 * @param age_ms  Its age, ms.
 * @return true when it may be shown.
 */
static bool fresh(bool present, const rcnode_bal_report_t *r, uint32_t age_ms)
{
    return present && r != NULL && age_ms < NB_STALE_MS;
}

void nb_read(bool present, const rcnode_bal_report_t *r, uint32_t age_ms,
             nb_reading_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (!present) {
        out->live = NB_LIVE_SIMULATED;
        return;
    }
    if (!fresh(present, r, age_ms)) {
        out->live = NB_LIVE_STALE;
        return;
    }
    out->live = NB_LIVE_FRESH;
    out->word = (uint8_t)nb_quality(r->flags, r->quality);
    out->counts = (r->flags & RCNODE_BF_COUNTS) != 0u;
    const bool valid = (r->flags & RCNODE_BF_VALID) != 0u;
    out->valid = valid;
    out->phase = valid && (r->flags & RCNODE_BF_NO_INDEX) == 0u;
    out->mag = out->counts ? (float)r->mag_1x : (float)r->mag_1x / 1000.0f;
    out->deg = (float)(r->phase_1x % RCNODE_PHASE_STEPS) / 10.0f;
    out->rpm = valid ? r->rpm : 0u;
    out->quality = r->quality > 100u ? 100u : r->quality;
}

/* ------------------------------------------------------------ captures */

void nb_init(nb_session_t *s)
{
    if (s != NULL) {
        memset(s, 0, sizeof(*s));
        s->method = NB_TWO_RUNS;
        s->taking = -1;
    }
}

uint8_t nb_slots(uint8_t m)
{
    switch (m) {
    case NB_TWO_RUNS:  return 2u;
    case NB_FOUR_RUNS: return 4u;
    case NB_THREE_RUNS: return 3u;
    default:           return 0u;
    }
}

void nb_clear(nb_session_t *s)
{
    if (s == NULL) {
        return;
    }
    memset(s->cap, 0, sizeof(s->cap));
    s->taking = -1;
    ++s->rev;
}

void nb_set_method(nb_session_t *s, uint8_t m)
{
    if (s == NULL || m >= NB_METHOD_COUNT || m == s->method) {
        return;
    }
    s->method = m;
    nb_clear(s);
}

nb_take_t nb_take(nb_session_t *s, uint8_t slot, bool is_fresh)
{
    if (s == NULL || slot >= nb_slots(s->method)) {
        return NB_TAKE_SLOT;
    }
    if (s->taking >= 0) {
        return NB_TAKE_BUSY;
    }
    if (!is_fresh) {
        return NB_TAKE_NO_DATA;
    }
    memset(&s->cap[slot], 0, sizeof(s->cap[slot]));
    s->cap[slot].state = NB_CAP_TAKING;
    s->cap[slot].out0 = s->out;
    s->taking = (int8_t)slot;
    ++s->rev;
    return NB_TAKE_STARTED;
}

/**
 * @brief Whether a capture's mean rpm lies more than NB_RPM_DRIFT_PCT
 *        (NB_RPM_DRIFT3_PCT for three runs) from the baseline's:
 *        vibe_solve.h and vibe_three.h take runs of one rpm only.
 * @param s    The session.
 * @param c    The capture, DONE.
 * @param base The baseline, DONE.
 * @return true when the two are too far apart.
 */
static bool rpm_apart(const nb_session_t *s, const nb_cap_t *c,
                      const nb_cap_t *base)
{
    const float pct = (float)(s->method == NB_THREE_RUNS ? NB_RPM_DRIFT3_PCT
                                                         : NB_RPM_DRIFT_PCT);
    return fabsf(c->rpm - base->rpm) * 100.0f > base->rpm * pct;
}

/**
 * @brief The trials held to the baseline's rpm: a DONE trial too far from
 *        a DONE baseline fails with NB_FAIL_RPM_BASE.
 * @param s The session.
 */
static void check_rpm(nb_session_t *s)
{
    const nb_cap_t *base = &s->cap[0];
    if (base->state != NB_CAP_DONE) {
        return;
    }
    for (uint8_t i = 1u; i < NB_SLOTS; ++i) {
        nb_cap_t *c = &s->cap[i];
        if (c->state == NB_CAP_DONE && rpm_apart(s, c, base)) {
            c->state = NB_CAP_FAILED;
            c->fail = NB_FAIL_RPM_BASE;
        }
    }
}

/**
 * @brief End the running capture.
 * @param s    The session.
 * @param why  NB_FAIL_NONE for DONE, else the reason.
 */
static void finish(nb_session_t *s, nb_fail_t why)
{
    nb_cap_t *c = &s->cap[s->taking];
    if (why != NB_FAIL_NONE) {
        c->state = NB_CAP_FAILED;
        c->fail = (uint8_t)why;
    } else {
        const float k = 1.0f / (float)c->n;
        c->vec.mag = sqrtf(c->sx * c->sx + c->sy * c->sy) * k;
        c->vec.deg = vibe_wrap_deg(atan2f(c->sy, c->sx) / NB_RAD);
        c->mag = c->smag * k;
        const float md = c->sdev * k;
        const float var = c->sdev2 * k - md * md;
        c->mag_se = var > 0.0f ? sqrtf(var * k) : 0.0f;
        c->rpm = c->srpm * k;
        c->out = s->out;
        c->state = NB_CAP_DONE;
        if (s->taking == 0) {
            ++s->base_seq;
        }
    }
    s->taking = -1;
    check_rpm(s);
    ++s->rev;
}

/**
 * @brief Why a report's flags make it no part of a capture, in the order
 *        of nb_quality(): the DC level, a clipped sample, the rpm's
 *        range, the index, a restart, an ambiguous peak, no counted
 *        revolution.  The quality
 *        flag and the blade-pass flag leave the 1x magnitude and phase
 *        standing.
 * @param flags RCNODE_BF_*.
 * @return NB_FAIL_NONE when the report counts.
 */
static nb_fail_t unusable(uint16_t flags)
{
    if ((flags & RCNODE_BF_DC_OK) == 0u) {
        return NB_FAIL_SENSOR;
    }
    if ((flags & RCNODE_BF_CLIPPED) != 0u) {
        return NB_FAIL_CLIPPED;
    }
    if ((flags & RCNODE_BF_RPM_RANGE) != 0u) {
        return NB_FAIL_RPM_RANGE;
    }
    if ((flags & (RCNODE_BF_INDEX_LOST | RCNODE_BF_EDGE_DROPPED)) != 0u) {
        return NB_FAIL_INDEX;
    }
    if ((flags & RCNODE_BF_RESTARTED) != 0u) {
        return NB_FAIL_RESTART;
    }
    if ((flags & RCNODE_BF_AMBIG) != 0u) {
        return NB_FAIL_RPM_NEEDED;
    }
    if ((flags & RCNODE_BF_VALID) == 0u) {
        return NB_FAIL_NO_REV;
    }
    return NB_FAIL_NONE;
}

/**
 * @brief One new report into the running capture.
 * @param s The session.
 * @param r The report.
 */
static void take_report(nb_session_t *s, const rcnode_bal_report_t *r)
{
    nb_cap_t *c = &s->cap[s->taking];
    const nb_fail_t bad = unusable(r->flags);
    if (bad != NB_FAIL_NONE) {
        finish(s, bad);
        return;
    }
    if (s->method == NB_TWO_RUNS && (r->flags & RCNODE_BF_NO_INDEX) != 0u) {
        finish(s, NB_FAIL_NO_PHASE);
        return;
    }
    if (c->n == 0u) {
        c->rpm0 = r->rpm;
        c->counts = (r->flags & RCNODE_BF_COUNTS) != 0u;
    } else {
        const uint32_t d = r->rpm > c->rpm0 ? (uint32_t)(r->rpm - c->rpm0)
                                            : (uint32_t)(c->rpm0 - r->rpm);
        if (d * 100u > (uint32_t)c->rpm0 * NB_RPM_DRIFT_PCT) {
            finish(s, NB_FAIL_RPM);
            return;
        }
    }
    const float mag = c->counts ? (float)r->mag_1x
                                : (float)r->mag_1x / 1000.0f;
    const float a = (float)(r->phase_1x % RCNODE_PHASE_STEPS) / 10.0f
                    * NB_RAD;
    c->sx += mag * cosf(a);
    c->sy += mag * sinf(a);
    if (c->n == 0u) {
        c->mag0 = mag;
    }
    const float dev = mag - c->mag0;
    c->smag += mag;
    c->sdev += dev;
    c->sdev2 += dev * dev;
    c->srpm += (float)r->rpm;
    ++c->n;
    ++s->rev;
    if (c->n >= NB_CAP_REPORTS) {
        finish(s, NB_FAIL_NONE);
    }
}

/**
 * @brief Whether the throttle sent left the baseline under way: more than
 *        NB_OUT_MOVE from where TAKE found it.  A trial is held by its rpm
 *        alone.
 * @param s The session, a capture running.
 * @return true when it did.
 */
static bool throttle_moved(const nb_session_t *s)
{
    const uint16_t from = s->cap[0].out0;
    const uint16_t d = s->out > from ? (uint16_t)(s->out - from)
                                     : (uint16_t)(from - s->out);
    return s->taking == 0 && d > NB_OUT_MOVE;
}

void nb_output(nb_session_t *s, uint16_t out)
{
    if (s != NULL) {
        s->out = out;
    }
}

uint32_t nb_reference(const nb_session_t *s, uint16_t *throttle,
                      uint16_t *rpm)
{
    const bool stands = s != NULL && s->cap[0].state == NB_CAP_DONE;
    *throttle = stands ? s->cap[0].out : 0u;
    *rpm = stands ? (uint16_t)lroundf(s->cap[0].rpm) : 0u;
    return stands ? s->base_seq : 0u;
}

void nb_feed(nb_session_t *s, bool present, const rcnode_bal_report_t *r,
             uint32_t age_ms)
{
    if (s == NULL) {
        return;
    }
    const bool ok = fresh(present, r, age_ms);
    bool is_new = false;
    if (r != NULL) {
        is_new = !s->have_last || r->hdr.seq != s->last_seq
                 || r->hdr.t_node != s->last_t;
        s->have_last = true;
        s->last_seq = r->hdr.seq;
        s->last_t = r->hdr.t_node;
    }
    if (s->taking < 0) {
        return;
    }
    if (!ok) {
        finish(s, NB_FAIL_STALE);
    } else if (throttle_moved(s)) {
        finish(s, NB_FAIL_RPM);
    } else if (is_new) {
        take_report(s, r);
    }
}

bool nb_ready(const nb_session_t *s)
{
    if (s == NULL || s->taking >= 0) {
        return false;
    }
    const uint8_t n = nb_slots(s->method);
    for (uint8_t i = 0; i < n; ++i) {
        if (s->cap[i].state != NB_CAP_DONE
            || (i > 0u && rpm_apart(s, &s->cap[i], &s->cap[0]))) {
            return false;
        }
    }
    return n > 0u;
}

bool nb_solve(const nb_session_t *s, float trial_g, vibe_solution_t *out)
{
    if (out == NULL || !nb_ready(s) || s->method == NB_THREE_RUNS) {
        return false;
    }
    if (s->method == NB_TWO_RUNS) {
        (void)vibe_solve_two_run(s->cap[0].vec, s->cap[1].vec, trial_g,
                                 0.0f, out);
    } else {
        (void)vibe_solve_four_run(s->cap[0].mag, s->cap[1].mag,
                                  s->cap[2].mag, s->cap[3].mag, trial_g,
                                  out);
    }
    return true;
}

bool nb_solve3(const nb_session_t *s, float strip_g, vibe_three_t *out)
{
    if (out == NULL || !nb_ready(s) || s->method != NB_THREE_RUNS) {
        return false;
    }
    const nb_cap_t *c = s->cap;
    const vibe_mag_t v0 = { c[0].mag, c[0].mag_se };
    const vibe_mag_t v1 = { c[1].mag, c[1].mag_se };
    const vibe_mag_t v2 = { c[2].mag, c[2].mag_se };
    (void)vibe_three_solve(v0, v1, v2, strip_g > 0.0f ? strip_g : 0.0f,
                           c[0].counts ? 0.0f : NB_TARGET_G, out);
    return true;
}

void nb_nearest_blades(float angle, int blades, int *lo, int *hi)
{
    if (blades < 1) { blades = 1; }
    const float step = 360.0f / (float)blades;
    int before = (int)(angle / step);
    if (before < 0) { before = 0; }
    *lo = (before % blades) + 1;
    *hi = ((before + 1) % blades) + 1;
}

const char *nb_csv_header(void)
{
    return "method,trial_g,unit,"
           "run0_mag,run0_deg,run0_rpm,run1_mag,run1_deg,run1_rpm,"
           "run2_mag,run2_rpm,run3_mag,run3_rpm,"
           "status,add_g,where_deg,blades,blade_lo,blade_hi,"
           "run0_throttle,run1_throttle,run2_throttle,run3_throttle\n";
}

/** @brief The status words of the CSV, by vibe_solve_status_t. */
static const char *const k_status[] = {
    "OK", "WEAK", "NO_EFFECT", "INCONSISTENT", "BAD_INPUT",
};

/**
 * @brief The throttle sent in a run, for its CSV cell.
 * @param c The capture, DONE.
 * @return It, %; 0 for a motor the bench does not drive.
 */
static double sent_pct(const nb_cap_t *c)
{
    return (double)c->out / 100.0;
}

size_t nb_csv_row(const nb_session_t *s, float trial_g,
                  const vibe_solution_t *sol, int blades, char *out,
                  size_t n)
{
    if (out == NULL || n == 0u || sol == NULL || !nb_ready(s)) {
        return 0u;
    }
    const nb_cap_t *c = s->cap;
    const bool two = s->method == NB_TWO_RUNS;
    const bool corr = sol->status == VIBE_SOLVE_OK
                      || sol->status == VIBE_SOLVE_WEAK;
    int lo = 0, hi = 0;
    if (corr) {
        nb_nearest_blades(sol->deg, blades, &lo, &hi);
    }
    const unsigned st = (unsigned)sol->status
                                < sizeof(k_status) / sizeof(k_status[0])
                            ? (unsigned)sol->status : 4u;
    int len;
    if (two) {
        len = snprintf(out, n,
                       "two,%.2f,%s,%.3f,%.1f,%.0f,%.3f,%.1f,%.0f,,,,,"
                       "%s,%.2f,%.1f,%d,%d,%d,%.1f,%.1f,,\n",
                       (double)trial_g, c[0].counts ? "counts" : "g",
                       (double)c[0].vec.mag, (double)c[0].vec.deg,
                       (double)c[0].rpm, (double)c[1].vec.mag,
                       (double)c[1].vec.deg, (double)c[1].rpm,
                       k_status[st], corr ? (double)sol->mass : 0.0,
                       corr ? (double)sol->deg : 0.0, blades, lo, hi,
                       sent_pct(&c[0]), sent_pct(&c[1]));
    } else {
        len = snprintf(out, n,
                       "four,%.2f,%s,%.3f,,%.0f,%.3f,,%.0f,%.3f,%.0f,"
                       "%.3f,%.0f,%s,%.2f,%.1f,%d,%d,%d,"
                       "%.1f,%.1f,%.1f,%.1f\n",
                       (double)trial_g, c[0].counts ? "counts" : "g",
                       (double)c[0].mag, (double)c[0].rpm,
                       (double)c[1].mag, (double)c[1].rpm,
                       (double)c[2].mag, (double)c[2].rpm,
                       (double)c[3].mag, (double)c[3].rpm,
                       k_status[st], corr ? (double)sol->mass : 0.0,
                       corr ? (double)sol->deg : 0.0, blades, lo, hi,
                       sent_pct(&c[0]), sent_pct(&c[1]), sent_pct(&c[2]),
                       sent_pct(&c[3]));
    }
    if (len <= 0 || (size_t)len >= n) {
        out[0] = '\0';
        return 0u;
    }
    return (size_t)len;
}

/** @brief The status words of a three-run CSV row, by vibe_three_status_t. */
static const char *const k_status3[] = {
    "OK", "BELOW_TARGET", "WEAK", "INCONSISTENT", "BAD_INPUT",
};

size_t nb_csv_row3(const nb_session_t *s, float strip_g,
                   const vibe_three_t *sol, char *out, size_t n)
{
    if (out == NULL || n == 0u || sol == NULL || !nb_ready(s)
        || s->method != NB_THREE_RUNS) {
        return 0u;
    }
    const nb_cap_t *c = s->cap;
    const bool corr = sol->status == VIBE_THREE_OK;
    const unsigned st = (unsigned)sol->status
                                < sizeof(k_status3) / sizeof(k_status3[0])
                            ? (unsigned)sol->status : 4u;
    const int blade = sol->blade == VIBE_THREE_BLADE_B ? 2 : 1;
    const int len = snprintf(out, n,
                             "three,%.2f,%s,%.3f,,%.0f,%.3f,,%.0f,%.3f,%.0f,,,"
                             "%s,%.2f,%.1f,2,%d,%d,%.1f,%.1f,%.1f,\n",
                             (double)strip_g, c[0].counts ? "counts" : "g",
                             (double)c[0].mag, (double)c[0].rpm,
                             (double)c[1].mag, (double)c[1].rpm,
                             (double)c[2].mag, (double)c[2].rpm, k_status3[st],
                             corr ? (double)sol->mass : 0.0,
                             corr && blade == 2 ? 180.0 : 0.0,
                             corr ? blade : 0, corr ? blade : 0,
                             sent_pct(&c[0]), sent_pct(&c[1]),
                             sent_pct(&c[2]));
    if (len <= 0 || (size_t)len >= n) {
        out[0] = '\0';
        return 0u;
    }
    return (size_t)len;
}
