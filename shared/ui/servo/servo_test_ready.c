/**
 * @file
 * @brief TEST's gate, the rows of its READY card and its HOLD 2s: ARM +
 *        START, one table of checks for the three.
 *
 * The gate is a list of checks, each a part of what a run asks of the
 * bench (check()); test_why() is the first one's text that is not NULL.
 * The card evaluates every check, each on its own, and shows on a row the
 * first text that belongs to it (test_row_of()), so every text of the
 * gate is on exactly one row:
 *
 *   - PORT: OUTPUTS, or a PROG PORT off the rbmod carrier, and its pulse.
 *     The carrier's ports run at a fixed 5V and take no steps;
 *   - METER: the INA3221 channel, the PD mini or the panel's model, the
 *     meter the run reads to its end.  On the PD mini a tap opens SETUP >
 *     SENSORS on the INA3221 (wb_open_meter());
 *   - PD MINI: its output and SUPPLY's SET A, the current limit the steps
 *     set (`ON 2.00A`), a tap SET A's keypad (rcur_edit()); answering,
 *     and not beside a rail fed from elsewhere: with
 *     its output off an INA3221 window that reads the rail at 3.0V or
 *     more (SERVO_LIMRUN_RAIL_MIN_MV) is fed by another supply, which the
 *     steps would switch the PD mini on beside;
 *   - STEPS: a step or the brown-out walk chosen, each step inside
 *     SUPPLY's caps.  A step past 6.0V reads `TAP: HV WARNING`: the hold
 *     is then a tap that opens the HV warning, whose own 2s hold fires;
 *   - RANGE: the run's ends either side of PULSE CENTER.  A tap opens
 *     TEST's list on its RANGE row;
 *   - ANGLE: the angle source; with ANGLE SOURCE NODE the hinge of NODE
 *     AXIS too steep is red and refuses the hold, the node not linked,
 *     not calibrated or its cell low amber (servo_angle_node.c);
 *   - ARM: ARMED, no limit run or AUTO under way, no report on its way;
 *   - LOG: USER LOGS, ON or OFF, amber while OFF: a run then writes no
 *     file.  A tap switches it and saves it, the one setting SETUP > SD
 *     CARD, LIMIT RUN's and RUDDER AUTO's lists show; under a run or the
 *     steps a tap is refused, the run keeps the state it started with.
 *
 * The hold fixes NOT ARMED and a port's PORT PWM off on a SAFE bench
 * itself (amber, `START ARMS`, `START SWITCHES IT ON`); every other text
 * is red and refuses it (test_hold_blocked()).  The PD mini's output is
 * the run's to switch, at each step's voltage: its row reads `START
 * SWITCHES IT ON` while it is off.
 *
 * When the hold fires the run's settings are read (test_cfg()) and the
 * steps begin (servo_start_seq.h): PORT PWM on a port, ARM, ARMED within
 * 500ms, then the run on those settings with the meter and the angle
 * source read again.  A failed step switches every output off and names
 * itself.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "link_pages_prog.h"
#include "prog_choice.h"
#include "prog_registry.h"
#include "sensors_rows.h"
#include "servo_angle_pick.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "srvn_screen.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_plot.h"
#include "ui_setlist.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/* ------------------------------------------------------------ the checks */

/** @brief The gate's checks, in test_why()'s order. */
enum {
    CK_NOT_ARMED = 0, /**< not ARMED                                   */
    CK_LIMIT,         /**< a limit run runs                            */
    CK_AUTO,          /**< AUTO runs                                   */
    CK_CARRIER,       /**< the rbmod carrier's PROG PORT: 5V fixed     */
    CK_PWM,           /**< a port's pulse off, or a session holding it */
    CK_BUSY,          /**< a report still on its way to the card       */
    CK_NO_STEPS,      /**< no step and no brown-out walk               */
    CK_NO_SUPPLY,     /**< no PD mini answering                        */
    CK_FED,           /**< the rail live with the PD mini's output off */
    CK_ENDS,          /**< the ends not either side of PULSE CENTER    */
    CK_CAP,           /**< a step outside SUPPLY's caps                */
    CK_HINGE,         /**< the angle node's hinge too steep            */
    CK_NODE,          /**< a node port: SERVO NODE > TEST's run on it  */
    CK_COUNT          /**< the count                                   */
};

/** @brief CK_NODE's line, the node's own words for the refusal. */
static char s_node_why[128];

