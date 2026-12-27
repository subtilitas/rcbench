/**
 * @file
 * @brief Board 4's POWER registers from the rail controller; see
 *        rsn9_power.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_power.h"

#include "link_msg.h"
#include "link_pages_power.h"

_Static_assert(RSN9_POWER_EXTRA == LINK_PW_COUNT_RSN9 - LINK_PW_RAIL_MV,
               "board 4's registers run from RAIL_MV to CHECK");
_Static_assert(LINK_PW_MV_MIN == RSN9_SET_MIN_MV && LINK_PW_MV_MAX == RSN9_SET_MAX_MV,
               "RAIL_MV's range is the controller's");
_Static_assert(RSN9_PORTS == LINK_PW_PORTS, "one POWER bit a port");
_Static_assert(LINK_PW_STATE_OFF == RSN9_ST_OFF && LINK_PW_STATE_RUN == RSN9_ST_RUN
                   && LINK_PW_STATE_FAULT == RSN9_ST_FAULT,
               "POWER's STATE names the controller's states");

void rsn9_power_regs(const rsn9_status_t *st, uint16_t set_mv,
                     rsn9_reason_t kept, uint16_t pause, uint16_t *out)
{
    out[0] = set_mv; /* LINK_PW_RAIL_MV */
    out[LINK_PW_STATE - LINK_PW_RAIL_MV] = (uint16_t)st->state;
    out[LINK_PW_REASON - LINK_PW_RAIL_MV] =
        (uint16_t)(st->reason != RSN9_R_NONE ? st->reason : kept);
    out[LINK_PW_VIN_MV - LINK_PW_RAIL_MV] = st->vin_mv;
    out[LINK_PW_RAIL_V_MV - LINK_PW_RAIL_MV] = st->rail_mv;
    out[LINK_PW_HB_PAUSE - LINK_PW_RAIL_MV] = pause;
    uint16_t ck = st->ports_checked ? (uint16_t)(st->ports_found & LINK_PW_PORT_ALL) : 0u;
    if (st->ports_checked)
        ck |= LINK_PW_CK_CHECKED;
    if (st->sw_mismatch)
        ck |= LINK_PW_CK_MISMATCH;
    if (st->tested)
        ck |= LINK_PW_CK_TESTED;
    out[LINK_PW_CHECK - LINK_PW_RAIL_MV] = ck;
}

uint16_t rsn9_power_fitted(const rsn9_status_t *st)
{
    if (st->ports_checked)
        return (uint16_t)(st->ports_found & LINK_PW_PORT_ALL);
    return st->sw_fitted ? (uint16_t)LINK_PW_PORT_ALL : 0u;
}

rsn9_reason_t rsn9_power_refusal(const rsn9_status_t *st)
{
    if (!st->sw_fitted || (st->ports_checked && st->ports_found == 0u))
        return RSN9_R_NO_SWITCHES;
    if (st->latched)
        return st->reason;
    if (st->test_only)
        return RSN9_R_TEST_RUNNING;
    /* A failure not cleared by an OFF yet (a console test's): RAIL 1 could
     * not start the controller, so it is refused, not taken in silence. */
    if (st->state == RSN9_ST_FAULT)
        return st->reason;
    return RSN9_R_NONE;
}

void rsn9_power_plan(uint8_t off, uint8_t n, const uint16_t *in,
                     const rsn9_status_t *st, bool on, rsn9_power_plan_t *p)
{
    const unsigned end = (unsigned)off + n;
    *p = (rsn9_power_plan_t){0};
    if (n == 0u || end > LINK_PW_COUNT_RSN9) {
        p->nack = (uint8_t)LINK_NACK_BAD_RANGE;
        return;
    }
    p->off_first = off == LINK_PW_RAIL && in[0] == 0u;
    if (end > LINK_PW_RAIL_MV + 1u) {
        p->nack = (uint8_t)LINK_NACK_READ_ONLY;
        return;
    }
    p->set_mv = end == LINK_PW_RAIL_MV + 1u;
    if (p->set_mv) {
        p->mv = in[LINK_PW_RAIL_MV - off];
        if (!rsn9_power_mv_ok(p->mv)) {
            p->nack = (uint8_t)LINK_NACK_BAD_VALUE;
            p->set_mv = false;
            return;
        }
    }
    if (off == LINK_PW_RAIL && in[0] == 1u && !on
        && rsn9_power_refusal(st) != RSN9_R_NONE) {
        p->nack = (uint8_t)LINK_NACK_BAD_VALUE;
        p->set_mv = false;
        return;
    }
    if (off < LINK_PW_COUNT)
        p->page_n = (uint8_t)((end > LINK_PW_COUNT ? LINK_PW_COUNT : end) - off);
}

uint16_t rsn9_power_trip(rsn9_state_t was, const rsn9_status_t *st,
                         bool requested)
{
    if (!requested || st->test_only || was == RSN9_ST_FAULT
        || st->state != RSN9_ST_FAULT)
        return 0u;
    uint16_t bits = LINK_PW_TRIP_RAIL;
    if (st->reason == RSN9_R_CRIT) {
        bits |= LINK_PW_TRIP_CRIT_N;
        if (st->crit_port < RSN9_PORTS)
            bits |= LINK_PW_TRIP_CF(st->crit_port);
    }
    return bits;
}

uint16_t rsn9_power_pause_reg(uint16_t seq, uint16_t ms)
{
    const uint16_t capped = ms > LINK_PW_PAUSE_MAX_MS ? (uint16_t)LINK_PW_PAUSE_MAX_MS : ms;
    return (uint16_t)(((unsigned)(seq & 0x0Fu) << 12) | capped);
}

bool rsn9_power_mv_ok(uint16_t mv)
{
    return mv >= LINK_PW_MV_MIN && mv <= LINK_PW_MV_MAX;
}

bool rsn9_power_busy(rsn9_state_t s)
{
    return s != RSN9_ST_OFF && s != RSN9_ST_RUN && s != RSN9_ST_FAULT;
}

bool rsn9_power_own_pause(rsn9_state_t s)
{
    return s == RSN9_ST_F8;
}
