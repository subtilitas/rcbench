/**
 * @file
 * @brief SERVO NODE > TEST: the run's states, its windows and its ends
 *        (srvn_test_run.h).  The files' lines are srvn_test_report.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_test_run.h"
#include "srvn_test_run_test.h"

#include <stdio.h>
#include <string.h>

#include "servo_node_run.h"
#include "srvn_model.h"

/* ------------------------------------------------------------- helpers */

/**
 * @brief A request to the screen's queue.
 * @param t The run.  @param kind The kind.  @param on Its on.
 * @param a Its a.  @param b Its b.
 */
static void ask(const snt_t *t, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                uint16_t b)
{
    if (t->io.ask != NULL) {
        t->io.ask(t->io.ctx, kind, on, a, b);
    }
}

/**
 * @brief The commands of the state, to the node.
 * @param t The run.  @param now_ms The clock, ms.
 */
static void send_cmd(snt_t *t, uint32_t now_ms)
{
    t->cmd_ms = now_ms;
    uint16_t cmd[RCNODE_SRV_CH];
    snt_commands(t, cmd);
    if (t->io.cmd != NULL) {
        t->io.cmd(t->io.ctx, cmd);
    }
}

/**
 * @brief Whether the node's current frame reads ARMED.
 * @param v The view.  @return true when the node's current frame reads ARMED.
 */
static bool node_armed(const srv_view_t *v)
{
    return srvn_up(v) && v->f.arm == RCNODE_SRV_ARMED;
}

/**
 * @brief The window period, ms.
 * @param v The view.  @return 50 or 100.
 */
static uint32_t period_ms(const srv_view_t *v)
{
    const uint32_t steps = (v != NULL && v->win_steps == 2u) ? 2u : 1u;
    return steps * RCNODE_SRV_WIN_MS;
}

/**
 * @brief Whether the run's state is ARMED and driving: POWER to BACK.
 * @param t The run.  @return true when the run's state is ARMED and driving.
 */
static bool driving(const snt_t *t)
{
    return t->st >= (uint8_t)SNT_POWER && t->st <= (uint8_t)SNT_BACK;
}

/**
 * @brief The step running.
 * @param t The run.  @return It; NULL for a brown-out voltage.
 */
static snt_step_t *cur_step(snt_t *t)
{
    return (!t->bo && t->step < t->n_steps) ? &t->steps[t->step] : NULL;
}

uint16_t snt_step_mv(const snt_t *t)
{
    if (t == NULL || !driving(t)) {
        return 0u;
    }
    if (!t->bo) {
        return t->step < t->n_steps ? t->steps[t->step].mv : 0u;
    }
    const uint32_t down = (uint32_t)t->bo_k * t->cfg.bo_step_mv;
    const uint32_t mv = SNT_BO_START_MV > down ? SNT_BO_START_MV - down : 0u;
    return (uint16_t)(mv < t->cfg.bo_floor_mv ? t->cfg.bo_floor_mv : mv);
}

void snt_commands(const snt_t *t, uint16_t *out)
{
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint16_t c = RCNODE_CMD_NONE;
        if (t != NULL && (t->cfg.chans & (1u << k)) != 0u) {
            const bool out_now = (t->st == (uint8_t)SNT_OUT
                                  || t->st == (uint8_t)SNT_HOLD)
                                 && (t->group_all || t->who == k);
            c = out_now ? t->high : (uint16_t)(RCNODE_CMD_MAX / 2u);
        }
        out[k] = c;
    }
}

/* ------------------------------------------------------------- the start */

void snt_init(snt_t *t, const snt_io_t *io)
{
    if (t == NULL) {
        return;
    }
    memset(t, 0, sizeof(*t));
    if (io != NULL) {
        t->io = *io;
    }
}

uint16_t snt_default_chans(const srv_view_t *v, uint16_t drivable)
{
    if (v == NULL) {
        return 0u;
    }
    const uint16_t bec = v->pw_fresh ? v->pw.bec : 0u;
    return (uint16_t)(v->f.fitted & ~bec & drivable & RCNODE_SPT_PORTS);
}

/**
 * @brief The lowest channel of a mask.
 * @param m The mask, not 0.  @return Its index.
 */
static unsigned lowest(uint16_t m)
{
    unsigned k = 0u;
    while (k < RCNODE_SRV_CH - 1u && (m & (1u << k)) == 0u) {
        ++k;
    }
    return k;
}

uint8_t snt_plan(const snt_cfg_t *cfg, uint16_t *mv, uint16_t bo[2])
{
    uint8_t n = 0u;
    for (unsigned i = 0; i < cfg->n_steps && i < SNT_STEPS_MAX; ++i) {
        if (cfg->steps_mv[i] <= SNT_HV_MV || cfg->hv) {
            mv[n++] = cfg->steps_mv[i];
        }
    }
    const bool walks = cfg->brownout && cfg->bo_step_mv > 0u;
    bo[0] = walks ? (uint16_t)SNT_BO_START_MV : 0u;
    bo[1] = !walks                              ? 0u
            : cfg->bo_floor_mv < RCNODE_SMV_MIN ? (uint16_t)RCNODE_SMV_MIN
                                                : cfg->bo_floor_mv;
    return n;
}

