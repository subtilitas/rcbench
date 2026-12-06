/**
 * @file ncore_policy.c
 * @brief The node core's power decisions (ncore_policy.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ncore_policy.h"

const ncore_policy_cfg_t ncore_policy_c6 = {
    .idle_ms = NCORE_IDLE_MS_C6,
    .off_mv = NCORE_BAT_OFF_MV,
    .upd_off_mv = NCORE_UPD_OFF_MV,
    .off_reads = NCORE_OFF_READS,
    .usb_holds = false,
};

void ncore_policy_init(ncore_policy_t *p, uint32_t now_ms, uint8_t low_reads)
{
    p->busy_ms   = now_ms;
    p->low_reads = low_reads;
}

/**
 * @brief Count one cell reading.
 * @param p      the policy
 * @param cfg    the board's values
 * @param bat_mv the cell, mV, or NCORE_BAT_ERR
 * @param off_mv the threshold, mV
 * @return true at off_reads low readings in a row
 */
static bool count_low(ncore_policy_t *p, const ncore_policy_cfg_t *cfg,
                      uint16_t bat_mv, uint16_t off_mv)
{
    if (bat_mv == NCORE_BAT_ERR) {
        /* No reading: the count stands. */
    } else if (bat_mv >= NCORE_BAT_NONE_MV && bat_mv < off_mv) {
        if (p->low_reads < cfg->off_reads) {
            ++p->low_reads;
        }
    } else {
        p->low_reads = 0u;
    }
    return p->low_reads >= cfg->off_reads;
}

ncore_act_t ncore_policy_step(ncore_policy_t *p, const ncore_policy_cfg_t *cfg,
                              const ncore_inputs_t *in)
{
    const bool usb_on = cfg->usb_holds && in->usb;
    if (count_low(p, cfg, in->bat_mv,
                  in->update ? cfg->upd_off_mv : cfg->off_mv)
        && !usb_on) {
        return NCORE_OFF;
    }
    if (in->link || in->pack || in->stay || in->update || usb_on) {
        p->busy_ms = in->now_ms;
        return NCORE_RUN;
    }
    if (cfg->idle_ms == 0u) {
        return NCORE_RUN;
    }
    return (uint32_t)(in->now_ms - p->busy_ms) >= cfg->idle_ms ? NCORE_SLEEP
                                                               : NCORE_RUN;
}

ncore_act_t ncore_policy_wake(ncore_policy_t *p, const ncore_policy_cfg_t *cfg,
                              bool held, uint16_t bat_mv)
{
    if (count_low(p, cfg, bat_mv, cfg->off_mv)) {
        return NCORE_OFF;
    }
    return held ? NCORE_RUN : NCORE_SLEEP;
}

uint16_t ncore_bat_mv(uint32_t pin_mv, uint32_t num, uint32_t den)
{
    if (den == 0u) {
        return NCORE_BAT_ERR;
    }
    const uint64_t mv = (uint64_t)pin_mv * num / den;
    return mv >= NCORE_BAT_ERR ? (uint16_t)(NCORE_BAT_ERR - 1u)
                               : (uint16_t)mv;
}

ncore_cell_t ncore_cell(uint16_t bat_mv)
{
    if (bat_mv == NCORE_BAT_ERR) {
        return NCORE_CELL_ERR;
    }
    if (bat_mv < NCORE_BAT_NONE_MV) {
        return NCORE_CELL_NONE;
    }
    if (bat_mv < NCORE_BAT_LOW_MV) {
        return NCORE_CELL_LOW;
    }
    return NCORE_CELL_OK;
}

ncore_off_t ncore_off_effect(bool latch, bool usb)
{
    if (!latch) {
        return NCORE_OFF_SLEEP;
    }
    return usb ? NCORE_OFF_STAYS_ON : NCORE_OFF_DARK;
}
