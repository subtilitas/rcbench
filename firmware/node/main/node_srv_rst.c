/**
 * @file node_srv_rst.c
 * @brief The servo node's RESTART in the control task (node_srv_rst.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_rst.h"

#include "mstime.h"
#include "node_srv_evq.h"

nss_rs_t nsx_take(nsx_t *x, const node_srv_view_t *v, bool on_waiting, uint32_t now)
{
    nss_rs_t why = nss_restart_check(v);
    if (why == NSS_RS_OK && on_waiting) {
        why = NSS_RS_RAIL;
    }
    if (why == NSS_RS_OK) {
        x->taken = true;
        x->ms = now;
    }
    return why;
}

bool nsx_refuses(const nsx_t *x, uint8_t kind)
{
    return x->taken && kind != EV_KA && kind != EV_SAFE && kind != EV_RESTART
           && kind != EV_ASK_RELEASE && kind != EV_RUN_END;
}

bool nsx_due(const nsx_t *x, uint32_t now, bool off_answered)
{
    return x->taken && mstime_elapsed(now, x->ms, NSX_MIN_MS)
           && (off_answered || mstime_elapsed(now, x->ms, NSX_MAX_MS));
}
