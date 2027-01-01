/**
 * @file
 * @brief The automatic servo test.  See servo_test.h for the method.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_test.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Add a reading to a mean.
 *
 * @param m Mean to add to.
 * @param v Value to add.
 */
static void mean_add(servo_test_mean_t *m, float v)
{
    m->sum += v;
    ++m->n;
}

/**
 * @brief Mean of the readings added so far.
 *
 * @param m Mean to read.
 * @return the mean, or 0 when no readings were added.
 */
static float mean_of(const servo_test_mean_t *m)
{
    return (m->n > 0u) ? m->sum / (float)m->n : 0.0f;
}

/**
 * @brief The angle in the commanded direction: with REVERSE on, the horn turns
 *        the other way for the same command, and the angle is negated.
 *
 * @param t   Run state.
 * @param raw Encoder count, 0 to 4095.
 * @return angle in degrees, negated when reverse is on.
 */
static float enc_dir_deg(const servo_test_t *t, uint16_t raw)
{
    const float d = servo_test_enc_deg(raw, t->cfg.enc_center);
    return t->cfg.reverse ? -d : d;
}

float servo_test_enc_deg(uint16_t raw, uint16_t center)
{
    int d = (int)((unsigned)(raw - center) & 4095u);
    if (d >= 2048) {
        d -= 4096;
    }
    return (float)d * (360.0f / 4096.0f);
}

float servo_test_enc_wrap(float deg)
{
    float d = fmodf(deg, 360.0f);
    if (d >= 180.0f) {
        d -= 360.0f;
    } else if (d < -180.0f) {
        d += 360.0f;
    }
    return d;
}

bool servo_test_enc_end(const servo_test_t *t, const servo_test_step_t *s,
                        unsigned end, float *deg, float *err)
{
    if (t == NULL || s == NULL || end > 1u || s->enc_end_off[end].n == 0u) {
        return false;
    }
    /* The first end angle from the center, and the mean of the offsets
     * from it; negated with REVERSE on as enc_dir_deg() does, and wrapped
     * after it, since -180 negated is 180. */
    float d = servo_test_enc_deg(s->enc_end_ref[end], t->cfg.enc_center)
              + mean_of(&s->enc_end_off[end]);
    if (t->cfg.reverse) {
        d = -d;
    }
    d = servo_test_enc_wrap(d);
    if (deg != NULL) {
        *deg = d;
    }
    if (err != NULL) {
        *err = servo_test_enc_wrap(d - t->cfg.enc_cmd_deg[end]);
    }
    return true;
}

void servo_test_meter_pdmini(servo_test_meter_t *m)
{
    if (m == NULL) {
        return;
    }
    memset(m, 0, sizeof(*m));
    m->kind        = (uint8_t)SERVO_TEST_METER_PDMINI;
    snprintf(m->name, sizeof(m->name), "PD mini");
    m->lag_ms      = SERVO_TEST_PDMINI_LAG_MS;
    m->repeats     = true;
    m->upper_bound = true;
}

void servo_test_meter_model(servo_test_meter_t *m)
{
    if (m == NULL) {
        return;
    }
    servo_test_meter_pdmini(m);
    m->kind    = (uint8_t)SERVO_TEST_METER_MODEL;
    snprintf(m->name, sizeof(m->name), "model");
    m->lag_ms  = 0u;
    m->repeats = false;
}

void servo_test_meter_ina3221(servo_test_meter_t *m, uint16_t shunt_dmohm)
{
    if (m == NULL) {
        return;
    }
    memset(m, 0, sizeof(*m));
    m->kind        = (uint8_t)SERVO_TEST_METER_INA3221;
    snprintf(m->name, sizeof(m->name), "INA3221");
    m->span_ms     = SERVO_TEST_WIN_MS;
    m->lag_ms      = SERVO_TEST_WIN_MS;
    m->repeats     = false;
    m->upper_bound = true;
    m->shunt_dmohm = shunt_dmohm;
    if (shunt_dmohm > 0u) {
        /* uV over 0.1mOhm is 10mA. */
        const uint32_t ma = SERVO_TEST_INA3221_END_UV * 10u / shunt_dmohm;
        m->range_ma = (ma > 0xFFFFu) ? (uint16_t)0xFFFFu : (uint16_t)ma;
    }
}

/**
 * @brief A current in whole mA, held to a range every reading lies in.
 *
 * @param a Current, A.
 * @return the current in whole mA; a value beyond +-1000000A is clamped to
 *        +-1000000000mA, and NaN gives 0.
 */
static long whole_ma(float a)
{
    if (!(a > -1.0e6f)) {
        return (a < 0.0f) ? -1000000000L : 0L;      /* and not a number */
    }
    if (!(a < 1.0e6f)) {
        return 1000000000L;
    }
    return lroundf(a * 1000.0f);
}

bool servo_test_over_a(float a, float limit_a)
{
    return whole_ma(fabsf(a)) > whole_ma(limit_a);
}

bool servo_test_stall_unreachable(const servo_test_cfg_t *cfg,
                                  bool *by_limit, bool *by_range)
{
    bool limit = false, range = false;
    if (cfg != NULL) {
        const long stall = whole_ma(cfg->stall_a);
        limit = cfg->i_limit > 0.0f && stall >= whole_ma(cfg->i_limit);
        range = cfg->meter.kind == (uint8_t)SERVO_TEST_METER_INA3221
                && cfg->meter.range_ma > 0u
                && stall >= (long)cfg->meter.range_ma;
    }
    if (by_limit != NULL) {
        *by_limit = limit;
    }
    if (by_range != NULL) {
        *by_range = range;
    }
    return limit || range;
}

/**
 * @brief Tell whether the run reads the INA3221 windows.
 *
 * @param t Run state.
 * @return true when the meter is the INA3221.
 */
static bool on_windows(const servo_test_t *t)
{
    return t->cfg.meter.kind == (uint8_t)SERVO_TEST_METER_INA3221;
}

/**
 * @brief The step's threshold, once its idle readings are in: the larger of the
 *        smallest and SERVO_TEST_NOISE_K times their standard deviation.
 *
 * @param s Step whose idle readings are in.
 */
static void set_threshold(servo_test_step_t *s)
{
    s->noise_a = servo_move_noise_a(s->idle.n, s->idle.sum, s->idle_sq);
    s->move_a  = servo_move_threshold_a(s->noise_a);
}

void servo_test_init(servo_test_t *t)
{
    if (t == NULL) {
        return;
    }
    memset(t, 0, sizeof(*t));
    t->ended = true;        /* nothing to hand over */
}

bool servo_test_running(const servo_test_t *t)
{
    return t != NULL && t->state == SERVO_TEST_RUNNING;
}

/*
 * The meter's lag is added to the window: see servo_move_window_ms().
 */
uint32_t servo_test_travel_window_ms(const servo_test_t *t)
{
    return servo_move_window_ms((t != NULL) ? (uint32_t)t->cfg.meter.lag_ms
                                            : 0u);
}

