/**
 * @file
 * @brief The end of a run as servo_run_result() gives it: the verdict, the
 *        reason with its number, what the run measured and its files.
 *
 * Each engine names its ends in its own terms (servo_test_abort_t,
 * servo_limrun_why_t, servo_rauto_why_t, snt_end_t, the start's step); the
 * functions here turn every one of them into a servo_run_code_t, whose
 * numbers stay.  A code under SERVO_RUN_C_FAULTS is a person's end: the
 * verdict then is STOPPED and not ABORTED.
 *
 * The panel's STOP reaches the screen as an event that a dead touch or the
 * far end raises as well: it counts as pressed only where the panel says so
 * (servo_screen_stop_pressed()).
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "servo_limrun.h"
#include "servo_node_target.h"
#include "srvn_screen.h"
#include "srvn_test_run.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/* --------------------------------------------------------------- the codes */

servo_run_code_t svs_code_abort(servo_test_abort_t why, bool by_person)
{
    static const uint16_t k_code[SERVO_TEST_AB_COUNT] = {
        [SERVO_TEST_AB_DISARMED]      = SERVO_RUN_C_DISARMED,
        [SERVO_TEST_AB_LINK]          = SERVO_RUN_C_LINK,
        [SERVO_TEST_AB_LEFT]          = SERVO_RUN_C_LEFT,
        [SERVO_TEST_AB_OPERATOR]      = SERVO_RUN_C_STOP,
        [SERVO_TEST_AB_SETTINGS]      = SERVO_RUN_C_SETTINGS,
        [SERVO_TEST_AB_TOUCH]         = SERVO_RUN_C_TOUCH,
        [SERVO_TEST_AB_SUPPLY_LOST]   = SERVO_RUN_C_SUPPLY_LOST,
        [SERVO_TEST_AB_TRIPPED]       = SERVO_RUN_C_SUPPLY_TRIP,
        [SERVO_TEST_AB_SUPPLY_OFF]    = SERVO_RUN_C_SUPPLY_OFF,
        [SERVO_TEST_AB_STALE]         = SERVO_RUN_C_SUPPLY_STALE,
        [SERVO_TEST_AB_NOT_ON]        = SERVO_RUN_C_SUPPLY_NOT_ON,
        [SERVO_TEST_AB_SET_NOT_TAKEN] = SERVO_RUN_C_SUPPLY_SET,
        [SERVO_TEST_AB_CAP]           = SERVO_RUN_C_SUPPLY_CAP,
        [SERVO_TEST_AB_STALL]         = SERVO_RUN_C_STALL,
        [SERVO_TEST_AB_CC]            = SERVO_RUN_C_SUPPLY_CC,
        [SERVO_TEST_AB_WIN_STALE]     = SERVO_RUN_C_METER_STALE,
        [SERVO_TEST_AB_INA_RESET]     = SERVO_RUN_C_METER_RESET,
        [SERVO_TEST_AB_INA_SILENT]    = SERVO_RUN_C_METER_SILENT,
        [SERVO_TEST_AB_INA_NO_WINDOW] = SERVO_RUN_C_METER_EMPTY,
        [SERVO_TEST_AB_INA_SETUP]     = SERVO_RUN_C_METER_SETUP,
        [SERVO_TEST_AB_INA_METER]     = SERVO_RUN_C_METER_OTHER,
        [SERVO_TEST_AB_ENC_SILENT]    = SERVO_RUN_C_AS5600_SILENT,
        [SERVO_TEST_AB_ENC_GAPS]      = SERVO_RUN_C_AS5600_GAPS,
        [SERVO_TEST_AB_IMU_SILENT]    = SERVO_RUN_C_IMU_SILENT,
        [SERVO_TEST_AB_IMU_GAPS]      = SERVO_RUN_C_IMU_GAPS,
        [SERVO_TEST_AB_NODE_SILENT]   = SERVO_RUN_C_ANGLE_SILENT,
        [SERVO_TEST_AB_NODE_GAPS]     = SERVO_RUN_C_ANGLE_GAPS,
        [SERVO_TEST_AB_SNODE_LOST]    = SERVO_RUN_C_NODE_LOST,
        [SERVO_TEST_AB_SNODE_LATE]    = SERVO_RUN_C_NODE_LATE,
        [SERVO_TEST_AB_SNODE_LEFT]    = SERVO_RUN_C_NODE_LEFT,
        [SERVO_TEST_AB_SNODE_STALL]   = SERVO_RUN_C_NODE_STALL,
        [SERVO_TEST_AB_SNODE_SESSION] = SERVO_RUN_C_NODE_SESSION,
        [SERVO_TEST_AB_SNODE_RANGE]   = SERVO_RUN_C_NODE_RANGE,
        [SERVO_TEST_AB_DECLINED]      = SERVO_RUN_C_DECLINED,
        [SERVO_TEST_AB_NO_ANSWER]     = SERVO_RUN_C_NO_ANSWER,
        [SERVO_TEST_AB_SNODE_SAFE]    = SERVO_RUN_C_NODE_SAFE,
        [SERVO_TEST_AB_SNODE_ERROR]   = SERVO_RUN_C_NODE_ERROR,
        [SERVO_TEST_AB_FAULT]         = SERVO_RUN_C_FAULT,
        [SERVO_TEST_AB_SNODE_STOP]    = SERVO_RUN_C_NODE_STOP,
    };
    if (why >= SERVO_TEST_AB_ERROR && why < SERVO_TEST_AB_COUNT) {
        return SERVO_RUN_C_BENCH_STOP;      /* the text names its site */
    }
    if (why == SERVO_TEST_AB_STOP) {
        return by_person ? SERVO_RUN_C_STOP : SERVO_RUN_C_BENCH_STOP;
    }
    return (unsigned)why < (unsigned)SERVO_TEST_AB_COUNT
               ? (servo_run_code_t)k_code[why] : SERVO_RUN_C_NONE;
}