snt_why_t snt_why(const snt_t *t, const snt_cfg_t *cfg, const srv_view_t *v,
                  uint16_t drivable, unsigned *bad)
{
    unsigned k = 0u;
    snt_why_t why = SNT_WHY_OK;
    if (t == NULL || cfg == NULL || v == NULL || !srvn_up(v)) {
        why = (t != NULL && (t->st != (uint8_t)SNT_IDLE || snt_files_busy(t)))
                  ? SNT_WHY_RUNNING : SNT_WHY_NO_NODE;
    } else if (t->st != (uint8_t)SNT_IDLE || snt_files_busy(t)) {
        why = SNT_WHY_RUNNING;
    } else if (!srvn_win(v)) {
        why = SNT_WHY_NO_STREAM;
    } else if (v->off_late != 0u) {
        why = SNT_WHY_OFF_LATE;
    } else if (v->stopped) {
        why = SNT_WHY_STOPPED;
    } else if (v->f.arm != RCNODE_SRV_SAFE) {
        why = SNT_WHY_NOT_SAFE;
    } else if ((cfg->chans & RCNODE_SPT_PORTS) == 0u) {
        why = SNT_WHY_NO_CHANS;
    } else if ((cfg->chans & ~drivable & RCNODE_SPT_PORTS) != 0u) {
        why = SNT_WHY_NO_SLOT;
        k = lowest((uint16_t)(cfg->chans & ~drivable));
    } else if (v->pw_fresh && (cfg->chans & v->pw.bec) != 0u) {
        why = SNT_WHY_BEC;
        k = lowest((uint16_t)(cfg->chans & v->pw.bec));
    } else if (snt_plan(cfg, (uint16_t[SNT_STEPS_MAX]){ 0u },
                        (uint16_t[2]){ 0u }) == 0u) {
        why = SNT_WHY_NO_STEPS;
    } else if (srvn_set_mv(v) == 0u) {
        why = SNT_WHY_NO_SET;
    }
    if (bad != NULL) {
        *bad = k;
    }
    return why;
}

/**
 * @brief The run's figures cleared for a new run.
 * @param t The run.
 */
static void clear_figures(snt_t *t)
{
    memset(t->steps, 0, sizeof(t->steps));
    memset(t->verdict, 0, sizeof(t->verdict));
    memset(t->fails, 0, sizeof(t->fails));
    memset(t->bo_mv, 0, sizeof(t->bo_mv));
    memset(t->stall_row, 0, sizeof(t->stall_row));
    memset(t->mv, 0, sizeof(t->mv));
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        t->hold_a[k] = -1.0f;
        t->out_a[k] = -1.0f;
        t->thr_a[k] = SERVO_MOVE_MIN_A;
        t->idle_a[k] = 0.0f;
    }
    t->run_fail = false;
    t->sag_fail = false;
    t->bo_gone = 0u;
    t->bo_moved = 0u;
    t->have_win = false;
    t->late_any = false;
    t->lates = 0u;
    t->lost = 0u;
    t->gap_ms = 0u;
    t->rows_n = 0u;
    t->rows_head = 0u;
    t->rows_dropped = 0u;
    t->rep_line = 0u;
    t->file[0] = '\0';
    t->end_ch = 0u;
    t->stall_rule = 0u;
    t->stall_seq_ok = false;
}