/* ------------------------------------------------------------ the outbox */

/**
 * @brief Queue a line for the card; a CSV row is counted as lost when the
 *        outbox is full.
 *
 * @param t    Run state.
 * @param kind Kind of the line.
 * @param text Line text.
 */
static void put_line(servo_test_t *t, servo_test_out_t kind, const char *text)
{
    if (t->box_n >= SERVO_TEST_OUTBOX) {
        /* The card fell behind: the row is lost and counted, and the
         * report says how many. */
        if (kind == SERVO_TEST_OUT_CSV) {
            ++t->rows_lost;
        }
        return;
    }
    const unsigned at = (t->box_head + t->box_n) % SERVO_TEST_OUTBOX;
    snprintf(t->box[at], SERVO_TEST_LINE_MAX, "%s", text);
    t->box_kind[at] = (uint8_t)kind;
    ++t->box_n;
    if (kind == SERVO_TEST_OUT_CSV) {
        ++t->rows;
    }
}

/**
 * @brief An aborted run's last CSV row into the scratch: the time of the end,
 *        every reading empty, and what ended it as `end` in `info`.  Written
 *        with the report's reason, which the caller may have named since
 *        (servo_screen_error_from()); the run's description before it where no
 *        reading came.
 * @param t Run state, ended.
 */
static void end_line(servo_test_t *t)
{
    const char *head = t->cfg.enc_on ? servo_test_csv_header_enc()
                                     : servo_test_csv_header();
    const uint32_t ms = t->end_ms - t->start_ms;
    const size_t cap = sizeof(t->scratch);
    size_t at = (size_t)snprintf(t->scratch, cap, "%lu.%03lu",
                                 (unsigned long)(ms / 1000u),
                                 (unsigned long)(ms % 1000u));
    for (const char *p = head; *p != '\0' && at + 1u < cap; ++p) {
        if (*p == ';') {
            t->scratch[at++] = ';';
        }
    }
    snprintf(&t->scratch[at], cap - at, "%s",
             t->rows == 0u ? t->cfg.info : "");
    servo_run_end_word(&t->scratch[at], cap - at,
                       servo_str(servo_test_why_str(t)));
}

servo_test_out_t servo_test_peek(servo_test_t *t, const char **text)
{
    static const char empty[] = "";
    if (text != NULL) {
        *text = empty;
    }
    if (t == NULL) {
        return SERVO_TEST_OUT_NONE;
    }
    if (t->box_n > 0u) {
        if (text != NULL) {
            *text = t->box[t->box_head];
        }
        return (servo_test_out_t)t->box_kind[t->box_head];
    }
    if (t->state != SERVO_TEST_DONE || t->ended) {
        return SERVO_TEST_OUT_NONE;
    }
    if (!t->end_row) {
        end_line(t);
        if (text != NULL) {
            *text = t->scratch;
        }
        return SERVO_TEST_OUT_CSV;
    }
    if (t->cfg.report
        && servo_report_line(t, t->report_line, t->scratch,
                             sizeof(t->scratch))) {
        if (text != NULL) {
            *text = t->scratch;
        }
        return SERVO_TEST_OUT_TXT;
    }
    return SERVO_TEST_OUT_END;
}

void servo_test_pop(servo_test_t *t)
{
    if (t == NULL) {
        return;
    }
    if (t->box_n > 0u) {
        t->box_head = (uint8_t)((t->box_head + 1u) % SERVO_TEST_OUTBOX);
        --t->box_n;
        return;
    }
    if (t->state != SERVO_TEST_DONE || t->ended) {
        return;
    }
    if (!t->end_row) {
        t->end_row = true;
        return;
    }
    if (t->cfg.report
        && servo_report_line(t, t->report_line, t->scratch,
                             sizeof(t->scratch))) {
        ++t->report_line;
        return;
    }
    t->ended = true;
}

bool servo_test_drained(const servo_test_t *t)
{
    return t == NULL || (t->state != SERVO_TEST_RUNNING && t->box_n == 0u
                         && t->ended);
}

/* --------------------------------------------------------------- the run */

/**
 * @brief The step running.
 *
 * @param t Run state.
 * @return the step running.
 */
static servo_test_step_t *cur(servo_test_t *t)
{
    return &t->steps[t->step];
}

/**
 * @brief The count at @p at_ms, by servo_test_enc_at()'s rule.
 *
 * @param t     Run state.
 * @param at_ms Time of the row, ms.
 * @param out   Out: count of the newest reading in reach.
 * @return true when a kept reading no older than SERVO_TEST_ENC_STALE_MS was
 *        taken at or before at_ms.
 */
static bool enc_raw_at(const servo_test_t *t, uint32_t at_ms, uint16_t *out)
{
    bool     found = false;
    uint32_t best  = 0u;                 /* the age of the best so far */
    uint16_t raw   = 0u;
    for (unsigned k = 0u; k < t->enc_hist_n; ++k) {
        const servo_test_enc_sample_t *h = &t->enc_hist[k];
        if ((int32_t)(at_ms - h->ms) < 0) {
            continue;                    /* taken after the row */
        }
        const uint32_t age = at_ms - h->ms;
        if (!found || age < best) {
            found = true;
            best  = age;
            raw   = h->raw;
        }
    }
    if (!found || best > SERVO_TEST_ENC_STALE_MS) {
        return false;
    }
    *out = raw;
    return true;
}

/**
 * @brief The move the encoder was judging is over: counted into its step.
 *
 * @param t Run state.
 */
static void enc_close(servo_test_t *t)
{
    if (!t->enc_open) {
        return;
    }
    t->enc_open = false;
    if (!t->enc_counted || !t->enc_ok || t->step_count == 0u) {
        return;
    }
    servo_test_step_t *s = cur(t);
    ++s->enc_moves;
    if (!t->enc_moved) {
        ++s->enc_unmoved;
    } else if (!t->enc_settled) {
        ++s->enc_late;
    } else {
        s->enc_travel_sum_ms += t->enc_travel_ms;
        ++s->enc_travels;
        if (t->enc_travel_ms > s->enc_travel_max_ms) {
            s->enc_travel_max_ms = t->enc_travel_ms;
        }
        /* On the circle: the offset from the step's first end angle at
         * this end, the shortest way round. */
        const uint8_t k = t->enc_end;
        if (s->enc_end_off[k].n == 0u) {
            s->enc_end_ref[k] = t->enc_last_raw;
        }
        mean_add(&s->enc_end_off[k],
                 servo_test_enc_deg(t->enc_last_raw, s->enc_end_ref[k]));
    }
}

/**
 * @brief A move to @p end is commanded at @p now_ms: the encoder judges it from
 *        the angle read before.
 *
 * @param t       Run state.
 * @param end     0 for the low end, 1 for the high end.
 * @param counted true when the move counts.
 * @param now_ms  Time of the command, ms.
 */
