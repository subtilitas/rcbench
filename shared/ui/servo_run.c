/**
 * @file
 * @brief The one interface over RUDDER AUTO, LIMIT RUN, TEST and CENTER;
 *        see servo_run.h.
 *
 * The runs' steps stay where they are: servo_rudder_auto_run.c,
 * servo_limit_panel.c, servo_test_ready.c with servo_test_panel.c, and
 * srvn_test_tab.c for TEST on a servo node port; what a run asks is in
 * servo_run_ask.c and its end in servo_run_result.c.  This file holds the
 * configuration a caller handed over, what it stands in for, and the hold
 * that may start the run.
 *
 * A configuration reaches the runs through the values they read anyway:
 * settings lent (settings_lend()), the profile and the modes in the
 * screen's state, the active servo, and the function shown.  So the
 * checks, the engines and the firmware's glue see one set of values, and no
 * run has a second way to read them.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "outputs.h"
#include "plane_screen.h"
#include "port_ref.h"
#include "servo_active.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "settings.h"
#include "srvn_screen.h"
#include "srvn_test.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief The least distance of PULSE MIN and MAX from PULSE CENTER, us, and
 *         the lowest frame rate, Hz: SERVO's keypads and its RATE list. */
#define PULSE_APART_US 50u
#define RATE_MIN_HZ    50u       /**< STANDARD PWM's lowest rate */
/** @brief The supply of RUDDER AUTO and LIMIT RUN, mV. */
#define RUN_MV ((uint16_t)SERVO_LIMRUN_SUPPLY_MV)
/** @brief A standard servo's highest supply, mV: a step past it is HV. */
#define STD_MV 6000u

/** @brief One of TEST's steps. */
typedef struct {
    setting_id_t id;   /**< the setting that chooses it */
    uint16_t     mv;   /**< its voltage, mV             */
} step_t;
/** @brief TEST's steps (servo_range_step_ok()): a setting each. */
static const step_t k_step[] = {
    { SET_SERVO_STEP_48, 4800u }, { SET_SERVO_STEP_60, 6000u },
    { SET_SERVO_STEP_74, 7400u }, { SET_SERVO_STEP_84, 8400u },
};
/** @brief How many. */
#define STEPS (sizeof(k_step) / sizeof(k_step[0]))

/** @brief What a configuration stands in for, put back at its end. */
typedef struct {
    int      type;            /**< the profile's type                    */
    uint16_t min_us;          /**< PULSE MIN, us                         */
    uint16_t center_us;       /**< PULSE CENTER, us                      */
    uint16_t max_us;          /**< PULSE MAX, us                         */
    uint16_t frame_hz;        /**< the frame rate, Hz                    */
    int16_t  trim_us;         /**< TRIM                                  */
    bool     reverse;         /**< REVERSE                               */
    bool     test_hv;         /**< HV SERVO                              */
    bool     lim_prog;        /**< LIMIT RUN's mode                      */
    bool     lim_pulses;      /**< SERVO PULSES                          */
    servo_rudder_t geo;       /**< RUDDER's zero and MAX                 */
    uint32_t geo_src;         /**< the source they were taken from       */
    uint8_t  fn;              /**< the function shown                    */
    char     id[SERVO_ID_SIZE];  /**< the active servo, "" none          */
    servo_active_from_t id_from; /**< how it became active               */
    bool     id_printed;      /**< its label was printed                 */
} kept_t;

/** @brief The interface's state. */
typedef struct {
    bool            own;      /**< a configuration is in force           */
    bool            giving;   /**< released: its values go back          */
    bool            entered;  /**< a SERVO screen took the function over */
    servo_run_cfg_t cfg;      /**< the configuration                     */
    kept_t          kept;     /**< what it stands in for                 */
    bool            wait;     /**< the hold went, the node's port is set up */
    bool            unset;    /**< it was not: the start came to no run   */
    unsigned        idle;     /**< frames without a tick                 */
    ui_hold_t      *press;    /**< the hold that may start the run       */
    bool            press_hv; /**< it stands on the HV warning           */
    bool            asked;    /**< a start was asked                     */
    bool            went;     /**< and the engine took it                */
    char            refused[128]; /**< why the last start was refused, ""
                                   for one that was not                  */
    bool            pressed;  /**< the next stop is one a person pressed */
    bool            by_person; /**< the last stop was                    */
    bool            watch;    /**< its start is watched, up to the pulse  */
    uint16_t        cut;      /**< what of the bench ended the set-up, a
                                   servo_run_code_t; 0 nothing            */
    bool            quiet;    /**< quiet_ma is this start's               */
    uint16_t        quiet_ma; /**< the rail's current before the pulse, mA */
} run_if_t;

/** @brief The one instance. */
static run_if_t taken;

/** @brief What one hold on CENTER still covers (servo_run_center_next()):
 *         kept over the configurations of its ports. */
typedef struct {
    bool     open;       /**< a hold's row is not cut                    */
    bool     rested;     /**< its last CENTER ended at rest              */
    bool     next;       /**< the one now went without a hold of its own */
    uint32_t end_ms;     /**< when, ms                                   */
    uint32_t rested_ms;  /**< the same, or when a node's port was back   */
    uint32_t nav;        /**< the router's changes of screen by then     */
    uint16_t ports;      /**< the ports it had, bit 0 port 1             */
    bool     node;       /**< they are a servo node's                    */
    uint16_t cut;        /**< what of the bench cut it, a
                              servo_run_code_t; 0 nothing                */
} center_row_t;

/** @brief A node's port goes back before the row's next: this long at most,
 *         ms.  At 140ms a way it takes 3 to 6s. */
#define ROW_BACK_MS 30000u

/** @brief The one row. */
static center_row_t row;

/* ---------------------------------------------------------- the kind */

/**
 * @brief The function screen of a run.
 * @param kind the run
 * @return the function
 */
