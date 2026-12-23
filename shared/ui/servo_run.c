/**
 * @file
 * @brief The one interface over RUDDER AUTO, LIMIT RUN and TEST; see
 *        servo_run.h.
 *
 * The runs' steps stay where they are: servo_rudder_auto_run.c,
 * servo_limit_panel.c, servo_test_ready.c with servo_test_panel.c, and
 * srvn_test_tab.c for TEST on a servo node port.  This file holds the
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
/** @brief TEST's steps: a setting each. */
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
    unsigned        idle;     /**< frames without a tick                 */
    ui_hold_t      *press;    /**< the hold that may start the run       */
    bool            press_hv; /**< it stands on the HV warning           */
    bool            asked;    /**< a start was asked                     */
    bool            went;     /**< and the engine took it                */
    char            refused[128]; /**< why the last start was refused, ""
                                   for one that was not                  */
} run_if_t;

/** @brief The one instance. */
static run_if_t taken;

/* ---------------------------------------------------------- the kind */

/**
 * @brief The function screen of a run.
 * @param kind the run
 * @return the function
 */
static servo_fn_t fn_of(servo_run_kind_t kind)
{
    return kind == SERVO_RUN_RAUTO   ? SERVO_FN_RAUTO
           : kind == SERVO_RUN_LIMIT ? SERVO_FN_LIMRUN
                                     : SERVO_FN_TEST;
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
    return svs_seq_busy() || svs_run_going(SERVO_RUN_RAUTO)
           || svs_run_going(SERVO_RUN_LIMIT) || svs_run_going(SERVO_RUN_TEST)
           || s.lim_leaving || s.lim_end_due || s.ra.leaving || s.ra.end_due
           || !servo_test_drained(&s.test) || !servo_limrun_drained(&s.lim)
           || !servo_rauto_drained(&s.ra.run) || s.logger_busy
           || srvn_screen_test_busy();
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
            && (!servo_id_parse(c->servo_id, &id)
                /* Its files go to the User log folder, by no servo. */
                || (c->node && c->kind == SERVO_RUN_TEST)))) {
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
            && c->reserve_pct != 0u)) {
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
    const bool reads = c->kind != SERVO_RUN_TEST && c->port != 0u;
    if (c->family > (reads ? (uint8_t)SERVO_LIMRUN_FAM_HITEC_C : 0u)) {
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
    bool known = false;
    for (size_t i = 0; i < STEPS; ++i) {
        known = known || k_step[i].mv == c->supply_mv;
    }
    if (!known) {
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
    } else if (c->node && c->kind == SERVO_RUN_TEST) {
        ok = false;                 /* its run reads no angle */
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
    e = (e != SERVO_RUN_CFG_OK) ? e : mode_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : goals_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : supply_why(c);
    e = (e != SERVO_RUN_CFG_OK) ? e : angle_why(c);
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
        lend(l, SET_RAUTO_FAMILY, (float)c->family);
        lend(l, SET_RUDDER_DEFL_LO, c->goal_deg[0]);
        lend(l, SET_RUDDER_DEFL_HI, c->goal_deg[1]);
        lend(l, SET_RUDDER_MARGIN, (float)c->reserve_pct);
        lend(l, SET_RUDDER_TOL, c->tol_deg);
        lend(l, SET_RUDDER_LEN_MM, c->length_mm);
    } else if (c->kind == SERVO_RUN_LIMIT) {
        lend(l, SET_LIMIT_FAMILY, (float)c->family);
    } else if (c->supply_mv != 0u) {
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

void servo_run_release(void)
{
    if (!taken.own || taken.giving) {
        return;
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

bool svs_run_giving(void)
{
    return taken.giving;
}

void svs_run_entered(void)
{
    servo_run_release();
    taken.entered = taken.own;
}

void svs_run_reset(void)
{
    if (taken.own) {
        settings_lend_end();
    }
    memset(&taken, 0, sizeof(taken));
}

void svs_run_service(void)
{
    if (!taken.own) {
        return;
    }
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
              : kind == SERVO_RUN_LIMIT ? s.lim_note : NULL;
    }
    return why != NULL ? why : "";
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
    if (svs_seq_busy() || going(kind)) {
        return SERVO_RUN_BUSY;
    }
    if (kind == SERVO_RUN_TEST && test_needs_hv() && !hv) {
        return SERVO_RUN_NO_HV;
    }
    taken.asked = true;
    taken.went  = false;
    taken.refused[0] = '\0';
    switch (kind) {
    case SERVO_RUN_RAUTO: rauto_begin(); break;
    case SERVO_RUN_LIMIT: lim_begin(); break;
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

void svs_run_went(void)
{
    taken.asked = true;
    taken.went  = true;
}

bool servo_run_stop(void)
{
    const servo_run_kind_t kind = servo_run_kind();
    if (node_test_end(SNT_END_USER)) {
        return true;
    }
    if (svs_run_going(kind)) {
        switch (kind) {
        case SERVO_RUN_RAUTO: rauto_end_now(SERVO_TEST_AB_OPERATOR); break;
        case SERVO_RUN_LIMIT: lim_end_now(SERVO_TEST_AB_OPERATOR); break;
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

void svs_run_stopped(void)
{
    taken.press = NULL;
    (void)node_test_end(SNT_END_STOP);
}

void servo_run_cancel(void)
{
    if (!taken.own || taken.giving) {
        return;
    }
    taken.press = NULL;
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
    } else if (kind == SERVO_RUN_LIMIT) {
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
    if (svs_seq_busy()) {
        out->state = SERVO_RUN_ST_STEPS;
        (void)svs_seq_line(out->phase, sizeof(out->phase));
        int count = 0;
        out->step = (uint16_t)servo_seq_number(
            &s.rdy.need, servo_seq_step_now(&s.rdy.seq), &count);
        out->steps = (uint16_t)count;
    } else if (going(kind)) {
        out->state = SERVO_RUN_ST_RUNNING;
        progress(kind, out);
    } else if (taken.went) {
        out->state = (anything_left() || bench_arming() || prog_holds()
                      || (kind == SERVO_RUN_LIMIT && s.lim_safe_due))
                         ? SERVO_RUN_ST_ENDING : SERVO_RUN_ST_DONE;
    }
}

/**
 * @brief The files of a run of the bench.
 * @param kind the run
 * @param o receives them
 */
static void files_of(servo_run_kind_t kind, servo_run_result_t *o)
{
    const uint8_t from = kind == SERVO_RUN_RAUTO   ? (uint8_t)PEEK_RAUTO
                         : kind == SERVO_RUN_LIMIT ? (uint8_t)PEEK_LIM
                                                   : (uint8_t)PEEK_TEST;
    const int file = kind == SERVO_RUN_RAUTO   ? s.ra.file
                     : kind == SERVO_RUN_LIMIT ? s.lim_file : s.test_file;
    const bool off = kind == SERVO_RUN_RAUTO   ? s.ra.off
                     : kind == SERVO_RUN_LIMIT ? s.lim_off : s.test_off;
    const bool whole = kind == SERVO_RUN_RAUTO   ? s.ra.report
                       : kind == SERVO_RUN_LIMIT ? s.lim_report
                                                 : s.test_report;
    o->files = off        ? SERVO_RUN_F_OFF
               : file > 0 ? SERVO_RUN_F_WRITTEN
               : file < 0 ? SERVO_RUN_F_NONE
                          : SERVO_RUN_F_WAIT;
    if (o->files != SERVO_RUN_F_WRITTEN) {
        return;
    }
    snprintf(o->dir, sizeof(o->dir), "%s", s.gk_dir[from]);
    /* The logger names the CSV, or the report of a run that has no CSV. */
    _Static_assert(sizeof(s.files_name[0]) == sizeof(o->csv)
                       && sizeof(o->csv) == sizeof(o->txt),
                   "a name the logger gives fits the result");
    const char *name = s.files_name[from];
    const size_t len = strlen(name);
    if (len > 4u && (name[len - 3u] == 'T' || name[len - 3u] == 't')) {
        memcpy(o->txt, name, len + 1u);
        return;
    }
    memcpy(o->csv, name, len + 1u);
    if (whole) {
        svs_report_name(o->txt, sizeof(o->txt), from);
    }
}

/**
 * @brief The end of TEST on a servo node port.
 * @param o receives it
 */
static void node_test_result(servo_run_result_t *o)
{
    const snt_t *t = srvn_screen_test_run();
    const unsigned k = servo_node_target();
    if (t->end != (uint8_t)SNT_END_DONE) {
        o->verdict = SERVO_RUN_V_ABORTED;
        snprintf(o->why, sizeof(o->why), "%s",
                 snt_end_text((snt_end_t)t->end));
    } else if (t->run_fail) {
        o->verdict = SERVO_RUN_V_FAIL;
    } else {
        o->verdict = t->verdict[k - 1u] == (uint8_t)SNT_V_PASS
                         ? SERVO_RUN_V_PASS : SERVO_RUN_V_UNSEEN;
    }
    o->files = !t->cfg.files ? SERVO_RUN_F_OFF
               : srvn_screen_test_busy() || s.logger_busy
                   ? SERVO_RUN_F_WAIT
               : srvn_screen_test_file(o->dir, sizeof(o->dir), o->csv,
                                       sizeof(o->csv))
                   ? SERVO_RUN_F_WRITTEN : SERVO_RUN_F_NONE;
    const size_t len = strlen(o->csv);
    if (len > 4u) {
        snprintf(o->txt, sizeof(o->txt), "%.*sTXT", (int)(len - 3u), o->csv);
    }
}

/**
 * @brief How a run of the bench ended.
 * @param kind the run
 * @param o receives the verdict and the reason
 */
static void verdict_of(servo_run_kind_t kind, servo_run_result_t *o)
{
    if (kind == SERVO_RUN_RAUTO) {
        const servo_rauto_verdict_t v = s.ra.run.verdict;
        o->verdict = v == SERVO_RAUTO_PASS   ? SERVO_RUN_V_PASS
                     : v == SERVO_RAUTO_FAIL ? SERVO_RUN_V_FAIL
                                             : SERVO_RUN_V_ABORTED;
        if (v != SERVO_RAUTO_PASS) {
            rauto_why_text(o->why, sizeof(o->why));
        }
    } else if (kind == SERVO_RUN_LIMIT) {
        const servo_limrun_verdict_t v = s.lim.verdict;
        o->verdict = v == SERVO_LIMRUN_PASS   ? SERVO_RUN_V_PASS
                     : v == SERVO_LIMRUN_FREE ? SERVO_RUN_V_FREE
                     : v == SERVO_LIMRUN_FAIL ? SERVO_RUN_V_FAIL
                     : v == SERVO_LIMRUN_ABORTED ? SERVO_RUN_V_ABORTED
                                                 : SERVO_RUN_V_FOUND;
        if (v == SERVO_LIMRUN_FAIL || v == SERVO_LIMRUN_ABORTED) {
            snprintf(o->why, sizeof(o->why), "%s",
                     ui_servo_str(servo_limrun_why_str(&s.lim)));
        }
    } else {
        const servo_test_verdict_t v = servo_test_verdict(&s.test);
        o->verdict = v == SERVO_TEST_PASS   ? SERVO_RUN_V_PASS
                     : v == SERVO_TEST_FAIL ? SERVO_RUN_V_FAIL
                     : v == SERVO_TEST_ABORTED ? SERVO_RUN_V_ABORTED
                                               : SERVO_RUN_V_UNSEEN;
        if (v == SERVO_TEST_ABORTED) {
            snprintf(o->why, sizeof(o->why), "%s",
                     ui_servo_str(servo_test_abort_str(s.test.why)));
        }
    }
}

bool servo_run_result(servo_run_result_t *out)
{
    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    const servo_run_kind_t kind = servo_run_kind();
    if (kind >= SERVO_RUN_KINDS || !taken.asked || svs_seq_busy()
        || going(kind)) {
        return false;
    }
    if (!taken.went) {
        out->verdict = SERVO_RUN_V_NOT_STARTED;
        out->files   = SERVO_RUN_F_NONE;
        snprintf(out->why, sizeof(out->why), "%s",
                 taken.refused[0] != '\0' ? taken.refused : start_why(kind));
    } else if (on_node_test(kind)) {
        node_test_result(out);
    } else {
        verdict_of(kind, out);
        files_of(kind, out);
    }
    return true;
}
