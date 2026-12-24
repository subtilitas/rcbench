/**
 * @file node_srv_card_ev.c
 * @brief The panel's operations into the ARM card and the run's grant
 *        (node_srv_card_ev.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_card_ev.h"

#include "esp_log.h"

#include "link_pages.h"
#include "node.h"
#include "node_srv_win.h"

uint8_t nce_ask_closed(const nsa_t *a, bool closed, const char *why)
{
    if (!closed) {
        return 0u;
    }
    ESP_LOGI(NODE_TAG, "srv: card %u closed without the hold: %s",
             (unsigned)a->seq, why);
    return RCNODE_SEV_ASK_END;
}

void nce_grant_ended(const nsg_t *g, bool ended, const char *why)
{
    if (ended) {
        ESP_LOGI(NODE_TAG, "srv: run grant ended after %u ARMs: %s",
                 (unsigned)g->arms, why);
    }
}

uint8_t nce_accept_went(const nsa_t *a, const node_srv_pol_t *p, nsg_acc_t r)
{
    if (r == NSG_ACC_CARD) {
        ESP_LOGI(NODE_TAG, "srv: ACCEPT: card %u waits for the hold", (unsigned)a->seq);
    } else if (r == NSG_ACC_TAKEN) {
        ESP_LOGI(NODE_TAG, "srv: ACCEPT: a bond in APP MODE, taken without the card");
    } else if (r == NSG_ACC_REFUSED) {
        ESP_LOGW(NODE_TAG, "srv: ACCEPT refused (%d %s)", (int)p->arm_why,
                 node_srv_arm_why_name(p->arm_why));
        return RCNODE_SEV_ASK_END;
    }
    return 0u;
}

uint8_t nce_event(const nce_t *c, const srv_ev_t *ev, const nce_in_t *in)
{
    uint8_t out = 0u;
    switch (ev->kind) {
    case EV_ARM: {
        /* A bond at the write and still at the pump, with APP MODE on,
         * arms at once; every other ARM waits for the card's 2s hold.
         * An ARM outside a run never uses the run's grant. */
        const bool was_on = c->grant->on;
        node_srv_arm_why_t why = NODE_SRV_ARM_OK;
        const nsg_arm_t r = nsg_arm(c->grant, c->ask, c->pol, ev->value,
                                    ev->addr, ev->bonded && in->bonded,
                                    in->app_mode, in->now, &why);
        nce_grant_ended(c->grant, was_on, "ARM");
        ESP_LOGI(NODE_TAG, "srv: ARM 0x%04X from %02X:%02X:%02X:%02X:%02X:%02X"
                 " (%s, APP MODE %s): %s (%d %s), card %u", (unsigned)ev->value,
                 ev->addr[5], ev->addr[4], ev->addr[3], ev->addr[2], ev->addr[1],
                 ev->addr[0], ev->bonded && in->bonded ? "bonded" : "not bonded",
                 in->app_mode ? "ON" : "OFF",
                 r == NSG_ARM_CARD ? "the card waits for the hold"
                 : r == NSG_ARM_TAKEN ? "taken without the card" : "refused",
                 (int)why, node_srv_arm_why_name((uint8_t)why), (unsigned)c->ask->seq);
        if (r == NSG_ARM_REFUSED) {
            out |= RCNODE_SEV_ARM_FAILED;
        }
        break;
    }
    case EV_ACCEPT: {
        /* A bond in APP MODE is accepted at once; any other waits for the
         * 2s hold on the glass.  Neither switches anything on. */
        const bool free_ok = ev->bonded && in->bonded && in->app_mode
                             && nsw_can_go(c->view);
        out |= nce_accept_went(c->ask, c->pol,
                               nsg_accept(c->grant, c->ask, c->pol, ev->addr,
                                          free_ok, in->now));
        break;
    }
    case EV_GRANT: {
        const nsg_gone_t gone =
            nsg_go(c->grant, c->pol, &ev->go, ev->addr,
                   ev->bonded && in->bonded && in->app_mode,
                   nsw_go_mv_ok(c->view, in->gate, &ev->go), in->now);
        if (gone != NSG_GO_KEPT) {
            ESP_LOGI(NODE_TAG, "srv: GRANT %u for S%u %s", (unsigned)ev->go.run,
                     (unsigned)ev->go.port,
                     gone == NSG_GO_TAKEN ? "taken" : "refused");
        }
        break;
    }
    case EV_RUN_GO: {
        const node_srv_arm_why_t why =
            nsg_run_go(c->grant, c->pol, ev->value, ev->addr,
                       c->view->power[LINK_PW_PORT_ON],
                       c->view->power[LINK_PW_RAIL_MV], in->now);
        ESP_LOGI(NODE_TAG, "srv: RUN %u: %s (%d %s)", (unsigned)ev->value,
                 why == NODE_SRV_ARM_OK ? "taken" : "refused", (int)why,
                 node_srv_arm_why_name((uint8_t)why));
        if (why != NODE_SRV_ARM_OK) {
            out |= RCNODE_SEV_ARM_FAILED;
        }
        break;
    }
    case EV_RUN: {
        bool carded = false;
        const node_srv_arm_why_t why =
            nsg_run(c->grant, c->ask, c->pol, ev->value, ev->addr, in->now, &carded);
        if (carded) {
            ESP_LOGI(NODE_TAG, "srv: RUN ARM 0x%04X: card %u waits for the hold",
                     (unsigned)ev->value, (unsigned)c->ask->seq);
        } else {
            ESP_LOGI(NODE_TAG, "srv: RUN ARM 0x%04X without the card %s (%d %s)",
                     (unsigned)ev->value,
                     why == NODE_SRV_ARM_OK ? "taken" : "refused", (int)why,
                     node_srv_arm_why_name((uint8_t)why));
            if (why != NODE_SRV_ARM_OK) {
                out |= RCNODE_SEV_ARM_FAILED;
            }
        }
        break;
    }
    case EV_RUN_END:
        nce_grant_ended(c->grant, nsg_end(c->grant, NSG_END_RUN), "RUN end");
        break;
    case EV_ASK_HOLD: {
        const node_srv_arm_why_t why =
            nsg_hold(c->grant, c->ask, c->pol, (uint8_t)ev->value, in->now);
        ESP_LOGI(NODE_TAG, "srv: card %u held: ARM 0x%04X %s (%d %s)",
                 (unsigned)ev->value, (unsigned)c->ask->roles,
                 why == NODE_SRV_ARM_OK ? "taken" : "refused", (int)why,
                 node_srv_arm_why_name((uint8_t)why));
        if (why != NODE_SRV_ARM_OK) {
            out |= RCNODE_SEV_ASK_END | RCNODE_SEV_ARM_FAILED;
        }
        break;
    }
    case EV_ASK_RELEASE:
        if (c->ask->seq == (uint8_t)ev->value) {
            out |= nce_ask_closed(c->ask, nsa_close(c->ask, NSA_END_RELEASED), "released");
        }
        break;
    default:
        break;
    }
    return out;
}