servo_run_code_t svs_code_limit(servo_limrun_why_t why,
                                servo_test_abort_t test, bool by_person)
{
    static const uint16_t k_code[SERVO_LIMRUN_WHY_COUNT] = {
        [SERVO_LIMRUN_WHY_HARD]           = SERVO_RUN_C_CURRENT,
        [SERVO_LIMRUN_WHY_CLIPPED]        = SERVO_RUN_C_CLIPPED,
        [SERVO_LIMRUN_WHY_STALL]          = SERVO_RUN_C_STALL,
        [SERVO_LIMRUN_WHY_SEARCH_LONG]    = SERVO_RUN_C_SEARCH_LONG,
        [SERVO_LIMRUN_WHY_SUPPLY_CHANGED] = SERVO_RUN_C_SUPPLY_CHANGED,
        [SERVO_LIMRUN_WHY_BENCH]          = SERVO_RUN_C_NO_SWITCH,
        [SERVO_LIMRUN_WHY_NOT_KST]        = SERVO_RUN_C_NO_SERVO,
        [SERVO_LIMRUN_WHY_PROG]           = SERVO_RUN_C_PROG,
        [SERVO_LIMRUN_WHY_WRITE]          = SERVO_RUN_C_WRITE,
        [SERVO_LIMRUN_WHY_OTHER_VALUES]   = SERVO_RUN_C_OTHER_VALUES,
        [SERVO_LIMRUN_WHY_MAPPING]        = SERVO_RUN_C_MAPPING,
        [SERVO_LIMRUN_WHY_SMALLEST]       = SERVO_RUN_C_SMALLEST,
        [SERVO_LIMRUN_WHY_WRITE_CAP]      = SERVO_RUN_C_WRITE_CAP,
        [SERVO_LIMRUN_WHY_STILL_BINDS]    = SERVO_RUN_C_STILL_BINDS,
        [SERVO_LIMRUN_WHY_NO_VOLTAGE]     = SERVO_RUN_C_RAIL_LOW,
        [SERVO_LIMRUN_WHY_NO_STOP]        = SERVO_RUN_C_NO_STOP,
        [SERVO_LIMRUN_WHY_BEFORE_NEUTRAL] = SERVO_RUN_C_BEFORE_NEUTRAL,
        [SERVO_LIMRUN_WHY_NEUTRAL]        = SERVO_RUN_C_NEUTRAL,
        [SERVO_LIMRUN_WHY_RANGE]          = SERVO_RUN_C_RANGE,
        [SERVO_LIMRUN_WHY_NOT_HITEC]      = SERVO_RUN_C_NO_SERVO,
        [SERVO_LIMRUN_WHY_NOT_STILL]      = SERVO_RUN_C_NOT_STILL,
        [SERVO_LIMRUN_WHY_NOT_AT_REST]    = SERVO_RUN_C_NOT_AT_REST,
        [SERVO_LIMRUN_WHY_NOT_SEEN]       = SERVO_RUN_C_NOT_SEEN,
        [SERVO_LIMRUN_WHY_LOADED]         = SERVO_RUN_C_LOADED,
        [SERVO_LIMRUN_WHY_CENTER]         = SERVO_RUN_C_AT_CENTER,
        [SERVO_LIMRUN_WHY_NEAR]           = SERVO_RUN_C_END_NEAR,
        [SERVO_LIMRUN_WHY_NEW_CENTER]     = SERVO_RUN_C_NEW_CENTER,
        [SERVO_LIMRUN_WHY_NARROW]         = SERVO_RUN_C_NARROW,
    };
    if (why == SERVO_LIMRUN_WHY_TEST) {
        return svs_code_abort(test, by_person);
    }
    return (unsigned)why < (unsigned)SERVO_LIMRUN_WHY_COUNT
               ? (servo_run_code_t)k_code[why] : SERVO_RUN_C_NONE;
}