snt_why_t snt_start(snt_t *t, const snt_cfg_t *cfg, const srv_view_t *v,
                    uint16_t drivable, uint32_t now_ms)
{
    const snt_why_t why = snt_why(t, cfg, v, drivable, NULL);
    if (why != SNT_WHY_OK) {
        return why;
    }
    t->cfg = *cfg;
    clear_figures(t);
    /* The steps that run, rising. */
    uint16_t steps[SNT_STEPS_MAX], bo[2];
    t->n_steps = snt_plan(cfg, steps, bo);
    for (unsigned i = 0; i < t->n_steps; ++i) {
        t->steps[i].mv = steps[i];
    }
    t->n_bo = 0u;
    if (bo[0] != 0u) {
        const uint16_t floor = bo[1];
        t->cfg.bo_floor_mv = floor;
        uint32_t mv = SNT_BO_START_MV;
        while (t->n_bo < SNT_BO_MAX) {
            ++t->n_bo;
            if (mv <= floor || mv - floor <= cfg->bo_step_mv) {
                if (mv > floor && t->n_bo < SNT_BO_MAX) {
                    ++t->n_bo;   /* the floor itself, a shorter step */
                }
                break;
            }
            mv -= cfg->bo_step_mv;
        }
    }
    const uint32_t half = RCNODE_CMD_MAX / 2u;
    const uint32_t pct = cfg->range_pct > 100u ? 100u : cfg->range_pct;
    t->high = (uint16_t)(half + (half * pct) / 100u);
    t->step = 0u;
    t->bo = false;
    t->bo_k = 0u;
    t->bo_done = 0u;
    t->bo_low_mv = 0u;
    t->trips0 = v->trips;
    t->cmd_gaps0 = v->cmd_gaps;
    /* The node counts its 50ms sense windows whatever rate the stream
     * sends them at (servo_node_run.h): 20 for 1000ms. */
    t->stall_wins = snr_stall_wins(SNT_STALL_MS, RCNODE_SRV_WIN_MS);
    (void)snprintf(t->node, sizeof(t->node), "%s", v->bound_name);
    t->minor = v->f.minor;
    /* The sources: BENCH for the run's channels, the others' kept. */
    t->src_was = 0u;
    uint16_t bench = 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const uint8_t src = srvn_src(v, k);
        t->src_of[k] = src;
        if ((cfg->chans & (1u << k)) != 0u && src <= RCNODE_SSRC_PASS) {
            t->src_was |= (uint16_t)(1u << k);
            bench |= (uint16_t)(1u << k);
        }
    }
    t->restore = false;
    /* The rail is shared: a port outside the run that is on would see
     * every set point the run asks.  It goes off before the first. */
    t->ports_off = (uint16_t)(v->f.port_on & v->f.fitted & ~cfg->chans & RCNODE_SPT_PORTS);
    if (t->ports_off != 0u) {
        ask(t, SRVN_REQ_PORT, 0u, t->ports_off, 0u);
    }
    if (bench != 0u) {
        ask(t, SRVN_REQ_SOURCE, RCNODE_SSRC_BENCH, bench, 0u);
    }
    const uint16_t mv = t->steps[0].mv;
    if (srvn_set_mv(v) != mv) {
        /* The start's 2s hold counts as the raise's while the rail is on. */
        const srvn_rail_t r = srvn_rail(v);
        ask(t, SRVN_REQ_SETMV, (uint8_t)(r == SRVN_RAIL_ON || r == SRVN_RAIL_STARTING),
            mv, cfg->held);
    }
    t->files = cfg->files;
    t->files_end = false;
    t->out_st = t->files ? (uint8_t)SNT_FO_OPEN : (uint8_t)SNT_FO_NONE;
    t->st = (uint8_t)SNT_PREP;
    t->t0 = now_ms;
    t->end = (uint8_t)SNT_END_NONE;
    t->cur.since_ms = v->w.since_ms;
    t->cur.seen = v->w.wins;     /* the windows from here on */
    t->cur.missed = 0u;
    ++t->runs;
    return SNT_WHY_OK;
}

/* --------------------------------------------------------------- the end */

/**
 * @brief A step's sag: its set point less the lowest port voltage of the
 *        run's channels, 0 without a reading.
 * @param t The run.  @param s The step.
 */
static void step_sag(const snt_t *t, snt_step_t *s)
{
    uint16_t low = 0u;
    bool any = false;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const snt_cell_t *c = &s->c[k];
        if ((t->cfg.chans & (1u << k)) != 0u && c->low_ok && (!any || c->low_mv < low)) {
            low = c->low_mv;
            any = true;
        }
    }
    s->sag_mv = (any && low < s->mv) ? (uint16_t)(s->mv - low) : 0u;
}

/**
 * @brief The verdicts from the figures.
 * @param t The run.
 */
static void judge(snt_t *t)
{
    t->run_fail = false;
    t->sag_fail = false;
    for (unsigned s = 0; s < t->n_steps; ++s) {
        const snt_step_t *st = &t->steps[s];
        if (st->run && t->cfg.sag_mv > 0u && st->sag_mv >= t->cfg.sag_mv) {
            t->sag_fail = true;
        }
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        t->verdict[k] = (uint8_t)SNT_V_NONE;
        if ((t->cfg.chans & (1u << k)) == 0u) {
            continue;
        }
        bool any = false;
        bool unseen = false;
        for (unsigned s = 0; s < t->n_steps; ++s) {
            const snt_step_t *st = &t->steps[s];
            const snt_cell_t *c = &st->c[k];
            if (!st->run) {
                continue;
            }
            any = true;
            if (c->idle_ok && t->cfg.idle_max_ma > 0u && c->idle_ma > t->cfg.idle_max_ma) {
                t->fails[k] |= SNT_F_IDLE;
            }
            if (c->hold_ok && t->cfg.hold_max_ma > 0u && c->hold_ma > t->cfg.hold_max_ma) {
                t->fails[k] |= SNT_F_HOLD;
            }
            unseen = unseen || c->seen < c->moves;
        }
        if (t->fails[k] != 0u) {
            t->verdict[k] = (uint8_t)SNT_V_FAIL;
            t->run_fail = true;
        } else if (unseen) {
            t->verdict[k] = (uint8_t)SNT_V_UNSEEN;
        } else if (any) {
            t->verdict[k] = (uint8_t)SNT_V_PASS;
        }
    }
    t->run_fail = t->run_fail || t->sag_fail;
}

/**
 * @brief The run ends: every OFF it needs asked at once, the verdicts, the
 *        report owed.
 * @param t      The run.
 * @param why    The end.
 * @param ch     The channel it names, 1 to 9; 0 none.
 * @param error  It is an error the panel counts.
 * @param now_ms The clock, ms.
 */