static servo_fn_t fn_of(servo_run_kind_t kind)
{
    return kind == SERVO_RUN_RAUTO  ? SERVO_FN_RAUTO
           : kind == SERVO_RUN_TEST ? SERVO_FN_TEST
                                    : SERVO_FN_LIMRUN;
}

servo_run_kind_t servo_run_kind(void)
{
    if (taken.own && !taken.giving) {
        return taken.cfg.kind;
    }
    switch ((servo_fn_t)s.fn) {
    case SERVO_FN_RAUTO:  return SERVO_RUN_RAUTO;
    case SERVO_FN_LIMRUN: return SERVO_RUN_LIMIT;
    case SERVO_FN_TEST:   return SERVO_RUN_TEST;
    default:              return SERVO_RUN_KINDS;
    }
}

/**
 * @brief Whether @p kind is SERVO NODE > TEST's run: TEST with a servo node
 *        port as the target.
 * @param kind the run
 * @return true then
 */
static bool on_node_test(servo_run_kind_t kind)
{
    return kind == SERVO_RUN_TEST && nr_on();
}

/**
 * @brief Whether the run of @p kind is under way, wherever it runs.
 * @param kind the run
 * @return true then
 */
static bool going(servo_run_kind_t kind)
{
    return on_node_test(kind) ? snt_running(srvn_screen_test_run())
                              : svs_run_going(kind);
}

/**
 * @brief Whether anything of a run is left: the steps, a run, the
 *        programmer's LEAVE, a line for the card or the logger's answer.
 * @return true while there is
 */
static bool anything_left(void)
{
    return taken.wait || srn_working() || svs_seq_busy()
           || svs_run_going(SERVO_RUN_RAUTO) || svs_run_going(SERVO_RUN_LIMIT) || svs_run_going(SERVO_RUN_TEST)
           || s.lim_leaving || s.lim_end_due || s.ra.leaving || s.ra.end_due
           || !servo_test_drained(&s.test) || !servo_limrun_drained(&s.lim)
           || !servo_rauto_drained(&s.ra.run) || s.logger_busy
           || srvn_screen_test_busy();
}

/* ----------------------------------------------- CENTER's row of ports */

/** @brief The port of the configuration in force as a bit of the row. */
static uint16_t row_bit(void)
{
    return (uint16_t)(taken.cfg.port > 0u ? 1u << (taken.cfg.port - 1u) : 0u);
}

/** @brief A CENTER went by a hold (@p held) or by the row: its port is in
 *         the row, which waits for its end. */
static void row_went(bool held)
{
    if (!taken.own || taken.cfg.kind != SERVO_RUN_CENTER) {
        row.open = false;
        return;
    }
    if (held) {
        row.ports = 0u;
        row.node = taken.cfg.node;
        row.nav = ui_router_navigations();
    }
    row.open = true;
    row.rested = false;
    row.next = !held;
    row.cut = 0u;
    row.ports |= row_bit();
}

/** @brief The CENTER of the row ended: at rest the row waits for its next
 *         port, any other end cuts it. */
static void row_follow(void)
{
    if (!row.open || row.rested || !taken.own || !taken.asked
        || taken.wait || svs_seq_busy() || going(taken.cfg.kind)) {
        return;
    }
    servo_run_result_t r;
    row.rested = servo_run_result(&r) && r.verdict == SERVO_RUN_V_FOUND;
    row.open = row.rested;
    row.rested_ms = row.end_ms = test_now();
}

/** @brief The node's port comes to no run: everything off, its way back. */
static void prep_end(void);

/** @brief Whether what starts, or runs, is on a servo node port.
 *  @return true then */
static bool on_node(void)
{
    return taken.own ? taken.cfg.node : nr_on();
}

/** @brief The start or the run under way ends by the bench.
 *  @param code the reason */
static void watch_cut(servo_run_code_t code)
{
    taken.by_person = false;
    if (taken.wait) {
        taken.cut = (uint16_t)code;
        prep_end();
        snprintf(taken.refused, sizeof(taken.refused), "%s",
                 ui_servo_str(servo_test_abort_str(svs_watch_abort(code))));
    }
    if (taken.watch && svs_watch_test_starts()) {
        srvn_screen_test_end(svs_watch_test_end(code));
    }
    test_end_now(svs_watch_abort(code));    /* the steps, or CENTER itself */
    taken.watch = false;
}

/** @brief An OFF a person pressed ends whatever run is under way: its next
 *         CONNECT or ON would switch the output on again.
 *  @return whether one ended */
static bool off_cut(void)
{
    const bool tab = snt_running(srvn_screen_test_run());
    if (!svs_watch_off(taken.wait || tab || servo_screen_start_under_way(),
                       plane_screen_batch_driven())) {
        return false;
    }
    if (row.open) {
        row.cut = (uint16_t)SERVO_RUN_C_SUPPLY_OFF;
        row.open = false;
    }
    if (tab) {
        srvn_screen_test_end(SNT_END_USER);     /* as its STOP TEST */
    }
    watch_cut(SERVO_RUN_C_SUPPLY_OFF);
    return true;
}

/** @brief From the hold to the end of the row a link lost, a fault, a meter
 *         that went silent cuts it in the frame it shows, however short it
 *         is, and the start under way with it: a row of CENTER, and any
 *         run's start on a node port up to its pulse.  What stood before the
 *         hold is none, up to the end of the first port. */