static void enc_open(servo_test_t *t, uint8_t end, bool counted,
                     uint32_t now_ms)
{
    if (!t->cfg.enc_on) {
        return;
    }
    t->enc_open       = true;
    t->enc_counted    = counted;
    t->enc_end        = end;
    t->enc_cmd_ms     = now_ms;
    uint16_t start = 0u;
    t->enc_ok         = enc_raw_at(t, now_ms, &start);
    t->enc_start_raw  = start;
    t->enc_last_raw   = start;
    t->enc_moved      = false;
    t->enc_settled    = false;
    t->enc_travel_ms  = 0u;
}

/**
 * @brief The run ends: the output off and the servo let go, whatever ended it,
 *        and the bench to SAFE when an error ended it
 *        (servo_test_abort_error()).
 *
 * @param t      Run state.
 * @param why    Reason for the end of the run.
 * @param now_ms Time of the end, ms.
 */
static void finish(servo_test_t *t, servo_test_abort_t why, uint32_t now_ms)
{
    if (why != SERVO_TEST_AB_NONE && !t->enc_settled) {
        /* An aborted run cut the move's window short: not counted, as
         * the current-based results do not count it. */
        t->enc_open = false;
    }
    enc_close(t);
    t->state  = SERVO_TEST_DONE;
    t->why    = why;
    t->error  = SERVO_TEST_AB_NONE;
    t->end_ms = now_ms;
    t->phase  = SERVO_TEST_PH_NONE;
    t->pend.off     = true;
    t->pend.release = true;
    t->pend.disarm  = servo_test_abort_error(why);
    t->pend.on      = false;
    t->pend.set     = false;
    t->pend.command = false;
    t->report_line  = 0u;
    t->ended        = false;
    t->end_row      = why == SERVO_TEST_AB_NONE;
}

void servo_test_abort(servo_test_t *t, servo_test_abort_t why,
                      uint32_t now_ms)
{
    if (servo_test_running(t)) {
        finish(t, why, now_ms);
    }
}