/**
 * @brief Why SERVO NODE > TEST takes no run on the target's node port now
 *        (srvn_screen_test_port()): the pick's reasons first.
 * @return the line in s_node_why; NULL when it takes one
 */
static const char *node_why(void)
{
    const unsigned k = servo_node_target();
    if (servo_node_target_refusal(k, s_node_why, sizeof(s_node_why))) {
        return s_node_why;
    }
    const char *slew = srn_busy_why();
    slew = slew != NULL ? slew : nr_slew_why();
    if (slew != NULL) {
        snprintf(s_node_why, sizeof(s_node_why), "%s", slew);
        return s_node_why;
    }
    return srvn_screen_test_port(k, s.test_hv, false, s_node_why,
                                 sizeof(s_node_why));
}

const char *test_node_line(void)
{
    return s_node_why;
}

/**
 * @brief Whether check @p k is the local bench's alone, met on a node
 *        port: SERVO NODE > TEST's run arms the node, switches its rail and
 *        sets its set points itself.
 * @param k the check
 * @return true when check @p k is the local bench's alone, met on a node port
 */
static bool node_skips(int k)
{
    return k == CK_NOT_ARMED || k == CK_CARRIER || k == CK_PWM
           || k == CK_NO_SUPPLY || k == CK_FED || k == CK_CAP;
}

/** @brief Whether the tester drives a PROG PORT.
 *  @return true when the tester drives a PROG PORT */
static bool port_target(void)
{
    const svs_told_t *told = svs_told();
    return told->drive_target >= 1u && told->drive_target <= LINK_PG_PORTS_MAX;
}

/** @brief Whether a PD mini answers that the steps set: not the panel's
 *         model.  @return true when a PD mini answers that the steps set */
static bool pd_real(void)
{
    const svs_told_t *told = svs_told();
    return told->have_sup && told->sup.online && !supply_screen_model();
}

/**
 * @brief Whether the servo rail is fed from elsewhere: the PD mini's
 *        output off, and the INA3221, the rail's meter, reads it at
 *        SERVO_LIMRUN_RAIL_MIN_MV or more.
 * @return true then; false without a window
 */
static bool fed_elsewhere(void)
{
    const svs_told_t *told = svs_told();
    return pd_real() && !told->sup.output
           && told->source == SERVO_SOURCE_INA3221
           && told->have_win && told->win.voltage
           && told->win.mean_mv >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV;
}

_Static_assert(CK_COUNT < (int)SERVO_RUN_WHY_MAX,
               "servo_run_blocked() holds every check and the target's");

int test_checks(void)
{
    return CK_COUNT;
}

const char *test_check(int k)
{
    const svs_told_t *told = svs_told();
    if (nr_on() && node_skips(k)) {
        return NULL;
    }
    switch (k) {
    case CK_NODE:
        return nr_on() ? node_why() : NULL;
    case CK_NOT_ARMED:
        return !value_live() ? ui_servo_str(SERVO_STR_START_NOT_ARMED)
                             : NULL;
    case CK_LIMIT:
        return svs_lim_running()
                   ? ui_servo_str(SERVO_STR_START_LIMIT_RUNS) : NULL;
    case CK_AUTO:
        return svs_rauto_running()
                   ? ui_servo_str(SERVO_STR_START_AUTO_RUNS) : NULL;
    case CK_CARRIER:
        /* The rbmod carrier's programming port: the steps' voltages reach
         * the servo rails, not the port, whatever its PROG 5V reads. */
        return (prog_choice_carrier() && prog_choice_port() != 0u)
                   ? ui_servo_str(SERVO_STR_START_PROG_STEPS) : NULL;
    case CK_PWM:
        /* A port off the carrier: its pulse, which a programmer holding
         * the port takes away too. */
        return (port_target() && !prog_choice_carrier()
                && (!told->drive_pwm || prog_reg_servo_holds()))
                   ? lim_pwm_why() : NULL;
    case CK_BUSY:
        return svs_run_files_busy()
                   ? ui_servo_str(SERVO_STR_START_BUSY) : NULL;
    case CK_NO_STEPS:
        return (test_steps(NULL) == 0u
                && !settings_get_bool(SET_SERVO_BROWNOUT))
                   ? ui_servo_str(SERVO_STR_START_NO_STEPS) : NULL;
    case CK_NO_SUPPLY:
        return (!told->have_sup || !told->sup.online)
                   ? ui_servo_str(SERVO_STR_START_NO_SUPPLY) : NULL;
    case CK_FED:
        return fed_elsewhere() ? TR(TST_RAIL_FED) : NULL;
    case CK_ENDS: {
        uint16_t lo, hi;
        test_ends(&lo, &hi);
        return !(lo < s.center_us && s.center_us < hi)
                   ? ui_servo_str(SERVO_STR_START_BAD_ENDS) : NULL;
    }
    case CK_CAP: {
        /* A step the supply's caps do not reach: refused here, before a
         * warning names a voltage the run would not use. */
        float v[SERVO_TEST_STEPS_MAX];
        const uint8_t n = test_steps(v);
        const supply_caps_t caps = supply_screen_caps();
        for (uint8_t i = 0; i < n; ++i) {
            if (v[i] > caps.v_max + 0.001f || v[i] < caps.v_min - 0.001f) {
                return ui_servo_str(SERVO_STR_START_ABOVE_CAP);
            }
        }
        return NULL;
    }
    case CK_HINGE:
        /* ANGLE SOURCE NODE with the hinge of NODE AXIS too steep: the
         * angle a run would read is not measurable. */
        return angle_node_hold_why(false);
    default:
        return NULL;
    }
}

