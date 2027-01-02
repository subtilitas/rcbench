/**
 * @file
 * @brief LOAD RUN between LIMIT RUN's shell and the bench: what its
 *        configuration must hold, what the run takes of it, and the curve for
 *        the caller (servo_run.h).
 *
 * The sweep is servo_limrun_load.c's, the curve and its evaluation are
 * servo_load.h's.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

/* Before ui_theme.h, which names a color UI_TEXT: ui_text.h takes the name
 * for its table and gives it back. */
#include "ui_text.h"

#include "servo_limrun.h"
#include "servo_load.h"
#include "servo_run.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief The kinds of port a curve is told by (servo_load_key_t.port): what
 *         feeds and measures the servo differs between them. */
enum {
    LOAD_PORT_OUTPUTS = 0,  /**< the bench's own PWM output   */
    LOAD_PORT_PROG,         /**< a programming port           */
    LOAD_PORT_NODE          /**< a port of the servo node     */
};

servo_run_cfg_err_t svs_cfg_load_why(const servo_run_cfg_t *c)
{
    const bool load = c->kind == SERVO_RUN_LOAD;
    const uint16_t lo = c->load_us[0], hi = c->load_us[1];
    const bool named = lo != 0u || hi != 0u;
    if (!load) {
        return c->load == (uint8_t)SERVO_LOAD_NO && !named
                   ? SERVO_RUN_CFG_OK : SERVO_RUN_CFG_LOAD;
    }
    const int span = c->profile.own ? c->profile.max_us - c->profile.min_us
                                    : s.max_us - s.min_us;
    const bool ok = (c->load == (uint8_t)SERVO_LOAD_FREE && (!named || lo < hi))
                    || (c->load == (uint8_t)SERVO_LOAD_LOADED && !named);
    return ok && span <= (int)SERVO_LOAD_SPAN_MAX_US ? SERVO_RUN_CFG_OK
                                                     : SERVO_RUN_CFG_LOAD;
}

void svs_run_load_cfg(servo_limrun_cfg_t *c)
{
    const servo_run_cfg_t *r = svs_run_cfg();
    if (r == NULL || r->kind != SERVO_RUN_LOAD) {
        return;
    }
    c->load = r->load;
    memcpy(c->load_us, r->load_us, sizeof(c->load_us));
    c->load_port = r->node        ? (uint8_t)LOAD_PORT_NODE
                   : r->port != 0u ? (uint8_t)LOAD_PORT_PROG
                                   : (uint8_t)LOAD_PORT_OUTPUTS;
}

const servo_load_curve_t *servo_run_load(void)
{
    return servo_run_kind() == SERVO_RUN_LOAD ? servo_limrun_load(svs_lim())
                                              : NULL;
}
