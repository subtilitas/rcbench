/**
 * @file rpbb_fault.c
 * @brief Fault latch, braking OVP stop, STATUS bits and the core 1
 *        heartbeat monitor of the rpbb board.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_fault.h"

#include <string.h>

/** @brief No converter: a board-level cause. */
#define BOARD 0xFFu

void rpbb_fault_init(rpbb_fault_t *f, rpbb_reset_t cause)
{
    memset(f, 0, sizeof *f);
    f->cause = RPBB_FAULT_NONE;
    f->cause_conv = BOARD;
    f->reset_cause = cause;
}

bool rpbb_fault_start_oe(rpbb_reset_t cause)
{
    (void)cause;
    return false;
}

void rpbb_fault_raise(rpbb_fault_t *f, rpbb_fault_cause_t cause, uint8_t conv)
{
    /* the firmware itself is in doubt: only a reset ends this latch */
    if (cause == RPBB_FAULT_HEARTBEAT || cause == RPBB_FAULT_MODEL) {
        f->reset_only = true;
    }
    if (f->latched) {
        return;
    }
    f->latched = true;
    f->latch_event = true;
    f->cause = cause;
    f->cause_conv = conv;
    for (unsigned k = 0; k < RPBB_CONVERTERS; ++k) {
        f->ovp_stop[k] = false;
    }
}

/**
 * @brief VOUT_PRE above the OVP threshold: 115% of the target, at least
 *        1.0V.
 * @param c converter inputs
 * @return true above it
 */
static bool over_ovp(const rpbb_fault_conv_in_t *c)
{
    int64_t thr = (int64_t)c->target_mv * RPBB_OVP_PCT;
    if (thr < (int64_t)RPBB_OVP_FLOOR_MV * 100) {
        thr = (int64_t)RPBB_OVP_FLOOR_MV * 100;
    }
    return (int64_t)c->vpre_mv * 100 > thr;
}

/**
 * @brief VOUT_PRE below the braking OVP resume level, 112.7% of the target.
 * @param c converter inputs
 * @return true below it
 */
static bool under_resume(const rpbb_fault_conv_in_t *c)
{
    int64_t thr = (int64_t)c->target_mv * RPBB_OVP_RESUME_PM;
    if (thr < (int64_t)RPBB_OVP_FLOOR_MV * 1000) {
        thr = (int64_t)RPBB_OVP_FLOOR_MV * 1000;
    }
    return (int64_t)c->vpre_mv * 1000 < thr;
}

/**
 * @brief The STATUS bits of the causes present in a tick's inputs.
 * @param f    fault state (braking stop)
 * @param in   inputs
 * @param conv converter index
 * @return SCP, OCP, OVP, TSD bits
 */
static uint8_t present_bits(const rpbb_fault_t *f, const rpbb_fault_in_t *in,
                            unsigned conv)
{
    const rpbb_fault_conv_in_t *c = &in->c[conv];
    uint8_t bits = 0;
    if (c->enabled && c->limiting) {
        bits |= RPBB_STATUS_OCP;
    }
    if (f->ovp_stop[conv] || (c->enabled && over_ovp(c))) {
        bits |= RPBB_STATUS_OVP;
    }
    if (c->enabled && !c->soft_start && c->at_max &&
        c->vpre_mv < RPBB_SCP_MV) {
        bits |= RPBB_STATUS_SCP;
    }
    if (c->temp_dc > RPBB_OTP_DC) {
        bits |= RPBB_STATUS_TSD;
    }
    return bits;
}

/**
 * @brief The first fault of one converter in a tick, braking OVP handled.
 * @param f    fault state
 * @param c    converter inputs
 * @param conv converter index
 * @return the cause, or RPBB_FAULT_NONE
 */
static rpbb_fault_cause_t conv_fault(rpbb_fault_t *f,
                                     const rpbb_fault_conv_in_t *c,
                                     unsigned conv)
{
    if (c->temp_dc > RPBB_OTP_DC) {
        return RPBB_FAULT_OTP;
    }
    if (!c->enabled) {
        f->ovp_stop[conv] = false;
        return RPBB_FAULT_NONE;
    }
    if (c->temp_dc < RPBB_NTC_OPEN_DC) {
        return RPBB_FAULT_NTC;
    }
    if (c->trips_armed && c->trip_i) {
        return RPBB_FAULT_TRIP_I;
    }
    if (c->trips_armed && c->trip_v) {
        return RPBB_FAULT_TRIP_V;
    }
    /* every latching cause before the braking exception: a latch wins */
    if (c->il_ma < RPBB_REVERSE_MA) {
        return RPBB_FAULT_REVERSE;
    }
    if (!f->ovp_stop[conv] && !c->soft_start && c->at_max &&
        c->vpre_mv < RPBB_SCP_MV) {
        return RPBB_FAULT_SCP;
    }
    if (f->ovp_stop[conv]) {
        if (under_resume(c)) {
            f->ovp_stop[conv] = false;
        }
        return RPBB_FAULT_NONE;
    }
    if (over_ovp(c)) {
        if (c->at_min) {
            f->ovp_stop[conv] = true;
            return RPBB_FAULT_NONE;
        }
        return RPBB_FAULT_OVP;
    }
    return RPBB_FAULT_NONE;
}

