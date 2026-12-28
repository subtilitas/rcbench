/**
 * @file
 * @brief The 5.0V every LIMIT RUN and RUDDER AUTO run programs at, and the
 *        current limit TEST, LIMIT RUN and RUDDER AUTO runs take.
 *
 * A run's programmer sessions, KST/CHASERVO and Hitec alike, ask for
 * SERVO_LIMRUN_SUPPLY_MV (5.0V) and never read the KST and HITEC pages'
 * Programming voltage (SET_SERVO_PROG_V).  Where a PD mini feeds the servo,
 * START sets it to 5.0V before the steps switch it on, keeping the current
 * limit; it stays at 5.0V after the run, however the run ended.  An error
 * switches every output off as it always does (servo_error_safe).
 *
 * A PD mini whose caps (SUPPLY's, narrowed by its LIMITS) leave out 5.0V
 * refuses the hold, and the READY card's supply row names it; a tap there
 * opens SUPPLY's LIMITS.  A PD mini that took no 5.0V at START names that
 * on the run's state lines, and no step is taken.  The start sequence's
 * read-back waits for the PD mini's reading to hold 5.0V with its output
 * on: one that does not answer with it in 1000ms fails the step.  The PD
 * mini reads its output ON before the output has risen, so a rail read
 * under 3.0V after that is judged again on each window until the same
 * 1000ms are up, and fails the step only then (servo_start_seq.h).
 *
 * The current limit: TEST's steps set the PD mini at SUPPLY's SET A; a
 * LIMIT RUN or RUDDER AUTO session runs at SET A where a PD mini feeds the
 * servo (rsup_ma()).  Without one the session's limit is stored and not
 * applied: the IOmcu switches no supply it does not hold (kst_port.c
 * low_begin()), and the rbmod carrier's PROG 5V takes no limit
 * (kst_hw_supply_set()); the servo's own supply limits it.  The READY
 * cards show SET A on the supply row (`ON 2.00A`, `5.0V 2.00A`, `ON AT
 * START 2.00A`), and a tap there opens its keypad; LIMIT RUN's and RUDDER
 * AUTO's lists hold it as CURRENT (`SET A 2.00A`), locked with the reason
 * where no PD mini feeds the servo.  The keypad is the SET row's of LIVE,
 * SWEEP and RUDDER (svs_set_point_open()): SUPPLY's caps narrowed by its
 * OUTPUT LIMITS, SUPPLY's question first while the output is live and
 * SUPPLY asks one for a typed set point.  It
 * opens neither while a run or its start steps are under way, nor while
 * a programming port holds the supply.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "prog_registry.h"
#include "servo_limrun.h"
#include "settings.h"
#include "srvn_screen.h"
#include "supply.h"
#include "supply_screen.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief The supply of RUDDER AUTO and LIMIT RUN, mV. */
#define RUN_MV ((uint16_t)SERVO_LIMRUN_SUPPLY_MV)
/** @brief A standard servo's highest supply, mV: a step past it is HV. */
#define STD_MV 6000u
/** @brief The run's voltage, V. */
#define RUN_V ((float)SERVO_LIMRUN_SUPPLY_MV / 1000.0f)
/** @brief Two voltages closer than this are one set point, V. */
#define SAME_V 0.005f

/**
 * @brief Whether @p v is the run's 5.0V.
 * @param v a voltage, V
 * @return true within SAME_V
 */
static bool at_run_v(float v)
{
    return fabsf(v - RUN_V) < SAME_V;
}

bool rsup_pd_used(void)
{
    return svs_seq_need().pd_mini;
}

const char *rsup_why(void)
{
    if (!rsup_pd_used()) {
        return NULL;
    }
    const supply_caps_t c = supply_screen_caps();
    return (c.v_max < RUN_V - SAME_V || c.v_min > RUN_V + SAME_V)
               ? TR(SV_RUN_PD_5V) : NULL;
}

bool rsup_begin(void)
{
    if (!rsup_pd_used()) {
        return true;
    }
    if (rsup_why() != NULL) {
        return false;
    }
    if (!at_run_v(supply_screen_set_v())) {
        supply_screen_put(RUN_V, supply_screen_set_i());
    }
    /* SUPPLY takes no set point while a port holds it, for one. */
    return at_run_v(supply_screen_set_v());
}

bool rsup_read_back(float set_v)
{
    if (s.fn != SERVO_FN_LIMRUN && s.fn != SERVO_FN_RAUTO) {
        return true;
    }
    return at_run_v(set_v);
}