void svs_run_watch(void)
{
    if (off_cut()) {
        return;
    }
    const bool starts = taken.wait || svs_seq_busy()
                        || (taken.watch && svs_watch_test_starts());
    const bool runs = row.open && !row.rested && taken.own
                      && going(taken.cfg.kind);
    taken.watch = taken.watch && (starts || runs);
    const servo_run_code_t lost =
        taken.watch ? svs_watch_code(starts && on_node()) : SERVO_RUN_C_NONE;
    if (lost != SERVO_RUN_C_NONE) {
        row.cut = row.open ? (uint16_t)lost : row.cut;
        row.open = false;
        watch_cut(lost);
        return;
    }
    if (!row.open || !(row.rested || (row.next && taken.own && starts))) {
        return;
    }
    const uint16_t node = row.node ? (uint16_t)srn_row_cut() : 0u;
    if (row.node && row.rested && srn_working()
        && test_now() - row.end_ms < ROW_BACK_MS) {
        row.rested_ms = test_now(); /* the node's port goes back first */
    }
    /* Between two ports a loss under a frame is one too. */
    const servo_run_code_t gone = svs_watch_code(false);
    row.cut = !s.link_up || gone == SERVO_RUN_C_LINK
                          ? (uint16_t)SERVO_RUN_C_LINK
              : node != 0u ? node
              : ui_router_status()->faults != 0u || gone != SERVO_RUN_C_NONE
                  ? (uint16_t)SERVO_RUN_C_FAULT
              : !row.node && svs_watch_silent()
                  ? (uint16_t)SERVO_RUN_C_METER_STALE : 0u;
    row.open = row.cut == 0u;
    if (!row.open && starts) {
        watch_cut((servo_run_code_t)row.cut);
    }
}

bool svs_row_on_node(void)
{
    return row.open && row.node
           && (!row.rested || test_now() - row.rested_ms <= SERVO_RUN_NEXT_MS);
}

servo_run_code_t servo_run_row_cut(void)
{
    return (servo_run_code_t)row.cut;
}

/* ---------------------------------------------- the configuration's check */

/**
 * @brief The port and the servo's id.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t target_why(const servo_run_cfg_t *c)
{
    const unsigned top = c->node ? PORT_REF_NODE_PORTS
                                 : (unsigned)LINK_PG_PORTS_MAX;
    if (c->port > top || (c->port == 0u
                          && (c->node || c->kind == SERVO_RUN_RAUTO))) {
        return SERVO_RUN_CFG_PORT;
    }
    servo_id_t id;
    if (memchr(c->servo_id, '\0', sizeof(c->servo_id)) == NULL
        || (c->servo_id[0] != '\0'
            && !servo_id_parse(c->servo_id, &id))) {
        return SERVO_RUN_CFG_ID;
    }
    return SERVO_RUN_CFG_OK;
}

/**
 * @brief RUDDER AUTO's goals, or none for another kind.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t goals_why(const servo_run_cfg_t *c)
{
    if (c->kind != SERVO_RUN_RAUTO) {
        return (c->goal_deg[0] != 0.0f || c->goal_deg[1] != 0.0f)
                   ? SERVO_RUN_CFG_GOALS
               : c->reserve_pct != 0u ? SERVO_RUN_CFG_RESERVE
               : c->tol_deg != 0.0f   ? SERVO_RUN_CFG_TOL
               : c->length_mm != 0.0f ? SERVO_RUN_CFG_LENGTH
                                      : SERVO_RUN_CFG_OK;
    }
    /* The run counts the tolerance in 0.1°. */
    if (!settings_lendable(SET_RUDDER_TOL, c->tol_deg)
        || fabsf(c->tol_deg * 10.0f - roundf(c->tol_deg * 10.0f)) > 0.01f) {
        return SERVO_RUN_CFG_TOL;
    }
    if (!settings_lendable(SET_RUDDER_DEFL_LO, c->goal_deg[0])
        || !settings_lendable(SET_RUDDER_DEFL_HI, c->goal_deg[1])
        || !servo_rauto_goals_ok(
               c->goal_deg, (uint16_t)lroundf(c->tol_deg * 10.0f))) {
        return SERVO_RUN_CFG_GOALS;
    }
    /* A Hitec servo has no pulse registers to hold a reserve. */
    if (!settings_lendable(SET_RUDDER_MARGIN, (float)c->reserve_pct)
        || (c->family != (uint8_t)SERVO_LIMRUN_FAM_KST
            && c->family != SERVO_RUN_FAMILY_READ && c->reserve_pct != 0u)) {
        return SERVO_RUN_CFG_RESERVE;
    }
    if (!settings_lendable(SET_RUDDER_LEN_MM, c->length_mm)
        || (c->length_mm != 0.0f
            && c->length_mm < SERVO_RUDDER_LEN_MIN_MM)) {
        return SERVO_RUN_CFG_LENGTH;
    }
    return SERVO_RUN_CFG_OK;
}

/**
 * @brief The programmer and LIMIT RUN's mode.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t mode_why(const servo_run_cfg_t *c)
{
    const bool reads = (c->kind == SERVO_RUN_RAUTO
                        || c->kind == SERVO_RUN_LIMIT) && c->port != 0u;
    if (c->family > (reads ? (uint8_t)SERVO_LIMRUN_FAM_HITEC_C : 0u)
        && !(reads && c->family == SERVO_RUN_FAMILY_READ)) {
        return SERVO_RUN_CFG_FAMILY;
    }
    /* OUTPUTS has no programmer; SERVO PULSES are KST's registers. */
    if ((c->program || c->set_pulses)
        && (c->kind != SERVO_RUN_LIMIT || !reads)) {
        return SERVO_RUN_CFG_MODE;
    }
    if (c->set_pulses && c->family != (uint8_t)SERVO_LIMRUN_FAM_KST) {
        return SERVO_RUN_CFG_MODE;
    }
    return SERVO_RUN_CFG_OK;
}

