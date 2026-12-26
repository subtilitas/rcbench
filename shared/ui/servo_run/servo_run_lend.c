/**
 * @file
 * @brief The settings a configuration of servo_run.h lends, and the value of
 *        each (settings_lend()).
 *
 * SPDX-License-Identifier: MIT
 */

#include "port_ref.h"
#include "settings.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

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

/**
 * @brief One setting more to lend.
 * @param l the list
 * @param id the setting
 * @param v its value
 */
static void lend(svs_run_lends_t *l, setting_id_t id, float v)
{
    if (l->n < SETTINGS_LEND_MAX) {
        l->id[l->n] = id;
        l->v[l->n] = v;
        ++l->n;
    }
}

void svs_run_lends_of(const servo_run_cfg_t *c, svs_run_lends_t *l)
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
    } else if (c->kind == SERVO_RUN_LIMIT || c->kind == SERVO_RUN_CENTER
               || c->kind == SERVO_RUN_FINE) {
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
