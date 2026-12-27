/**
 * @file servo_run_prep_rig.h
 * @brief A servo node nobody has set up for a run: its rail, ports, sources
 *        and set point move only by the writes of the panel's own controller
 *        (node_ble_far.h), each answered np_lat() ms after it went, and its
 *        binding only by the jobs the panel's one writer posts.  For the
 *        suites of a configuration with node_prep.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "link_pages_outputs.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "outputs_node.h"
#include "servo_node_prep.h"
#include "servo_run_node_rig.h"

/** @brief The node. */
static struct {
    uint8_t    src[9];         /**< each channel's source */
    uint16_t   mv;             /**< the set point */
    bool       rail;           /**< on */
    uint16_t   ports;          /**< on */
    bool       accepted;       /**< this link's card was held */
    uint32_t   trips;          /**< counted */
    uint32_t   offs;           /**< OFFs pressed on it, counted */
    bool       deaf_on;        /**< takes no ON */
    bool       deaf_src;       /**< takes no source */
    bool       deaf_mv;        /**< takes no set point */
    bool       deaf_port;      /**< takes the rail's ON and no port's */
    bool       deaf_off;       /**< its rail stays on */
    bool       iomcu_gone;     /**< the node has lost its IOmcu */
    bool       restarted;      /**< it started anew: every source BENCH */
    unsigned   ons;            /**< ONs taken */
    uint8_t    flash[SNP_NOTE_MAX]; /**< the panel's note */
    size_t     flash_n;        /**< its bytes */
    bool       owed;           /**< a port waited to go back in some frame */
    bool       job_due;        /**< a register job posted */
    rio_bind_job_t job;        /**< it */
    unsigned   jobs;           /**< run */
    unsigned   hot;            /**< jobs run with the rail or a port on */
    unsigned   no_note;        /**< jobs or ONs without a note in the flash */
    uint16_t   slots[LINK_OS_ALL];   /**< the binding as np_remember() */
    uint16_t   cfg[LINK_CC_ALL];     /**< found it */
    uint16_t   prog[LINK_PG_REGS];   /**< see slots */
} np;

/** @brief A write the node took. */
static inline void np_wrote(const rcnode_ctl_t *w)
{
    switch (w->op) {
    case RCNODE_OP_SRV_POWER:
        if (w->pw_on != 0u
                ? np.deaf_on || np.iomcu_gone
                      || (np.deaf_port && w->pw_what != RCNODE_SPT_RAIL)
                : np.deaf_off && w->pw_what == RCNODE_SPT_RAIL) {
            break;
        }
        if (w->pw_on != 0u) {
            np.no_note += np.flash_n == 0u ? 1u : 0u;
            ++np.ons;
        }
        if (w->pw_what == RCNODE_SPT_RAIL) {
            np.rail = w->pw_on != 0u;
        } else if (w->pw_on != 0u) {
            np.ports = (uint16_t)(np.ports | w->pw_what);
        } else {
            np.ports = (uint16_t)(np.ports & ~w->pw_what);
        }
        break;
    case RCNODE_OP_SRV_SETMV:
        np.mv = np.deaf_mv ? np.mv : w->mv;
        break;
    case RCNODE_OP_SRV_SOURCE:
        for (unsigned c = 0u; c < 9u && !np.deaf_src; ++c) {
            /* OFF and PASS-THROUGH take the pin: a bound one is BUSY. */
            if ((w->src_mask & (1u << c)) != 0u
                && (w->src == RCNODE_SSRC_BENCH || nio_owners(c + 1u) == 0u)) {
                np.src[c] = w->src;
            }
        }
        break;
    case RCNODE_OP_SRV_CMD:             /* TEST's, by its PWM slot */
        for (unsigned s = 0u; s < OUT_MAX_SLOTS; ++s) {
            const out_slot_t *sl = &nio.bank.slot[s];
            for (unsigned k = 1u; k <= 9u; ++k) {
                if (sl->driver == OUT_DRIVER_PWM && sl->pin == nio_gpio(k)
                    && w->cmd[k - 1u] != RCNODE_CMD_NONE) {
                    outputs_set(&nio.bank, sl->first_channel,
                                w->cmd[k - 1u], nio_now);
                }
            }
        }
        break;
    case RCNODE_OP_SRV_STOP:            /* the node's own rule */
        np.rail = np.rail && np.deaf_off;
        np.ports = 0u;
        break;
    default:
        break;
    }
}

/** @brief The node as its frames show it, before the screen's tick. */
static inline void np_see(void)
{
    if (run.cut) {                      /* PANEL LOST switches it off */
        np.rail = false;
        np.ports = 0u;
        np.accepted = false;
    }
    /* Its own rule without a panel or after a STOP: a free BENCH port goes to
     * PASS-THROUGH. */
    for (unsigned c = 0u; c < 9u && (run.cut || run.stopped); ++c) {
        if (np.src[c] == RCNODE_SSRC_BENCH && nio_owners(c + 1u) == 0u) {
            np.src[c] = RCNODE_SSRC_PASS;
        }
    }
    v.link = (uint8_t)(run.cut ? SRV_LINK_CONNECTING : SRV_LINK_UP);
    np.owed = np.owed || servo_run_node_owed() != NULL;
    ble_power(np.rail, np.ports);
    ble_iomcu_lost(np.iomcu_gone);
    srv_view_t c;
    ble_view(&c);
    v.off_open = c.off_open;
    v.off_late = c.off_late;
    v.stopped = run.stopped;
    v.trips = np.trips;
    v.node_offs = np.offs;
    v.pw_fresh = !run.cut;
    v.f.flags = (uint16_t)((np.iomcu_gone ? RCNODE_SF_IOMCU_LOST
                                          : RCNODE_SF_IOMCU)
                           | (np.rail ? RCNODE_SF_RAIL : 0u)
                           | (np.accepted ? RCNODE_SF_ACCEPTED : 0u)
                           | (v.f.flags & RCNODE_SF_RUN_FREE));
    v.f.port_on = np.ports;
    v.f.rail_mv = np.rail ? np.mv : 0u;
    v.pw.set_mv = np.mv;
    v.pw.state = np.rail ? LINK_PW_STATE_RUN : LINK_PW_STATE_OFF;
    v.w.win.have_i = v.w.win.have_v = 0x01FFu;
    v.w.win.src = 0u;
    for (unsigned s = 0u; s < 9u; ++s) {
        v.w.win.src |= (uint32_t)np.src[s] << (2u * s);
    }
    if (np.iomcu_gone) {                /* no PASS, every source reads 0 */
        v.w.win.flags &= (uint8_t)~RCNODE_SWF_PASS;
        v.w.win.src = 0u;
    } else {
        v.w.win.flags |= RCNODE_SWF_PASS;
    }
    outputs_node_set_snapshot(&nio_rio.snap, nio_now);
}

