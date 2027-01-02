/**
 * @file
 * @brief The gate in front of a servo run's start, once for RUDDER AUTO,
 *        LIMIT RUN and TEST: the walks over each run's checks, and the
 *        READY rows LIMIT RUN and RUDDER AUTO share (servo_run_int.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "link_pages_prog.h"
#include "prog_choice.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "srvn_screen.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

_Static_assert((int)RAR_PORT == 0 && (int)LRR_PORT == 0 && (int)TRR_PORT == 0,
               "PORT is the first row of every run's card");

bool servo_run_profile(uint8_t type, servo_run_profile_t *out)
{
    if (out == NULL || type >= TYPE_COUNT
        || dangerous(type, k_types[type].default_hz)) {
        return false;
    }
    const servo_type_t *t = &k_types[type];
    *out = (servo_run_profile_t){ true, type, t->min_us, t->center_us,
                                  t->max_us, t->default_hz };
    return true;
}

/* -------------------------------------------------- each run's own part */

/**
 * @brief How many checks @p kind has.
 * @param kind the run
 * @return the count; 0 for none
 */
static int checks_of(servo_run_kind_t kind)
{
    switch (kind) {
    case SERVO_RUN_RAUTO: return rauto_checks();
    case SERVO_RUN_LIMIT:
    case SERVO_RUN_FINE:
    case SERVO_RUN_LOAD:
    case SERVO_RUN_CENTER: return lim_checks();
    case SERVO_RUN_TEST:  return test_checks();
    default:              return 0;
    }
}

/**
 * @brief Check @p k of @p kind.
 * @param kind the run
 * @param k the check
 * @return its text; NULL when it is met
 */
static const char *check_of(servo_run_kind_t kind, int k)
{
    switch (kind) {
    case SERVO_RUN_RAUTO: return rauto_check(k);
    case SERVO_RUN_LIMIT:
    case SERVO_RUN_FINE:
    case SERVO_RUN_LOAD:
    case SERVO_RUN_CENTER: return lim_check(k);
    case SERVO_RUN_TEST:  return test_check(k);
    default:              return NULL;
    }
}

/**
 * @brief Whether @p kind's hold fixes @p why itself.
 * @param kind the run
 * @param why a gate text
 * @return true when @p kind's hold fixes @p why itself
 */
static bool fixes(servo_run_kind_t kind, const char *why)
{
    switch (kind) {
    case SERVO_RUN_RAUTO: return rauto_seq_fixes(why);
    case SERVO_RUN_LIMIT:
    case SERVO_RUN_FINE:
    case SERVO_RUN_LOAD:
    case SERVO_RUN_CENTER: return lim_seq_fixes(why);
    case SERVO_RUN_TEST:  return test_seq_fixes(why);
    default:              return false;
    }
}

/**
 * @brief The row of @p kind's card @p why belongs to.
 * @param kind the run
 * @param why a gate text
 * @return the row; past the last for a text of none
 */
static int row_of(servo_run_kind_t kind, const char *why)
{
    switch (kind) {
    case SERVO_RUN_RAUTO: return (int)rauto_row_of(why);
    case SERVO_RUN_LIMIT:
    case SERVO_RUN_FINE:
    case SERVO_RUN_LOAD:
    case SERVO_RUN_CENTER: return (int)lim_row_of(why);
    default:              return (int)test_row_of(why);
    }
}

/**
 * @brief Row @p row of @p kind's card as it reads now.
 * @param kind the run
 * @param row the row
 * @param r receives it
 * @return false for a text of no row
 */
static bool row_shown(servo_run_kind_t kind, int row, rdy_row_t *r)
{
    return kind == SERVO_RUN_RAUTO  ? rauto_ready_row(row, r)
           : kind == SERVO_RUN_TEST ? test_ready_row(row, r)
                                    : lim_ready_row(row, r);
}

bool svs_run_going(servo_run_kind_t kind)
{
    switch (kind) {
    case SERVO_RUN_RAUTO: return svs_rauto_running();
    case SERVO_RUN_LIMIT:
    case SERVO_RUN_FINE:
    case SERVO_RUN_LOAD:
    case SERVO_RUN_CENTER: return svs_lim_running();
    case SERVO_RUN_TEST:  return svs_test_running();
    default:              return false;
    }
}