const char *test_why(void)
{
    return svs_gate_first(SERVO_RUN_TEST);
}

/* -------------------------------------------------------------- the rows */

test_row_t test_row_of(const char *why)
{
    if (why == NULL) {
        return TRR_COUNT;
    }
    if (why == s_node_why) {
        return TRR_PORT;            /* the node port's run */
    }
    /* Each text of the gate, by the row it belongs to.  A text is the
     * table's own string, so the pointers compare. */
    const char *const port[] = {
        ui_servo_str(SERVO_STR_START_PROG_STEPS), TR(OUT_PORT_HELD),
        TR(SV_LIM_PWM_SAFE), TR(SV_LIM_PWM_OFF), TR(SV_LIM_PWM_OFF_ARMED),
        ui_servo_str(SERVO_STR_START_PROG_5V),
    };
    const char *const pd[] = {
        ui_servo_str(SERVO_STR_START_NO_SUPPLY), TR(TST_RAIL_FED),
    };
    const char *const steps[] = {
        ui_servo_str(SERVO_STR_START_NO_STEPS),
        ui_servo_str(SERVO_STR_START_ABOVE_CAP),
    };
    const char *const arm[] = {
        ui_servo_str(SERVO_STR_START_NOT_ARMED),
        ui_servo_str(SERVO_STR_START_LIMIT_RUNS),
        ui_servo_str(SERVO_STR_START_AUTO_RUNS),
        ui_servo_str(SERVO_STR_START_BUSY),
    };
    const struct {
        const char *const *t;
        size_t n;
        test_row_t row;
    } k_own[] = {
        { port, sizeof(port) / sizeof(port[0]), TRR_PORT },
        { pd, sizeof(pd) / sizeof(pd[0]), TRR_PD },
        { steps, sizeof(steps) / sizeof(steps[0]), TRR_STEPS },
        { arm, sizeof(arm) / sizeof(arm[0]), TRR_ARM },
    };
    for (size_t g = 0; g < sizeof(k_own) / sizeof(k_own[0]); ++g) {
        for (size_t i = 0; i < k_own[g].n; ++i) {
            if (why == k_own[g].t[i]) {
                return k_own[g].row;
            }
        }
    }
    if (why == ui_servo_str(SERVO_STR_START_BAD_ENDS)) {
        return TRR_RANGE;
    }
    if (why == TR(RA_NODE_STEEP)) {
        return TRR_ANGLE;
    }
    return TRR_COUNT;
}

bool test_seq_fixes(const char *why)
{
    if (why == NULL) {
        return false;
    }
    if (why == ui_servo_str(SERVO_STR_START_NOT_ARMED)) {
        return true;
    }
    if (!svs_bench_safe()) {
        return false;
    }
    if (why == TR(SV_LIM_PWM_OFF)) {
        return !target_locked_by_bench(SET_SERVO_PORT_PWM);
    }
    /* The pulse comes on while SAFE: the read-back waits for it. */
    return why == TR(SV_LIM_PWM_SAFE);
}

