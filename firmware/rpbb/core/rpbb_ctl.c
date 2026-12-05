/**
 * @file rpbb_ctl.c
 * @brief The core 1 control tick of both converters (rpbb_ctl.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_ctl.h"

#include <string.h>

#include "rpbb_dis.h"

/**
 * @brief Millivolts of a voltage in V, rounded.
 * @param v volts
 * @return mV
 */
static int32_t to_mv(float v)
{
    return (int32_t)(v * 1000.0f + (v < 0.0f ? -0.5f : 0.5f));
}

void rpbb_ctl_init(rpbb_ctl_t *c, rpbb_reset_t cause)
{
    memset(c, 0, sizeof *c);
    rpbb_fault_init(&c->fault, cause);
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_conv_init(&c->conv[k]);
        rpbb_outsw_init(&c->sw[k]);
    }
}

/**
 * @brief EN, stop and DAC fault requests of converter @p k, before the
 *        fault policy runs.
 * @param c   control state
 * @param cmd its command
 * @param en  ENk high
 * @param k   0 or 1
 */
static void take_stops(rpbb_ctl_t *c, const rpbb_cmd_t *cmd, bool en,
                       unsigned k)
{
    if (!en && c->en_prev[k]) {
        ++c->en_falls[k];
    }
    c->en_prev[k] = en;
    if (!en) {
        c->want[k] = false;
        c->connect[k] = false;
    }
    if (!cmd->run) {
        c->want[k] = false; /* host stop: the output stays connected */
    }
    if (cmd->dis_open) {
        c->connect[k] = false; /* the discharge's abort */
    }
    if (cmd->stop_seq != c->stop_seen[k]) {
        c->stop_seen[k] = cmd->stop_seq;
        c->want[k] = false;
        rpbb_conv_stop(&c->conv[k]);
    }
    if (cmd->dac_fault_seq != c->dac_seen[k]) {
        c->dac_seen[k] = cmd->dac_fault_seq;
        if (c->want[k]) {
            rpbb_fault_raise(&c->fault, RPBB_FAULT_DAC, (uint8_t)k);
        }
    }
}

/**
 * @brief A new start request of converter @p k, after the fault policy
 *        ran on this tick's inputs, so the release sees the start target
 *        of this command.
 * @param c   control state
 * @param cmd its command
 * @param en  ENk high
 * @param k   0 or 1
 * @param latched_now a latch was taken in this tick: the start is refused
 */
static void take_start(rpbb_ctl_t *c, const rpbb_cmd_t *cmd, bool en,
                       unsigned k, bool latched_now)
{
    if (cmd->start_seq == c->start_seen[k]) {
        return;
    }
    c->start_seen[k] = cmd->start_seq;
    const bool ok = en && cmd->run && !latched_now &&
                    rpbb_fault_release(&c->fault, (uint8_t)k);
    c->start_ok[k] = ok;
    if (ok) {
        c->want[k] = true;
        c->connect[k] = true;
        c->ran[k] = false;
    }
}

/**
 * @brief Fault inputs of converter @p k.
 * @param c   control state
 * @param cmd its command
 * @param s   measurements
 * @param k   0 or 1
 * @param in  fault inputs out
 */
static void fault_inputs(const rpbb_ctl_t *c, const rpbb_cmd_t *cmd,
                         const rpbb_sample_t *s, unsigned k,
                         rpbb_fault_conv_in_t *in)
{
    const rpbb_conv_t *v = &c->conv[k];
    /* a clamp event holds only this output off, no latch */
    in->enabled = c->want[k] && !c->clamped[k] &&
                  !(s->clamp[k] && !cmd->dis_owns_clamp);
    in->trips_armed = cmd->levels_armed;
    in->soft_start = v->running && v->spo.soft_start;
    in->at_max = v->running && v->loop.at_max;
    /* not switching: no current demand, an overvoltage comes from outside */
    in->at_min = !v->running || v->loop.at_min;
    in->limiting = v->running && v->spo.limiting;
    in->trip_i = s->trip_i[k];
    /* a pull down steps VLIM below VOUT_PRE on purpose */
    in->trip_v = s->trip_v[k] && cmd->vtrip_armed;
    in->vpre_mv = s->fast.vpre_mv[k];
    /* off: the target it starts to; before the first switching tick of a
     * start the soft start ramps from the output, so an output above the
     * new target is not an overvoltage yet */
    in->target_mv = v->running ? to_mv(v->spo.vtarget) : cmd->vset_mv;
    if (!v->running && c->want[k] && !c->ran[k] &&
        s->fast.vpre_mv[k] > in->target_mv) {
        in->target_mv = s->fast.vpre_mv[k];
    }
    in->il_ma = s->fast.il_ma[k];
    in->temp_dc = s->fast.temp_dc[k];
}

