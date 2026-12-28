/**
 * @file
 * @brief The servo node's channel stream into a bench file's node columns,
 *        see srv_win_log.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_win_log.h"
#include "srv_win_log_test.h"

#include <string.h>

void srv_win_log_take(log_node_t *out, const rcnode_srv_win_t *w)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (w == NULL) {
        return;
    }
    out->have   = true;
    out->swin   = w->swin;
    out->have_i = (uint16_t)(w->have_i & LOG_NODE_MASK);
    out->have_v = (uint16_t)(w->have_v & LOG_NODE_MASK);
    for (unsigned k = 0u; k < LOG_NODE_PORTS && k < RCNODE_SRV_CH; ++k) {
        out->mean_ma[k] = w->ch[k].mean_ma;
        out->max_ma[k]  = w->ch[k].max_ma;
        out->mean_mv[k] = w->ch[k].mean_mv;
    }
}

size_t srv_win_log_next(const srv_win_t *m, srv_win_cursor_t *c,
                        log_node_t *out, size_t max)
{
    if (m == NULL || c == NULL) {
        return 0u;
    }
    size_t n = 0u;
    while (out == NULL || n < max) {
        const srv_win_rec_t *rec = srv_win_next(m, c);
        if (rec == NULL) {
            break;
        }
        const uint8_t f = rec->win.flags;
        if ((f & RCNODE_SWF_SENSE) == 0u || (f & RCNODE_SWF_REPEAT) != 0u) {
            continue;               /* no new window in it */
        }
        if (out != NULL) {
            srv_win_log_take(&out[n], &rec->win);
            ++n;
        }
    }
    return n;
}

size_t srv_win_log_pass(const srv_win_t *m, srv_win_cursor_t *c,
                        bool logged, log_node_t *out, size_t max)
{
    if (!logged || out == NULL) {
        return 0u;              /* they wait for a pass with rows */
    }
    return srv_win_log_next(m, c, out, max);
}
