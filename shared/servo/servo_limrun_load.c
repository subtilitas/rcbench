/**
 * @file
 * @brief LOAD RUN in LIMIT RUN's shell: the sweep that measures the curve of
 *        servo_load.h, and the rows of its CSV.
 *
 * The shell keeps what every run needs (servo_limrun.h, "Protections") and
 * hands a window on only once it has passed them.  The ramp goes at
 * SERVO_LOAD_RATE_US during the triangles alone: the ways to their start and
 * back to PULSE CENTER go at the shell's rate.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_int.h"

#include <stdio.h>
#include <stdlib.h>

#include "mstime.h"

/** @brief Trips of a sweep: each triangle is one up and one down. */
#define TRIPS (2u * SERVO_LOAD_CYCLES)

_Static_assert(TRIPS <= 7u && SERVO_LIMRUN_HARD_MA <= 4095
                   && SERVO_LIMRUN_SWEEP_MS / 10u < (1u << 14),
               "a row's fields hold what a sweep gives");
_Static_assert(SERVO_LIMRUN_LOAD_ROWS * SERVO_TEST_WIN_MS
                   >= TRIPS * SERVO_LOAD_SPAN_MAX_US * 1000u
                          / SERVO_LOAD_RATE_US,
               "the rows hold the longest sweep");

bool limrun_load_ok(const servo_limrun_cfg_t *cfg)
{
    const uint16_t lo = cfg->load_us[0], hi = cfg->load_us[1];
    const bool named = lo != 0u || hi != 0u;
    if (cfg->load == (uint8_t)SERVO_LOAD_NO) {
        return !named;
    }
    return cfg->load < (uint8_t)SERVO_LOAD_KINDS && !cfg->program
           && !cfg->set_pulses && !cfg->ask.move && !cfg->center_only
           && !cfg->fine
           && cfg->max_us - cfg->min_us <= (int)SERVO_LOAD_SPAN_MAX_US
           && (!named
               || (cfg->load == (uint8_t)SERVO_LOAD_FREE && lo < hi));
}

/**
 * @brief The range to sweep: between the ends found, or the search's range
 *        and of it what the caller names.
 * @param r  Run state.
 * @param us Receives the lower and the upper end, us.
 */
static void range_of(const servo_limrun_t *r, uint16_t us[2])
{
    us[0] = r->end_us[SERVO_LIMRUN_LO];
    us[1] = r->end_us[SERVO_LIMRUN_HI];
    if (r->cfg.load == (uint8_t)SERVO_LOAD_LOADED) {
        us[0] = r->first[SERVO_LIMRUN_LO].limit_us;
        us[1] = r->first[SERVO_LIMRUN_HI].limit_us;
    } else if (r->cfg.load_us[1] != 0u) {
        us[0] = r->cfg.load_us[0] > us[0] ? r->cfg.load_us[0] : us[0];
        us[1] = r->cfg.load_us[1] < us[1] ? r->cfg.load_us[1] : us[1];
    }
}

void limrun_load_begin(servo_limrun_t *r, uint32_t now_ms)
{
    servo_limrun_load_t *l = &r->load;
    uint16_t us[2];
    range_of(r, us);
    memset(l, 0, sizeof(*l));
    if (!servo_load_begin(&l->curve, us[0], us[1])) {
        limrun_fail(r, SERVO_LIMRUN_WHY_NARROW, now_ms);
        return;
    }
    r->searched = true;
    r->phase    = SERVO_LIMRUN_PH_SWEEP;
    r->phase_ms = now_ms;
    l->from_ms  = now_ms;
    limrun_go(r, us[0], now_ms);
}

/**
 * @brief The next trip, up or down.
 * @param r      Run state, at an end of the range.
 * @param now_ms Time, ms.
 */
static void next_trip(servo_limrun_t *r, uint32_t now_ms)
{
    servo_limrun_load_t *l = &r->load;
    if (l->trip == 0u) {
        l->t0_ms = now_ms;
    }
    ++l->trip;
    l->fresh = true;
    memset(&l->watch, 0, sizeof(l->watch));
    r->ramp.rate_us = (uint16_t)SERVO_LOAD_RATE_US;
    limrun_go(r, (l->trip & 1u) != 0u ? l->curve.hi_us : l->curve.lo_us,
              now_ms);
}

/**
 * @brief Every trip is over: the curve is whole, and the servo goes back.
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void sweep_over(servo_limrun_t *r, uint32_t now_ms)
{
    servo_limrun_load_t *l = &r->load;
    servo_load_key_t *k = &l->curve.key;
    if (l->peak_ma < SERVO_CENTER_SEEN_MA || l->rows_n == 0u) {
        limrun_fail(r, SERVO_LIMRUN_WHY_NOT_SEEN, now_ms);
        return;
    }
    k->read = r->read_once;
    if (k->read) {
        memcpy(k->end, r->servo.angle, sizeof(k->end));
        memcpy(k->pulse_dus, r->pulse_now, sizeof(k->pulse_dus));
    }
    k->port     = r->cfg.load_port;
    k->frame_hz = r->cfg.frame_hz;
    k->mv = (uint16_t)(l->mv_sum / ((uint32_t)l->rows_n + l->rows_past));
    l->curve.whole = true;
    servo_ramp_rate(&r->ramp, r->cfg.min_us, r->cfg.center_us, r->cfg.max_us);
    limrun_finish_well(r, SERVO_LIMRUN_FOUND, now_ms);
}

void limrun_load_step(servo_limrun_t *r, uint32_t now_ms)
{
    const servo_limrun_load_t *l = &r->load;
    if (mstime_since(now_ms, l->from_ms) >= SERVO_LIMRUN_SWEEP_MS) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_SEARCH_LONG, now_ms);
        return;
    }
    if (servo_ramp_moving(&r->ramp) || r->ramp.due
        || (l->trip == 0u
            && mstime_since(now_ms, r->phase_ms) < SERVO_LIMRUN_RETURN_MS)) {
        return;
    }
    if (l->trip < TRIPS) {
        next_trip(r, now_ms);
    } else {
        sweep_over(r, now_ms);
    }
}

/**
 * @brief A current's magnitude in a row's 12 bits: the shell ended the run on
 *        one past SERVO_LIMRUN_HARD_MA.
 * @param ma The current, mA, signed.
 * @return it, mA
 */