/* -------------------------------------------------------------- the walks */

bool svs_bench_safe(void)
{
    return !svs_arm_stops() && !bench_arming();
}

bool svs_pd_output_on(void)
{
    const svs_told_t *told = svs_told();
    return told->have_sup && told->sup.online && told->sup.output;
}

const char *svs_gate_first(servo_run_kind_t kind)
{
    const int n = checks_of(kind);
    for (int k = 0; k < n; ++k) {
        const char *why = check_of(kind, k);
        if (why != NULL) {
            return why;
        }
    }
    return NULL;
}

const char *servo_run_port_refusal(unsigned port)
{
    static char why[64];
    if (port == 0u || port > LINK_PG_PORTS_MAX || !svs_told()->link_up) {
        return NULL;
    }
    if (prog_choice_refusal((uint8_t)port, why, sizeof(why))
        || prog_choice_no_drive((uint8_t)port, why, sizeof(why))) {
        return why;
    }
    /* An IOmcu without the carrier's ports by position keeps the standard
     * outputs as its target: the pulse would go to J2. */
    return prog_choice_carrier() && !prog_choice_offered()
               ? ui_tr((ui_text_id_t)prog_choice_text((int)TX_KP_NEED_TARGET_2))
               : NULL;
}

const char *svs_port_refusal(void)
{
    const bool old = prog_choice_carrier() && !prog_choice_offered();
    return old && svs_run_cfg() == NULL
               ? NULL : servo_run_port_refusal(prog_choice_port());
}

/**
 * @brief What refuses every start of @p kind before its checks: a node
 *        target, never a local output instead, an output the receiver
 *        feeds, or a programming port that cannot give the pulse.
 * @param kind the run
 * @return the text; NULL for none
 */
static const char *arm_refusal(servo_run_kind_t kind)
{
    return (kind == SERVO_RUN_TEST && nr_on()) ? NULL : servo_arm_refusal();
}

const char *svs_gate_hold(servo_run_kind_t kind, int *row)
{
    const char *node = arm_refusal(kind);
    if (node != NULL) {
        if (row != NULL) {
            *row = 0;               /* PORT */
        }
        return node;
    }
    const int n = checks_of(kind);
    for (int k = 0; k < n; ++k) {
        const char *why = check_of(kind, k);
        if (why != NULL && !fixes(kind, why)) {
            if (row != NULL) {
                *row = row_of(kind, why);
            }
            return why;
        }
    }
    return NULL;
}

/**
 * @brief The ARM row of @p kind's card.
 * @param kind the run
 * @return its place
 */
static int arm_row_of(servo_run_kind_t kind)
{
    return kind == SERVO_RUN_RAUTO  ? (int)RAR_ARM
           : kind == SERVO_RUN_TEST ? (int)TRR_ARM
                                    : (int)LRR_ARM;
}

void svs_gate_row(servo_run_kind_t kind, int row, svs_gate_row_t *out)
{
    const char *bad = NULL, *seq = NULL;
    memset(out, 0, sizeof(*out));
    /* The PORT row shows what svs_gate_hold() refuses before the checks. */
    out->no_node = nr_on()
                   && servo_node_target_refusal(servo_node_target(), NULL, 0u);
    out->port_bad = svs_port_refusal() != NULL || out->no_node;
    bad = (row == 0) ? arm_refusal(kind) : NULL;
    const int n = checks_of(kind);
    for (int k = 0; k < n; ++k) {
        const char *why = check_of(kind, k);
        if (why == NULL) {
            continue;
        }
        const int at = row_of(kind, why);
        out->port_bad = out->port_bad || at == 0;
        if (at != row) {
            continue;
        }
        if (!fixes(kind, why) && !svs_seq_rail_waits(why)) {
            bad = (bad != NULL) ? bad : why;
        } else {
            seq = (seq != NULL) ? seq : why;
        }
    }
    /* A run under way: its rows as it started, the ARM row its own. */
    if (!svs_run_going(kind)) {
        out->why   = (bad != NULL) ? bad : seq;
        out->amber = bad == NULL && seq != NULL;
        if (out->amber && row == arm_row_of(kind) && !svs_arm_asked()
            && !svs_seq_busy() && svs_gate_hold(kind, NULL) != NULL) {
            /* START arms nothing while another reason refuses it. */
            out->amber = false;
            out->waits = true;
        }
    }
}

