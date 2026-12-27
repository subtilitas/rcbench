/**
 * @file
 * @brief The SERVO NODE screen's requests to the controller (srvn_req.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_req.h"

#include <stddef.h>

#include "link_pages_control.h"

bool srvn_req_is_off(const srvn_req_t *r)
{
    if (r == NULL) {
        return false;
    }
    switch (r->kind) {
    case SRVN_REQ_RAIL:
    case SRVN_REQ_PORT:
    case SRVN_REQ_SOURCE:   /* RCNODE_SSRC_OFF is 0, as for RAIL and PORT */
        return r->on == 0u;
    case SRVN_REQ_SAFE:
        return true;
    default:
        return false;
    }
}

bool srvn_req_void(const srvn_req_t *r, uint32_t stamp, uint32_t safes)
{
    return r != NULL && stamp != safes
           && (r->kind == SRVN_REQ_ARM || r->kind == SRVN_REQ_ARM_RUN);
}

void srvn_req_stops(srvn_req_t *r, uint32_t stamp, uint32_t stops)
{
    if (stamp != stops && r->kind != SRVN_REQ_STALL) {
        r->b = 0u;
    }
}

/** @brief An ON or a set point asked: the hold for it, where one completed.
 *  @param c The controller.  @param r The request, its b the hold's number.
 *  @param port 1 to 9.  @param what As srv_node_held()'s.
 *  @param ok The controller took it.  @param now_ms The clock, ms.
 *  @return @p ok. */
static bool by_hold(srv_node_t *c, const srvn_req_t *r, unsigned port,
                    uint16_t what, bool ok, uint32_t now_ms)
{
    if (ok) {
        srv_node_held(c, r->b, (uint8_t)port, what, now_ms);
    }
    return ok;
}

/** @brief The first port of a mask.  @param mask Not 0.  @return 1 to 9; 1
 *         for none. */
static unsigned first_port(uint16_t mask)
{
    unsigned k = 0u;
    while (k + 1u < RCNODE_SRV_CH && (mask & (1u << k)) == 0u) {
        ++k;
    }
    return (mask & (1u << k)) != 0u ? k + 1u : 1u;
}

/**
 * @brief Every port of a mask on or off.
 * @param c The controller.  @param mask The ports.  @param on ON or OFF.
 * @return true when each was taken.
 */
static bool ports(srv_node_t *c, uint16_t mask, bool on)
{
    bool ok = mask != 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((mask & (1u << k)) != 0u) {
            ok = srv_node_port(c, k, on) && ok;
        }
    }
    return ok;
}

bool srvn_req_apply(srv_node_t *c, const srvn_req_t *r, uint32_t now_ms)
{
    if (c == NULL || r == NULL) {
        return false;
    }
    switch (r->kind) {
    case SRVN_REQ_RAIL:
        return by_hold(c, r, 1u, RCNODE_SPT_RAIL, srv_node_rail(c, r->on != 0u),
                       now_ms);
    case SRVN_REQ_PORT:
        return by_hold(c, r, first_port(r->a), r->a,
                       ports(c, r->a, r->on != 0u), now_ms);
    case SRVN_REQ_SETMV:
        return by_hold(c, r, 1u, SRV_HELD_MV,
                       srv_node_setmv(c, r->a, r->on != 0u), now_ms);
    case SRVN_REQ_SOURCE: return srv_node_source(c, r->a, r->on);
    case SRVN_REQ_PEAKS:  return srv_node_peaks(c, r->on);
    case SRVN_REQ_ARM:    return srv_node_arm(c, now_ms) == SRV_ARM_OK;
    case SRVN_REQ_ARM_RUN:
        /* A test run arms surfaces only: a PASS-through throttle stays
         * SAFE and cannot mirror the receiver during the run. */
        return srv_node_arm_run(c, LINK_ARM_SURFACE, true, now_ms) == SRV_ARM_OK;
    case SRVN_REQ_SAFE:   return srv_node_safe(c);
    case SRVN_REQ_STALL:  return srv_node_stall(c, r->a, r->b, r->on);
    default:              return false;
    }
}

uint8_t srvn_req_win_steps(bool open, bool run)
{
    return (open || run) ? 1u : 2u;
}