void servo_test_meter_now(servo_test_t *t, const servo_test_meter_now_t *m,
                          uint32_t now_ms)
{
    if (!servo_test_running(t) || m == NULL || !on_windows(t)
        || (m->ina3221 && m->changes == t->cfg.meter_changes)) {
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_INA_METER;
    if (m->dropped != SERVO_TEST_AB_NONE
        && (int32_t)(m->dropped_at - t->cfg.meter_changes) > 0) {
        why = m->dropped;
    }
    finish(t, why, now_ms);
}

/**
 * @brief Command a pulse width.
 *
 * @param t      Run state.
 * @param us     Pulse width to command, us.
 * @param now_ms Time of the command, ms.
 */
static void command(servo_test_t *t, uint16_t us, uint32_t now_ms)
{
    t->cmd_us = us;
    t->cmd_ms = now_ms;
    t->pend.command = true;
    t->pend.cmd_us  = us;
}

/**
 * @brief The voltage step @p idx begins: its set point, the servo at its
 *        center, and on the first step the output on.
 *
 * @param t      Run state.
 * @param idx    Index of the step to begin.
 * @param now_ms Time of the start, ms.
 */
static void begin_step(servo_test_t *t, uint8_t idx, uint32_t now_ms)
{
    enc_close(t);
    t->step = idx;
    servo_test_step_t *s = cur(t);
    if (s->set_v > t->v_max + 0.001f) {
        finish(t, SERVO_TEST_AB_CAP, now_ms);
        return;
    }
    s->begun      = true;
    t->pend.set   = true;
    t->pend.set_v = s->set_v;
    t->pend.set_i = t->cfg.i_limit;
    if (!t->on_seen) {
        t->pend.on = true;
    }
    command(t, t->cfg.center_us, now_ms);
    t->hold_known[0] = false;
    t->hold_known[1] = false;
    t->moves_done    = 0u;
    t->placed        = 0u;
    t->phase    = SERVO_TEST_PH_SET;
    t->phase_ms = now_ms;
}

/**
 * @brief A move to end @p end: counted or not, measured against that end's
 *        holding level, or the idle current while it is not known.
 *
 * @param t       Run state.
 * @param end     0 for the low end, 1 for the high end.
 * @param counted true when the move counts.
 * @param now_ms  Time of the command, ms.
 */
static void begin_move(servo_test_t *t, uint8_t end, bool counted,
                       uint32_t now_ms)
{
    const servo_test_step_t *s = cur(t);
    const float idle = mean_of(&s->idle);
    const float to   = t->hold_known[end] ? t->hold_ref[end] : idle;
    /* Where it starts from: the end it holds, or the center's idle. */
    const uint8_t from = (uint8_t)(end ^ 1u);
    float start = idle;
    if (t->phase == SERVO_TEST_PH_HOLD && t->hold_known[from]) {
        start = t->hold_ref[from];
    }
    enc_close(t);
    t->end     = end;
    t->counted = counted;
    /* The supply's readings one by one: the settled rule over two in a
     * row, and no filter. */
    const servo_move_cfg_t mc = {
        .cmd_t    = now_ms,
        .window_t = servo_test_travel_window_ms(t),
        .rise_a   = start,
        .ref_a    = to,
        .move_a   = s->move_a,
        .band_a   = SERVO_TEST_BAND_A,
        .settle_n = 2u,
        .filter_n = 1u,
    };
    servo_move_begin(&t->move, &mc);
    t->move_peak_now = 0.0f;
    command(t, end ? t->cfg.end_hi_us : t->cfg.end_lo_us, now_ms);
    enc_open(t, end, counted, now_ms);
    t->phase = SERVO_TEST_PH_MOVE;
}

/**
 * @brief Begin holding at an end.
 *
 * @param t       Run state.
 * @param from_ms Start of the hold, ms.
 */
static void begin_hold(servo_test_t *t, uint32_t from_ms)
{
    t->phase        = SERVO_TEST_PH_HOLD;
    t->hold_from_ms = from_ms;
    memset(&t->hold_now, 0, sizeof(t->hold_now));
}

/**
 * @brief The move is over: arrived at @p at_ms, or timed out.
 *
 * @param t       Run state.
 * @param arrived true when the move arrived.
 * @param at_ms   Time the move ended, ms.
 */
static void end_move(servo_test_t *t, bool arrived, uint32_t at_ms)
{
    servo_test_step_t *s = cur(t);
    const bool rose = servo_move_moved(&t->move);
    if (rose) {
        s->moved = true;
    }
    if (t->counted) {
        ++s->moves;
        if (!rose) {
            /* Unseen: whether it moved, the current cannot say. */
            ++s->no_rise;
        }
        if (arrived) {
            const uint32_t ms = at_ms - t->cmd_ms;
            s->travel_sum_ms += ms;
            ++s->travels;
            if (ms > s->travel_max_ms) {
                s->travel_max_ms = ms;
            }
            t->travel_now_ms = (ms > 0u) ? ms : 1u;
            s->move.sum += t->move.sum;
            s->move.n   += t->move.n;
            /* On the INA3221 the peak is a window's 1ms sample, not the
             * highest window mean. */
            const float peak = on_windows(t) ? t->move_peak_now
                                             : t->move.peak;
            if (fabsf(peak) > fabsf(s->move_peak_a)) {
                s->move_peak_a = peak;
            }
        } else if (rose) {
            ++s->timeouts;
        }
        ++t->moves_done;
    } else {
        ++t->placed;
    }
    begin_hold(t, at_ms);
}

/**
 * @brief Length of the hold at an end, ms.
 *
 * @param t Run state.
 * @return hold time, ms: DWELL or SERVO_TEST_HOLD_MIN_MS, whichever is longer.
 */
static uint32_t hold_ms(const servo_test_t *t)
{
    return (t->cfg.dwell_ms > SERVO_TEST_HOLD_MIN_MS) ? t->cfg.dwell_ms
                                                     : SERVO_TEST_HOLD_MIN_MS;
}

/**
 * @brief Append the brown-out step at @p v and begin it.
 *
 * @param t      Run state.
 * @param v      Set voltage of the step, V.
 * @param now_ms Time of the start, ms.
 */
static void begin_brownout(servo_test_t *t, float v, uint32_t now_ms)
{
    if (t->step_count >= SERVO_TEST_STEP_SLOTS) {
        finish(t, SERVO_TEST_AB_NONE, now_ms);
        return;
    }
    servo_test_step_t *s = &t->steps[t->step_count];
    memset(s, 0, sizeof(*s));
    s->set_v    = v;
    s->brownout = true;
    ++t->step_count;
    begin_step(t, (uint8_t)(t->step_count - 1u), now_ms);
}

/**
 * @brief End the step: begin the next one, or finish the run.
 *
 * @param t      Run state.
 * @param now_ms Time of the end, ms.
 */
static void end_step(servo_test_t *t, uint32_t now_ms)
{
    servo_test_step_t *s = cur(t);
    s->done = true;
    if (!s->brownout) {
        /* The next characterisation step, or the brown-out walk. */
        if ((unsigned)t->step + 1u < t->cfg.step_count) {
            begin_step(t, (uint8_t)(t->step + 1u), now_ms);
        } else if (t->cfg.brownout && t->bo_start_v >= t->floor_v - 0.001f) {
            begin_brownout(t, t->bo_start_v, now_ms);
        } else {
            finish(t, SERVO_TEST_AB_NONE, now_ms);
        }
        return;
    }
    /* Down a step while it still moves; done at the first that shows no
     * movement, or at the floor.  A floor off the step's grid -- a supply
     * whose lowest set point is 3.3V, LOWEST VOLTAGE 3.1V in 0.2V steps --
     * is the last step itself.  The k-th voltage is counted from the start,
     * so 30 steps of 0.1V add up no rounding. */
    const unsigned k = (unsigned)t->step_count - (unsigned)t->cfg.step_count;
    const float next = servo_test_brownout_v(t->bo_start_v, t->floor_v,
                                             t->bo_step_v, k);
    if (!s->moved || next < 0.0f) {
        finish(t, SERVO_TEST_AB_NONE, now_ms);
        return;
    }
    begin_brownout(t, next, now_ms);
}

/**
 * @brief The hold at an end is over: its level, and the next move or the step's
 *        end.
 *
 * @param t      Run state.
 * @param now_ms Time of the end, ms.
 */
static void end_hold(servo_test_t *t, uint32_t now_ms)
{
    if (t->hold_now.n > 0u) {
        t->hold_ref[t->end]   = mean_of(&t->hold_now);
        t->hold_known[t->end] = true;
    }
    const servo_test_step_t *s = cur(t);
    if (s->brownout) {
        if (t->moves_done >= SERVO_TEST_BROWNOUT_MOVES) {
            end_step(t, now_ms);
        } else {
            begin_move(t, (uint8_t)(t->end ^ 1u), true, now_ms);
        }
        return;
    }
    /* Both ends placed first, uncounted, so each end's holding level is
     * known before a counted move falls back to it. */
    if (t->placed < 2u) {
        begin_move(t, 1u, false, now_ms);
        return;
    }
    if (t->moves_done == 0u) {
        t->moves_from_ms = now_ms;   /* the counted moves start here */
    }
    bool more = t->moves_done < SERVO_TEST_MOVES_MAX;
    if (t->cfg.by_moves) {
        more = more && t->moves_done < t->cfg.moves;
    } else {
        more = more && (now_ms - t->moves_from_ms)
                           < (uint32_t)t->cfg.time_s * 1000u;
    }
    if (more) {
        begin_move(t, (uint8_t)(t->end ^ 1u), true, now_ms);
    } else {
        end_step(t, now_ms);
    }
}

servo_test_start_t servo_test_start(servo_test_t *t,
                                    const servo_test_cfg_t *cfg,
                                    uint32_t now_ms,
                                    const servo_test_reading_t *last,
                                    float v_min, float v_max)
{
    if (t == NULL || cfg == NULL) {
        return SERVO_TEST_START_NO_STEPS;
    }
    if (cfg->step_count == 0u && !cfg->brownout) {
        return SERVO_TEST_START_NO_STEPS;
    }
    if (cfg->step_count > SERVO_TEST_STEPS_MAX) {
        return SERVO_TEST_START_NO_STEPS;
    }
    for (unsigned k = 0; k < cfg->step_count; ++k) {
        if (cfg->steps_v[k] > v_max + 0.001f
            || cfg->steps_v[k] < v_min - 0.001f) {
            return SERVO_TEST_START_ABOVE_CAP;
        }
    }
    if (last == NULL || !last->online) {
        return SERVO_TEST_START_NO_SUPPLY;
    }
    if (!(cfg->end_lo_us < cfg->center_us && cfg->center_us < cfg->end_hi_us)) {
        return SERVO_TEST_START_BAD_ENDS;
    }

    servo_test_init(t);
    t->cfg      = *cfg;
    t->cfg.dut[sizeof(t->cfg.dut) - 1u]           = '\0';
    t->cfg.type[sizeof(t->cfg.type) - 1u]         = '\0';
    t->cfg.danger[sizeof(t->cfg.danger) - 1u]     = '\0';
    t->cfg.firmware[sizeof(t->cfg.firmware) - 1u] = '\0';
    t->cfg.meter.name[sizeof(t->cfg.meter.name) - 1u] = '\0';
    t->cfg.enc_source[sizeof(t->cfg.enc_source) - 1u] = '\0';
    t->state    = SERVO_TEST_RUNNING;
    t->ended    = false;
    t->start_ms = now_ms;
    t->v_max    = v_max;
    servo_test_brownout_walk(cfg->bo_floor_v, cfg->bo_step_v, v_min, v_max,
                             &t->bo_start_v, &t->floor_v, &t->bo_step_v);
    /* The output already on is not switched on again, and is watched from
     * the start. */
    t->on_seen  = last->output;
    for (unsigned k = 0; k < cfg->step_count; ++k) {
        t->steps[k].set_v = cfg->steps_v[k];
    }
    t->step_count = cfg->step_count;

    put_line(t, SERVO_TEST_OUT_OPEN, "");
    put_line(t, SERVO_TEST_OUT_CSV, cfg->enc_on ? servo_test_csv_header_enc()
                                                : servo_test_csv_header());
    t->rows = 0u;           /* the header is not a reading */

    if (cfg->step_count > 0u) {
        begin_step(t, 0u, now_ms);
    } else if (t->bo_start_v >= t->floor_v - 0.001f) {
        begin_brownout(t, t->bo_start_v, now_ms);
    } else {
        finish(t, SERVO_TEST_AB_NONE, now_ms);
    }
    return SERVO_TEST_START_OK;
}

/**
 * @brief One reading of the run's meter: a reading of the supply, or a window.
 */
typedef struct {
    float    i;         /**< A, signed: the reading, a window's mean        */
    float    i_peak;    /**< the sample of the largest magnitude in it      */
    float v,                                /**< V: the reading                                 */
          v_min;                            /**< V: the lowest in it                            */
    uint32_t at;        /**< when the panel had it                          */
    uint32_t from;      /**< when it began: at, less the meter's span       */
} sample_t;

/**
 * @brief One row of the CSV, for a reading: the columns every run has, the
 *        encoder's two where it is on, and the meter's six in @p tail.
 *
 * @param t           Run state.
 * @param m           Reading.
 * @param mode        Supply mode, 0 off, 1 CV, 2 CC; other values print no
 *        mode.
 * @param position_us Measured pulse width, us; 0 for none.
 * @param tail        Columns after the meter word.
 */
static void log_row(servo_test_t *t, const sample_t *m, uint8_t mode,
                    uint16_t position_us, const char *tail)
{
    static const char *const k_mode[] = { "OFF", "CV", "CC" };
    const servo_test_step_t *s = cur(t);
    const uint32_t since = ((int32_t)(m->at - t->start_ms) > 0)
                               ? m->at - t->start_ms : 0u;
    char pos[8] = "";
    if (position_us != 0u) {
        snprintf(pos, sizeof(pos), "%u", (unsigned)position_us);
    }
    char travel[12] = "";
    if (t->travel_now_ms != 0u) {
        snprintf(travel, sizeof(travel), "%lu", (unsigned long)t->travel_now_ms);
        t->travel_now_ms = 0u;
    }
    char line[SERVO_TEST_LINE_MAX];
    snprintf(line, sizeof(line),
             "%lu.%03lu;%s;%u;%s;%u;%s;%.2f;%.3f;%.2f;%.3f;%.3f;%s;%s",
             (unsigned long)(since / 1000u), (unsigned long)(since % 1000u),
             servo_str(s->brownout ? SERVO_STR_TEST_BROWNOUT
                                   : SERVO_STR_TEST_STEP),
             (unsigned)t->step + 1u, servo_test_phase_name(t->phase),
             (unsigned)t->cmd_us, pos, (double)s->set_v, (double)m->v,
             (double)t->cfg.i_limit, (double)m->i, (double)(m->v * m->i),
             (mode < 3u) ? k_mode[mode] : "", travel);
    if (t->cfg.enc_on) {
        /* The angle, while it is a reading younger than the start angle may
         * be, and the settle once, on the row after it was found. */
        const size_t used = strlen(line);
        char angle[12] = "";
        float deg = 0.0f;
        if (servo_test_enc_at(t, m->at, &deg)) {
            snprintf(angle, sizeof(angle), "%.2f", (double)deg);
        }
        char settle[12] = "";
        /* On the first row taken at or after the reading that found it:
         * a row older than that reading waits for the next. */
        if (t->enc_travel_now_ms != 0u
            && (int32_t)(m->at - t->enc_travel_at_ms) >= 0) {
            snprintf(settle, sizeof(settle), "%lu",
                     (unsigned long)t->enc_travel_now_ms);
            t->enc_travel_now_ms = 0u;
        }
        char gap[12] = "";
        if (t->enc_gap_now_ms != 0u
            && (int32_t)(m->at - t->enc_gap_at_ms) >= 0) {
            snprintf(gap, sizeof(gap), "%lu",
                     (unsigned long)t->enc_gap_now_ms);
            t->enc_gap_now_ms = 0u;
        }
        snprintf(line + used, sizeof(line) - used, ";%s;%s;%s", angle, settle,
                 gap);
    }
    const size_t used = strlen(line);
    /* The run's description, info, on the first data row the outbox takes;
     * empty on every later one. */
    snprintf(line + used, sizeof(line) - used, ";%s;%s%s%s;%s",
             servo_test_meter_word(t->cfg.meter.kind), tail,
             t->cfg.enc_on ? ";" : "",
             t->cfg.enc_on ? servo_test_enc_source(&t->cfg) : "",
             t->rows == 0u ? t->cfg.info : "");
    put_line(t, SERVO_TEST_OUT_CSV, line);
}

/**
 * @brief A new reading of the meter, measured by the phase it falls in.
 *
 * @param t Run state.
 * @param m Reading of the meter.
 */
static void measure(servo_test_t *t, const sample_t *m)
{
    servo_test_step_t *s = cur(t);
    const float i = m->i;
    const uint32_t at = m->at;

    if (t->phase != SERVO_TEST_PH_SET && t->phase != SERVO_TEST_PH_SETTLE) {
        if (s->v.n == 0u || m->v_min < s->v_min) {
            s->v_min = m->v_min;
        }
        mean_add(&s->v, m->v);
        if (fabsf(m->i_peak) > fabsf(s->peak_a)) {
            s->peak_a = m->i_peak;
        }
        if (!s->brownout && fabsf(i) > fabsf(t->stall_peak_a)) {
            t->stall_peak_a = i;
        }
    }
    /* Stall threshold, wherever the run is: counted on a characterisation step,
     * and ending the run once it lasts.  The time counts from the start of
     * the first reading above it, so a window counts its 50ms. */
    if (servo_test_over_a(i, t->cfg.stall_a)) {
        if (!s->brownout && t->phase != SERVO_TEST_PH_SET
            && t->phase != SERVO_TEST_PH_SETTLE) {
            t->stalled = true;
        }
        if (!t->stalling) {
            t->stalling       = true;
            t->stall_since_ms = m->from;
        }
        if (at - t->stall_since_ms >= SERVO_TEST_STALL_ABORT_MS) {
            finish(t, SERVO_TEST_AB_STALL, at);
            return;
        }
    } else {
        t->stalling = false;
    }

    switch (t->phase) {
    case SERVO_TEST_PH_IDLE:
        /* A window that began before the phase is not in it. */
        if ((int32_t)(m->from - t->phase_ms) >= 0) {
            mean_add(&s->idle, i);
            s->idle_sq += i * i;
        }
        break;
    case SERVO_TEST_PH_MOVE:
        /* Movement and arrival by servo_move's rules; a reading taken
         * before the command is not the move.  The window open at the
         * command is. */
        if ((int32_t)(at - t->cmd_ms) >= 0
            && fabsf(m->i_peak) > fabsf(t->move_peak_now)) {
            t->move_peak_now = m->i_peak;
        }
        servo_move_sample(&t->move, at, i, SERVO_MOVE_CLIP_NONE);
        if (servo_move_arrived(&t->move)) {
            end_move(t, true, t->move.end_t);
        }
        break;
    case SERVO_TEST_PH_HOLD: {
        /* A reading after the one that showed the arrival; a window that
         * began at or after it. */
        const bool in = on_windows(t)
                            ? (int32_t)(m->from - t->hold_from_ms) >= 0
                            : (int32_t)(at - t->hold_from_ms) > 0;
        if (in) {
            mean_add(&t->hold_now, i);
            mean_add(&s->hold[t->end], i);
        }
        break;
    }
    default:
        break;
    }
}

/**
 * @brief A reading count that moved from @p was to @p now: what the meter took
 *        since, and what of it never reached the run.
 *
 * @param t   Run state.
 * @param was Count before.
 * @param now Count now.
 */
static void count_step(servo_test_t *t, uint16_t was, uint16_t now)
{
    const uint16_t step = (uint16_t)(now - was);
    /* A step of half the range or more is the count starting again after an
     * IOmcu restart, not readings taken: counted as one. */
    const bool restarted = step >= 0x8000u;
    t->module_samples += restarted ? 1u : step;
    /* Readings the meter took between two the test saw: not measured, and
     * counted for the report.  A move between them is timed from the next
     * one that arrives, so the interval the report states is the measured
     * one, skips included. */
    if (!restarted && step > 1u) {
        t->skipped += (uint32_t)step - 1u;
    }
}

void servo_test_reading(servo_test_t *t, const servo_test_reading_t *r,
                        uint16_t position_us)
{
    if (!servo_test_running(t) || r == NULL) {
        return;
    }
    /* The supply's state, on every sample and on either meter. */
    if (!r->online) {
        finish(t, SERVO_TEST_AB_SUPPLY_LOST, r->taken_ms);
        return;
    }
    if (t->on_seen && !r->output) {
        finish(t, (r->trip != 0u) ? SERVO_TEST_AB_TRIPPED
                                  : SERVO_TEST_AB_SUPPLY_OFF, r->taken_ms);
        return;
    }
    if (r->output) {
        t->on_seen = true;
    }
    /* A new reading only once: the sample count moved, and both values
     * arrived. */
    if (!r->ok || (t->sup_have && r->samples == t->sup_samples)) {
        return;
    }
    const bool     had = t->sup_have;
    const uint16_t was = t->sup_samples;
    t->sup_have    = true;
    t->sup_samples = r->samples;
    t->sup_ms      = r->taken_ms;
    t->sup_mode    = r->mode;

    /* The set point read back ends SET, whichever meter measures. */
    if (t->phase == SERVO_TEST_PH_SET && t->on_seen
        && fabsf(r->set_v - cur(t)->set_v) <= SERVO_TEST_SET_TOL_V) {
        t->phase    = SERVO_TEST_PH_SETTLE;
        t->phase_ms = r->taken_ms;
    }

    if (!on_windows(t)) {
        if (had) {
            count_step(t, was, r->samples);
        } else {
            t->first_ms = r->taken_ms;
        }
        t->have_reading = true;
        t->samples      = r->samples;
        t->last_ms      = r->taken_ms;
        ++t->readings;

        const sample_t m = { r->i, r->i, r->v, r->v, r->taken_ms,
                             r->taken_ms };
        measure(t, &m);
        log_row(t, &m, r->mode, position_us, ";;;;");
        if (!servo_test_running(t)) {
            return;
        }
    }

    /* Constant current: the supply holds its limit, and the voltage the
     * step names is not at the servo.  Counted, and ending the run once it
     * lasts, whatever Stall threshold is. */
    if (r->mode == 2u) {
        ++t->cc_readings;
        if (!t->cc_on) {
            t->cc_on       = true;
            t->cc_since_ms = r->taken_ms;
        }
        const uint32_t held = r->taken_ms - t->cc_since_ms;
        if (held > t->cc_longest_ms) {
            t->cc_longest_ms = held;
        }
        if (held >= SERVO_TEST_CC_ABORT_MS) {
            finish(t, SERVO_TEST_AB_CC, r->taken_ms);
        }
    } else {
        t->cc_on = false;
    }
}

void servo_test_window(servo_test_t *t, const servo_test_win_t *w,
                       uint16_t position_us)
{
    if (!servo_test_running(t) || w == NULL || !on_windows(t)) {
        return;
    }
    /* A window only once, and only one that holds both quantities. */
    if (!w->current || !w->voltage
        || (t->have_reading && w->number == t->samples)) {
        return;
    }
    if (t->have_reading) {
        count_step(t, t->samples, w->number);
    } else {
        t->first_ms = w->taken_ms;
    }
    t->have_reading = true;
    t->samples      = w->number;
    t->last_ms      = w->taken_ms;
    ++t->readings;
    if (w->clipped != 0u) {
        ++t->clipped;
    }

    /* The sample of the largest magnitude, with its sign. */
    const int peak_ma = (abs((int)w->min_ma) > abs((int)w->max_ma))
                            ? (int)w->min_ma : (int)w->max_ma;
    const sample_t m = {
        (float)w->mean_ma / 1000.0f, (float)peak_ma / 1000.0f,
        (float)w->mean_mv / 1000.0f, (float)w->min_mv / 1000.0f,
        w->taken_ms, w->taken_ms - SERVO_TEST_WIN_MS,
    };
    measure(t, &m);
    char tail[64];
    snprintf(tail, sizeof(tail), "%u;%.3f;%.3f;%.3f;%u", (unsigned)w->number,
             (double)w->max_ma / 1000.0, (double)w->min_ma / 1000.0,
             (double)w->min_mv / 1000.0, (unsigned)w->clipped);
    /* The supply's mode as its last reading had it; none before one. */
    log_row(t, &m, t->sup_have ? t->sup_mode : (uint8_t)0xFFu, position_us,
            tail);
}

/**
 * @brief The part not answering, judged by servo_gap.h's rule: a reading not
 *        valid without no_magnet opens a gap, one from a part that answers --
 *        an angle, or no magnet -- closes it.  Only while a run with the
 *        encoder in use runs.
 *
 * A gap that ends the run ends it at @p e's time, as an error; the reading
 * is then kept as one after the run's end is.
 *
 * @param t Run state, running or not.
 * @param e Encoder reading.
 */
static void enc_gap_judge(servo_test_t *t, const servo_test_enc_t *e)
{
    if (!servo_test_running(t) || !t->cfg.enc_on) {
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_NONE;
    if (!e->valid && !e->no_magnet) {
        if (servo_gap_lost(&t->enc_gap, e->taken_ms) == SERVO_GAP_TOO_SOON) {
            why = servo_test_source_abort(t->cfg.enc_imu, t->cfg.enc_node,
                                          true);
        }
    } else if (t->enc_gap.open) {
        const servo_gap_verdict_t v = servo_gap_back(&t->enc_gap, e->taken_ms);
        if (v == SERVO_GAP_TOO_LONG) {
            why = servo_test_source_abort(t->cfg.enc_imu, t->cfg.enc_node,
                                          false);
        } else {
            /* Its length on the first row at or after the reading that
             * ended it. */
            const uint32_t ms = (uint32_t)(e->taken_ms - t->enc_gap.from_ms);
            t->enc_gap_now_ms = ((int32_t)ms > 0) ? ms : 1u;
            t->enc_gap_at_ms  = e->taken_ms;
        }
    }
    if (why != SERVO_TEST_AB_NONE) {
        finish(t, why, e->taken_ms);
    }
}

bool servo_test_enc_at(const servo_test_t *t, uint32_t at_ms, float *deg)
{
    uint16_t raw = 0u;
    if (!enc_raw_at(t, at_ms, &raw)) {
        return false;
    }
    *deg = enc_dir_deg(t, raw);
    return true;
}

void servo_test_encoder(servo_test_t *t, const servo_test_enc_t *e)
{
    if (t == NULL || e == NULL) {
        return;
    }
    enc_gap_judge(t, e);
    if (!e->valid || e->gap) {
        /* The angle is not known across a gap: nor is the move open over
         * it, unless it had settled before.  A reading that follows lost
         * ones ends the validity as one that is not valid does, and is
         * kept after it. */
        t->enc_hist_n    = 0u;
        t->enc_hist_next = 0u;
        if (t->enc_open && !t->enc_settled) {
            t->enc_ok = false;
        }
        if (!e->valid) {
            if (e->no_magnet && servo_test_running(t) && t->cfg.enc_on) {
                ++t->enc_no_magnet;
            }
            return;
        }
    }
    t->enc_hist[t->enc_hist_next].ms  = e->taken_ms;
    t->enc_hist[t->enc_hist_next].raw = e->raw;
    t->enc_hist_next = (uint8_t)((t->enc_hist_next + 1u) % SERVO_TEST_ENC_HIST);
    if (t->enc_hist_n < SERVO_TEST_ENC_HIST) {
        ++t->enc_hist_n;
    }
    if (!servo_test_running(t) || !t->cfg.enc_on) {
        return;
    }
    ++t->enc_reads;
    if (e->weak) {
        ++t->enc_weak;
    }
    if (e->strong) {
        ++t->enc_strong;
    }
    /* A reading taken before the command is not the move. */
    if (!t->enc_open || !t->enc_ok
        || (int32_t)(e->taken_ms - t->enc_cmd_ms) < 0) {
        return;
    }
    t->enc_last_raw = e->raw;
    /* How far from the start, on the circle: 2 counts across the half
     * turn from the center are 0.18 degrees, not 359.8. */
    if (!t->enc_moved
        && fabsf(servo_test_enc_deg(e->raw, t->enc_start_raw))
               > SERVO_TEST_ENC_MOVED_DEG) {
        t->enc_moved = true;
    }
    if (t->enc_moved && !t->enc_settled
        && e->still_ms >= SERVO_TEST_ENC_HOLD_MS) {
        /* When the stillness began, on the panel's clock; it must have
         * begun after the command, or it is the stillness before it. */
        const int32_t began =
            (int32_t)(e->taken_ms - e->still_ms - t->enc_cmd_ms);
        if (began >= 0) {
            t->enc_settled   = true;
            t->enc_travel_ms = (uint32_t)began;
            t->enc_travel_now_ms = (began > 0) ? (uint32_t)began : 1u;
            t->enc_travel_at_ms  = e->taken_ms;
        }
    }
}

void servo_test_step(servo_test_t *t, uint32_t now_ms,
                     const servo_test_in_t *in, servo_test_do_t *out)
{
    if (t == NULL) {
        return;
    }
    if (servo_test_running(t) && in != NULL) {
        t->v_max = in->v_max;
        if (!in->armed) {
            finish(t, SERVO_TEST_AB_DISARMED, now_ms);
        }
    }
    if (servo_test_running(t)) {
        const uint32_t heard = t->sup_have ? t->sup_ms : t->start_ms;
        if ((int32_t)(now_ms - heard) > (int32_t)SERVO_TEST_STALE_MS) {
            finish(t, SERVO_TEST_AB_STALE, now_ms);
        }
    }
    if (servo_test_running(t) && on_windows(t)) {
        /* The meter's own silence: at SERVO_TEST_WIN_STALE_MS without a
         * window, not after it. */
        const uint32_t heard = t->have_reading ? t->last_ms : t->start_ms;
        if ((int32_t)(now_ms - heard) >= (int32_t)SERVO_TEST_WIN_STALE_MS) {
            finish(t, SERVO_TEST_AB_WIN_STALE, now_ms);
        }
    }
    if (servo_test_running(t) && t->cfg.enc_on
        && servo_gap_check(&t->enc_gap, now_ms) == SERVO_GAP_TOO_LONG) {
        /* The encoder's silence: 1ms past SERVO_GAP_MAX_MS,
         * after the meter's, which names the meter in a pass that finds
         * both. */
        finish(t,
               servo_test_source_abort(t->cfg.enc_imu, t->cfg.enc_node,
                                       false),
               now_ms);
    }
    if (servo_test_running(t)) {
        const uint32_t in_phase = now_ms - t->phase_ms;
        switch (t->phase) {
        case SERVO_TEST_PH_SET:
            if (in_phase > SERVO_TEST_SET_TIMEOUT_MS) {
                finish(t, t->on_seen ? SERVO_TEST_AB_SET_NOT_TAKEN
                                     : SERVO_TEST_AB_NOT_ON, now_ms);
            }
            break;
        case SERVO_TEST_PH_SETTLE:
            if ((int32_t)(now_ms - t->phase_ms) >= (int32_t)t->cfg.settle_ms) {
                t->phase    = SERVO_TEST_PH_IDLE;
                t->phase_ms = now_ms;
            }
            break;
        case SERVO_TEST_PH_IDLE:
            if (in_phase >= SERVO_TEST_IDLE_MS) {
                if (cur(t)->idle.n == 0u) {
                    /* No reading in all of IDLE.  On the INA3221 the run
                     * has ended before this, 200ms after its last
                     * window. */
                    finish(t, SERVO_TEST_AB_STALE, now_ms);
                    break;
                }
                set_threshold(cur(t));
                if (cur(t)->brownout) {
                    /* From the center to the high end, then back. */
                    begin_move(t, 1u, true, now_ms);
                } else {
                    /* To the low end, not counted: the counted moves go
                     * end to end. */
                    begin_move(t, 0u, false, now_ms);
                }
            }
            break;
        case SERVO_TEST_PH_MOVE:
            servo_move_tick(&t->move, now_ms);
            if (servo_move_over(&t->move)) {
                end_move(t, false, now_ms);
            }
            break;
        case SERVO_TEST_PH_HOLD:
            if ((int32_t)(now_ms - t->hold_from_ms) >= (int32_t)hold_ms(t)) {
                end_hold(t, now_ms);
            }
            break;
        default:
            break;
        }
    }
    if (out != NULL) {
        *out = t->pend;
    }
    memset(&t->pend, 0, sizeof(t->pend));
}

/* ----------------------------------------------------------- the results */

unsigned servo_test_late_moves(const servo_test_t *t)
{
    unsigned late = 0u;
    for (unsigned k = 0; t != NULL && k < t->step_count; ++k) {
        if (!t->steps[k].brownout) {
            late += t->steps[k].timeouts;
        }
    }
    return late;
}

servo_test_fail_t servo_test_fail(const servo_test_t *t)
{
    if (t == NULL || t->why != SERVO_TEST_AB_NONE) {
        return SERVO_TEST_FAIL_NONE;
    }
    float a;
    uint32_t ms;
    if (t->stalled) {
        return SERVO_TEST_FAIL_STALL;
    }
    if (t->cfg.hold_max_a > 0.0f && servo_test_max_hold(t, &a)
        && servo_test_over_a(a, t->cfg.hold_max_a)) {
        return SERVO_TEST_FAIL_HOLD;
    }
    if (t->cfg.idle_max_a > 0.0f && servo_test_max_idle(t, &a)
        && servo_test_over_a(a, t->cfg.idle_max_a)) {
        return SERVO_TEST_FAIL_IDLE;
    }
    /* A meter whose travel times are an upper bound cannot fail one. */
    if (t->cfg.travel_max_ms > 0u && !t->cfg.meter.upper_bound
        && servo_test_max_travel(t, &ms) && ms > t->cfg.travel_max_ms) {
        return SERVO_TEST_FAIL_TRAVEL;
    }
    /* A move that started and never came back to its holding level. */
    return servo_test_late_moves(t) > 0u ? SERVO_TEST_FAIL_LATE
                                         : SERVO_TEST_FAIL_NONE;
}

servo_test_verdict_t servo_test_verdict(const servo_test_t *t)
{
    if (t == NULL || t->why != SERVO_TEST_AB_NONE) {
        return SERVO_TEST_ABORTED;
    }
    if (servo_test_fail(t) != SERVO_TEST_FAIL_NONE) {
        return SERVO_TEST_FAIL;
    }
    bool unseen = false;
    bool walked = false;
    for (unsigned k = 0; k < t->step_count; ++k) {
        const servo_test_step_t *s = &t->steps[k];
        if (s->brownout) {
            /* A walk that saw no movement at its first voltage measured
             * nothing: the servo may move there under the threshold. */
            if (s->done && !walked) {
                walked = true;
                unseen = unseen || !s->moved;
            }
            continue;
        }
        if (s->no_rise > 0u) {
            unseen = true;
        }
    }
    return unseen ? SERVO_TEST_NOT_MEASURABLE : SERVO_TEST_PASS;
}

unsigned servo_test_steps_planned(const servo_test_t *t)
{
    if (t == NULL) {
        return 0u;
    }
    return (unsigned)t->cfg.step_count + (t->cfg.brownout ? 1u : 0u);
}

unsigned servo_test_step_now(const servo_test_t *t)
{
    if (t == NULL || t->step_count == 0u) {
        return 0u;
    }
    if (t->steps[t->step].brownout) {
        return (unsigned)t->cfg.step_count + 1u;
    }
    return (unsigned)t->step + 1u;
}

bool servo_test_max_idle(const servo_test_t *t, float *a)
{
    bool any = false;
    float best = 0.0f;
    for (unsigned k = 0; t != NULL && k < t->step_count; ++k) {
        const servo_test_step_t *s = &t->steps[k];
        if (!s->brownout && s->idle.n > 0u) {
            const float v = mean_of(&s->idle);
            if (!any || fabsf(v) > fabsf(best)) {
                best = v;
            }
            any = true;
        }
    }
    if (a != NULL) {
        *a = best;
    }
    return any;
}

bool servo_test_max_hold(const servo_test_t *t, float *a)
{
    bool any = false;
    float best = 0.0f;
    for (unsigned k = 0; t != NULL && k < t->step_count; ++k) {
        const servo_test_step_t *s = &t->steps[k];
        for (unsigned e = 0; e < 2u && !s->brownout; ++e) {
            if (s->hold[e].n > 0u) {
                const float v = mean_of(&s->hold[e]);
                if (!any || fabsf(v) > fabsf(best)) {
                    best = v;
                }
                any = true;
            }
        }
    }
    if (a != NULL) {
        *a = best;
    }
    return any;
}

bool servo_test_max_travel(const servo_test_t *t, uint32_t *ms)
{
    bool any = false;
    uint32_t best = 0u;
    for (unsigned k = 0; t != NULL && k < t->step_count; ++k) {
        const servo_test_step_t *s = &t->steps[k];
        if (!s->brownout && s->travels > 0u) {
            if (s->travel_max_ms > best) {
                best = s->travel_max_ms;
            }
            any = true;
        }
    }
    if (ms != NULL) {
        *ms = best;
    }
    return any;
}

bool servo_test_brownout(const servo_test_t *t, float *moved_v, bool *stopped)
{
    bool any = false;
    float lowest = 0.0f;
    bool none = false;
    for (unsigned k = 0; t != NULL && k < t->step_count; ++k) {
        const servo_test_step_t *s = &t->steps[k];
        if (!s->brownout || !s->done) {
            continue;
        }
        if (s->moved) {
            if (!any || s->set_v < lowest) {
                lowest = s->set_v;
            }
            any = true;
        } else {
            none = true;
        }
    }
    if (moved_v != NULL) {
        *moved_v = lowest;
    }
    if (stopped != NULL) {
        *stopped = none;
    }
    return any;
}

bool servo_test_negative_at_rest(const servo_test_t *t)
{
    for (unsigned k = 0; t != NULL && k < t->step_count; ++k) {
        const servo_test_step_t *s = &t->steps[k];
        /* In whole mA, as the limits are compared. */
        if (s->idle.n > 0u
            && whole_ma(mean_of(&s->idle)) < -whole_ma(SERVO_TEST_NEG_IDLE_A)) {
            return true;
        }
    }
    return false;
}

bool servo_test_rates(const servo_test_t *t, float *per_s,
                      float *module_per_s, uint32_t *interval_ms)
{
    if (t == NULL || t->readings < 2u || t->last_ms == t->first_ms) {
        return false;
    }
    const uint32_t span = t->last_ms - t->first_ms;
    const float s = (float)span / 1000.0f;
    if (per_s != NULL) {
        *per_s = (float)(t->readings - 1u) / s;
    }
    if (module_per_s != NULL) {
        *module_per_s = (float)t->module_samples / s;
    }
    if (interval_ms != NULL) {
        const uint32_t gaps = t->readings - 1u;
        *interval_ms = (span + gaps / 2u) / gaps;
    }
    return true;
}