/**
 * @brief What the run asks, and TEST's choices on a servo node port.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t ask_why(const servo_run_cfg_t *c)
{
    const bool rauto = c->kind == SERVO_RUN_RAUTO;
    if ((c->ask_move && !rauto && c->kind != SERVO_RUN_LIMIT)
        || (c->compare && !rauto && !c->program && !c->set_pulses)) {
        return SERVO_RUN_CFG_ASK;
    }
    const servo_ident_t *w = &c->want;
    if (w->known
        && (!c->compare || w->family > (uint8_t)SERVO_LIMRUN_FAM_HITEC_C
            || memchr(w->model, '\0', sizeof(w->model)) == NULL
            || memchr(w->unit, '\0', sizeof(w->unit)) == NULL)) {
        return SERVO_RUN_CFG_WANT;
    }
    const servo_run_node_test_t *t = &c->node_test;
    const bool ok = t->own ? c->kind == SERVO_RUN_TEST && c->node
                                 && t->move < (uint8_t)SNT_MOVES
                                 && srvn_screen_test_sag_ok(t->sag_mv)
                           : t->move == 0u && t->sag_mv == 0u;
    return ok ? SERVO_RUN_CFG_OK : SERVO_RUN_CFG_NODE_TEST;
}

/**
 * @brief The supply and HV SERVO.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t supply_why(const servo_run_cfg_t *c)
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

/**
 * @brief The angle source.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t angle_why(const servo_run_cfg_t *c)
{
    const servo_run_angle_t *a = &c->angle;
    bool ok = false;
    if (!a->own) {
        ok = a->src == 0u && a->axis == 0u && !a->neg;
    } else if (c->kind == SERVO_RUN_CENTER
               || (c->node && c->kind == SERVO_RUN_TEST)) {
        ok = false;                 /* the run reads no angle */
    } else if (a->src == (uint8_t)SERVO_ANGLE_AS5600) {
        ok = a->axis == 0u && !a->neg;
    } else if (a->src == (uint8_t)SERVO_ANGLE_IMU) {
        ok = settings_lendable(SET_IMU_AXIS, (float)a->axis);
    } else if (a->src == (uint8_t)SERVO_ANGLE_NODE) {
        ok = settings_lendable(SET_NOD_AXIS, (float)a->axis);
    }
    return ok ? SERVO_RUN_CFG_OK : SERVO_RUN_CFG_ANGLE;
}

/**
 * @brief The pulse profile: what SERVO's keypads and its RATE list take,
 *        and no profile past its warning but the one in force.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the reason
 */
static servo_run_cfg_err_t profile_why(const servo_run_cfg_t *c)
{
    const servo_run_profile_t *p = &c->profile;
    if (!p->own) {
        return (p->type != 0u || p->min_us != 0u || p->center_us != 0u
                || p->max_us != 0u || p->frame_hz != 0u)
                   ? SERVO_RUN_CFG_PROFILE : SERVO_RUN_CFG_OK;
    }
    if ((c->node && c->kind == SERVO_RUN_TEST) || p->type >= TYPE_COUNT
        || p->min_us + PULSE_APART_US > p->center_us
        || p->center_us + PULSE_APART_US > p->max_us) {
        return SERVO_RUN_CFG_PROFILE;
    }
    /* The range a command carries lies about the center (cmd_range()). */
    const unsigned below = (unsigned)p->center_us - p->min_us;
    const unsigned above = (unsigned)p->max_us - p->center_us;
    const unsigned half = below > above ? below : above;
    if (p->center_us < OUT_FLOOR_US + half
        || p->center_us + half > OUT_CEILING_US || p->frame_hz < RATE_MIN_HZ
        || p->frame_hz
               > max_rate_for(p->type, (uint16_t)(p->center_us + half))) {
        return SERVO_RUN_CFG_PROFILE;
    }
    const bool in_force = (int)p->type == s.type && p->min_us == s.min_us
                          && p->center_us == s.center_us
                          && p->max_us == s.max_us
                          && p->frame_hz == s.frame_hz;
    return dangerous(p->type, p->frame_hz) && !in_force
               ? SERVO_RUN_CFG_WARNING : SERVO_RUN_CFG_OK;
}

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

/**
 * @brief Everything of @p c that the bench has no part in.
 * @param c the configuration
 * @return SERVO_RUN_CFG_OK or the first reason
 */
static servo_run_cfg_err_t cfg_why(const servo_run_cfg_t *c)
{
    if (c == NULL || (int)c->kind < 0 || c->kind >= SERVO_RUN_KINDS) {
        return SERVO_RUN_CFG_ARG;
    }
    servo_run_cfg_err_t e = target_why(c);
    e = (e == SERVO_RUN_CFG_OK && c->node_prep && !c->node)
            ? SERVO_RUN_CFG_PREP : e;
    e = (e != SERVO_RUN_CFG_OK) ? e : mode_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : goals_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : supply_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : angle_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : ask_why(c);
    return (e != SERVO_RUN_CFG_OK) ? e : profile_why(c);
}

/* ----------------------------------------------------- in force and back */

/** @brief The settings a configuration lends. */
typedef struct {
    setting_id_t id[SETTINGS_LEND_MAX];   /**< the settings   */
    float        v[SETTINGS_LEND_MAX];    /**< their values   */
    unsigned     n;                       /**< how many       */
} lends_t;

/**
 * @brief One setting more to lend.
 * @param l the list
 * @param id the setting
 * @param v its value
 */
static void lend(lends_t *l, setting_id_t id, float v)
{
    if (l->n < SETTINGS_LEND_MAX) {
        l->id[l->n] = id;
        l->v[l->n] = v;
        ++l->n;
    }
}

/**
 * @brief The settings @p c lends, PORT PWM left out: the start's steps lend
 *        it (svs_run_port_pwm()).
 * @param c the configuration, checked
 * @param l receives them
 */