uint16_t rsup_ma(void)
{
    const float a = rsup_pd_used() ? supply_screen_set_i()
                                   : settings_get(SET_SERVO_PROG_I);
    return (uint16_t)lroundf(a * 1000.0f);
}

void rsup_text(char *b, size_t n)
{
    snprintf(b, n, "%u.%uV", SERVO_LIMRUN_SUPPLY_MV / 1000u,
             SERVO_LIMRUN_SUPPLY_MV % 1000u / 100u);
}

/**
 * @brief TEST's voltages as text, with the first and the highest.
 * @param f  Receives them.
 * @param mv The steps, mV.
 * @param n  How many.
 * @param bo The brown-out walk's start and floor, mV; a start of 0 for none.
 */
static void test_feeds(servo_run_feed_t *f, const uint16_t *mv, uint8_t n,
                       const uint16_t bo[2])
{
    int at = 0;
    const int size = (int)sizeof(f->text);
    for (uint8_t i = 0u; i < n && at < size; ++i) {
        at += snprintf(&f->text[at], (size_t)(size - at), "%s%.1f",
                       i > 0u ? "/" : "", (double)mv[i] / 1000.0);
        f->top_mv = mv[i] > f->top_mv ? mv[i] : f->top_mv;
    }
    if (bo[0] != 0u && at < size) {
        at += snprintf(&f->text[at], (size_t)(size - at), "%s%.1f-%.1f",
                       n > 0u ? "/" : "", (double)bo[0] / 1000.0,
                       (double)bo[1] / 1000.0);
        f->top_mv = bo[0] > f->top_mv ? bo[0] : f->top_mv;
    }
    if (at > 0 && at < size) {
        snprintf(&f->text[at], (size_t)(size - at), "V");
    }
    f->first_mv = n > 0u ? mv[0] : bo[0];
}

bool servo_run_feeds(servo_run_feed_t *f)
{
    const svs_told_t *told = svs_told();
    memset(f, 0, sizeof(*f));
    const servo_run_kind_t kind = servo_run_kind();
    if (kind == SERVO_RUN_KINDS) {
        return false;
    }
    const bool pd = lim_pd_feeds();
    f->switched = kind == SERVO_RUN_TEST || nr_on() || lim_fixed_supply()
                  || rsup_pd_used();
    if (kind != SERVO_RUN_TEST) {
        if (f->switched) {
            rsup_text(f->text, sizeof(f->text));
            f->first_mv = (uint16_t)SERVO_LIMRUN_SUPPLY_MV;
        } else {
            uint8_t st = (uint8_t)RDY_OK;
            svs_row_rail_text(f->text, sizeof(f->text), &st);
            f->silent = st == (uint8_t)RDY_OK    ? NULL
                        : lim_meter_why() != NULL ? lim_meter_why()
                                                  : TR(SV_LIM_INA_NO_WIN);
            f->first_mv = told->win.voltage ? (uint16_t)told->win.mean_mv : 0u;
        }
        f->top_mv = f->first_mv;
    } else {
        uint16_t mv[SERVO_TEST_STEPS_MAX] = { 0u }, bo[2] = { 0u, 0u };
        uint8_t n = 0u;
        if (nr_on()) {
            n = srvn_screen_test_steps(s.test_hv, mv, bo);
        } else {
            float v[SERVO_TEST_STEPS_MAX];
            n = test_steps(v);
            for (uint8_t i = 0u; i < n; ++i) {
                mv[i] = (uint16_t)lroundf(v[i] * 1000.0f);
            }
            if (settings_get_bool(SET_SERVO_BROWNOUT)) {
                const supply_caps_t caps = supply_screen_caps();
                float from = 0.0f, to = 0.0f, step = 0.0f;
                servo_test_brownout_walk(settings_get(SET_SERVO_BO_FLOOR),
                                         settings_get(SET_SERVO_BO_STEP),
                                         caps.v_min, caps.v_max, &from, &to,
                                         &step);
                bo[0] = (uint16_t)lroundf(from * 1000.0f);
                bo[1] = (uint16_t)lroundf(to * 1000.0f);
            }
        }
        test_feeds(f, mv, n, bo);
    }
    f->on = nr_on() ? srvn_screen_view()->fresh
                          && (srvn_screen_view()->f.flags & RCNODE_SF_RAIL)
                                 != 0u
            : lim_fixed_supply() ? prog5v_box_on()
                                 : pd && svs_pd_output_on();
    const long on = (pd && f->switched && svs_pd_output_on())
                        ? lroundf(told->sup.set_v * 1000.0f) : 0;
    f->on_mv = labs(on - (long)f->first_mv) > (long)(SAME_V * 1000.0f)
                   ? (uint16_t)on : 0u;
    return true;
}