const char *svs_gate_loose(servo_run_kind_t kind)
{
    const int n = checks_of(kind);
    const int rows = kind == SERVO_RUN_RAUTO  ? (int)RAR_COUNT
                     : kind == SERVO_RUN_TEST ? (int)TRR_COUNT
                                              : (int)LRR_COUNT;
    for (int k = 0; k < n; ++k) {
        const char *why = check_of(kind, k);
        if (why != NULL && !fixes(kind, why) && row_of(kind, why) >= rows) {
            return why;
        }
    }
    return NULL;
}

/**
 * @brief The label of @p kind's row @p row.
 * @param kind the run
 * @param row the row
 * @return it; "" for a text of no row
 */
static const char *label_of(servo_run_kind_t kind, int row)
{
    rdy_row_t r;
    return row_shown(kind, row, &r) ? r.label : "";
}

/**
 * @brief One reason more, kept where the list has room.
 * @param list the list, or NULL to count
 * @param max how many it holds
 * @param n how many there are
 * @param w the reason
 * @return how many there are now
 */
static size_t add_why(servo_run_why_t *list, size_t max, size_t n,
                      const servo_run_why_t *w)
{
    if (list != NULL && n < max) {
        list[n] = *w;
    }
    return n + 1u;
}

size_t servo_run_blocked(servo_run_why_t *list, size_t max)
{
    static const servo_str_t k_going[SERVO_RUN_KINDS] = {
        SERVO_STR_START_AUTO_RUNS, SERVO_STR_START_LIMIT_RUNS,
        SERVO_STR_START_TEST_RUNS, SERVO_STR_START_CENTER_RUNS,
    };
    const servo_run_kind_t kind = servo_run_kind();
    if (kind >= SERVO_RUN_KINDS) {
        return 0u;
    }
    if (svs_run_going(kind) || svs_seq_busy()) {
        const servo_run_why_t w = { ui_servo_str(k_going[kind]), TR(RDY_L_ARM),
                                    false, false, false };
        return add_why(list, max, 0u, &w);
    }
    size_t n = 0u;
    const char *seen[SERVO_RUN_WHY_MAX];
    const char *node = arm_refusal(kind);
    if (node != NULL) {
        const servo_run_why_t w = { node, label_of(kind, 0), false,
                                    false, false };
        seen[n] = node;
        n = add_why(list, max, n, &w);
    }
    const servo_run_cfg_t *cfg = svs_run_cfg();
    const bool prep = cfg != NULL && cfg->node_prep;
    if (prep) {
        const char *port = srn_refusal(cfg);
        if (port != NULL) {
            const servo_run_why_t w = { port, label_of(kind, 0), false,
                                        false, false };
            seen[n] = port;
            n = add_why(list, max, n, &w);
        }
    }
    const int checks = checks_of(kind);
    for (int k = 0; k < checks; ++k) {
        const char *why = check_of(kind, k);
        bool twice = why == NULL || (prep && srn_mends(why));
        for (size_t i = 0; i < n && !twice; ++i) {
            twice = seen[i] == why;
        }
        if (twice || n >= SERVO_RUN_WHY_MAX) {
            continue;
        }
        const servo_run_why_t w = { why, label_of(kind, row_of(kind, why)),
                                    fixes(kind, why), false,
                                    lim_meter_settles(why) };
        seen[n] = why;
        n = add_why(list, max, n, &w);
    }
    if (kind == SERVO_RUN_TEST && enc_src() == SERVO_ANGLE_NODE) {
        /* TEST steps the pulse from end to end: the servo's full speed, and
         * no slow ramp. */
        const servo_run_why_t w = { TR(SV_RUN_WARN_NODE), TR(RDY_ANGLE),
                                    false, true, false };
        n = add_why(list, max, n, &w);
    }
    const char *range = svs_run_warn_family();
    if (range != NULL) {
        const servo_run_why_t w = {
            range, label_of(kind, row_of(kind, TR(SV_LIM_REFUSED))), false, true,
            false
        };
        n = add_why(list, max, n, &w);
    }
    return n;
}