static void lends_of(const servo_run_cfg_t *c, lends_t *l)
{
    l->n = 0u;
    lend(l, SET_SERVO_TARGET,
         (float)(c->node ? PORT_REF_TARGET_NODE_FIRST + (int)c->port - 1
                         : (int)c->port));
    /* RUDDER's zero is the person's on the AS5600, kept in the settings:
     * the run's is in the screen's state alone. */
    lend(l, SET_RUDDER_ZERO_KEY, 0.0f);
    lend(l, SET_RUDDER_ZERO_DEG, settings_get(SET_RUDDER_ZERO_DEG));
    if (c->kind == SERVO_RUN_RAUTO) {
        lend(l, SET_RAUTO_FAMILY, (float)svs_run_family_first(c));
        lend(l, SET_RUDDER_DEFL_LO, c->goal_deg[0]);
        lend(l, SET_RUDDER_DEFL_HI, c->goal_deg[1]);
        lend(l, SET_RUDDER_MARGIN, (float)c->reserve_pct);
        lend(l, SET_RUDDER_TOL, c->tol_deg);
        lend(l, SET_RUDDER_LEN_MM, c->length_mm);
    } else if (c->kind == SERVO_RUN_LIMIT || c->kind == SERVO_RUN_CENTER) {
        lend(l, SET_LIMIT_FAMILY, (float)svs_run_family_first(c));
    } else if (c->kind == SERVO_RUN_TEST && c->supply_mv != 0u) {
        for (size_t i = 0; i < STEPS; ++i) {
            lend(l, k_step[i].id, k_step[i].mv == c->supply_mv ? 1.0f : 0.0f);
        }
        lend(l, SET_SERVO_BROWNOUT, 0.0f);
    }
    if (c->angle.own) {
        lend(l, SET_ANGLE_SOURCE, (float)c->angle.src);
        if (c->angle.src == (uint8_t)SERVO_ANGLE_IMU) {
            lend(l, SET_IMU_AXIS, (float)c->angle.axis);
            lend(l, SET_IMU_SIGN, c->angle.neg ? 1.0f : 0.0f);
        } else if (c->angle.src == (uint8_t)SERVO_ANGLE_NODE) {
            lend(l, SET_NOD_AXIS, (float)c->angle.axis);
            lend(l, SET_NOD_SIGN, c->angle.neg ? 1.0f : 0.0f);
        }
    }
}

/** @brief What the configuration stands in for, taken down. */
static void keep(void)
{
    kept_t *k = &taken.kept;
    memset(k, 0, sizeof(*k));
    k->type       = s.type;
    k->min_us     = s.min_us;
    k->center_us  = s.center_us;
    k->max_us     = s.max_us;
    k->frame_hz   = s.frame_hz;
    k->trim_us    = s.trim_us;
    k->reverse    = s.reverse;
    k->test_hv    = s.test_hv;
    k->lim_prog   = s.lim_prog;
    k->lim_pulses = s.lim_pulses;
    k->geo        = *rudder_geo();
    k->geo_src    = s.rud.geo_src;
    /* KST's and HITEC's functions open their session as they show. */
    k->fn = (s.fn == SERVO_FN_KST || s.fn == SERVO_FN_HITEC)
                ? (uint8_t)SERVO_FN_HUB : s.fn;
    const char *id = servo_active_id();
    if (id != NULL) {
        snprintf(k->id, sizeof(k->id), "%s", id);
        k->id_from    = servo_active_from();
        k->id_printed = servo_active_printed();
    }
}

/**
 * @brief The profile's numbers into the screen, the bench SAFE.
 * @param t the type
 * @param us PULSE MIN, CENTER and MAX
 * @param hz the frame rate
 */
static void profile_put(int t, const uint16_t us[3], uint16_t hz)
{
    s.type      = t;
    s.min_us    = us[0];
    s.center_us = us[1];
    s.max_us    = us[2];
    apply_profile(t, hz);
}

/**
 * @brief The servo the files go by.
 * @param id its id, "" for none
 * @param from how it became active
 */
static void servo_put(const char *id, servo_active_from_t from)
{
    if (id[0] != '\0') {
        (void)servo_active_set(id, from, false);
    } else {
        (void)servo_active_clear(false);
    }
}

/** @brief The person's own values back, everything of the run over. */
static void put_back(void)
{
    const kept_t *k = &taken.kept;
    settings_lend_end();
    s.trim_us    = k->trim_us;
    s.reverse    = k->reverse;
    s.test_hv    = k->test_hv;
    s.lim_prog   = k->lim_prog;
    s.lim_pulses = k->lim_pulses;
    /* The settings are the axes' owner: one the run did not lend may have
     * been set meanwhile. */
    servo_screen_set_imu_axis((uint8_t)settings_get_int(SET_IMU_AXIS),
                              settings_get_int(SET_IMU_SIGN) == 1);
    servo_screen_set_node_axis((uint8_t)settings_get_int(SET_NOD_AXIS),
                               settings_get_int(SET_NOD_SIGN) == 1);
    s.rud.geo     = k->geo;
    s.rud.geo_src = k->geo_src;
    const uint16_t us[3] = { k->min_us, k->center_us, k->max_us };
    profile_put(k->type, us, k->frame_hz);
    servo_put(k->id, k->id_from);
    if (k->id_printed) {
        servo_active_set_printed();
    }
    if (taken.cfg.kind == SERVO_RUN_CENTER) {
        servo_limrun_init(&s.lim);  /* no LIMIT RUN's end to show */
    }
    const bool show = !taken.entered;
    const uint8_t fn = k->fn;
    memset(&taken, 0, sizeof(taken));
    if (show) {
        servo_screen_show_fn((servo_fn_t)fn);
    }
}

/** @brief The values back once nothing of the run needs them: the bench
 *         SAFE, no command waiting, the programmer's port back in PWM, the
 *         files written. */
static void give_back(void)
{
    if (taken.giving && !anything_left() && !prog_holds() && !bench_arming()
        && s.pending.kind == SERVO_CMD_NONE) {
        put_back();
    }
}