const char *test_hold_blocked(test_row_t *row)
{
    int r = (int)TRR_COUNT;
    const char *why = svs_gate_hold(SERVO_RUN_TEST, &r);
    if (why != NULL && row != NULL) {
        *row = (test_row_t)r;
    }
    return why;
}

/**
 * @brief Whether a tap on METER opens SETUP > SENSORS: no run under way,
 *        and one started now would read the PD mini, not the INA3221 nor
 *        the panel's model.
 * @return true when a tap on METER opens SETUP > SENSORS
 */
static bool meter_opens(void)
{
    return !svs_test_running() && !test_on_ina_now()
           && !supply_screen_model();
}

/**
 * @brief Each row's label; PD MINI and ARM are the bench's own words.
 * @param i the row, TRR_*
 * @return the label; SERVO NODE's rail in PD MINI's place on a node port
 */
static const char *row_label(int i)
{
    switch ((test_row_t)i) {
    case TRR_PORT:  return TR(SVH_PORT);
    case TRR_METER: return TR(RDY_METER);
    case TRR_ANGLE: return TR(RDY_ANGLE);
    case TRR_PD:    return nr_on() ? TR(SND_RAIL) : "PD MINI";
    case TRR_STEPS: return TR(TST_STEPS);
    case TRR_RANGE: return TR(RDY_RANGE);
    case TRR_LOG:   return TR(RDY_LOG);
    default:        return TR(RDY_L_ARM);
    }
}

/**
 * @brief A met row's value: what it holds now, or as the run under way
 *        started.
 * @param i the row
 * @param b where it goes
 * @param n its size
 * @param st receives RDY_LIVE where an output is live through it
 */
static void met_value(int i, char *b, size_t n, uint8_t *st)
{
    const bool running = svs_test_running();
    const servo_test_cfg_t *rc = &svs_test()->cfg;
    b[0] = '\0';
    if (nr_on() && (i == TRR_METER || i == TRR_PD)) {
        /* A node port: its windows; the node's rail, which the run
         * switches and sets itself. */
        (void)nr_value(i == TRR_METER ? NR_ROW_METER : NR_ROW_RAIL, b, n);
        return;
    }
    switch ((test_row_t)i) {
    case TRR_PORT:
        (void)ready_port_line(b, n);
        break;
    case TRR_METER:
        if (running ? rc->meter.kind == (uint8_t)SERVO_TEST_METER_INA3221
                    : test_on_ina_now()) {
            if (running) {
                snprintf(b, n, "%s", rc->meter.name);
            } else {
                (void)sensors_rows_meter(b, n);
            }
        } else if (running ? rc->model : supply_screen_model()) {
            snprintf(b, n, "%s", TR(SV_METER_MODEL));
        } else {
            snprintf(b, n, "PD MINI");
        }
        break;
    case TRR_PD: {
        /* The output and SET A, the limit the steps set: the run's own
         * while it runs. */
        char a[16];
        rcur_amps(a, sizeof(a), running ? rc->i_limit
                                        : supply_screen_set_i());
        snprintf(b, n, "%s %s",
                 supply_screen_model() ? TR(SV_METER_MODEL)
                                       : ui_on_off(svs_told()->sup.output),
                 a);
        break;
    }
    case TRR_STEPS:
        if (running) {
            test_steps_text(b, n, rc->steps_v, rc->step_count,
                            rc->brownout);
        } else {
            float v[SERVO_TEST_STEPS_MAX];
            const uint8_t k = test_steps(v);
            test_steps_text(b, n, v, k,
                            settings_get_bool(SET_SERVO_BROWNOUT));
        }
        break;
    case TRR_RANGE: {
        uint16_t lo = rc->end_lo_us, hi = rc->end_hi_us;
        if (!running) {
            test_ends(&lo, &hi);
        }
        snprintf(b, n, "%u-%uus", (unsigned)lo, (unsigned)hi);
        break;
    }
    default:
        snprintf(b, n, "%s", TR(RDY_V_ARMED));
        *st = (uint8_t)RDY_LIVE;
        break;
    }
}

