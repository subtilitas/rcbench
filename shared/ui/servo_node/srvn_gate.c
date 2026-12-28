/**
 * @file
 * @brief SERVO NODE's gates: which part acts on the press as an OFF, which is
 *        a 2s hold, why one takes no press, and what stands of the node's
 *        last frame while none comes: the OFFs offered and whether leaving
 *        the screen owes a SAFE.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <string.h>

#include "settings.h"

bool sn_rail_up(void)
{
    const srvn_rail_t r = srvn_rail(&sn.view);
    return r == SRVN_RAIL_ON || r == SRVN_RAIL_STARTING;
}

int sn_port_of(srvn_part_t p, int k)
{
    if (p == SRVN_P_PORT) {
        return k;
    }
    return p == SRVN_P_CH_PORT ? sn.chan : -1;
}

/**
 * @brief Why START LOG is refused now.
 * @return SRVN_WHY_OK when it is taken.
 */
static srvn_why_t log_why(void)
{
    const srv_view_t *v = &sn.view;
    if (!srvn_up(v)) {
        return srvn_src_why(v) != SRVN_WHY_OK ? srvn_src_why(v) : SRVN_WHY_NO_NODE;
    }
    if (v->win_st != (uint8_t)SRV_WINS_ON) {
        return SRVN_WHY_NO_STREAM;
    }
    if (srvn_screen_test_busy()) {
        return SRVN_WHY_TEST;
    }
    return settings_get_bool(SET_LOG_USER) ? SRVN_WHY_OK : SRVN_WHY_USER_LOGS;
}

/**
 * @brief Whether a part is an OFF while the node is linked and sends no
 *        frame.  What is on is not known then: the node's own display or its
 *        app may have switched it on since the last frame.  RAIL OFF, DISARM
 *        and ALL PORTS OFF are always there, PORT OFF for every port that
 *        may have a switch.
 * @param p The part.  @param k Its index.
 * @return true for an OFF.
 */
static bool quiet_off(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_RAIL:
    case SRVN_P_ARM:
    case SRVN_P_ALL_OFF:
        return true;
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT: {
        const int port = sn_port_of(p, k);
        return port >= 0
               && (!sn.seen.known || (sn.seen.fitted & (1u << port)) != 0u);
    }
    default:
        return false;
    }
}

bool sn_is_off(srvn_part_t p, int k)
{
    if (p >= SRVN_P_T_FIRST) {
        return sn_ext_is_off(p, k);   /* STOP TEST, LEAVE with or without a node */
    }
    if (p == SRVN_P_LOG_RUN) {
        return sn.log.on;   /* STOP LOG on the press, with or without a node */
    }
    if (!srvn_up(&sn.view)) {
        return srvn_takes_off(&sn.view) && quiet_off(p, k);
    }
    switch (p) {
    case SRVN_P_RAIL:    return sn_rail_up();
    case SRVN_P_ARM:     return srvn_armed(&sn.view) || srvn_asking(&sn.view);
    case SRVN_P_ALL_OFF: return true;
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT: {
        const int port = sn_port_of(p, k);
        return port >= 0 && (sn.view.f.port_on & (1u << port)) != 0u;
    }
    default:
        return false;
    }
}

bool sn_is_hold(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_RAIL:
    case SRVN_P_ARM:
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT:
        return !sn_is_off(p, k);
    case SRVN_P_ACTIVE_ON:
        return true;
    case SRVN_P_MV_SET:
        return sn.mv_raise;
    default:
        return p >= SRVN_P_T_FIRST && sn_ext_is_hold(p, k);
    }
}

srvn_why_t sn_why(srvn_part_t p, int k)
{
    const srv_view_t *v = &sn.view;
    if (sn_is_off(p, k)) {
        return SRVN_WHY_OK;
    }
    switch (p) {
    case SRVN_P_RAIL:
    case SRVN_P_MV_SET:
        return srvn_on_why(v);
    case SRVN_P_ALL_OFF:
        return srvn_off_why(v);
    case SRVN_P_ARM:
        return srvn_arm_why(v);
    case SRVN_P_PORT:
    case SRVN_P_CH_PORT:
        return srvn_port_why(v, (unsigned)sn_port_of(p, k));
    case SRVN_P_ACTIVE_ON: {
        const srvn_why_t why = srvn_on_why(v);
        return why != SRVN_WHY_OK ? why
               : srvn_active_off(v) == 0u ? SRVN_WHY_NONE_ACTIVE : SRVN_WHY_OK;
    }
    case SRVN_P_SRC:
    case SRVN_P_CH_SRC:
        return srvn_src_why(v);
    case SRVN_P_LIST:
        /* OFF always; PASS and BENCH, its last row for every channel. */
        return k == (int)RCNODE_SSRC_OFF ? srvn_src_why(v)
               : srvn_src_on_why(v, k == SRVN_LIST_ROWS - 1 || sn.list < 0
                                        ? (uint16_t)RCNODE_SPT_PORTS
                                        : (uint16_t)(1u << sn.list));
    case SRVN_P_ALL_PASS:
    case SRVN_P_ALL_BENCH:
        return srvn_src_on_why(v, RCNODE_SPT_PORTS);
    case SRVN_P_LOG_RUN:
        return log_why();
    case SRVN_P_LOG_GRAPH:
        return sn.last.name[0] != '\0' ? SRVN_WHY_OK : SRVN_WHY_NO_LOG;
    case SRVN_P_RESET_COUNTS:
    case SRVN_P_G_PEAKS:
    case SRVN_P_CH_PEAKS: {
        const srvn_why_t why = srvn_src_why(v);
        return why == SRVN_WHY_ARMED ? SRVN_WHY_OK : why;
    }
    case SRVN_P_MV_DOWN:
    case SRVN_P_MV_UP: {
        const srvn_why_t why = srvn_src_why(v);
        if (why != SRVN_WHY_OK && why != SRVN_WHY_ARMED) {
            return why;
        }
        if (srvn_set_mv(v) == 0u) {
            return SRVN_WHY_NO_SET;
        }
        if (p == SRVN_P_MV_DOWN) {
            return sn.mv <= RCNODE_SMV_MIN ? SRVN_WHY_RANGE : SRVN_WHY_OK;
        }
        if (sn.mv >= RCNODE_SMV_MAX) {
            return SRVN_WHY_RANGE;
        }
        return sn_rail_up() ? SRVN_WHY_OK : srvn_on_why(v);
    }
    default:
        return p >= SRVN_P_T_FIRST ? sn_ext_why(p, k) : SRVN_WHY_OK;
    }
}

void sn_remember(const srv_view_t *v)
{
    if (srvn_up(v)) {
        const bool named = (v->f.flags & RCNODE_SF_IOMCU) != 0u
                           && v->f.fitted != 0u;
        sn.seen.known = true;
        sn.seen.arm = srvn_armed(v) || srvn_asking(v);
        sn.seen.fitted = named ? v->f.fitted : (uint16_t)RCNODE_SPT_PORTS;
    } else if (!srvn_takes_off(v)) {
        memset(&sn.seen, 0, sizeof(sn.seen));
    }
}

bool sn_leave_owes_safe(void)
{
    const bool unseen = srvn_takes_off(&sn.view) && !sn.seen.known;
    return sn.seen.arm || sn.arm_asked || unseen;
}