servo_run_code_t svs_code_rauto(servo_rauto_why_t why,
                                servo_test_abort_t test, bool by_person)
{
    static const uint16_t k_code[SERVO_RAUTO_WHY_COUNT] = {
        [SERVO_RAUTO_WHY_HARD]      = SERVO_RUN_C_CURRENT,
        [SERVO_RAUTO_WHY_STALL]     = SERVO_RUN_C_STALL,
        [SERVO_RAUTO_WHY_BINDS]     = SERVO_RUN_C_BINDS,
        [SERVO_RAUTO_WHY_NOT_STILL] = SERVO_RUN_C_NOT_STILL,
        [SERVO_RAUTO_WHY_ANGLE]     = SERVO_RUN_C_ANGLE_LOST,
        [SERVO_RAUTO_WHY_NO_SERVO]  = SERVO_RUN_C_NO_SERVO,
        [SERVO_RAUTO_WHY_PROG]      = SERVO_RUN_C_PROG,
        [SERVO_RAUTO_WHY_WRITE]     = SERVO_RUN_C_WRITE,
        [SERVO_RAUTO_WHY_MAPPING]   = SERVO_RUN_C_MAPPING,
        [SERVO_RAUTO_WHY_LIMIT]     = SERVO_RUN_C_REGISTER,
        [SERVO_RAUTO_WHY_WRITE_CAP] = SERVO_RUN_C_WRITE_CAP,
        [SERVO_RAUTO_WHY_BENCH]     = SERVO_RUN_C_NO_SWITCH,
        [SERVO_RAUTO_WHY_SUPPLY]    = SERVO_RUN_C_SUPPLY_CHANGED,
        [SERVO_RAUTO_WHY_NO_EFFECT] = SERVO_RUN_C_NO_EFFECT,
        [SERVO_RAUTO_WHY_CAP]       = SERVO_RUN_C_VALUE_FAR,
        [SERVO_RAUTO_WHY_VERIFY]    = SERVO_RUN_C_VERIFY,
        [SERVO_RAUTO_WHY_STOP]      = SERVO_RUN_C_STOP_SHORT,
        [SERVO_RAUTO_WHY_NEUTRAL]   = SERVO_RUN_C_NEUTRAL,
        [SERVO_RAUTO_WHY_RESERVE]   = SERVO_RUN_C_RESERVE,
        [SERVO_RAUTO_WHY_NO_VOLTAGE] = SERVO_RUN_C_RAIL_LOW,
        [SERVO_RAUTO_WHY_CENTER]    = SERVO_RUN_C_AT_CENTER,
        [SERVO_RAUTO_WHY_ROOM]      = SERVO_RUN_C_ROOM,
    };
    if (why == SERVO_RAUTO_WHY_TEST) {
        return svs_code_abort(test, by_person);
    }
    return (unsigned)why < (unsigned)SERVO_RAUTO_WHY_COUNT
               ? (servo_run_code_t)k_code[why] : SERVO_RUN_C_NONE;
}

