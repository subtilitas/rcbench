/**
 * @file node_srv_stallq.c
 * @brief The stall stop's glue on the `srv` task (node_srv_stallq.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"
#include "node_srv_chan.h"
#include "node_srv_stall.h"
#include "node_srv_stallq.h"
#include "node_srv_subq.h"

#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the mailbox */
static rcnode_ctl_t s_box;     /**< the newest SRV_STALL */
static bool         s_full;    /**< s_box waits for the pump */
static nstall_t     s_stall;   /**< the rule (`srv`'s own; zero is no rule) */

void node_srv_post_stall(const rcnode_ctl_t *c)
{
    if (c == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_box = *c;
    s_full = true;
    taskEXIT_CRITICAL(&s_mux);
}

bool node_srv_stallq_pump(node_srv_pol_t *p, nsa_t *ask, bool ble_up, bool accepted)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    bool have = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_full) {
        c = s_box;
        s_full = false;
        have = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!ble_up) {
        nstall_end(&s_stall);
        return false;
    }
    if (have) {
        const uint8_t why = nstall_set(&s_stall, &c, accepted);
        node_srv_chan_end(RCNODE_OP_SRV_STALL,
                          (uint8_t)(why == RCNODE_SOY_OK ? RCNODE_SOR_TAKEN
                                                         : RCNODE_SOR_REFUSED),
                          why);
        ESP_LOGI(NODE_TAG, "srv: stall rule 0x%03X at %umA for %u windows: %s",
                 (unsigned)c.stall_mask, (unsigned)c.stall_ma,
                 (unsigned)c.stall_wins, why == RCNODE_SOY_OK ? "taken" : "refused");
    }
    const int k = nstall_take(&s_stall, node_srv_link_own());
    if (k < 0) {
        return false;
    }
    const bool closed = nstall_stop(p, ask);
    node_srv_chan_end(RCNODE_OP_SRV_STALL, RCNODE_SOR_TAKEN, (uint8_t)(k + 1));
    ESP_LOGW(NODE_TAG, "srv: S%d stalled: STOP, all outputs off", k + 1);
    return closed;
}