bool test_ready_row(int i, rdy_row_t *r)
{
    if (r == NULL || i < 0 || i >= (int)TRR_COUNT) {
        return false;
    }
    memset(r, 0, sizeof(*r));
    r->label = row_label(i);
    if (i == TRR_ANGLE) {
        /* The source the run reads, as it started while it runs; no check
         * of the gate belongs to it. */
        const servo_test_cfg_t *rc = &svs_test()->cfg;
        char name[24];
        const bool running = svs_test_running();
        angle_pick_run_row(r, running ? servo_test_enc_source(rc)
                                      : enc_name(name, sizeof(name)),
                           running ? rc->enc_on : enc_on_now());
        if (!running) {
            /* The angle node's state: its hinge too steep red (CK_HINGE),
             * the rest amber. */
            angle_node_row(r, false);
            r->fix = r->st != (uint8_t)RDY_BAD || angle_fixable(r->why);
        }
        return true;
    }
    if (i == TRR_LOG) {
        /* USER LOGS, as the run under way started; no check of the gate
         * belongs to it.  OFF needs nothing: the run writes no file. */
        const bool on = svs_test_running()
                            ? !svs_run_file(PEEK_TEST)->off
                            : settings_get_bool(SET_LOG_USER);
        r->st  = (uint8_t)(on ? RDY_OK : RDY_OPT);
        r->fix = true;
        snprintf(r->value, sizeof(r->value), "%s", ui_on_off(on));
        return true;
    }
    const bool running = svs_test_running();
    svs_gate_row_t g;
    svs_gate_row(SERVO_RUN_TEST, i, &g);
    const char *mine = g.why;
    if (g.waits) {
        /* ARM waits on the reason that refuses the hold. */
        r->st  = (uint8_t)RDY_IDLE;
        r->why = mine;
        snprintf(r->value, sizeof(r->value), "--");
    } else if (g.amber) {
        r->st  = (uint8_t)RDY_SEQ;
        r->why = mine;
        svs_row_amber_value(r->value, sizeof(r->value), i == TRR_ARM, false);
    } else if (mine != NULL) {
        /* The whole text for the band, its tag on the row. */
        r->st = (uint8_t)RDY_BAD;
        ready_set_why(r, mine);
    } else if (!running && i == TRR_PD && pd_real()
               && !svs_told()->sup.output) {
        /* The run's first step switches it on at its own voltage, at
         * SET A. */
        r->st = (uint8_t)RDY_SEQ;
        rcur_seq(r->value, sizeof(r->value), true);
    } else if (!running && i == TRR_STEPS && test_needs_hv()) {
        /* A step past 6.0V: the HV warning's hold starts it. */
        r->st = (uint8_t)RDY_WARN;
        ready_set_why(r, TR(SV_TAP_HV));
    } else {
        r->st = (uint8_t)RDY_OK;
        met_value(i, r->value, sizeof(r->value), &r->st);
    }
    /* The rows a tap fixes: PORT and RANGE always, STEPS refused or past
     * 6.0V, PD MINI's SET A on its keypad unless a text refuses, METER on
     * SETUP while the run would not read the INA3221 nor the model. */
    r->fix = (i == TRR_PORT && (r->st != (uint8_t)RDY_BAD
                                || ready_port_fix(r->why)))
             || i == TRR_RANGE
             || (i == TRR_STEPS && (r->st == (uint8_t)RDY_BAD
                                    || r->why == TR(SV_TAP_HV)))
             || (i == TRR_PD && r->st != (uint8_t)RDY_BAD)
             || (i == TRR_METER && meter_opens());
    if (i == TRR_PD && nr_on()) {
        svs_row_supply_on(r);
    } else if (i == TRR_PD && svs_pd_output_on()) {
        char a[16];
        rcur_amps(a, sizeof(a), running ? svs_test()->cfg.i_limit
                                        : supply_screen_set_i());
        ready_say_on(r, ui_on_off(1), a);
    } else if (i == TRR_ARM) {
        svs_row_bench_on(r, true);
    }
    return true;
}

/** @brief A tap on LOG: USER LOGS switched and saved; refused in the alert
 *         band under a run or the steps, which keep the state they
 *         started with. */
static void log_tap(void)
{
    if (svs_test_running() || svs_seq_busy()) {
        char line[128];
        snprintf(line, sizeof(line), TR(RDY_BAND), TR(RDY_LOG),
                 TR(RDY_LOG_RUN));
        ui_router_set_alert(line);
        return;
    }
    settings_set(SET_LOG_USER, settings_get_bool(SET_LOG_USER) ? 0.0f : 1.0f);
    settings_request_save();
    ++s.test_rev;
    ++s.ctrl_rev;
}