static uint16_t mag12(int16_t ma)
{
    return (uint16_t)abs((int)ma);
}

void limrun_load_window(servo_limrun_t *r, const servo_test_win_t *w)
{
    servo_limrun_load_t *l = &r->load;
    const uint16_t mean = mag12(w->mean_ma);
    const uint16_t a = mag12(w->max_ma), b = mag12(w->min_ma);
    const uint16_t peak = a > b ? a : b;
    const uint16_t at = (uint16_t)(r->ramp.pos_mus / 1000);
    l->peak_ma = peak > l->peak_ma ? peak : l->peak_ma;
    if (l->trip == 0u) {
        l->last_us = at;
        return;
    }
    const uint16_t us = l->fresh ? at : (uint16_t)((l->last_us + at + 1) / 2);
    l->last_us = at;
    l->fresh   = false;
    const unsigned way = (l->trip & 1u) != 0u ? SERVO_LOAD_RISING
                                              : SERVO_LOAD_FALLING;
    const servo_load_sign_t is = servo_load_window(
        &l->curve, &l->watch, way, (l->trip - 1u) / 2u, us, mean, peak);
    l->flats  = (uint16_t)(l->flats + (is == SERVO_LOAD_FLAT ? 1u : 0u));
    l->jerks  = (uint16_t)(l->jerks + (is == SERVO_LOAD_JERK ? 1u : 0u));
    l->mv_sum += w->mean_mv;
    if (l->rows_n >= SERVO_LIMRUN_LOAD_ROWS) {
        ++l->rows_past;
        return;
    }
    if (l->rows_n == 0u) {
        l->mv0 = w->mean_mv;
    }
    servo_limrun_load_row_t *o = &r->load_rows[l->rows_n++];
    const uint32_t cs = mstime_since(w->taken_ms, l->t0_ms) / 10u;
    /* A window taken before the first trip's start counts as at it. */
    o->t_cs  = (int32_t)(w->taken_ms - l->t0_ms) < 0 ? 0u : cs & 0x3FFFu;
    o->us    = us & 0xFFFu;
    o->trip  = l->trip & 7u;
    o->sign  = (uint32_t)is & 3u;
    o->ma    = mean & 0xFFFu;
    o->peak  = peak & 0xFFFu;
    /* The shell holds the rail to +/-1000mV of its first window, so to
     * +/-2000mV of this one: 125 steps are kept. */
    const int dv = ((int)w->mean_mv - (int)l->mv0) / SERVO_LIMRUN_LOAD_MV;
    o->rail = (uint32_t)(128 + (dv > 125 ? 125 : dv < -125 ? -125 : dv)) & 0xFFu;
}

const servo_load_curve_t *servo_limrun_load(const servo_limrun_t *r)
{
    return r != NULL && r->cfg.load != (uint8_t)SERVO_LOAD_NO
               ? &r->load.curve : NULL;
}

bool limrun_load_line(const servo_limrun_t *r, unsigned idx, char *buf,
                      size_t n)
{
    const servo_limrun_load_t *l = &r->load;
    if (idx == 0u) {
        snprintf(buf, n, "%s", SERVO_LIMRUN_LOAD_HEAD);
        return true;
    }
    if (idx > l->rows_n) {
        return false;
    }
    static const char *const k_sign[4] = { "MOVES", "FLAT", "JERK", "" };
    const servo_limrun_load_row_t *w = &r->load_rows[idx - 1u];
    /* On the first row the run's description and how many windows
     * show a servo that stands or jerks; on
     * the last one of a run cut short what ended it. */
    char info[SERVO_TEST_LINE_MAX];
    snprintf(info, sizeof(info), "%s", idx == 1u ? r->cfg.info : "");
    if (idx == 1u && r->unread) {
        limrun_info_pair(info, sizeof(info), LIMRUN_INFO_UNREAD);
    }
    if (idx == 1u && (l->flats > 0u || l->jerks > 0u)) {
        char pair[32];
        snprintf(pair, sizeof(pair), "flat=%u&jerks=%u", (unsigned)l->flats,
                 (unsigned)l->jerks);
        limrun_info_pair(info, sizeof(info), pair);
    }
    if (idx == l->rows_n
        && (r->verdict == SERVO_LIMRUN_ABORTED
            || r->verdict == SERVO_LIMRUN_FAIL || r->return_cut)) {
        servo_run_end_word(info, sizeof(info),
                           servo_str(servo_limrun_why_str(r)));
    }
    snprintf(buf, n, "%.2f;%s;%u;%s;%u;%.3f;%.3f;%.2f;%s;%s",
             (double)w->t_cs / 100.0,
             r->cfg.load == (uint8_t)SERVO_LOAD_LOADED ? "LOADED" : "FREE",
             (unsigned)w->trip, (w->trip & 1u) != 0u ? "RISING" : "FALLING",
             (unsigned)w->us, (double)w->ma / 1000.0,
             (double)w->peak / 1000.0,
             (double)((int)l->mv0
                      + ((int)w->rail - 128) * SERVO_LIMRUN_LOAD_MV) / 1000.0,
             k_sign[w->sign], info);
    return true;
}