servo_run_code_t svs_code_node(snt_end_t end, bool by_person)
{
    static const uint16_t k_code[SNT_ENDS] = {
        [SNT_END_USER]    = SERVO_RUN_C_STOP,
        [SNT_END_LINK]    = SERVO_RUN_C_NODE_LOST,
        [SNT_END_STREAM]  = SERVO_RUN_C_METER_STALE,
        [SNT_END_LATE]    = SERVO_RUN_C_NODE_LATE,
        [SNT_END_LEFT]    = SERVO_RUN_C_NODE_LEFT,
        [SNT_END_SCREEN]  = SERVO_RUN_C_LEFT,
        [SNT_END_TRIP]    = SERVO_RUN_C_NODE_TRIP,
        [SNT_END_STALL]   = SERVO_RUN_C_NODE_STALL,
        [SNT_END_STALL_P] = SERVO_RUN_C_STALL,
        [SNT_END_RAIL]    = SERVO_RUN_C_NODE_RAIL,
        [SNT_END_PREP]    = SERVO_RUN_C_NODE_PREP,
        [SNT_END_CARD]    = SERVO_RUN_C_NODE_CARD,
        [SNT_END_TOUCH]   = SERVO_RUN_C_TOUCH,
        [SNT_END_CMD]     = SERVO_RUN_C_NODE_CMD,
        [SNT_END_ARM]     = SERVO_RUN_C_NODE_ARM,
        [SNT_END_IOMCU]   = SERVO_RUN_C_LINK,
        [SNT_END_FAULT]   = SERVO_RUN_C_FAULT,
        [SNT_END_NSTOP]   = SERVO_RUN_C_NODE_STOP,
        [SNT_END_NERR]    = SERVO_RUN_C_NODE_ERROR,
    };
    if (end == SNT_END_STOP) {
        return by_person ? SERVO_RUN_C_STOP : SERVO_RUN_C_BENCH_STOP;
    }
    return (unsigned)end < (unsigned)SNT_ENDS ? (servo_run_code_t)k_code[end]
                                              : SERVO_RUN_C_NONE;
}

servo_run_code_t svs_code_start(const servo_seq_t *q, servo_test_abort_t stop,
                                bool by_person)
{
    static const uint16_t k_part[SERVO_SEQ_PARTS] = {
        [SERVO_SEQ_PART_NONE]    = SERVO_RUN_C_REFUSED,
        [SERVO_SEQ_PART_PWM]     = SERVO_RUN_C_START_PWM,
        [SERVO_SEQ_PART_PROG_5V] = SERVO_RUN_C_START_5V,
        [SERVO_SEQ_PART_PD_MINI] = SERVO_RUN_C_START_PD,
        [SERVO_SEQ_PART_ARM]     = SERVO_RUN_C_START_ARM,
        [SERVO_SEQ_PART_RUN]     = SERVO_RUN_C_START_RUN,
        [SERVO_SEQ_PART_CLEAR]   = SERVO_RUN_C_START_FAILSAFE,
    };
    switch ((servo_seq_why_t)q->why) {
    case SERVO_SEQ_WHY_STOP:
        return svs_code_abort(stop, by_person);
    case SERVO_SEQ_WHY_FAILSAFE:
        return SERVO_RUN_C_START_FAILSAFE;
    default:
        return q->part < (uint8_t)SERVO_SEQ_PARTS
                   ? (servo_run_code_t)k_part[q->part] : SERVO_RUN_C_REFUSED;
    }
}

/* ------------------------------------------------------------- the values */

/**
 * @brief A current for the result: rounded, 0 for none and for a negative
 *        one.
 * @param a the current, A
 * @return it, mA
 */
static uint16_t ma_of(float a)
{
    const float ma = a * 1000.0f;
    return !(ma > 0.0f) ? 0u : ma > 65535.0f ? 65535u : (uint16_t)lroundf(ma);
}

/** @brief The larger one.  @param a one  @param b the other
 *  @return @p a or @p b */
static uint16_t more(uint16_t a, uint16_t b)
{
    return a > b ? a : b;
}

/**
 * @brief TEST's currents on a servo node port, over the run's steps.
 * @param t the run
 * @param k the channel, from 0
 * @param v receives them
 */
