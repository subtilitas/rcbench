/**
 * @file servo_run_power.c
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
 * | a servo node's port | the node's frame reads the rail on, and the port where the board switches ports | it does not |
 * | the rbmod carrier's PROG 5V | the box reads ON | the box reads OFF |
 * | a PD mini | its output reads on, or the INA3221 reads the servo rail at 3.0V or more | neither |
 * | a supply from elsewhere | the INA3221 reads the servo rail at 3.0V or more | it reads less |
 *
 * Without a reading the line says so.  For SRP_GOING_MS after the run's end a
 * rail that still reads on is on its way off.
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
    if (s.source != SERVO_SOURCE_INA3221 || !s.have_win || !s.win.voltage
        || (int32_t)(test_now() - s.win.taken_ms) > (int32_t)SRP_WIN_MS) {
        return SRP_UNREAD;
    }
    return s.win.mean_mv >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV ? SRP_ON
                                                               : SRP_OFF;
}

/** @brief A servo node's port.  @return its rail and its switch, as the last
 *         frame has them */
static srp_t node_reads(void)
{
    const srv_view_t *v = srvn_screen_view();
    const uint16_t bit = (uint16_t)(1u << (servo_node_target() - 1u));
    if (!v->fresh) {
        return SRP_UNREAD;
    }
    return (v->f.flags & RCNODE_SF_RAIL) != 0u
                   && ((v->f.fitted & bit) == 0u || (v->f.port_on & bit) != 0u)
               ? SRP_ON : SRP_OFF;
}

/** @brief What feeds the servo of the target.  @return its reading */
static srp_t feed_reads(void)
{
    if (nr_on()) {
        return node_reads();
    }
    if (lim_fixed_supply()) {
        return prog5v_box_on()     ? SRP_ON
               : prog5v_box_live() ? SRP_OFF : SRP_UNREAD;
    }
    if (!lim_pd_feeds()) {
        return rail_reads();
    }
    /* Its output off, another supply may stand on the rail. */
    return s.sup.output || rail_reads() == SRP_ON ? SRP_ON : SRP_OFF;
}

const char *svs_run_power(uint32_t end_ms, ui_color_id_t *col)
{
    const srp_t p = feed_reads();
    const bool going = p == SRP_ON && test_now() - end_ms < SRP_GOING_MS;
    if (col != NULL) {
        *col = p == SRP_OFF || going ? UI_C_TEXT : UI_C_WARN;
    }
    return p == SRP_OFF      ? TR(SRP_IS_OFF)
           : going           ? TR(SRP_IS_GOING)
           : p == SRP_ON     ? TR(SRP_IS_ON)
                             : TR(SRP_IS_UNREAD);
}