void rpbb_fault_step(rpbb_fault_t *f, const rpbb_fault_in_t *in)
{
    bool any_enabled = false;
    for (unsigned k = 0; k < RPBB_CONVERTERS; ++k) {
        any_enabled = any_enabled || in->c[k].enabled;
    }
    if (in->vin_mv > RPBB_VIN_OV_MV) {
        rpbb_fault_raise(f, RPBB_FAULT_VIN_OV, BOARD);
    }
    if (!in->adc_ok) {
        rpbb_fault_raise(f, RPBB_FAULT_ADC, BOARD);
    }
    if (!in->model_ok) {
        rpbb_fault_raise(f, RPBB_FAULT_MODEL, BOARD);
    }
    if (any_enabled && in->vin_mv < RPBB_VIN_UV_MV) {
        rpbb_fault_raise(f, RPBB_FAULT_VIN_UV, BOARD);
    }
    for (unsigned k = 0; k < RPBB_CONVERTERS; ++k) {
        f->status[k] |= present_bits(f, in, k);
        if (f->latched) {
            /* off: only the temperature still counts, for the status */
            continue;
        }
        const rpbb_fault_cause_t c = conv_fault(f, &in->c[k], k);
        if (c != RPBB_FAULT_NONE) {
            rpbb_fault_raise(f, c, (uint8_t)k);
            f->status[k] |= present_bits(f, in, k);
        }
    }
    f->last = *in;
    f->have_last = true;
}

bool rpbb_fault_may_switch(const rpbb_fault_t *f, uint8_t conv)
{
    if (conv >= RPBB_CONVERTERS) {
        return false;
    }
    return !f->latched && !f->ovp_stop[conv];
}

bool rpbb_fault_take_latch(rpbb_fault_t *f)
{
    const bool ev = f->latch_event;
    f->latch_event = false;
    return ev;
}

/**
 * @brief Whether the last inputs allow a start.
 * @param f fault state
 * @return true when every release condition holds
 */
static bool start_allowed(const rpbb_fault_t *f)
{
    if (!f->have_last) {
        return false;
    }
    const rpbb_fault_in_t *in = &f->last;
    if (in->vin_mv < RPBB_VIN_START_MV || in->vin_mv > RPBB_VIN_OV_RELEASE_MV ||
        !in->adc_ok || !in->model_ok) {
        return false;
    }
    for (unsigned k = 0; k < RPBB_CONVERTERS; ++k) {
        if (in->c[k].temp_dc > RPBB_OTP_RELEASE_DC) {
            return false;
        }
    }
    return true;
}

bool rpbb_fault_release(rpbb_fault_t *f, uint8_t conv)
{
    if (conv >= RPBB_CONVERTERS || f->reset_only || !start_allowed(f)) {
        return false;
    }
    const rpbb_fault_conv_in_t *c = &f->last.c[conv];
    if (c->temp_dc < RPBB_NTC_OPEN_DC) {
        return false; /* open NTC: no start */
    }
    /* the output side of this converter: no overvoltage, and a braking
     * stop ends only at its own resume level */
    if (over_ovp(c) || (f->ovp_stop[conv] && !under_resume(c))) {
        return false;
    }
    if (f->latched) {
        f->latched = false;
        f->latch_event = false;
        f->cause = RPBB_FAULT_NONE;
        f->cause_conv = BOARD;
    }
    f->ovp_stop[conv] = false;
    return true;
}

uint8_t rpbb_fault_take_status(rpbb_fault_t *f, uint8_t conv)
{
    if (conv >= RPBB_CONVERTERS) {
        return 0;
    }
    const uint8_t bits = f->status[conv];
    f->status[conv] = f->have_last ? present_bits(f, &f->last, conv) : 0u;
    return bits;
}

uint8_t rpbb_fault_present(const rpbb_fault_t *f, uint8_t conv)
{
    if (conv >= RPBB_CONVERTERS || !f->have_last) {
        return 0;
    }
    return present_bits(f, &f->last, conv);
}

void rpbb_hb_init(rpbb_hb_t *hb, uint32_t now_us, uint32_t count)
{
    hb->count = count;
    hb->since_us = now_us;
    hb->ok = true;
}

bool rpbb_hb_check(rpbb_hb_t *hb, uint32_t now_us, uint32_t count)
{
    if (!hb->ok) {
        return false;
    }
    if (count != hb->count) {
        hb->count = count;
        hb->since_us = now_us;
        return true;
    }
    if ((uint32_t)(now_us - hb->since_us) >= RPBB_HB_TIMEOUT_US) {
        hb->ok = false;
    }
    return hb->ok;
}