/* ------------------------------------------------------- the current limit */

bool rcur_set_a(void)
{
    switch ((servo_fn_t)s.fn) {
    case SERVO_FN_TEST:
        return true;
    case SERVO_FN_LIMRUN:
    case SERVO_FN_RAUTO:
        return rsup_pd_used();
    default:
        return false;
    }
}

void rcur_amps(char *b, size_t n, float a)
{
    const long ma = lroundf(a * 1000.0f);
    const unsigned u = (ma > 0) ? (unsigned)ma : 0u;
    if (u % 10u == 0u) {
        snprintf(b, n, "%u.%02uA", u / 1000u, u % 1000u / 10u);
    } else {
        snprintf(b, n, "%u.%03uA", u / 1000u, u % 1000u);
    }
}

void rcur_join(char *b, size_t n, const char *head, bool set_a)
{
    if (!set_a) {
        snprintf(b, n, "%s", head);
        return;
    }
    char a[16];
    rcur_amps(a, sizeof(a), supply_screen_set_i());
    snprintf(b, n, "%s%s%s", head, head[0] != '\0' ? " " : "", a);
}

void rcur_seq(char *b, size_t n, bool set_a)
{
    if (!set_a) {
        snprintf(b, n, "%s", TR(RDY_SEQ_ON));
        return;
    }
    char a[16];
    rcur_amps(a, sizeof(a), supply_screen_set_i());
    snprintf(b, n, TR(RDY_SEQ_ON_AT), a);
}

const char *rcur_why(void)
{
    /* A run reads its limit at its start (TEST) or at each session's
     * CONNECT (LIMIT RUN, RUDDER AUTO): none changes under one. */
    if (svs_test_running()
        || (svs_seq_busy() && s.fn == SERVO_FN_TEST)) {
        return ui_servo_str(SERVO_STR_START_TEST_RUNS);
    }
    if (svs_lim_running()
        || (svs_seq_busy() && s.fn == SERVO_FN_LIMRUN)) {
        return ui_servo_str(SERVO_STR_START_LIMIT_RUNS);
    }
    if (svs_rauto_running() || svs_seq_busy()) {
        return ui_servo_str(SERVO_STR_START_AUTO_RUNS);
    }
    if (!rcur_set_a()) {
        return TR(SVL_CURRENT_NO_PD);
    }
    /* SUPPLY's own keypad takes nothing then either. */
    if (supply_screen_port_held()) {
        return prog_reg_esc_holds() ? TR(SUP_HELD_REFUSED_ESC)
                                           : TR(SUP_HELD_REFUSED);
    }
    return NULL;
}

void rcur_edit(void)
{
    const char *why = rcur_why();
    if (why != NULL) {
        ui_action_refused(why);
        return;
    }
    /* The SET row's keypad and question (servo_settings_panel.c). */
    svs_set_point_open(KT_SUP_I);
}

/**
 * @brief CURRENT's value: `SET A 2.00A`, or `--` where no PD mini feeds
 *        the servo and the run sets no limit.
 * @param out takes it
 * @param n its size
 */
static void row_value(char *out, size_t n)
{
    if (rcur_set_a()) {
        rcur_join(out, n, "SET A", true);
    } else {
        snprintf(out, n, "--");
    }
}

const ui_setlist_custom_t rcur_row = {
    .label = TX_SV_CURRENT, .help = TX_SVL_CURRENT_HELP,
    .value_text = row_value, .tap = rcur_edit, .locked = rcur_why,
};

/* -------------------------------------------------------- a configuration's */

servo_run_cfg_err_t svs_cfg_supply_why(const servo_run_cfg_t *c)
{
    if (c->kind != SERVO_RUN_TEST) {
        return (c->supply_mv != 0u && c->supply_mv != RUN_MV)
                   ? SERVO_RUN_CFG_SUPPLY
               : c->hv ? SERVO_RUN_CFG_HV
                       : SERVO_RUN_CFG_OK;
    }
    if (c->supply_mv == 0u) {
        return SERVO_RUN_CFG_OK;
    }
    if (!servo_range_step_ok(c->supply_mv)) {
        return SERVO_RUN_CFG_SUPPLY;
    }
    return c->hv != (c->supply_mv > STD_MV) ? SERVO_RUN_CFG_HV
                                            : SERVO_RUN_CFG_OK;
}