/**
 * @brief The fault policy of the tick: trip edges, the step, a new latch.
 * @param c     control state
 * @param cmd   commands
 * @param s     measurements
 * @param trips trip edges since the last tick
 * @return true on a new latch
 */
static bool run_faults(rpbb_ctl_t *c, const rpbb_cmds_t *cmd,
                       const rpbb_sample_t *s, uint32_t trips)
{
    rpbb_fault_in_t in;
    memset(&in, 0, sizeof in);
    for (unsigned k = 0; k < 2u; ++k) {
        fault_inputs(c, &cmd->c[k], s, k, &in.c[k]);
        if (in.c[k].enabled && in.c[k].trips_armed) {
            if (trips & (1u << (2u * k))) {
                rpbb_fault_raise(&c->fault, RPBB_FAULT_TRIP_I, (uint8_t)k);
            }
            if ((trips & (2u << (2u * k))) && cmd->c[k].vtrip_armed) {
                rpbb_fault_raise(&c->fault, RPBB_FAULT_TRIP_V, (uint8_t)k);
            }
        }
    }
    in.vin_mv = s->fast.vin_mv;
    in.adc_ok = s->adc_ok;
    in.model_ok = true;
    rpbb_fault_step(&c->fault, &in);
    if (!rpbb_fault_take_latch(&c->fault)) {
        return false;
    }
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_conv_stop(&c->conv[k]);
        c->want[k] = false;
        c->connect[k] = false;
    }
    ++c->latch_count;
    return true;
}

/**
 * @brief Disconnect sequence, start and stop, control step and discharge
 *        of converter @p k.
 * @param c      control state
 * @param cmd    its command
 * @param s      measurements
 * @param hb_ok  heartbeat line running
 * @param now_us time, us
 * @param k      0 or 1
 * @param out    outputs
 */
static void drive(rpbb_ctl_t *c, const rpbb_cmd_t *cmd, const rpbb_sample_t *s,
                  bool hb_ok, uint32_t now_us, unsigned k, rpbb_ctl_out_t *out)
{
    rpbb_conv_t *v = &c->conv[k];
    const float vpre = (float)s->fast.vpre_mv[k] / 1000.0f;
    /* CLAMPk as an over-voltage event: not while a discharge runs */
    const bool clamp_ev = s->clamp[k] && !cmd->dis_owns_clamp;
    if (!cmd->dis_owns_clamp) {
        c->run_uj[k] = 0;
        c->dis_abort[k] = false;
    } else if (!s->clamp[k]) {
        c->run_uj[k] = 0;
    } else {
        /* 8.8A x VOUT x one tick: mA x mV x clocks / (clocks/us) = pJ */
        const uint64_t mv = s->fast.vpre_mv[k] > 0
                                ? (uint64_t)s->fast.vpre_mv[k]
                                : 0u;
        c->run_uj[k] += (uint64_t)RPBB_DIS_CLAMP_MAX_MA * mv *
                        (uint64_t)RPBB_TICK_CLKS / (uint64_t)150000000u;
        if (c->run_uj[k] > RPBB_DIS_PULSE_UJ) {
            c->dis_abort[k] = true;
        }
    }
    if (c->dis_abort[k]) {
        c->connect[k] = false; /* open now, before core 0 hears of it */
    }

    rpbb_outsw_in_t in;
    /* the console's connect: only while nothing holds the output open
     * (EN low, the discharge's open request) */
    in.connect = c->connect[k] || (cmd->connect_test && !c->want[k] &&
                                   s->en[k] && !cmd->dis_open &&
                                   !c->dis_abort[k]);
    in.run = c->want[k] && rpbb_fault_may_switch(&c->fault, (uint8_t)k) &&
             (v->running || (cmd->levels_armed && cmd->vtrip_armed)) &&
             !c->disch[k];
    in.fault = c->fault.latched;
    in.hb_ok = hb_ok;
    in.clamp = clamp_ev;
    in.vout_mv = s->fast.vpre_mv[k];
    in.vtrip_mv = cmd->vtrip_mv;
    const rpbb_outsw_out_t o = rpbb_outsw_step(&c->sw[k], &in, now_us);

    v->sp.cfg = cmd->sp;
    v->sp.cfg.vset = (float)cmd->vset_mv / 1000.0f;
    v->fpwm = cmd->fpwm;
    if (o.legs_on && !v->running) {
        rpbb_conv_start(v, vpre);
        c->ran[k] = true;
    } else if (!o.legs_on && v->running) {
        rpbb_conv_stop(v);
    }
    rpbb_conv_meas_t m;
    m.vin = (float)s->fast.vin_mv / 1000.0f;
    m.vpre = vpre;
    m.il = (float)s->fast.il_ma[k] / 1000.0f;
    m.vout_post = (float)s->prec.vout_mv[k] / 1000.0f;
    m.post_valid = s->prec_valid && c->prec_age <= RPBB_PREC_MAX_AGE_TICKS;
    rpbb_conv_step(v, &m, out->words[k]);

    const bool legs = o.legs_on && !rpbb_conv_legs_off(v);
    const bool disch = cmd->dischg && !c->want[k] && !o.clamped && !clamp_ev;
    out->legs[k] = legs;
    out->dcon[k] = o.dcon;
    out->disch[k] = disch;
    c->legs[k] = legs;
    c->dcon[k] = o.dcon;
    c->disch[k] = disch;
    c->clamped[k] = o.clamped;
}