/** @brief The `rio` task's turn: a posted job, the frames going on. */
static inline void np_rio(void)
{
    if (!np.job_due || run.cut) {
        return;
    }
    rio_bind_res_t res;
    np.job_due = false;
    ++np.jobs;
    np.hot += np.rail || np.ports != 0u ? 1u : 0u;
    np.no_note += np.flash_n == 0u ? 1u : 0u;
    rio_bind_run(&nio_rio, &np.job, 1000u, 2000u, nio_now, &res);
    outputs_node_set_result(&res);
}

static inline bool np_post(const rio_bind_job_t *job)
{
    if (np.job_due) {
        return false;
    }
    np.job = *job;
    np.job_due = true;
    return true;
}

static inline bool np_keep(void *ctx, const uint8_t *note, size_t n)
{
    (void)ctx;
    memcpy(np.flash, note != NULL ? note : np.flash, n);
    np.flash_n = n;
    return true;
}

/** @brief The binding as it stands now, to compare with later. */
static inline void np_remember(void)
{
    memcpy(np.slots, nio.slots, sizeof(np.slots));
    memcpy(np.cfg, nio.cfg, sizeof(np.cfg));
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, np.prog);
}

/** @brief Whether it, S@p k's source and the set point stand so again: a port
 *         given back later never raises the set point, and the node's own rule
 *         holds for a source of BENCH. */
static inline bool np_as_before(unsigned k, uint8_t src, uint16_t mv)
{
    uint16_t is[LINK_PG_REGS];
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, is);
    is[LINK_PG_FLAGS] = np.prog[LINK_PG_FLAGS];
    is[LINK_PG_PWM] = np.prog[LINK_PG_PWM];
    for (unsigned p = 0u; p < LINK_PG_PORTS_MAX; ++p) {
        /* The last command of a port that drives nothing. */
        is[LINK_PG_REG(p, LINK_PG_CMD)] = np.prog[LINK_PG_REG(p, LINK_PG_CMD)];
    }
    return memcmp(np.slots, nio.slots, sizeof(np.slots)) == 0
           && memcmp(np.cfg, nio.cfg, sizeof(np.cfg)) == 0
           && memcmp(np.prog, is, sizeof(is)) == 0
           && (np.src[k - 1u] == src
               || (np.restarted && np.src[k - 1u] == RCNODE_SSRC_BENCH)
               || (src == RCNODE_SSRC_BENCH && nio_owners(k) == 0u
                   && np.src[k - 1u] == RCNODE_SSRC_PASS))
           && (np.mv == mv || (np.owed && np.mv < mv));
}

/** @brief The node's IOmcu starts anew: everything off, every source BENCH,
 *         what it had bound still bound; np.iomcu_gone until it answers. */
static inline void np_iomcu_restart(void)
{
    np.rail = false;
    np.ports = 0u;
    memset(np.src, RCNODE_SSRC_BENCH, sizeof(np.src));
    nio_arm(false);
    np.iomcu_gone = np.restarted = true;
}

/** @brief The rail and every port off, the pin quiet. */
static inline bool np_off(void)
{
    return !np.rail && np.ports == 0u && !outputs_driving(&nio.bank);
}

/** @brief The time a write and a tunnel exchange take. */
static inline void np_lat(uint32_t ms)
{
    nio_cost = ms;
    ble_write_ms(ms);
}

/** @brief The panel's flash as it is after a restart. */
static inline void np_restart(void)
{
    static uint8_t b[SNP_NOTE_MAX];
    memcpy(b, np.flash, sizeof(b));
    servo_run_node_store(np_keep, NULL, b, np.flash_n);
}

/** @brief The bench of caller_up() on S@p k with nothing set up: SOURCE
 *         @p src, the set point 7.40V, everything off. */
static inline void np_up(unsigned k, uint8_t src)
{
    memset(&np, 0, sizeof(np));
    memset(np.src, RCNODE_SSRC_BENCH, sizeof(np.src));
    np.src[k - 1u] = src;
    np.mv = 7400u;
    np.accepted = true;
    run_req = ble_req;
    run_see = np_see;
    run_job = np_rio;
    ble_on_write(np_wrote);
    servo_run_node_store(np_keep, NULL, NULL, 0u);
    caller_up(k, false);
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:10 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-3A10");
    outputs_node_reset();
    outputs_node_set_apply(np_post);
    outputs_node_set_written(servo_run_node_written);
    np_remember();
}