static void finish(snt_t *t, snt_end_t why, uint8_t ch, bool error, uint32_t now_ms)
{
    if (t->st == (uint8_t)SNT_IDLE || t->st == (uint8_t)SNT_END) {
        return;
    }
    const bool armed_asked = t->st >= (uint8_t)SNT_ARM;
    if (t->stall_rule != 0u) {
        ask(t, SRVN_REQ_STALL, 0u, 0u, 0u);   /* the rule ends */
    }
    if (t->st >= (uint8_t)SNT_POWER) {
        ask(t, SRVN_REQ_PORT, 0u, (uint16_t)(t->cfg.chans & RCNODE_SPT_PORTS), 0u);
        ask(t, SRVN_REQ_RAIL, 0u, 0u, 0u);
    }
    if (armed_asked) {
        ask(t, SRVN_REQ_SAFE, 0u, 0u, 0u);
    }
    if (error) {
        ++t->errors;
        t->err_end = (uint8_t)why;
    }
    t->end = (uint8_t)why;
    t->end_ch = ch;
    /* A step a stop cut short is judged on its sag so far as well. */
    snt_step_t *cut = cur_step(t);
    if (cut != NULL && t->st >= (uint8_t)SNT_SETTLE) {
        step_sag(t, cut);
    }
    judge(t);
    t->files_end = true;   /* the rows held, then the report */
    t->st = (uint8_t)SNT_END;
    t->t0 = now_ms;
}

void snt_abort(snt_t *t, snt_end_t why, uint32_t now_ms)
{
    if (t != NULL) {
        finish(t, why, 0u, false, now_ms);
    }
}

/* ------------------------------------------------------------- the phases */

/**
 * @brief A phase begins: its time and its sums cleared.
 * @param t The run.  @param st The state.  @param now_ms The clock, ms.
 */
static void enter(snt_t *t, snt_state_t st, uint32_t now_ms)
{
    t->st = (uint8_t)st;
    t->t0 = now_ms;
    memset(t->sum, 0, sizeof(t->sum));
    memset(t->sq, 0, sizeof(t->sq));
    memset(t->n, 0, sizeof(t->n));
}

/**
 * @brief A step's set point: SET for a step after the first.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void begin_set(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    enter(t, SNT_SET, now_ms);
    t->step_ms = now_ms;
    const uint16_t mv = snt_step_mv(t);
    /* A raise with the rail on: the run's 2s hold, and HV SERVO's for a
     * step over 6.00V, count as the raise's hold. */
    ask(t, SRVN_REQ_SETMV, (uint8_t)(mv > srvn_set_mv(v)), mv, 0u);
    t->bo_moved = 0u;
}

/**
 * @brief Channels moving in the segment.
 * @param t The run.  @return Bit k channel k.
 */
static uint16_t movers(const snt_t *t)
{
    return t->group_all ? (uint16_t)(t->cfg.chans & RCNODE_SPT_PORTS)
                        : (uint16_t)(1u << t->who);
}

/**
 * @brief A move segment begins: OUT to the high end or BACK to center.
 * @param t The run.  @param st SNT_OUT or SNT_BACK.  @param now_ms The clock,
 *                            ms.
 */
static void begin_move(snt_t *t, snt_state_t st, uint32_t now_ms)
{
    const uint16_t m = movers(t);
    enter(t, st, now_ms);
    send_cmd(t, now_ms);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        t->mv[k].on = (m & (1u << k)) != 0u;
        if (!t->mv[k].on) {
            continue;
        }
        const float idle = t->idle_a[k];
        /* The brown-out walk has no HOLD: BACK starts from OUT's last
         * window at this voltage, not from the characterization's. */
        const float level = t->bo ? t->out_a[k] : t->hold_a[k];
        const float held = level >= 0.0f ? level : idle;
        if (st == SNT_OUT) {
            t->out_a[k] = -1.0f;
        }
        const servo_move_cfg_t c = {
            .cmd_t = now_ms,
            .window_t = servo_move_window_ms(SNT_LAG_MS),
            .rise_a = st == SNT_OUT ? idle : held,
            .ref_a = st == SNT_OUT ? held : idle,
            .move_a = t->thr_a[k],
            .band_a = SERVO_MOVE_BAND_A,
            .settle_n = 2u,
            .filter_n = 1u,
        };
        servo_move_begin(&t->mv[k].m, &c);
    }
}

/**
 * @brief The first move segment of a step after IDLE.
 * @param t The run.  @param now_ms The clock, ms.
 */
static void begin_moves(snt_t *t, uint32_t now_ms)
{
    t->group_all = t->bo || t->cfg.move == (uint8_t)SNT_MOVE_ALL;
    t->who = (uint8_t)lowest(t->cfg.chans);
    begin_move(t, SNT_OUT, now_ms);
}