servo_run_cfg_err_t servo_run_configure(const servo_run_cfg_t *c)
{
    const servo_run_cfg_err_t e = cfg_why(c);
    if (e != SERVO_RUN_CFG_OK) {
        return e;
    }
    if (taken.own || anything_left() || prog_holds()) {
        return SERVO_RUN_CFG_BUSY;
    }
    if (bench_arming() || s.pending.kind == SERVO_CMD_ARM) {
        return SERVO_RUN_CFG_ARMED;
    }
    lends_t l;
    lends_of(c, &l);
    for (unsigned i = 0; i < l.n; ++i) {
        if (settings_held(l.id[i]) || settings_fixed(l.id[i])) {
            return SERVO_RUN_CFG_HELD;
        }
    }
    keep();
    for (unsigned i = 0; i < l.n; ++i) {
        if (!settings_lend(l.id[i], l.v[i])) {
            settings_lend_end();
            return SERVO_RUN_CFG_HELD;
        }
    }
    taken.cfg     = *c;
    taken.own     = true;
    taken.giving  = false;
    taken.entered = false;
    taken.idle    = 0u;
    taken.press   = NULL;
    taken.asked   = false;
    taken.went    = false;
    taken.wait    = false;
    taken.unset   = false;
    taken.quiet   = false;
    row.open      = row.open && c->kind == SERVO_RUN_CENTER;
    if (c->profile.own) {
        const uint16_t us[3] = { c->profile.min_us, c->profile.center_us,
                                 c->profile.max_us };
        s.trim_us = 0;
        s.reverse = false;
        profile_put(c->profile.type, us, c->profile.frame_hz);
    }
    s.test_hv    = c->hv;
    s.lim_prog   = c->program;
    s.lim_pulses = c->set_pulses;
    if (c->angle.own && c->angle.src == (uint8_t)SERVO_ANGLE_IMU) {
        servo_screen_set_imu_axis(c->angle.axis, c->angle.neg);
    } else if (c->angle.own && c->angle.src == (uint8_t)SERVO_ANGLE_NODE) {
        servo_screen_set_node_axis(c->angle.axis, c->angle.neg);
    }
    if (c->kind == SERVO_RUN_RAUTO) {
        /* The neutral of another surface is none of this one's. */
        (void)rudder_geo();
        servo_rudder_init(&s.rud.geo);
    }
    servo_put(c->servo_id, SERVO_ACTIVE_PICK);
    servo_screen_show_fn(fn_of(c->kind));
    svs_enter();
    return SERVO_RUN_CFG_OK;
}

/**
 * @brief The configuration's TEST on a servo node port ended now.
 * @param why the end
 * @return whether it was under way
 */
static bool node_test_end(snt_end_t why)
{
    if (!taken.own || !on_node_test(taken.cfg.kind)
        || !snt_running(srvn_screen_test_run())) {
        return false;
    }
    srvn_screen_test_end(why);
    return true;
}

static void prep_end(void)
{
    if (taken.wait) {
        taken.wait = false;
        taken.unset = true;
        srn_end(true);
        snprintf(taken.refused, sizeof(taken.refused), "%s", srn_failure());
    }
}

/** @brief The node's port, every frame: begin()'s other half, below. */
static void prep_follow(void);

void servo_run_release(void)
{
    if (!taken.own || taken.giving) {
        return;
    }
    row_follow();
    if (taken.wait) {
        taken.by_person = true;
        prep_end();
    }
    (void)node_test_end(SNT_END_SCREEN);
    taken.press  = NULL;
    taken.giving = true;
    svs_leave();
    give_back();
}

bool servo_run_own(void)
{
    return taken.own;
}

const servo_run_cfg_t *svs_run_cfg(void)
{
    return (taken.own && !taken.giving) ? &taken.cfg : NULL;
}

bool svs_run_giving(void)
{
    return taken.giving;
}

void svs_run_entered(void)
{
    row.open = false;
    servo_run_release();
    taken.entered = taken.own;
}

void svs_run_reset(void)
{
    if (taken.own) {
        settings_lend_end();
    }
    memset(&taken, 0, sizeof(taken));
    memset(&row, 0, sizeof(row));
}

/**
 * @brief The rail's current with every part the start switches reading ON
 *        and no pulse yet: the last window before ARMED, taken wholly after
 *        they did.  A node's port has none: the bench's meter is not at it.
 */
static void quiet_follow(void)
{
    const servo_seq_t *q = &s.rdy.seq;
    if (nr_on() || !svs_seq_busy() || !q->parts_on || value_live() || !s.have_win
        || !s.win.stamped || !s.win.current
        || (int32_t)(s.win.taken_ms - (uint32_t)SENSE_LINK_WINDOW_MS
                     - q->parts_ms) < 0) {
        return;
    }
    const int ma = s.win.mean_ma;
    taken.quiet = true;
    taken.quiet_ma = (uint16_t)(ma < 0 ? -ma : ma);
}

void svs_run_service(void)
{
    svs_run_watch();            /* before the set-up asks an ON */
    svs_watch_tab();
    prep_follow();
    if (!taken.own) {
        return;
    }
    quiet_follow();
    row_follow();
    if (!taken.giving && ++taken.idle > SERVO_RUN_IDLE_FRAMES) {
        servo_run_release();        /* nobody steps the run any more */
    }
    give_back();
}

void svs_run_port_pwm(void)
{
    if (taken.own) {
        (void)settings_lend(SET_SERVO_PORT_PWM, 1.0f);
        return;
    }
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    settings_request_save();
}

/* ---------------------------------------------------- the frame, the zero */

void servo_run_tick(float dt_s)
{
    if (!taken.own || taken.giving) {
        return;
    }
    taken.idle = 0u;
    svs_tick(dt_s);
}

bool servo_run_zero(void)
{
    if (!taken.own || taken.giving || taken.cfg.kind != SERVO_RUN_RAUTO
        || svs_seq_busy() || going(taken.cfg.kind) || !enc_shown()) {
        return false;
    }
    rudder_zero();
    return s.rud.geo.zeroed;
}

/* ----------------------------------------------------- the hold, the start */

void servo_run_press(ui_hold_t *h, int hint, bool hv)
{
    ui_hold_begin(h, hint);
    taken.press    = h;
    taken.press_hv = hv;
}

/**
 * @brief Why the last start came to no run: the step that failed, or what
 *        the run's own start refused.
 * @param kind the run
 * @return the text; "" for none kept
 */
static const char *start_why(servo_run_kind_t kind)
{
    const char *why = svs_seq_failure();
    if (why == NULL) {
        why = kind == SERVO_RUN_RAUTO   ? s.ra.note
              : kind != SERVO_RUN_TEST  ? s.lim_note : NULL;
    }
    return why != NULL ? why : "";
}

/**
 * @brief The run's own steps.
 * @param kind the run
 * @return SERVO_RUN_GO, or why it did not start
 */