static void node_draw(const snt_t *t, unsigned k, servo_run_values_t *v)
{
    for (unsigned i = 0; i < t->n_steps && i < SNT_STEPS_MAX; ++i) {
        const snt_cell_t *c = &t->steps[i].c[k];
        if (!t->steps[i].run) {
            continue;
        }
        v->draw = true;
        v->idle_ma = more(v->idle_ma,
                          c->idle_ok ? ma_of((float)c->idle_ma / 1000.0f) : 0u);
        v->hold_ma = more(v->hold_ma,
                          c->hold_ok ? ma_of((float)c->hold_ma / 1000.0f) : 0u);
        v->peak_ma = more(v->peak_ma, ma_of((float)c->peak_ma / 1000.0f));
    }
}

/**
 * @brief TEST's currents on the bench, over the steps that ran.
 * @param v receives them
 */
static void test_draw(servo_run_values_t *v)
{
    for (unsigned i = 0; i < svs_test()->step_count; ++i) {
        const servo_test_step_t *p = &svs_test()->steps[i];
        if (!p->begun) {
            continue;
        }
        v->draw = v->draw || p->idle.n > 0u;
        if (p->idle.n > 0u) {
            v->idle_ma = more(v->idle_ma, ma_of(p->idle.sum
                                                / (float)p->idle.n));
        }
        for (unsigned e = 0; e < 2u; ++e) {
            if (p->hold[e].n > 0u) {
                v->hold_ma = more(v->hold_ma, ma_of(p->hold[e].sum
                                                    / (float)p->hold[e].n));
            }
        }
        v->peak_ma = more(v->peak_ma, ma_of(p->peak_a));
    }
    uint32_t ms = 0u;
    if (servo_test_max_travel(svs_test(), &ms)) {
        v->travel_ms = (uint16_t)(ms < UINT16_MAX ? ms : UINT16_MAX);
    }
}

/**
 * @brief What RUDDER AUTO measured: the last measure of each side, and the
 *        ends its search found.
 * @param v receives them
 */
static void rauto_values(servo_run_values_t *v)
{
    const servo_rauto_t *r = svs_rauto();
    v->throws = r->have_first[0] && r->have_first[1];
    v->ends   = r->searched;
    servo_rauto_linkage(r, r->cfg.full_travel, &v->linkage);
    for (unsigned k = 0; k < 2u; ++k) {
        if (v->throws) {
            /* The verify pass measures 1000us, then 2000us, last. */
            v->throw_deg[k] = r->vn > k ? r->vdeg[k] : r->measured_deg[k];
        }
        if (v->ends) {
            const servo_rauto_end_t *e = &r->ends[k];
            v->end_us[k]  = e->end_us;
            v->bound[k]   = e->bound;
            v->free_ma[k] = ma_of(e->free_a);
            v->bind_ma[k] = e->bound ? ma_of(e->bound_a) : 0u;
        }
    }
}

/**
 * @brief What LIMIT RUN found, its last check or its first search; LOAD RUN's
 *        search with the load.
 * @param v receives it
 */
static void limit_values(servo_run_values_t *v)
{
    const servo_limrun_t *r = svs_lim();
    const servo_limrun_side_t *f = (r->after[0].done && r->after[1].done)
                                       ? r->after : r->first;
    /* No servo seen: two ends that nothing pushed against are none found. */
    v->ends = f[0].done && f[1].done && r->why != SERVO_LIMRUN_WHY_NOT_SEEN;
    for (unsigned k = 0; v->ends && k < 2u; ++k) {
        v->end_us[k]  = f[k].limit_us;
        v->bound[k]   = f[k].bound;
        v->at_center[k] = f[k].bound && f[k].limit_us == r->ctr_us;
        v->bind_us[k] = f[k].bind_us;
        v->free_ma[k] = ma_of(f[k].baseline_a);
        v->bind_ma[k] = f[k].bound ? ma_of(f[k].knee_a) : 0u;
        v->left_pct[k] = r->end[k].asked == (uint8_t)SERVO_LIMRUN_END_REFUSED
                             ? (uint8_t)(1u + r->end[k].pct) : 0u;
    }
}

/**
 * @brief CENTER's currents, once the servo came to rest.
 * @param v receives them
 */
static void center_values(servo_run_values_t *v)
{
    v->rest = svs_lim()->rested;
    if (v->rest) {
        v->peak_ma = (uint16_t)svs_lim()->center_ma[0];
        v->hold_ma = (uint16_t)svs_lim()->center_ma[1];
    }
}

/* ------------------------------------------------------ the end of a run */

