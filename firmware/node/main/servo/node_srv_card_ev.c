/**
 * @file node_srv_card_ev.c
 * @brief The panel's operations into the ARM card and the run's grant
 *        (node_srv_card_ev.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_card_ev.h"

#include "esp_log.h"

#include "link_pages_power.h"
#include "node.h"
#include "node_srv_frame.h"
#include "node_srv_thr.h"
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
        nce_grant_ended(c->grant, nsg_run_end(c->grant, ev->value != 0u, in->now),
                        "RUN end");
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

uint8_t nce_stop(const nce_t *c, uint32_t now)
{
    node_srv_pol_stop(c->pol, now);
    nce_grant_ended(c->grant, nsg_stop(c->grant), "STOP");
    return nce_ask_closed(c->ask, nsa_close(c->ask, NSA_END_STOP), "STOP");
}

uint8_t nce_safe(const nce_t *c)
{
    node_srv_pol_safe(c->pol);
    return nce_ask_closed(c->ask, nsa_close(c->ask, NSA_END_SAFE), "SAFE");
}

void nce_power_on(const nce_t *c, const srv_ev_t *ev, uint32_t now)
{
    /* A central's ON (SRV_POWER, after the 2s hold on its own screen) is
     * judged as the screen's. */
    node_srv_pw_why_t why = node_srv_pol_power_on(c->pol, now);
    if (ev->kind == EV_PW_ON_BLE) {
        /* Only the card accepts a central: the console's source never
         * does, while it stands or after. */
        why = node_srv_ble_on_why(why, c->pol->card);
        if (why == NODE_SRV_PW_OK && nsg_off_keeps(c->grant, ev->value)) {
            why = NODE_SRV_PW_OFF_OWED; /* every panel has words for it */
        }
        if (why == NODE_SRV_PW_OK
            && !nsg_on_ok(c->grant, ev->value, c->view->power[LINK_PW_RAIL_MV])) {
            why = NODE_SRV_PW_GRANT;
        }
        if (why == NODE_SRV_PW_OK) {
            nsg_began(c->grant);        /* its page comes before the output */
        }
    }
    ESP_LOGI(NODE_TAG, "srv: %s ON 0x%04X %s (%d)",
             ev->kind == EV_PW_ON ? "screen" : "central", (unsigned)ev->value,
             why == NODE_SRV_PW_OK ? "taken" : "refused", (int)why);
    nsp_post_on(c->pw, ev->value, why);
}

void nce_off_here(const nce_t *c, uint16_t what, uint32_t at)
{
    bool known = false;
    const uint16_t thr = nthr_bound(c->view, &known);
    nsg_off_here(c->grant, c->pol, what,
                 known ? thr : (uint16_t)RCNODE_SPT_PORTS, at);
    if (nsp_busy(c->pw) && nsg_off_keeps(c->grant, nsp_target(c->pw))) {
        (void)nsp_drop(c->pw, NODE_SRV_PW_OFF_OWED);    /* a port's, under RAIL OFF */
    }
}

uint8_t nce_link(const nce_t *c, const nce_in_t *in)
{
    if (nsg_bond(c->grant, c->pol, in->bonded, in->app_mode)) {
        ESP_LOGW(NODE_TAG, "srv: APP MODE off or no bond: the link is no longer"
                 " accepted, every output off");
        nsp_post_off(c->pw, (uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
    }
    return nce_accept_went(c->ask, c->pol,
                           nsg_accept_step(c->grant, c->ask, c->pol, in->now));
}

uint8_t nce_step(const nce_t *c, uint32_t now, node_srv_out_t *out)
{
    node_srv_pol_step(c->pol, now, out);
    if (!c->pol->ble && c->pw->end.why == (uint8_t)NODE_SRV_PW_GRANT) {
        /* The grant went with its link.  A panel before SRV_GRANT refuses a
         * power packet with this reason: the next one is not to get it. */
        c->pw->end.why = (uint8_t)NODE_SRV_PW_NO_PANEL;
    }
    const nsa_end_t e = nsa_step(c->ask, c->pol, now);
    const uint8_t sev = nce_ask_closed(c->ask, e != NSA_END_NONE,
                                       e == NSA_END_TIMEOUT ? "10s" :
                                       e == NSA_END_STOP ? "STOP flag" : "link");
    const nsg_end_t ge = nsg_step(c->grant, c->pol, now);
    nce_grant_ended(c->grant, ge != NSG_END_NONE,
                    ge == NSG_END_STOP ? "STOP" : ge == NSG_END_IOMCU ? "IOmcu"
                    : ge == NSG_END_SAFE ? "SAFE 30s"
                    : ge == NSG_END_WORD ? "no word of the run for 30s" : "link");
    if (nsg_take_off(c->grant, c->pol)) {
        ESP_LOGW(NODE_TAG, "srv: the run lost its grant: SAFE, every output off");
        node_srv_pol_off(c->pol);
        nsp_post_off(c->pw, (uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
    }
    /* An ON waiting, or waiting for the PD mini, ends with the gate; the
     * OFFs owed hold the reads back. */
    nsp_pump(c->pw, c->pol, now);
    return sev;
}