/**
 * @brief The run's next step, or its end when none is left.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void next_step(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    snt_step_t *s = cur_step(t);
    if (s != NULL) {
        step_sag(t, s);
    } else {
        /* A brown-out voltage: the channels that showed no movement. */
        const uint16_t gone = (uint16_t)(t->cfg.chans & ~t->bo_moved & ~t->bo_gone);
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if ((gone & (1u << k)) != 0u) {
                t->bo_mv[k] = snt_step_mv(t);
            }
        }
        t->bo_gone |= gone;
        ++t->bo_done;
        t->bo_low_mv = snt_step_mv(t);
    }
    if (!t->bo && t->step + 1u < t->n_steps) {
        ++t->step;
    } else if (!t->bo && t->n_bo > 0u) {
        t->bo = true;
        t->bo_k = 0u;
    } else if (t->bo && t->bo_k + 1u < t->n_bo
               && (t->bo_gone & t->cfg.chans) != t->cfg.chans) {
        ++t->bo_k;
    } else {
        finish(t, SNT_END_DONE, 0u, false, now_ms);
        return;
    }
    begin_set(t, v, now_ms);
}

/**
 * @brief A move segment is over: its moves counted, and the next one.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void move_over(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    snt_step_t *s = cur_step(t);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (!t->mv[k].on) {
            continue;
        }
        const bool moved = servo_move_moved(&t->mv[k].m);
        if (s != NULL) {
            ++s->c[k].moves;
            s->c[k].seen = (uint8_t)(s->c[k].seen + (moved ? 1u : 0u));
        } else if (moved) {
            t->bo_moved |= (uint16_t)(1u << k);
        }
    }
    if (t->st == (uint8_t)SNT_OUT) {
        if (t->bo) {
            begin_move(t, SNT_BACK, now_ms);
        } else {
            enter(t, SNT_HOLD, now_ms);
        }
        return;
    }
    /* BACK is over: the next channel, ALL TOGETHER, or the next step. */
    if (!t->group_all) {
        const uint16_t rest = (uint16_t)(t->cfg.chans & ~((2u << t->who) - 1u));
        if (rest != 0u) {
            t->who = (uint8_t)lowest(rest);
            begin_move(t, SNT_OUT, now_ms);
            return;
        }
        if (t->cfg.move == (uint8_t)SNT_MOVE_BOTH) {
            t->group_all = true;
            begin_move(t, SNT_OUT, now_ms);
            return;
        }
    }
    next_step(t, v, now_ms);
}

/**
 * @brief HOLD is over: each holder's holding current, then BACK.
 * @param t The run.  @param now_ms The clock, ms.
 */
static void hold_over(snt_t *t, uint32_t now_ms)
{
    snt_step_t *s = cur_step(t);
    const uint16_t m = movers(t);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((m & (1u << k)) == 0u || t->n[k] == 0u) {
            continue;
        }
        const float a = t->sum[k] / (float)t->n[k];
        t->hold_a[k] = a;
        if (s != NULL) {
            const int32_t ma = (int32_t)(a * 1000.0f + (a < 0.0f ? -0.5f : 0.5f));
            /* The higher of ONE BY ONE's and ALL TOGETHER's. */
            if (!s->c[k].hold_ok || ma > s->c[k].hold_ma) {
                s->c[k].hold_ma = ma;
            }
            s->c[k].hold_ok = true;
        }
    }
    begin_move(t, SNT_BACK, now_ms);
}

/**
 * @brief IDLE is over: each channel's idle mean and threshold.
 * @param t The run.  @param now_ms The clock, ms.
 */
static void idle_over(snt_t *t, uint32_t now_ms)
{
    snt_step_t *s = cur_step(t);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((t->cfg.chans & (1u << k)) == 0u || t->n[k] == 0u) {
            continue;
        }
        const float a = t->sum[k] / (float)t->n[k];
        t->idle_a[k] = a;
        t->thr_a[k] = servo_move_threshold_a(servo_move_noise_a(t->n[k], t->sum[k], t->sq[k]));
        if (s != NULL) {
            s->c[k].idle_ma = (int32_t)(a * 1000.0f + (a < 0.0f ? -0.5f : 0.5f));
            s->c[k].idle_ok = true;
        }
    }
    begin_moves(t, now_ms);
}

/* ------------------------------------------------------------ the windows */

/**
 * @brief A CSV row for the card, when the run writes one.
 * @param t The run.  @param r The window.  @param v The view.
 */
static void put_row(snt_t *t, const srv_win_rec_t *r, const srv_view_t *v)
{
    if (!t->files || t->files_end || t->out_st < SNT_FO_OPEN || t->out_st > SNT_FO_ROWS) {
        return;
    }
    if (t->rows_n >= SNT_ROWS) {
        ++t->rows_dropped;
        return;
    }
    const unsigned slot = (t->rows_head + t->rows_n) % SNT_ROWS;
    (void)snt_csv_row(t, r, v, t->rows[slot], sizeof(t->rows[slot]));
    ++t->rows_n;
    t->gap_ms = 0u;
}

/**
 * @brief One window's figures into the step's cells and the stall rows.
 * @param t The run.  @param r The window.  @param v The view.
 * @param now_ms The clock, ms.
 */