/**
 * @brief The files of a run of the bench.
 * @param kind the run
 * @param o receives them
 */
static void files_of(servo_run_kind_t kind, servo_run_result_t *o)
{
    const uint8_t from = kind == SERVO_RUN_RAUTO   ? (uint8_t)PEEK_RAUTO
                         : kind == SERVO_RUN_TEST  ? (uint8_t)PEEK_TEST
                                                   : (uint8_t)PEEK_LIM;
    const svs_run_file_t *f = svs_run_file(from);
    o->files = f->off          ? SERVO_RUN_F_OFF
               : f->number > 0 ? SERVO_RUN_F_WRITTEN
               : f->number < 0 ? SERVO_RUN_F_NONE
                               : SERVO_RUN_F_WAIT;
    if (o->files != SERVO_RUN_F_WRITTEN) {
        return;
    }
    snprintf(o->dir, sizeof(o->dir), "%s", f->dir);
    /* The logger names the CSV, or the report of a run that has no CSV. */
    _Static_assert(sizeof(f->name) == sizeof(o->csv)
                       && sizeof(o->csv) == sizeof(o->txt),
                   "a name the logger gives fits the result");
    const char *name = f->name;
    const size_t len = strlen(name);
    if (len > 4u && (name[len - 3u] == 'T' || name[len - 3u] == 't')) {
        memcpy(o->txt, name, len + 1u);
        return;
    }
    memcpy(o->csv, name, len + 1u);
    if (f->report) {
        svs_report_name(o->txt, sizeof(o->txt), from);
    }
}

/**
 * @brief The end of TEST on a servo node port.
 * @param by_person as svs_result_fill()
 * @param o receives it
 */
static void node_test_result(bool by_person, servo_run_result_t *o)
{
    const snt_t *t = srvn_screen_test_run();
    const unsigned k = servo_node_target();
    if (t->end != (uint8_t)SNT_END_DONE) {
        o->code = svs_code_node((snt_end_t)t->end, by_person);
        o->verdict = SERVO_RUN_V_ABORTED;
        snprintf(o->why, sizeof(o->why), "%s",
                 snt_end_text((snt_end_t)t->end));
    } else if (t->run_fail) {
        o->code = SERVO_RUN_C_LIMITS;
        o->verdict = SERVO_RUN_V_FAIL;
    } else {
        o->verdict = t->verdict[k - 1u] == (uint8_t)SNT_V_PASS
                         ? SERVO_RUN_V_PASS : SERVO_RUN_V_UNSEEN;
    }
    node_draw(t, k - 1u, &o->values);
    o->files = !t->cfg.files ? SERVO_RUN_F_OFF
               : srvn_screen_test_busy() || svs_logger_busy()
                   ? SERVO_RUN_F_WAIT
               : srvn_screen_test_file(o->dir, sizeof(o->dir), o->csv,
                                       sizeof(o->csv))
                   ? SERVO_RUN_F_WRITTEN : SERVO_RUN_F_NONE;
    const size_t len = strlen(o->csv);
    if (len > 4u) {
        /* By number NTESTnnn.TXT, in a servo's folder a lower-case one. */
        snprintf(o->txt, sizeof(o->txt), "%.*s%s", (int)(len - 3u), o->csv,
                 o->csv[len - 1u] == 'v' ? "txt" : "TXT");
    }
}

/**
 * @brief How a run of the bench ended.
 * @param kind the run
 * @param by_person as svs_result_fill()
 * @param o receives the verdict, the reason and its code
 */
