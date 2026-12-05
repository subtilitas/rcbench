/**
 * @file rpbb_sup.c
 * @brief Core 0's supervision of both converters (rpbb_sup.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_sup.h"

#include <string.h>

#include "rpbb_limits.h"

/** @brief Control tick, clk_sys cycles (1496 at 150MHz). */
#define TICK_CLKS 1496u
/** @brief clk_sys cycles per microsecond. */
#define CLKS_PER_US 150u

void rpbb_sup_init(rpbb_sup_t *s)
{
    memset(s, 0, sizeof *s);
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_dis_init(&s->c[k].dis);
        s->c[k].dis_out.vlim_mv = -1;
    }
}

/**
 * @brief Step both discharges on a new core 1 report.
 * @param s supervision
 * @param r report
 */
static void discharge(rpbb_sup_t *s, const rpbb_report_t *r)
{
    if (r->ticks == s->ticks) {
        return;
    }
    s->dis_us += (uint32_t)((uint64_t)(r->ticks - s->ticks) * TICK_CLKS /
                            CLKS_PER_US);
    s->ticks = r->ticks;
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_sup_conv_t *c = &s->c[k];
        const rpbb_report_conv_t *rc = &r->c[k];
        const uint32_t high = (uint32_t)((uint64_t)(rc->clamp_ticks -
                                                    c->clamp_ticks) *
                                         TICK_CLKS / CLKS_PER_US);
        c->clamp_ticks = rc->clamp_ticks;
        /* a host start (OE 1) ends the discharge at once, before core 1
         * accepts it, so VLIM can rise for the start to cover */
        const bool ask = c->map.dischg && !c->map.oe && rc->en &&
                         !rc->want && !rc->running && !rc->clamped;
        /* a braking stop: the converter cannot pull the output down, the
         * clamp takes it to the set value */
        const bool pull = rc->ovp_stop && rc->want && rc->en && !rc->clamped;
        /* the level whose clamp holds at most the set value (offset up to
         * 0.90V), so the output passes the 112.7% resume level */
        int32_t floor_mv = (c->vset_mv - RPBB_DIS_CLAMP_OFS_MAX_MV) * 10000 /
                           10049;
        if (floor_mv < 1) {
            floor_mv = 1;
        }
        c->dis_out = rpbb_dis_step(&c->dis, ask || pull, rc->vpre_mv, high,
                                   rc->dis_abort, pull ? floor_mv : 0,
                                   s->dis_us);
        if (pull) {
            c->pull_hold = true; /* ends once VLIM covers (rpbb_sup_step) */
        }
    }
}

/**
 * @brief EN of converter @p k into its model.
 * @param c  supervision of the converter
 * @param t  its model
 * @param rc its report
 * @return true when its I2C block answers
 */
static bool take_en(rpbb_sup_conv_t *c, tps55285_target_t *t,
                    const rpbb_report_conv_t *rc)
{
    if (!rc->en || rc->en_falls != c->en_falls) {
        c->en_falls = rc->en_falls;
        tps55285_target_set_en(t, false); /* every register reset */
    }
    if (rc->en && !t->en) {
        tps55285_target_set_en(t, true);
    }
    return t->en;
}

/**
 * @brief The gated output voltage and cable compensation.
 * @param c   supervision of the converter
 * @param dac DAC state
 * @param k   0 or 1
 * @return true when the gated values equal the register's
 */
static bool gate(rpbb_sup_conv_t *c, const rpbb_sup_dac_t *dac, unsigned k)
{
    const int32_t req = c->map.vset_mv;
    const float cdc = c->map.sp.cdc_v_per_a;
    const bool lower = req <= c->vset_mv && cdc <= c->cdc_v_per_a;
    if (lower || (dac->armed[k] &&
                  rpbb_vlim_mv(rpbb_map_cover_mv(req, cdc)) <= dac->vlim_mv[k])) {
        c->vset_mv = req;
        c->cdc_v_per_a = cdc;
    }
    return c->vset_mv == req && c->cdc_v_per_a == cdc;
}