static void figures(snt_t *t, const srv_win_rec_t *r, const srv_view_t *v,
                    uint32_t now_ms)
{
    const rcnode_srv_win_t *w = &r->win;
    snt_step_t *s = cur_step(t);
    /* The rows count the windows received, each once: after one the
     * stream did not carry (100ms packets carry every second one) a row
     * starts again at 1. */
    const bool sense = (w->flags & RCNODE_SWF_SENSE) != 0u;
    const bool next = sense && t->have_swin
                      && (uint16_t)(w->swin - t->last_swin) == 1u;
    if (sense) {
        t->have_swin = true;
        t->last_swin = w->swin;
    }
    /* A window stamped before the step's set point was asked is the step
     * before's voltage, not this one's. */
    const bool measure = t->st >= (uint8_t)SNT_SETTLE && s != NULL
                         && (int32_t)(r->ms - t->step_ms) >= 0;
    /* A window stamped before the phase began is the phase before's: the
     * difference is signed, so it does not wrap past the lag. */
    const bool late_ok = (int32_t)(r->ms - t->t0) >= (int32_t)SNT_LAG_MS;
    int32_t total = 0;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((t->cfg.chans & (1u << k)) == 0u) {
            continue;
        }
        const rcnode_srv_ch_t *c = &w->ch[k];
        const bool has_i = (w->have_i & (1u << k)) != 0u;
        const bool has_v = (w->have_v & (1u << k)) != 0u;
        if (!has_i) {
            t->stall_row[k] = 0u;   /* no samples: the row starts again, as on the node */
        } else {
            total += c->mean_ma;
            /* The node's predicate: the signed mean at the threshold or
             * over (node_srv_stall.c); a negative reading is no stall. */
            if ((int32_t)c->mean_ma >= (int32_t)t->cfg.stall_ma) {
                if (!t->bo) {
                    t->fails[k] |= SNT_F_STALL;
                }
                const uint32_t row = next ? (uint32_t)t->stall_row[k] + 1u : 1u;
                t->stall_row[k] = (uint8_t)(row > 255u ? 255u : row);
            } else {
                t->stall_row[k] = 0u;
            }
        }
        if (measure) {
            snt_cell_t *cell = &s->c[k];
            if (has_i && c->max_ma > cell->peak_ma) {
                cell->peak_ma = c->max_ma;
            }
            /* 0mV is a reading too: low_ok, not the value, says none. */
            if (has_v && (!cell->low_ok || c->mean_mv < cell->low_mv)) {
                cell->low_mv = c->mean_mv;
                cell->low_ok = true;
            }
        }
        const float a = (float)c->mean_ma / 1000.0f;
        if (has_i && late_ok
            && (t->st == (uint8_t)SNT_IDLE_PH
                || (t->st == (uint8_t)SNT_HOLD && (movers(t) & (1u << k)) != 0u))) {
            t->sum[k] += a;
            t->sq[k] += a * a;
            ++t->n[k];
        }
        if (has_i && t->mv[k].on && t->st == (uint8_t)SNT_OUT) {
            t->out_a[k] = a;
        }
        if (has_i && t->mv[k].on
            && (t->st == (uint8_t)SNT_OUT || t->st == (uint8_t)SNT_BACK)) {
            (void)servo_move_sample(&t->mv[k].m, r->ms, a, SERVO_MOVE_CLIP_NONE);
        }
    }
    if (measure) {
        if (total > s->total_ma) {
            s->total_ma = total;
        }
        const uint16_t rail = v->f.rail_mv;
        if (rail != 0u && (s->rail_low_mv == 0u || rail < s->rail_low_mv)) {
            s->rail_low_mv = rail;
        }
    }
    /* The panel's own stall stop, past the node's rule, while the node
     * still reads ARMED: the node did not stop. */
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (t->stall_row[k] >= (unsigned)t->stall_wins + SNT_STALL_EXTRA && node_armed(v)) {
            finish(t, SNT_END_STALL_P, (uint8_t)(k + 1u), true, now_ms);
            return;
        }
    }
}

/**
 * @brief The windows that came since the last view.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void take(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    const srv_win_rec_t *r;
    while ((r = srv_win_next(&v->w, &t->cur)) != NULL) {
        if (!driving(t) || (int32_t)(r->ms - t->run_ms) < 0) {
            /* Before ARMED, stamped before POWER began, or ended: not the
             * run's.  The CSV's time counts from POWER. */
            continue;
        }
        if (t->have_win) {
            const uint32_t gap = r->ms - t->last_ms;
            const uint16_t step = (uint16_t)(r->win.num - t->last_num);
            if (step > 1u && step < 0x8000u) {
                t->lost += (uint32_t)(step - 1u);
                /* The node saw the windows the radio lost: no row of
                 * stall readings runs across them. */
                memset(t->stall_row, 0, sizeof(t->stall_row));
            }
            /* Decision 4d's rule, the one servo_node_run.h holds. */
            const snr_gap_t g = snr_gap_judge(gap, period_ms(v), t->late_any,
                                              r->ms - t->late_ms);
            if (g == SNR_GAP_STALE) {
                finish(t, SNT_END_STREAM, 0u, false, now_ms);
                return;
            }
            if (g == SNR_GAP_TWICE) {
                finish(t, SNT_END_LATE, 0u, true, now_ms);
                return;
            }
            if (g == SNR_GAP_LATE) {
                t->late_any = true;
                t->late_ms = r->ms;
                ++t->lates;
                t->gap_ms = gap;
            }
        }
        t->have_win = true;
        t->last_ms = r->ms;
        t->last_num = r->win.num;
        if ((r->win.flags & RCNODE_SWF_REPEAT) == 0u) {
            figures(t, r, v, now_ms);
            if (!driving(t)) {
                return;
            }
        }
        put_row(t, r, v);
    }
}