/* ------------------------------------------------------- the shared rows */

const char *svs_row_supply_label(void)
{
    if (nr_on()) {
        return TR(SND_RAIL);        /* the node's rail feeds the port */
    }
    if (lim_fixed_supply()) {
        return "PROG 5V";
    }
    return lim_pd_feeds() ? "PD MINI" : TR(RDY_SUPPLY);
}

bool svs_rail_read(void)
{
    const svs_told_t *told = svs_told();
    return told->source == SERVO_SOURCE_INA3221 && told->have_win
           && told->win.voltage
           && lim_meter_why() == NULL;
}

void svs_row_rail_text(char *b, size_t n, uint8_t *st)
{
    if (!svs_rail_read()) {
        /* The window it left behind is no reading, and a rail fed from
         * elsewhere may be live. */
        snprintf(b, n, "%s", TR(RDY_TAG_NO_READING));
        *st = (uint8_t)RDY_WARN;
        return;
    }
    snprintf(b, n, "%u.%02uV", (unsigned)(svs_told()->win.mean_mv / 1000u),
             (unsigned)((svs_told()->win.mean_mv % 1000u) / 10u));
}

void svs_row_supply_value(char *b, size_t n, uint8_t *st)
{
    char head[24];
    if (lim_fixed_supply() || rsup_pd_used()) {
        rsup_text(head, sizeof(head));
    } else {
        svs_row_rail_text(head, sizeof(head), st);
    }
    rcur_join(b, n, head, rcur_set_a());
}

void svs_row_supply_on(rdy_row_t *r)
{
    char v[32];
    if (nr_on()) {
        const srv_view_t *w = srvn_screen_view();
        if (w->fresh && (w->f.flags & RCNODE_SF_RAIL) != 0u) {
            (void)nr_value(NR_ROW_RAIL, v, sizeof(v));
            ready_say_on(r, ui_on_off(1), v);
        }
        return;
    }
    if (lim_fixed_supply()) {
        if (prog5v_box_on()) {
            rsup_text(v, sizeof(v));
            ready_say_on(r, ui_on_off(1), v);
        }
        return;
    }
    if (svs_pd_output_on()) {
        char at[16];
        snprintf(at, sizeof(at), "%.1fV", (double)svs_told()->sup.set_v);
        rcur_join(v, sizeof(v), at, rcur_set_a());
        ready_say_on(r, ui_on_off(1), v);
    }
}

void svs_row_bench_on(rdy_row_t *r, bool arm)
{
    const svs_told_t *told = svs_told();
    if (r->on || !(arm ? svs_armed()
                       : !nr_on() && told->drive_target >= 1u
                             && told->drive_target <= LINK_PG_PORTS_MAX
                             && told->drive_pwm && value_live())) {
        return;
    }
    ready_say_on(r, arm ? TR(RDY_V_ARMED) : ui_on_off(1), NULL);
}

void svs_row_arm_value(char *b, size_t n, uint8_t *st)
{
    if (value_live()) {
        snprintf(b, n, "%s", TR(RDY_V_ARMED));
        *st = (uint8_t)RDY_LIVE;
    } else {
        snprintf(b, n, "%s", TR(RDY_V_SAFE));
    }
}

void svs_row_amber_value(char *b, size_t n, bool arm, bool supply)
{
    if (supply) {
        rcur_seq(b, n, rcur_set_a());
        return;
    }
    snprintf(b, n, "%s",
             !arm ? TR(RDY_SEQ_ON)
             : svs_arm_asked() ? TR(RDY_ARMING)
             : srn_card_here()  ? TR(RDY_SEQ_ARM_N) : TR(RDY_SEQ_ARM));
}

bool svs_row_supply_fix(uint8_t st, const char *why)
{
    if (st == (uint8_t)RDY_BAD) {
        return why == TR(SV_RUN_PD_5V);
    }
    return st != (uint8_t)RDY_IDLE && rcur_set_a();
}