/** @brief A tap on RANGE: TEST's list on its RANGE row, or why the list
 *         stays shut in the alert band. */
static void range_tap(void)
{
    if (svs_list_refused() != NULL) {
        ui_action_refused(svs_list_refused());
        return;
    }
    svs_list_open();
    if (svs_list_shown()) {
        ui_setlist_scroll_to(&s.sl, SVS_TEST_ROW_RANGE);
    }
}

void test_ready_tap(int i)
{
    rdy_row_t r;
    if (!test_ready_row(i, &r)) {
        return;
    }
    if (i == TRR_LOG) {
        log_tap();
        return;
    }
    /* Nothing changes under a run or the steps: the rows as they
     * started. */
    if (svs_test_running() || svs_seq_busy()) {
        return;
    }
    if (i == TRR_PORT) {
        port_list_open();
        return;
    }
    if (i == TRR_ANGLE) {
        angle_pick_open();
        return;
    }
    if (i == TRR_PD && r.fix) {
        rcur_edit();                /* SET A, the steps' current limit */
        return;
    }
    if (i == TRR_METER && r.fix) {
        wb_open_meter();            /* SETUP > SENSORS, the INA3221 */
        return;
    }
    if (i == TRR_RANGE) {
        range_tap();
        return;
    }
    if (i == TRR_STEPS && r.fix) {
        if (svs_press_held()) {
            ui_action_refused(TR(FOOT_PRESS_HELD));
        } else if (r.why == TR(SV_TAP_HV)) {
            ask_hv_test();
        } else if (svs_list_refused() != NULL) {
            ui_action_refused(svs_list_refused());
        } else {
            svs_list_open();        /* the list at its steps */
        }
        return;
    }
    /* ARM behind its dash waits on another row, which names the reason. */
    if (r.why != NULL && r.st != (uint8_t)RDY_SEQ
        && !(i == (int)TRR_ARM && r.st == (uint8_t)RDY_IDLE)) {
        char line[128];
        snprintf(line, sizeof(line), TR(RDY_BAND), r.label, r.why);
        ui_router_set_alert(line);
    }
}

/* -------------------------------------------------------------- the hold */

/** @brief ARM + START's hold: the press on the footer's button is the
 *         overlay's (OP_TEST_START). */
typedef struct {
    ui_hold_t hold;        /**< the hold                                 */
    bool      down;        /**< a finger is on it, the hold not fired    */
    servo_test_cfg_t snap; /**< the run's settings as they read when the
                                hold fired, which the run starts on after
                                the steps                                */
} test_hold_t;

/** @brief The one instance. */
static test_hold_t s_hold;

void test_hold_reset(void)
{
    memset(&s_hold, 0, sizeof(s_hold));
}

bool test_hold_is_down(void)
{
    return s_hold.down;
}

bool test_hold_begun(void)
{
    return s_hold.down || s_hold.hold.held_s > 0.0f;
}

void test_hold_drop(void)
{
    ui_hold_reset(&s_hold.hold);
    s_hold.down = false;
}

bool test_hold_rest(const touch_event_t *evt, bool up)
{
    if (!s_hold.down) {
        return false;
    }
    if (!up) {
        /* A finger that leaves ARM + START abandons the hold. */
        if (gfx_rect_contains(test_start_rect(), evt->point.x, evt->point.y)
            || !ui_hold_leave(&s_hold.hold)) {
            return true;
        }
    } else {
        (void)ui_hold_end(&s_hold.hold, evt, test_start_rect());
    }
    s_hold.down = false;
    ++s.test_rev;
    ++s.arm_rev;
    ov_let_go();
    return true;
}

/**
 * @brief The run started on the settings the hold read, once the steps
 *        have armed the bench: the gate asked again on the bench now.
 * @param why receives the refusal, for the failure's line
 * @return whether the run took it
 */
static bool start_now(const char **why)
{
    *why = test_why();
    if (*why != NULL) {
        return false;
    }
    servo_test_cfg_t c = s_hold.snap;
    test_cfg_bench(&c);
    if (!test_launch(&c)) {
        *why = ui_servo_str((servo_str_t)test_refusal());
        return false;
    }
    return true;
}