/* -------------------------------------------------------------- the watch */

/**
 * @brief The node's answers to the stall rule: taken, refused, or a stall
 *        stop naming a channel.
 * @param t The run.  @param v The view.
 * @return The channel the node stopped for, 1 to 9; 0 none.
 */
static uint8_t stall_answer(snt_t *t, const srv_view_t *v)
{
    return snr_stall_answer(v, &t->stall_rule, &t->stall_seq_ok, &t->stall_seq);
}

/**
 * @brief What ends a run from the view: the panel's stop, the node, its
 *        stream, a trip, the node's stall stop.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void watch(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    if (v == NULL || !srvn_up(v)) {
        finish(t, SNT_END_LINK, 0u, false, now_ms);
    } else if (v->cmd_gaps != t->cmd_gaps0) {
        finish(t, SNT_END_CMD, 0u, false, now_ms);   /* the controller's error */
    } else if (v->stopped && !(driving(t) && srvn_stopped_there(v))) {
        finish(t, SNT_END_STOP, 0u, false, now_ms);
    } else if (v->trips != t->trips0) {
        finish(t, SNT_END_TRIP, 0u, false, now_ms);
    } else if (driving(t)) {
        const uint8_t ch = stall_answer(t, v);
        if (ch != 0u) {
            finish(t, SNT_END_STALL, ch, false, now_ms);
        } else if (srvn_stopped_there(v)) {
            finish(t, SNT_END_NSTOP, 0u, false, now_ms);
        } else if (v->f.arm != RCNODE_SRV_ARMED) {
            finish(t, SNT_END_LEFT, 0u, false, now_ms);
        } else if (!srvn_win(v) || (t->have_win && (int32_t)(now_ms - t->last_ms) >= (int32_t)SNT_STALE_MS)) {
            finish(t, SNT_END_STREAM, 0u, false, now_ms);
        }
    }
}

/**
 * @brief Whether the run's sources and the first set point stand.
 * @param t The run.  @param v The view.  @return true when they do.
 */
static bool prep_done(const snt_t *t, const srv_view_t *v)
{
    if ((v->w.win.flags & RCNODE_SWF_PASS) != 0u) {
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if ((t->cfg.chans & (1u << k)) != 0u && srvn_src(v, k) != RCNODE_SSRC_BENCH) {
                return false;
            }
        }
    }
    return srvn_set_mv(v) == t->steps[0].mv && (v->f.port_on & t->ports_off) == 0u;
}

/**
 * @brief Whether the rail stands at the step and the run's ports have power.
 * @param t The run.  @param v The view.  @param ports The ports too.
 * @return true when they do.
 */
static bool rail_ready(const snt_t *t, const srv_view_t *v, bool ports)
{
    const uint16_t mv = snt_step_mv(t);
    const uint16_t rail = v->f.rail_mv;
    const uint16_t d = rail > mv ? (uint16_t)(rail - mv) : (uint16_t)(mv - rail);
    if (srvn_rail(v) != SRVN_RAIL_ON || rail == 0u || d > SNT_TOL_MV) {
        return false;
    }
    return !ports || (srvn_powered(v) & t->cfg.chans) == t->cfg.chans;
}

