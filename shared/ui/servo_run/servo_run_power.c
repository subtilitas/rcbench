/**
 * @file
 * @brief Whether the servo has power after a LIMIT RUN or RUDDER AUTO that
 *        ended well, for the page a person reads before reaching for the
 *        linkage.
 *
 * Such a run asks off what feeds its servo (svs_run_off()): the PROG 5V, the
 * PD mini's output, or a servo node's port and rail.  A supply from elsewhere
 * the bench cannot switch.  The line follows the readings, not the OFF asked:
 *
 * | What feeds the servo | Power is on | Off |
 * | --- | --- | --- |
 * | a servo node's port | the node's frame reads the rail on or at 3.0V or more, and the port on where the board switches ports | it does not |
 * | the rbmod carrier's PROG 5V | the box reads ON, or the INA3221 the rail at 3.0V or more | the box reads OFF and the INA3221 less |
 * | a PD mini | its output reads on, or the INA3221 the rail at 3.0V or more | its output reads off and the INA3221 less |
 * | a supply from elsewhere | the INA3221 reads the rail at 3.0V or more | it reads less |
 *
 * Short of a reading the line says so.  For SRP_GOING_MS after the run's end a
 * supply of the bench's that still reads on is on its way off.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog5v_box.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "srvn_screen.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief A supply asked off reads off this long after it at the latest, ms:
 *         the OFF, its reading and the rail's fall. */
#define SRP_GOING_MS 2000u
/** @brief A window of the INA3221 older than this reads nothing, ms. */
#define SRP_WIN_MS 1000u

/** @brief What the readings say of the servo's power. */
typedef enum {
    SRP_UNREAD = 0, /**< no reading of what feeds it */
    SRP_OFF,        /**< it has none                 */
    SRP_ON,         /**< it has power                */
} srp_t;

/** @brief The servo rail as the INA3221 reads it.  @return SRP_UNREAD without
 *         a window of the last SRP_WIN_MS that has a voltage */
static srp_t rail_reads(void)
{
    const svs_told_t *told = svs_told();
    if (told->source != SERVO_SOURCE_INA3221 || !told->have_win
        || !told->win.voltage
        || (int32_t)(test_now() - told->win.taken_ms) > (int32_t)SRP_WIN_MS) {
        return SRP_UNREAD;
    }
    return told->win.mean_mv >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV ? SRP_ON
                                                               : SRP_OFF;
}

/** @brief A servo node's port, as the last frame has it.  The rail's voltage
 *         is measured ahead of the ports' switches: with this port's off it
 *         is not at the servo.  @return whether the rail reaches the port */
static srp_t node_reads(void)
{
    const srv_view_t *v = srvn_screen_view();
    const uint16_t bit = (uint16_t)(1u << (servo_node_target() - 1u));
    if (!v->fresh) {
        return SRP_UNREAD;
    }
    const bool rail = (v->f.flags & RCNODE_SF_RAIL) != 0u
                      || v->f.rail_mv >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV;
    const bool port = (v->f.fitted & bit) == 0u || (v->f.port_on & bit) != 0u;
    return rail && port ? SRP_ON : SRP_OFF;
}

/** @brief A supply the bench switches and the rail behind it, which another
 *         supply may feed.
 *  @param sw what the supply's own reading says
 *  @return on by either, off by both, unread otherwise */
static srp_t with_rail(srp_t sw)
{
    const srp_t rail = rail_reads();
    return sw == SRP_ON || rail == SRP_ON     ? SRP_ON
           : sw == SRP_OFF && rail == SRP_OFF ? SRP_OFF : SRP_UNREAD;
}

/** @brief What feeds the servo of the target.
 *  @param own receives whether the bench switches it
 *  @return its reading */
static srp_t feed_reads(bool *own)
{
    *own = true;
    if (nr_on()) {
        return node_reads();
    }
    if (lim_fixed_supply()) {
        return with_rail(prog5v_box_on()     ? SRP_ON
                         : prog5v_box_live() ? SRP_OFF : SRP_UNREAD);
    }
    if (lim_pd_feeds()) {
        return with_rail(svs_told()->sup.output ? SRP_ON : SRP_OFF);
    }
    *own = false;
    return rail_reads();
}

bool svs_run_powered(uint32_t end_ms)
{
    bool own;
    return feed_reads(&own) == SRP_ON
           && !(own && test_now() - end_ms < SRP_GOING_MS);
}

const char *svs_run_power(uint32_t end_ms, ui_color_id_t *col)
{
    bool own;
    const srp_t p = feed_reads(&own);
    const bool going = p == SRP_ON && own
                       && test_now() - end_ms < SRP_GOING_MS;
    if (col != NULL) {
        *col = p == SRP_OFF || going ? UI_C_TEXT
               : p == SRP_ON         ? UI_C_DANGER : UI_C_WARN;
    }
    return p == SRP_OFF      ? TR(SRP_IS_OFF)
           : going           ? TR(SRP_IS_GOING)
           : p == SRP_ON     ? TR(SRP_IS_ON)
                             : TR(SRP_IS_UNREAD);
}

servo_run_power_t servo_run_power(bool node)
{
    if (node) {
        /* All of it, not only what reaches the run's port: a port's OFF taken
         * and the rail's not is not off. */
        const srv_view_t *v = srvn_screen_view();
        return !v->fresh ? SERVO_RUN_PW_UNREAD
               : v->f.arm != RCNODE_SRV_SAFE
                         || (v->f.flags & RCNODE_SF_RAIL) != 0u
                         || v->f.rail_mv >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV
                         || (v->f.port_on & v->f.fitted) != 0u
                     ? SERVO_RUN_PW_ON : SERVO_RUN_PW_OFF;
    }
    bool own;
    const srp_t p = feed_reads(&own);
    return bench_arming() || svs_armed() || p == SRP_ON ? SERVO_RUN_PW_ON
           : p == SRP_OFF                                ? SERVO_RUN_PW_OFF
                                                         : SERVO_RUN_PW_UNREAD;
}