void rpbb_sup_step(rpbb_sup_t *s, tps55285_target_t *const models[2],
                   const rpbb_report_t *r, const rpbb_sup_dac_t *dac,
                   rpbb_cmds_t *cmd, rpbb_sup_out_t *out)
{
    if (r->latch_count != s->latch_seen) {
        s->latch_seen = r->latch_count;
        for (unsigned k = 0; k < 2u; ++k) {
            tps55285_target_clear_oe(models[k]);
        }
    }
    const bool fresh_status = r->status_seq != s->status_seen;
    s->status_seen = r->status_seq;
    cmd->status_ack = s->status_seen;

    discharge(s, r);
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_sup_conv_t *c = &s->c[k];
        tps55285_target_t *t = models[k];
        const rpbb_report_conv_t *rc = &r->c[k];
        out->listen[k] = take_en(c, t, rc);

        const uint8_t live = rc->live;
        if (fresh_status) {
            tps55285_target_set_faults(t, (uint8_t)(r->status_bits[k] | live));
        }
        tps55285_target_set_faults(t, live);
        tps55285_target_set_op(t, (tps55285_op_t)rc->op);

        /* a start refused by EN, an open NTC or the latch: OE reads 0 */
        if (c->start_done != c->start_seq && rc->start_ack == c->start_seq) {
            c->start_done = c->start_seq;
            if (!rc->start_ok) {
                tps55285_target_clear_oe(t);
            }
        }
        tps55285_cfg_t cfg;
        tps55285_target_cfg(t, &cfg);
        rpbb_map_cfg(&cfg, &c->map);
        if (t->oe_offs != c->oe_offs) {
            /* an OE 0 write, maybe hidden by a later OE 1 */
            c->oe_offs = t->oe_offs;
            ++c->stop_seq;
            c->oe_prev = false;
        }
        if (c->map.oe && !c->oe_prev) {
            c->start_pending = true;
        }
        c->oe_prev = c->map.oe;
        if (!c->map.oe) {
            c->start_pending = false;
        }
        const bool covered =
            dac->armed[k] &&
            rpbb_vlim_mv(rpbb_map_cover_mv(c->vset_mv, c->cdc_v_per_a)) <=
                dac->vlim_mv[k];
        if (c->pull_hold && covered && c->dis_out.vlim_mv < 0) {
            c->pull_hold = false;
        }
        if (!rc->en || !rc->want) {
            c->pull_hold = false;
        }
        if (gate(c, dac, k) && covered && !c->pull_hold && c->start_pending) {
            c->start_pending = false;
            ++c->start_seq;
        }

        rpbb_cmd_t *o = &cmd->c[k];
        o->run = c->map.oe;
        o->start_seq = c->start_seq;
        o->stop_seq = c->stop_seq;
        o->vset_mv = c->vset_mv;
        o->sp = c->map.sp;
        o->sp.vset = (float)c->vset_mv / 1000.0f;
        o->sp.cdc_v_per_a = c->cdc_v_per_a;
        o->fpwm = c->map.fpwm;
        o->dischg = c->map.dischg && c->dis_out.direct;
        o->dis_owns_clamp = c->dis_out.owns_clamp || c->pull_hold;
        o->dis_open = c->dis_out.open;
        o->dac_fault_seq = c->dac_fault_seq;
        /* TRIP_I: levels read back; TRIP_V also covering the gated
         * target, and not while a pull down owns VLIM */
        o->levels_armed = dac->armed[k];
        o->vtrip_armed = covered && !c->pull_hold;
        o->vtrip_mv = dac->vlim_mv[k];

        out->vlim_mv[k] = c->dis_out.vlim_mv;
        out->nint[k] = tps55285_target_int(t);
        out->final_mv[k] =
            rpbb_map_cover_mv(c->map.vset_mv, c->map.sp.cdc_v_per_a);
        out->now_mv[k] = rc->running
                             ? rc->vtarget_mv
                             : rpbb_map_cover_mv(c->vset_mv, c->cdc_v_per_a);
    }
}

void rpbb_sup_dac_result(rpbb_sup_t *s, const rpbb_report_t *r,
                         uint8_t failed, rpbb_cmds_t *cmd)
{
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_sup_conv_t *c = &s->c[k];
        if (!r->c[k].want || !(failed & (1u << k))) {
            c->dac_fails = 0;
            continue;
        }
        if (++c->dac_fails >= RPBB_DAC_FAIL_LATCH) {
            c->dac_fails = 0;
            ++c->dac_fault_seq;
            cmd->c[k].dac_fault_seq = c->dac_fault_seq;
        }
    }
}