static servo_run_start_t begin_now(servo_run_kind_t kind)
{
    switch (kind) {
    case SERVO_RUN_RAUTO: rauto_begin(); break;
    case SERVO_RUN_LIMIT:
    case SERVO_RUN_CENTER: lim_begin(); break;
    default:              test_hold_fired(); break;
    }
    if (taken.went || svs_seq_busy()) {
        return SERVO_RUN_GO;
    }
    /* The gate's reason, or the run's own. */
    const char *why = svs_gate_hold(kind, NULL);
    snprintf(taken.refused, sizeof(taken.refused), "%s",
             why != NULL ? why : start_why(kind));
    return SERVO_RUN_REFUSED;
}

/**
 * @brief The start of @p kind, its evidence given: a node's port is set up
 *        first where the configuration says so.
 * @param kind the run
 * @return SERVO_RUN_GO, or why it did not start
 */
static servo_run_start_t begin(servo_run_kind_t kind)
{
    taken.asked = true;
    taken.went  = false;
    taken.by_person = false;
    taken.quiet = false;
    taken.unset = false;
    taken.refused[0] = '\0';
    taken.cut = 0u;
    taken.watch = on_node() || kind == SERVO_RUN_CENTER;
    svs_watch_hold();
    if (!taken.own || !taken.cfg.node_prep) {
        return begin_now(kind);
    }
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    const char *why = NULL;
    for (size_t i = 0u; i < n && i < SERVO_RUN_WHY_MAX && why == NULL; ++i) {
        why = (w[i].by_start || w[i].warn) ? NULL : w[i].why;
    }
    why = why != NULL ? why : srn_begin(&taken.cfg);
    if (why != NULL) {
        snprintf(taken.refused, sizeof(taken.refused), "%s", why);
        return SERVO_RUN_REFUSED;
    }
    taken.wait = true;
    return SERVO_RUN_GO;
}

/** @brief The node's port: the run once it is set up, and the way back once
 *         the run has let go of it. */
static void prep_follow(void)
{
    srn_service();
    if (taken.wait && !srn_preparing()) {
        taken.wait = false;
        if (srn_ready()) {
            if (begin_now(taken.cfg.kind) == SERVO_RUN_GO) {
                return;
            }
            srn_end(false);
        } else {
            taken.unset = true;
            const char *why = srn_failure();
            snprintf(taken.refused, sizeof(taken.refused), "%s",
                     why != NULL ? why : "");
        }
        row.open = false;
    }
    if (srn_ready() && !svs_seq_busy() && !prog_holds()
        && !(taken.own && going(taken.cfg.kind))) {
        srn_end(false);             /* a PASS too leaves nothing on */
    }
}

/** @brief Whether the servo's supply still reads on: the OFF of the CENTER
 *         before is on its way.  A start now would take that ON for its
 *         own. */
static bool feed_reads_on(void)
{
    if (nr_on()) {
        return false;           /* the node's rail stays on between ports */
    }
    return lim_fixed_supply() ? prog5v_box_on()
                              : lim_pd_feeds() && svs_pd_output_on();
}

servo_run_start_t servo_run_center_next(void)
{
    svs_run_watch();
    const bool on = taken.own && !taken.giving
                    && taken.cfg.kind == SERVO_RUN_CENTER && row.open
                    && row.rested && taken.cfg.port != 0u
                    && row.node == taken.cfg.node
                    && (row.ports & row_bit()) == 0u
                    && row.nav == ui_router_navigations()
                    && test_now() - row.rested_ms <= SERVO_RUN_NEXT_MS;
    if (!on) {
        row.open = false;
        return SERVO_RUN_NO_HOLD;
    }
    if (taken.wait || srn_working() || svs_seq_busy()
        || going(SERVO_RUN_CENTER) || feed_reads_on()) {
        return SERVO_RUN_BUSY;
    }
    const servo_run_start_t r = begin(SERVO_RUN_CENTER);
    row_went(false);
    row.open = r == SERVO_RUN_GO;
    return r;
}

servo_run_start_t servo_run_start(ui_hold_t *h)
{
    /* The hold itself is the evidence: begun by servo_run_press() on what
     * is in force now, the finger still on it, its 2s complete. */
    const bool held = h != NULL && h == taken.press && h->down && h->fired
                      && h->held_s >= UI_HOLD_S
                      && h->nav == ui_router_navigations();
    const bool hv = taken.press_hv;
    taken.press = NULL;
    if (!held) {
        return SERVO_RUN_NO_HOLD;
    }
    ui_hold_spend(h);
    const servo_run_kind_t kind = servo_run_kind();
    if (kind >= SERVO_RUN_KINDS || taken.giving) {
        return SERVO_RUN_REFUSED;
    }
    if (taken.wait || srn_working() || svs_seq_busy() || going(kind)) {
        return SERVO_RUN_BUSY;
    }
    if (kind == SERVO_RUN_TEST && test_needs_hv() && !hv) {
        return SERVO_RUN_NO_HV;
    }
    if (on_node_test(kind)) {
        srvn_screen_test_keep();    /* the bench's test_hold_fired() does it */
    }
    /* The hold is newer than every OFF before it, in a batch too. */
    (void)svs_watch_off(false, false);
    const servo_run_start_t r = begin(kind);
    row_went(true);
    row.open = row.open && r == SERVO_RUN_GO;
    return r;
}

void svs_run_went(void)
{
    taken.asked = true;
    taken.went  = true;
    lim_seam_fresh();
}

bool servo_run_stop(void)
{
    const servo_run_kind_t kind = servo_run_kind();
    row.open = false;
    if (taken.wait) {
        taken.by_person = true;
        prep_end();
        return true;
    }
    if (node_test_end(SNT_END_USER)) {
        return true;
    }
    if (svs_run_going(kind)) {
        switch (kind) {
        case SERVO_RUN_RAUTO: rauto_end_now(SERVO_TEST_AB_OPERATOR); break;
        case SERVO_RUN_LIMIT:
        case SERVO_RUN_CENTER: lim_end_now(SERVO_TEST_AB_OPERATOR); break;
        default:              test_end_now(SERVO_TEST_AB_OPERATOR); break;
        }
        return true;
    }
    if (svs_seq_busy()) {
        svs_seq_end(SERVO_TEST_AB_OPERATOR);
        return true;
    }
    return false;
}

