/**
 * @file node_ble_far.c
 * @brief See node_ble_far.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_ble_far.h"

#include "snl_rig.h"

static uint32_t s_card_ms;   /**< the 2s hold on the node's card */
static uint32_t s_ask_at;    /**< when the card opened */
static uint32_t s_cut_at;    /**< when the radio went */
static bool     s_cut;       /**< it is gone */
static bool     s_run;       /**< a run's grant stands (node_srv_grant.h) */
static unsigned s_cmds, s_cards;
static uint32_t s_safe_at;   /**< since when it is SAFE                    */
static bool     s_was_safe;  /**< and that it is                           */

/* node_srv_grant.h and node_srv_ask.h of the node's firmware. */
#define FAR_SAFE_MS 30000u   /**< NSG_SAFE_MS: SAFE this long ends a grant */
#define FAR_OPEN_MS 10000u   /**< NSA_OPEN_MS: how long a card is open     */

void ble_card(uint32_t card_ms) { s_card_ms = card_ms; }
static uint16_t s_flags;     /**< RCNODE_SF_RAIL while the rail is on */
static void   (*s_on_write)(const rcnode_ctl_t *w); /**< the suite's node */

void ble_fresh(uint32_t t0, uint32_t card_ms)
{
    /* The suite's main() is the other file's: greatest.h's parts here. */
    (void)t_case_failed;
    (void)test_summary;
    (void)t_install_crash_handler;
    up_at(t0 - 300u);
    s_card_ms = card_ms;
    s_cut = false;
    s_run = false;
    s_was_safe = false;
    s_cmds = 0u;
    s_cards = 0u;
    s_flags = 0u;
    ble_iomcu_lost(false);
    clear_writes(&g);
}

/** @brief The node's IOmcu answers nothing: SAFE, the grant over. */
static bool s_lost;

void ble_iomcu_lost(bool lost) { s_lost = lost; }

/** @brief The node acts on what it took. */
static void node(void)
{
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (s_on_write != NULL) {
            s_on_write(&g.w[i]);
        }
        switch (g.w[i].op) {
        case RCNODE_OP_SRV_SAFE:
            s_arm = RCNODE_SRV_SAFE;
            break;
        case RCNODE_OP_SRV_STOP:        /* latched: the grant ends */
            s_arm = RCNODE_SRV_SAFE;
            s_run = false;
            break;
        case RCNODE_OP_SRV_RUN:
            if (g.w[i].run_on == 0u) {
                s_run = false;
                break;
            }
            if (s_run) {                /* the grant: no second card */
                s_arm = RCNODE_SRV_ARMED;
                break;
            }
            s_run = true;
            s_arm = RCNODE_SRV_ARM_ASK;
            s_ask_at = g.now;
            ++s_cards;
            break;
        case RCNODE_OP_SRV_ARM:
            s_arm = RCNODE_SRV_ARM_ASK;
            s_ask_at = g.now;
            ++s_cards;
            break;
        case RCNODE_OP_SRV_CMD:
            ++s_cmds;
            break;
        default:
            break;
        }
    }
    clear_writes(&g);
    if (s_lost) {
        s_arm = RCNODE_SRV_SAFE;
        s_run = false;
    }
    if (s_arm == RCNODE_SRV_ARM_ASK && g.now - s_ask_at >= s_card_ms) {
        s_arm = RCNODE_SRV_ARMED;
    } else if (s_arm == RCNODE_SRV_ARM_ASK
               && g.now - s_ask_at >= FAR_OPEN_MS) {
        s_arm = RCNODE_SRV_SAFE;        /* nobody held it */
        s_run = false;
    }
    const bool safe = s_arm == RCNODE_SRV_SAFE;
    if (safe && !s_was_safe) {
        s_safe_at = g.now;
    } else if (safe && g.now - s_safe_at >= FAR_SAFE_MS) {
        s_run = false;
    }
    s_was_safe = safe;
}

void ble_ms(uint32_t seq, uint8_t st, rio_pulse_ask_t *ask)
{
    if (s_cut) {
        ++g.now;
        if (g.now - s_cut_at >= 300u) {
            s_arm = RCNODE_SRV_SAFE;
        }
    } else {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, s_flags, s_ports);
        }
        run(&g, 1u);
        node();
    }
    snl_pulse_state(&l, seq, st);
    snl_step(&l, &g.c, g.now);
    snl_pulse(&l, ask);
}

void ble_post(const servo_cmd_t *c, unsigned k, const snl_range_t *range)
{
    snl_set_range(&l, range);
    snl_post(&l, c, k, &g.c, g.now);
}

void ble_power(bool rail, uint16_t ports)
{
    s_flags = rail ? RCNODE_SF_RAIL : 0u;
    s_ports = ports;
}

void ble_scope(bool on) { srv_node_run_scope(&g.c, on); }

void ble_safe(void) { (void)srv_node_safe(&g.c); }

void ble_stop(bool on)
{
    g.stopped = on;
    g.stop_seq += on ? 1u : 0u;
}

void ble_cut(void)
{
    s_cut = true;
    s_cut_at = g.now;
}

bool ble_req(const srvn_req_t *r) { return srvn_req_apply(&g.c, r, g.now); }

void ble_cmd(const uint16_t *cmd) { (void)srv_node_cmd(&g.c, cmd, g.now); }

void ble_on_write(void (*fn)(const rcnode_ctl_t *w)) { s_on_write = fn; }

void ble_write_ms(uint32_t ms) { g.wr_delay = ms; }

void ble_bond(bool on) { g.unbonded = !on; }

uint32_t ble_errors(void) { return srv_node_errors(&g.c); }

void ble_view(srv_view_t *out) { srv_node_view(&g.c, g.now, out); }

uint8_t ble_arm(void) { return s_arm; }

const snl_t *ble_session(void) { return &l; }

unsigned ble_cmds(void) { return s_cmds; }

unsigned ble_cards(void) { return s_cards; }