void rpbb_ctl_step(rpbb_ctl_t *c, const rpbb_cmds_t *cmd,
                   const rpbb_sample_t *s, uint32_t trips, bool hb_ok,
                   uint32_t now_us, rpbb_ctl_out_t *out)
{
    ++c->ticks;
    /* trip edges of a converter that ran before this tick's requests: a
     * stop and start in one command must not hide them; an output held
     * by a clamp event is not running */
    for (unsigned k = 0; k < 2u; ++k) {
        const bool clamp_ev = s->clamp[k] && !cmd->c[k].dis_owns_clamp;
        if (c->want[k] && !c->clamped[k] && !clamp_ev &&
            cmd->c[k].levels_armed) {
            if (trips & (1u << (2u * k))) {
                rpbb_fault_raise(&c->fault, RPBB_FAULT_TRIP_I, (uint8_t)k);
            }
            if ((trips & (2u << (2u * k))) && cmd->c[k].vtrip_armed) {
                rpbb_fault_raise(&c->fault, RPBB_FAULT_TRIP_V, (uint8_t)k);
            }
        }
    }
    if (s->prec_frames != c->prec_frames) {
        c->prec_frames = s->prec_frames;
        c->prec_age = 0;
    } else if (c->prec_age < UINT32_MAX) {
        ++c->prec_age;
    }
    for (unsigned k = 0; k < 2u; ++k) {
        take_stops(c, &cmd->c[k], s->en[k], k);
        c->clamp_ticks[k] += s->clamp[k] ? 1u : 0u;
        c->vpre_mv[k] = s->fast.vpre_mv[k];
    }
    out->latch_now = run_faults(c, cmd, s, trips);
    for (unsigned k = 0; k < 2u; ++k) {
        take_start(c, &cmd->c[k], s->en[k], k, out->latch_now);
        drive(c, &cmd->c[k], s, hb_ok, now_us, k, out);
    }
}

void rpbb_ctl_report(rpbb_ctl_t *c, uint32_t status_ack, rpbb_report_t *r)
{
    if (status_ack == c->status_seq) {
        for (unsigned k = 0; k < 2u; ++k) {
            c->status_bits[k] = rpbb_fault_take_status(&c->fault, (uint8_t)k);
        }
        ++c->status_seq;
    }
    for (unsigned k = 0; k < 2u; ++k) {
        const rpbb_conv_t *v = &c->conv[k];
        rpbb_report_conv_t *o = &r->c[k];
        o->en = c->en_prev[k];
        o->en_falls = c->en_falls[k];
        o->want = c->want[k];
        o->connect = c->connect[k];
        o->running = v->running;
        o->legs = c->legs[k];
        o->dcon = c->dcon[k];
        o->disch = c->disch[k];
        o->clamped = c->clamped[k];
        o->ovp_stop = c->fault.ovp_stop[k];
        o->start_ack = c->start_seen[k];
        o->start_ok = c->start_ok[k];
        o->op = rpbb_mod_status_bits(v->mod.mode);
        o->live = rpbb_fault_present(&c->fault, (uint8_t)k);
        o->vtarget_mv = v->running ? to_mv(v->spo.vtarget) : 0;
        o->iout_ma = v->running ? to_mv(v->iout_est) : 0;
        r->status_bits[k] = c->status_bits[k];
        o->vpre_mv = c->vpre_mv[k];
        o->clamp_ticks = c->clamp_ticks[k];
        o->dis_abort = c->dis_abort[k];
    }
    r->latched = c->fault.latched;
    r->reset_only = c->fault.reset_only;
    r->cause = c->fault.cause;
    r->cause_conv = c->fault.cause_conv;
    r->latch_count = c->latch_count;
    r->status_seq = c->status_seq;
    r->ticks = c->ticks;
}