/** @brief The steps' frame on TEST, and the run on their last. */
static void seq_step(void)
{
    if (s.fn != SERVO_FN_TEST || !svs_seq_busy()) {
        return;
    }
    if (svs_seq_frame(test_hold_blocked(NULL))) {
        const char *why = NULL;
        const bool ok = start_now(&why);
        svs_seq_started(ok, why);
    }
}

void test_hold_fired(void)
{
    /* The hold that fired is spent, whatever comes of it: a press the
     * overlay let go of never reaches ui_hold_end().  Its flash runs on. */
    ui_hold_spend(&s_hold.hold);
    s_hold.down = false;
    test_refusal_clear();
    ++s.test_rev;
    ++s.arm_rev;
    ++s.ctrl_rev;
    if (test_hold_blocked(NULL) != NULL || svs_seq_busy()) {
        return;
    }
    if (nr_on()) {
        /* A node port: the hold is the START of SERVO NODE > TEST's run on
         * it, which shows there (srvn_test_run.h). */
        if (srvn_screen_test_port(servo_node_target(), s.test_hv, true,
                                  s_node_why, sizeof(s_node_why)) != NULL) {
            ui_router_set_alert(s_node_why);
            return;
        }
        close_panels();
        svs_run_went();
        if (!servo_run_own()) {
            ui_router_goto(SCREEN_SERVO_NODE);
        }
        return;
    }
    /* The settings as they read now: the run starts on these whatever
     * changes while the steps take their time. */
    test_cfg(&s_hold.snap);
    close_panels();
    if (svs_seq_begin()) {
        seq_step();             /* an ARMED bench starts at once */
    }
}

bool test_hold_down(const touch_event_t *evt)
{
    if (evt == NULL
        || !gfx_rect_contains(test_start_rect(), evt->point.x,
                              evt->point.y)) {
        return false;
    }
    /* STOP TEST, and a stop of the steps, at once on the press, every
     * output off. */
    if (servo_run_stop()) {
        return true;
    }
    if (s.ov_have) {
        return true;                    /* one press at a time */
    }
    ov_take(evt, OP_TEST_START, -1);
    /* A hold, unless a row refuses it (a tap says why) or a step is past
     * 6.0V (a tap opens the HV warning, whose hold starts it). */
    test_refusal_clear();
    if (test_hold_blocked(NULL) == NULL && !test_needs_hv()) {
        s_hold.down = true;
        servo_run_press(&s_hold.hold, TX_HOLD_HINT_TEST, false);
    }
    ++s.test_rev;
    ++s.arm_rev;
    return true;
}

void test_frame(float dt_s)
{
    if (s_hold.down) {
        ++s.test_rev;
        ++s.arm_rev;
        /* A row that turns red under the hold drops it: the hold fires
         * only on a bench that may start. */
        if (test_hold_blocked(NULL) != NULL && ui_hold_leave(&s_hold.hold)) {
            s_hold.down = false;
        } else if (ui_hold_tick(&s_hold.hold, dt_s)) {
            ov_let_go();
            s_hold.down = false;    /* the press is spent, taken or not */
            (void)servo_run_start(&s_hold.hold);
        }
    }
    if (ui_hold_flashing(&s_hold.hold)) {
        ui_hold_flash_step(&s_hold.hold, dt_s);
        ++s.arm_rev;                    /* the frames of the flash */
    }
    seq_step();
    test_tick();
}

void test_draw_hold(gfx_canvas_t *c)
{
    const bool running = svs_test_running();
    const bool seq = svs_seq_busy();
    char label[40];
    ui_action_t now = UI_ACTION_AVAILABLE;
    if (running) {
        snprintf(label, sizeof(label), "%s", TR(SV_STOP_TEST));
        now = UI_ACTION_ACTIVE;
    } else if (seq) {
        (void)svs_seq_label(label, sizeof(label));
        now = UI_ACTION_WAITING;
    } else {
        snprintf(label, sizeof(label), "%s",
                 test_needs_hv() ? TR(SV_TAP_HV) : TR(RA_START));
    }
    /* The fade runs from green to the amber of the steps the hold
     * starts. */
    ui_action_hold(c, test_start_rect(), label, now, UI_ACTION_WAITING,
                   &s_hold.hold, s.ov_have && s.ov_pressed == OP_TEST_START,
                   running || seq || test_hold_blocked(NULL) == NULL,
                   SV_FONT_LABEL);
}

void test_draw_plot(gfx_canvas_t *c)
{
    svs_power_view(c, test_plot_rect());
}