void servo_screen_stop_pressed(bool pressed)
{
    taken.pressed = pressed;
}

void svs_run_stopped(void)
{
    row.open = false;
    taken.press = NULL;
    if (svs_seq_busy() || svs_run_going(SERVO_RUN_RAUTO)
        || svs_run_going(SERVO_RUN_LIMIT) || svs_run_going(SERVO_RUN_TEST)
        || snt_running(srvn_screen_test_run())) {
        taken.by_person = taken.pressed;
    }
    if (taken.wait) {
        taken.by_person = taken.pressed;
        prep_end();
    }
    taken.pressed = false;
    (void)node_test_end(SNT_END_STOP);
}

void servo_run_cancel(void)
{
    row.open = false;           /* between two ports nothing is in force */
    if (!taken.own || taken.giving) {
        return;
    }
    taken.press = NULL;
    prep_end();
    (void)node_test_end(SNT_END_TOUCH);
    svs_cancel();
}

/* ------------------------------------------------------ state and result */

/**
 * @brief The step under way of @p kind's run, for its status.
 * @param kind the run
 * @param o receives phase, step, steps and cmd_us
 */
static void progress(servo_run_kind_t kind, servo_run_status_t *o)
{
    if (on_node_test(kind)) {
        const snt_t *t = srvn_screen_test_run();
        snprintf(o->phase, sizeof(o->phase), "%s", snt_phase_name(t));
        o->step   = (uint16_t)(t->step + 1u);
        o->steps  = t->n_steps;
        return;
    }
    servo_str_t ph;
    if (kind == SERVO_RUN_RAUTO) {
        const servo_rauto_t *r = &s.ra.run;
        ph = servo_rauto_phase_str(r->phase);
        o->cmd_us = r->cmd_us;
        if (r->phase == SERVO_RAUTO_PH_SEARCH) {
            o->step  = (uint16_t)r->s_steps;
            o->steps = (uint16_t)r->s_plan;
        }
    } else if (kind != SERVO_RUN_TEST) {
        ph = servo_limrun_phase_str(s.lim.phase);
        o->cmd_us = s.lim.cmd_us;
    } else {
        ph = servo_test_phase_str(s.test.phase);
        o->cmd_us = s.test.cmd_us;
        o->step   = (uint16_t)servo_test_step_now(&s.test);
        o->steps  = (uint16_t)servo_test_steps_planned(&s.test);
    }
    snprintf(o->phase, sizeof(o->phase), "%s", ui_servo_str(ph));
}

void servo_run_status(servo_run_status_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    const servo_run_kind_t kind = servo_run_kind();
    out->kind = kind;
    out->own  = taken.own;
    if (kind >= SERVO_RUN_KINDS) {
        return;
    }
    out->angle = kind == SERVO_RUN_RAUTO && rudder_defl(&out->angle_deg);
    if (taken.wait) {
        out->state = SERVO_RUN_ST_STEPS;
        srn_phase(out->phase, sizeof(out->phase));
    } else if (svs_seq_busy()) {
        out->state = SERVO_RUN_ST_STEPS;
        (void)svs_seq_line(out->phase, sizeof(out->phase));
        int count = 0;
        out->step = (uint16_t)servo_seq_number(
            &s.rdy.need, servo_seq_step_now(&s.rdy.seq), &count);
        out->steps = (uint16_t)count;
    } else if (going(kind)) {
        out->state = servo_run_ask(NULL) ? SERVO_RUN_ST_ASKING
                                         : SERVO_RUN_ST_RUNNING;
        progress(kind, out);
    } else if (taken.unset) {
        out->state = srn_working() ? SERVO_RUN_ST_ENDING : SERVO_RUN_ST_DONE;
    } else if (taken.went) {
        out->state = (anything_left() || bench_arming() || prog_holds()
                      || ((kind == SERVO_RUN_LIMIT || kind == SERVO_RUN_CENTER)
                          && s.lim_safe_due))
                         ? SERVO_RUN_ST_ENDING : SERVO_RUN_ST_DONE;
    }
}

bool servo_run_result(servo_run_result_t *out)
{
    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    const servo_run_kind_t kind = servo_run_kind();
    if (kind >= SERVO_RUN_KINDS || !taken.asked || taken.wait || svs_seq_busy()
        || going(kind)) {
        return false;
    }
    if (!taken.went) {
        out->verdict = SERVO_RUN_V_NOT_STARTED;
        out->files   = SERVO_RUN_F_NONE;
        snprintf(out->why, sizeof(out->why), "%s",
                 taken.refused[0] != '\0' ? taken.refused : start_why(kind));
        out->code = taken.cut != 0u ? (servo_run_code_t)taken.cut
                    : taken.unset ? srn_code(taken.by_person)
                    : svs_seq_failure() != NULL
                        ? svs_code_start(&s.rdy.seq, svs_seq_stop_why(),
                                         taken.by_person)
                        : SERVO_RUN_C_REFUSED;
        if ((unsigned)out->code < (unsigned)SERVO_RUN_C_FAULTS) {
            out->verdict = SERVO_RUN_V_STOPPED;
        }
    } else {
        svs_result_fill(kind, on_node_test(kind), taken.by_person, out);
    }
    if (taken.own && taken.cfg.node_prep) {
        out->off = srn_working() ? SERVO_RUN_OFF_WAIT
                   : srn_proven() ? SERVO_RUN_OFF_READ : SERVO_RUN_OFF_LOST;
    }
    out->values.quiet = taken.quiet;
    out->values.quiet_ma = taken.quiet ? taken.quiet_ma : 0u;
    return true;
}
