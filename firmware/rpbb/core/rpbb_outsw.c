/**
 * @file rpbb_outsw.c
 * @brief Output disconnect and leg enable sequence, heartbeat line
 *        (rpbb_outsw.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_outsw.h"

void rpbb_outsw_init(rpbb_outsw_t *s)
{
    s->st = RPBB_SW_OPEN;
    s->since_us = 0;
}

rpbb_outsw_out_t rpbb_outsw_step(rpbb_outsw_t *s, const rpbb_outsw_in_t *in,
                                 uint32_t now_us)
{
    if (in->clamp) {
        s->st = RPBB_SW_CLAMPED;
    } else if (s->st == RPBB_SW_CLAMPED && in->vout_mv < in->vtrip_mv) {
        s->st = RPBB_SW_OPEN;
    }
    if (s->st == RPBB_SW_CLAMPED) {
        /* held open until CLAMPk is low and VOUT below the trip level */
    } else if (in->fault || !in->hb_ok || !in->connect) {
        s->st = RPBB_SW_OPEN;
    } else if (s->st == RPBB_SW_OPEN) {
        s->st = RPBB_SW_CLOSING;
        s->since_us = now_us;
    }
    if (s->st == RPBB_SW_CLOSING &&
        (uint32_t)(now_us - s->since_us) >= RPBB_DCON_CLOSE_US) {
        s->st = RPBB_SW_CLOSED;
    }
    rpbb_outsw_out_t out;
    out.dcon = s->st == RPBB_SW_CLOSING || s->st == RPBB_SW_CLOSED;
    out.clamped = s->st == RPBB_SW_CLAMPED;
    out.legs_on = s->st == RPBB_SW_CLOSED && in->run;
    return out;
}

void rpbb_hbout_init(rpbb_hbout_t *h, uint32_t now_us)
{
    h->level = false;
    h->stopped = false;
    h->last_us = now_us;
}

bool rpbb_hbout_step(rpbb_hbout_t *h, bool loop_ok, uint32_t now_us)
{
    if (!loop_ok) {
        h->stopped = true;
    }
    if (h->stopped) {
        h->level = false;
        return false;
    }
    if ((uint32_t)(now_us - h->last_us) >= RPBB_HB_HALF_US) {
        h->level = !h->level;
        /* keep the 2ms cadence against the caller's jitter; resync
         * after a gap of more than one half period */
        h->last_us += RPBB_HB_HALF_US;
        if ((uint32_t)(now_us - h->last_us) >= RPBB_HB_HALF_US) {
            h->last_us = now_us;
        }
    }
    return h->level;
}