static void verdict_of(servo_run_kind_t kind, bool by_person,
                       servo_run_result_t *o)
{
    if (kind == SERVO_RUN_RAUTO) {
        const servo_rauto_verdict_t v = svs_rauto()->verdict;
        o->verdict = v == SERVO_RAUTO_PASS   ? SERVO_RUN_V_PASS
                     : v == SERVO_RAUTO_FAIL ? SERVO_RUN_V_FAIL
                                             : SERVO_RUN_V_ABORTED;
        if (v != SERVO_RAUTO_PASS) {
            rauto_why_text(o->why, sizeof(o->why));
            o->code = svs_code_rauto(svs_rauto()->why, svs_rauto()->test_why,
                                     by_person);
        }
    } else if (kind != SERVO_RUN_TEST) {
        const servo_limrun_verdict_t v = svs_lim()->verdict;
        o->verdict = v == SERVO_LIMRUN_PASS   ? SERVO_RUN_V_PASS
                     : v == SERVO_LIMRUN_FREE ? SERVO_RUN_V_FREE
                     : v == SERVO_LIMRUN_FAIL ? SERVO_RUN_V_FAIL
                     : v == SERVO_LIMRUN_ABORTED ? SERVO_RUN_V_ABORTED
                                                 : SERVO_RUN_V_FOUND;
        if (v == SERVO_LIMRUN_FAIL || v == SERVO_LIMRUN_ABORTED) {
            snprintf(o->why, sizeof(o->why), "%s",
                     ui_servo_str(servo_limrun_why_str(svs_lim())));
            o->code = svs_code_limit(svs_lim()->why, svs_lim()->test_why,
                                     by_person);
        }
    } else {
        const servo_test_verdict_t v = servo_test_verdict(svs_test());
        o->verdict = v == SERVO_TEST_PASS   ? SERVO_RUN_V_PASS
                     : v == SERVO_TEST_FAIL ? SERVO_RUN_V_FAIL
                     : v == SERVO_TEST_ABORTED ? SERVO_RUN_V_ABORTED
                                               : SERVO_RUN_V_UNSEEN;
        if (v == SERVO_TEST_ABORTED) {
            snprintf(o->why, sizeof(o->why), "%s",
                     ui_servo_str(servo_test_why_str(svs_test())));
            o->code = svs_code_abort(svs_test()->why, by_person);
        } else if (v == SERVO_TEST_FAIL) {
            o->code = SERVO_RUN_C_LIMITS;
        }
    }
}

void svs_result_fill(servo_run_kind_t kind, bool node_test, bool by_person,
                     servo_run_result_t *o)
{
    if (node_test) {
        node_test_result(by_person, o);
    } else {
        const servo_test_abort_t e =
            kind == SERVO_RUN_RAUTO  ? svs_rauto()->error
            : kind != SERVO_RUN_TEST ? svs_lim()->error
                                     : svs_test()->error;
        o->site = e != SERVO_TEST_AB_NONE;
        /* A STOP pressed after the error is not what ended it. */
        verdict_of(kind, by_person && !o->site, o);
        files_of(kind, o);
        switch (kind) {
        case SERVO_RUN_RAUTO:
            rauto_values(&o->values);
            o->return_cut = svs_rauto()->return_cut;
            break;
        case SERVO_RUN_LIMIT:
            limit_values(&o->values);
            o->values.no_angles = svs_lim()->cfg.enc_silent;
            o->return_cut = svs_lim()->return_cut;
            break;
        case SERVO_RUN_LOAD:
            limit_values(&o->values);
            o->return_cut = svs_lim()->return_cut;
            if (svs_lim()->load.rows_n == 0u) {
                o->files = SERVO_RUN_F_NONE;    /* nothing measured */
            }
            break;
        case SERVO_RUN_TEST:
            test_draw(&o->values);
            o->values.no_angles = svs_test()->cfg.enc_silent;
            break;
        default:
            center_values(&o->values);
            o->files = SERVO_RUN_F_NONE;
            break;
        }
        if (kind == SERVO_RUN_FINE) {
            lim_seam_ident(&o->ident);  /* with the new center */
        }
        if (kind == SERVO_RUN_RAUTO || kind == SERVO_RUN_LIMIT
            || kind == SERVO_RUN_LOAD) {
            lim_seam_ident(&o->ident);
            lim_seam_held(&o->held);
            o->read = lim_seam_found(o->found);
            const servo_rauto_t *a = svs_rauto();
            const servo_limrun_t *l = svs_lim();
            if (o->held.on && kind == SERVO_RUN_RAUTO) {
                svs_held_pulses(&o->held, a->pulses_landed,
                                a->servo.pulse_dus, a->pulse_now);
            } else if (o->held.on) {
                svs_held_pulses(&o->held, l->pulses_landed,
                                l->servo.pulse_dus, l->pulse_now);
            }
        }
    }
    if (o->verdict == SERVO_RUN_V_ABORTED
        && (unsigned)o->code < (unsigned)SERVO_RUN_C_FAULTS) {
        o->verdict = SERVO_RUN_V_STOPPED;
    }
}