/**
 * @brief POWER begins at the node's ARMED: the stall rule, the centers,
 *        the rail and the run's ports.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void begin_power(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    enter(t, SNT_POWER, now_ms);
    t->run_ms = now_ms;
    t->step_ms = now_ms;
    t->stall_seq = v->w.win.op_seq;
    t->stall_seq_ok = srvn_win(v);
    ask(t, SRVN_REQ_STALL, t->stall_wins, (uint16_t)(t->cfg.chans & RCNODE_SPT_PORTS),
        t->cfg.stall_ma);
    t->stall_rule = 1u;
    send_cmd(t, now_ms);
    const srvn_rail_t r = srvn_rail(v);
    if (r != SRVN_RAIL_ON && r != SRVN_RAIL_STARTING) {
        ask(t, SRVN_REQ_RAIL, 1u, 0u, 0u);
    }
    const uint16_t off = (uint16_t)(t->cfg.chans & v->f.fitted & ~v->f.port_on);
    if (off != 0u) {
        ask(t, SRVN_REQ_PORT, 1u, off, 0u);
    }
}

/**
 * @brief The state's next step.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void advance(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    const uint32_t in = now_ms - t->t0;
    switch ((snt_state_t)t->st) {
    case SNT_PREP:
        if (prep_done(t, v)) {
            enter(t, SNT_ARM, now_ms);
            t->ask_ms = now_ms;
            t->seen_off = v->f.arm != RCNODE_SRV_ARMED;
            t->seen_ask = false;
            ask(t, SRVN_REQ_ARM_RUN, 0u, 0u, 0u);
        } else if (in >= SNT_PREP_MS) {
            finish(t, SNT_END_PREP, 0u, false, now_ms);
        }
        break;
    case SNT_ARM:
        t->seen_ask = t->seen_ask || v->f.arm == RCNODE_SRV_ARM_ASK;
        if (v->f.arm == RCNODE_SRV_ARMED && t->seen_off) {
            begin_power(t, v, now_ms);
        } else if ((t->seen_ask && v->f.arm == RCNODE_SRV_SAFE) || in >= SNT_CARD_MS) {
            finish(t, SNT_END_CARD, 0u, false, now_ms);
        } else {
            t->seen_off = t->seen_off || v->f.arm != RCNODE_SRV_ARMED;
        }
        break;
    case SNT_POWER:
    case SNT_SET:
        /* Ready under SNT_RAIL_MS; at it an error, ready or not then
         * (decision 4c). */
        if (in >= SNT_RAIL_MS) {
            finish(t, SNT_END_RAIL, 0u, true, now_ms);
        } else if (rail_ready(t, v, t->st == (uint8_t)SNT_POWER)) {
            snt_step_t *s = cur_step(t);
            if (s != NULL) {
                s->run = true;
            }
            enter(t, SNT_SETTLE, now_ms);
        }
        break;
    case SNT_SETTLE:
        if (in >= t->cfg.settle_ms) {
            enter(t, SNT_IDLE_PH, now_ms);
        }
        break;
    case SNT_IDLE_PH:
        if (in >= SNT_IDLE_MS) {
            idle_over(t, now_ms);
        }
        break;
    case SNT_HOLD:
        if (in >= (t->cfg.dwell_ms > SNT_HOLD_MIN_MS ? t->cfg.dwell_ms : SNT_HOLD_MIN_MS)) {
            hold_over(t, now_ms);
        }
        break;
    case SNT_OUT:
    case SNT_BACK: {
        bool over = true;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if (t->mv[k].on) {
                (void)servo_move_tick(&t->mv[k].m, now_ms);
                over = over && servo_move_over(&t->mv[k].m);
            }
        }
        if (over) {
            move_over(t, v, now_ms);
        }
        break;
    }
    default:
        break;
    }
}

/**
 * @brief After the end: the node SAFE, then the sources as they were.
 * @param t The run.  @param v The view.  @param now_ms The clock, ms.
 */
static void after(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    if (t->st == (uint8_t)SNT_END) {
        const bool safe = v != NULL && srvn_up(v) && v->f.arm == RCNODE_SRV_SAFE;
        if (!safe && (uint32_t)(now_ms - t->t0) < SNT_SAFE_MS) {
            return;
        }
        t->st = (uint8_t)SNT_IDLE;
        t->restore = t->src_was != 0u;
    }
    if (!t->restore) {
        return;
    }
    if (v == NULL || !srvn_up(v)) {
        t->restore = false;   /* the link ended: its sources went with it */
        return;
    }
    if (srvn_src_why(v) != SRVN_WHY_OK) {
        return;               /* stopped or not SAFE: later */
    }
    for (uint8_t src = RCNODE_SSRC_OFF; src <= RCNODE_SSRC_PASS; ++src) {
        uint16_t m = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if ((t->src_was & (1u << k)) != 0u && t->src_of[k] == src) {
                m |= (uint16_t)(1u << k);
            }
        }
        if (m != 0u) {
            ask(t, SRVN_REQ_SOURCE, src, m, 0u);
        }
    }
    t->restore = false;
}

void snt_view(snt_t *t, const srv_view_t *v, uint32_t now_ms)
{
    if (t == NULL) {
        return;
    }
    if (v != NULL && srvn_up(v) && driving(t)) {
        take(t, v, now_ms);
    } else if (v != NULL) {
        while (srv_win_next(&v->w, &t->cur) != NULL) {
        }
    }
    if (snt_running(t)) {
        watch(t, v, now_ms);
    }
    if (snt_running(t)) {
        advance(t, v, now_ms);
    }
    /* The commands go again while the run drives: one the panel's queue
     * or the controller dropped (150ms old behind other writes) reaches
     * the node with the next. */
    if (driving(t) && (uint32_t)(now_ms - t->cmd_ms) >= SNT_CMD_AGAIN_MS) {
        send_cmd(t, now_ms);
    }
    after(t, v, now_ms);
}

bool snt_watched(const snt_t *t)
{
    return t != NULL && t->st >= (uint8_t)SNT_ARM && t->st <= (uint8_t)SNT_END;
}

bool snt_running(const snt_t *t)
{
    return t != NULL && t->st >= (uint8_t)SNT_PREP && t->st <= (uint8_t)SNT_BACK;
}

bool snt_files_busy(const snt_t *t)
{
    return t != NULL && t->out_st != 0u;
}
