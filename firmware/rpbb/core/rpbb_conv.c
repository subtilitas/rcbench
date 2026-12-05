/**
 * @file rpbb_conv.c
 * @brief One converter's control step (rpbb_conv.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_conv.h"

#include <string.h>

/** @brief Weight of a new sample in the output current estimate. */
#define IOUT_WEIGHT 0.25f

/**
 * @brief Millivolts of a voltage, 0 for a negative one.
 * @param v volts
 * @return mV
 */
static uint32_t mv(float v)
{
    return v > 0.0f ? (uint32_t)(v * 1000.0f + 0.5f) : 0u;
}

void rpbb_conv_init(rpbb_conv_t *c)
{
    memset(c, 0, sizeof *c);
    rpbb_mod_init(&c->mod, NULL);
    rpbb_loop_init(&c->loop, NULL);
    rpbb_sp_init(&c->sp);
    c->k_out = 1.0f;
}

void rpbb_conv_start(rpbb_conv_t *c, float vpre)
{
    rpbb_sp_start(&c->sp, vpre);
    rpbb_loop_reset(&c->loop);
    rpbb_mod_start(&c->mod);
    c->iout_est = 0.0f;
    c->running = true;
}

void rpbb_conv_stop(rpbb_conv_t *c)
{
    rpbb_mod_stop(&c->mod);
    rpbb_sp_stop(&c->sp);
    rpbb_loop_reset(&c->loop);
    c->k_out = 1.0f;
    c->iout_est = 0.0f;
    memset(&c->spo, 0, sizeof c->spo);
    c->vl = 0.0f;
    c->running = false;
}

void rpbb_conv_step(rpbb_conv_t *c, const rpbb_conv_meas_t *m,
                    uint32_t words[RPBB_PERIODS_PER_TICK])
{
    if (!c->running) {
        memset(words, 0, RPBB_PERIODS_PER_TICK * sizeof words[0]);
        return;
    }
    if (!m->post_valid) {
        c->loop.trim = 0.0f; /* no stale precision trim */
    }
    c->iout_est += (m->il * c->k_out - c->iout_est) * IOUT_WEIGHT;
    c->spo = rpbb_sp_step(&c->sp, c->iout_est, m->vin, c->loop.at_max);
    rpbb_mod_update_mode(&c->mod, mv(m->vpre), mv(m->vin));
    rpbb_loop_in_t in;
    memset(&in, 0, sizeof in);
    in.vtarget = c->spo.vtarget;
    in.vout = m->vpre;
    in.vout_post = m->vout_post;
    in.post_valid = m->post_valid;
    in.il = m->il;
    in.iout_max = c->spo.iout_max;
    in.k_out = c->k_out;
    in.fpwm = c->fpwm;
    in.dvdt = c->spo.dvdt;
    rpbb_loop_vl_range(&c->mod, m->vin, m->vpre, &in.vl_lo, &in.vl_hi);
    c->vl = rpbb_loop_step(&c->loop, &in);
    const rpbb_duty_t d = rpbb_mod_map(&c->mod, c->vl, m->vin, m->vpre);
    rpbb_mod_set(&c->mod, d);
    c->k_out = 1.0f - d.dB;
    rpbb_mod_skip(&c->mod, c->loop.skip);
    rpbb_mod_fill(&c->mod, words, RPBB_PERIODS_PER_TICK);
}

bool rpbb_conv_legs_off(const rpbb_conv_t *c)
{
    return !c->running || c->mod.skipping;
}
