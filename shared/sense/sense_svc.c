/**
 * @file
 * @brief The IOmcu's sensor service.
 *
 * See sense_svc.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sense_svc.h"

#include <string.h>

void sense_svc_init(sense_svc_t *v, const sense_svc_io_t *io)
{
    memset(v, 0, sizeof(*v));
    v->io = *io;
}

/**
 * @brief The service's clock, in µs.
 *
 * @param v The service.
 * @return The time the schedule's clock reads, in µs.
 */
static uint64_t now_us(const sense_svc_t *v)
{
    return v->io.sched.now_us(v->io.sched.ctx);
}

/**
 * @brief Test whether a configuration enables any part.
 *
 * @param c The schedule configuration.
 * @return true when the INA228, an INA3221 or the output encoder is enabled.
 */
static bool any_part(const sense_sched_cfg_t *c)
{
    return c->ina228_en || c->i3221.fitted != 0u || c->as5600_en;
}

/**
 * @brief The set-up: the bus closed, and opened again with a fresh schedule on
 * the command's pins when a part is enabled.
 *
 * @param v The service.
 * @param cmd The command.
 */
static void set_up(sense_svc_t *v, const sense_cmd_t *cmd)
{
    if (v->open) {
        v->io.close(v->io.sched.ctx);
        v->open = false;
        /* The count of captures runs on across set-ups. */
        v->seq_base = (uint16_t)(v->seq_base + v->sched.cap.seq);
    }
    v->cfg_gen  = cmd->cfg_gen;
    memcpy(v->crit_ma, cmd->parts.i3221.crit_ma, sizeof(v->crit_ma));
    v->present  = 0u;
    v->lim_have = false;        /* the new schedule numbers from 0 */
    v->scan_due = false;
    /* Whatever happens to the bus, the set-up ends the capture and the run
     * before it: the ones in force are taken as they stand and act from
     * their next move, and a refused arm's LOST does not outlive the
     * set-up the page has just cleared to idle. */
    v->run_gen    = cmd->run_gen;
    v->cap_gen    = cmd->cap_gen;
    v->edge_given = true;
    v->refused    = false;
    if (!any_part(&cmd->parts)
        || !v->io.open(v->io.sched.ctx, cmd->sda, cmd->scl)) {
        return;
    }
    v->open = true;
    v->sda  = cmd->sda;
    v->scl  = cmd->scl;
    sense_sched_init(&v->sched, &v->io.sched, &cmd->parts);
    v->sched.gen = ++v->setups;
    v->scan_due = true;
}

bool sense_window_over(const sense_window_t *w, int32_t clip_ua,
                       uint16_t limit_ma)
{
    if (limit_ma == 0u) {
        return false;
    }
    const int64_t lim_ua = (int64_t)limit_ma * 1000;
    /* Rounded to mA, halves away from zero: above the limit from
     * limit + 0.5mA on. */
    const bool max_over = w->n_i > 0u
                          && (int64_t)w->i_max_ua >= lim_ua + 500;
    const bool clip_over = w->clip_hi && (int64_t)clip_ua > lim_ua;
    return max_over || clip_over;
}

/**
 * @brief The windows that closed in this tick, each channel against its limit,
 * once a window.
 *
 * A part not online as the windows rolled (last_online) is judged on nothing.
 *
 * @param v The service.
 * @param cmd The command, with the limits.
 */
static void judge(sense_svc_t *v, const sense_cmd_t *cmd)
{
    const sense_sched_t *s = &v->sched;
    if (!s->have_last) {
        return;
    }
    const uint16_t number = s->last[0].number;
    if (v->lim_have && v->lim_win == number) {
        return;
    }
    v->lim_have = true;
    v->lim_win  = number;
    for (unsigned c = 0; c < SENSE_CHANNELS; ++c) {
        if ((s->last_online & (1u << (c / INA3221_CHANNELS))) != 0u
            && sense_window_over(&s->last[c], s->ch_top_ua[c],
                                 cmd->limit_ma[c])) {
            ++v->over_n[c];
        }
    }
}

/**
 * @brief Act on the capture part of a command, once per capture generation.
 *
 * @param v The service.
 * @param cmd The command.
 */
static void capture(sense_svc_t *v, const sense_cmd_t *cmd)
{
    if (cmd->cap_gen != v->cap_gen) {
        v->cap_gen    = cmd->cap_gen;
        v->edge_given = false;
        v->refused    = false;
        if (!cmd->cap_on) {
            sense_sched_cap_disarm(&v->sched);
        } else if (!sense_sched_cap_arm(&v->sched, &cmd->cap)) {
            /* Ended before it began: no FAST channel is being read. */
            sense_sched_cap_disarm(&v->sched);
            v->refused = true;
            ++v->refusals;
        }
    }
    if (cmd->edge_set && !v->edge_given) {
        v->edge_given = true;
        sense_sched_cap_edge(&v->sched, cmd->edge_us);
    }
}

/**
 * @brief An enabled part that is not online, whose address a scan may find.
 *
 * @param s The schedule.
 * @return true when an enabled part is not online.
 */
static bool part_missing(const sense_sched_t *s)
{
    if (s->cfg.ina228_en && ina228_state(&s->i228) != SENSE_PART_ONLINE) {
        return true;
    }
    for (unsigned a = 0; a < SENSE_I3221_PARTS; ++a) {
        if ((s->cfg.i3221.fitted & (1u << a)) != 0u
            && ina3221_state(&s->i3221[a]) != SENSE_PART_ONLINE) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Test whether a capture is armed, waiting or moving.
 *
 * @param s The schedule.
 * @return true while the capture is armed, waiting or moving.
 */
static bool capture_under_way(const sense_sched_t *s)
{
    const sense_cap_state_t st = s->cap.state;
    return st == SENSE_CAP_ARMED || st == SENSE_CAP_WAITING
           || st == SENSE_CAP_MOVING;
}

/**
 * @brief The bit a part's address has in PRESENT while it is online, else 0.
 *
 * @param st The part's state.
 * @param addr The part's I2C address.
 * @return The bit for the address when the part is online, else 0.
 */
static uint16_t online_bit(sense_state_t st, uint8_t addr)
{
    if (st != SENSE_PART_ONLINE || addr < SENSE_SCAN_FIRST
        || addr >= SENSE_SCAN_FIRST + SENSE_SCAN_COUNT) {
        return 0u;
    }
    return (uint16_t)(1u << (addr - SENSE_SCAN_FIRST));
}

/**
 * @brief The PRESENT mask of the parts online now.
 *
 * @param s The schedule.
 * @return One bit per online part address.
 */
static uint16_t online_mask(const sense_sched_t *s)
{
    uint16_t m = online_bit(ina228_state(&s->i228), s->i228.part.addr);
    for (unsigned a = 0; a < SENSE_I3221_PARTS; ++a) {
        m |= online_bit(ina3221_state(&s->i3221[a]), s->i3221[a].part.addr);
    }
    return m;
}

/**
 * @brief Scan the addresses of the scan range for parts that may have appeared.
 *
 * @param v The service.
 * @param now The current time, in µs.
 */
static void scan(sense_svc_t *v, uint64_t now)
{
    sense_sched_t *s = &v->sched;
    if (!v->scan_due && !(part_missing(s) && (int64_t)(now - v->scan_at_us) >= 0)) {
        return;
    }
    if (s->bus.stuck || capture_under_way(s)) {
        return;
    }
    v->scan_due   = false;
    v->scan_at_us = now + (uint64_t)SENSE_RETRY_MS * 1000u;
    const uint16_t online = online_mask(s);
    uint16_t found    = 0u;
    uint16_t answered = 0u;      /* asked and answered, yes or no */
    for (unsigned k = 0; k < SENSE_SCAN_COUNT && !s->bus.stuck; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        if ((online & bit) != 0u
            || !sense_bus_may_ask(&s->bus,
                                  (uint8_t)(SENSE_SCAN_FIRST + k))) {
            continue;   /* online, or another master's part: not asked */
        }
        const sense_err_t e = v->io.ask(v->io.sched.ctx,
                                        (uint8_t)(SENSE_SCAN_FIRST + k));
        /* The bus hears of every answer: a held line or timeouts make it
         * stuck, and its recovery is due at the next tick. */
        sense_bus_note(&s->bus, e);
        if (e == SENSE_OK || e == SENSE_NACK) {
            answered |= bit;
            if (e == SENSE_OK) {
                found |= bit;
            }
        }
    }
    /* An address without an answer keeps its last one; a read-only
     * part's is its online state. */
    const uint16_t ro = (uint16_t)(s->bus.ro_mask & ~online);
    v->present = (uint16_t)(((found & answered)
                             | (v->present & (uint16_t)~answered) | online)
                            & (uint16_t)~ro);
}

/**
 * @brief The capture's fields: the schedule's, or lost for an arm refused.
 *
 * @param v The service.
 * @param out Receives the snapshot.
 */
static void snap_capture(const sense_svc_t *v, sense_snap_t *out)
{
    const sense_cap_t *c = &v->sched.cap;
    out->cap_seq = (uint16_t)(v->seq_base + (v->open ? c->seq : 0u)
                              + v->refusals);
    if (v->refused) {
        out->cap_state = SENSE_CAP_LOST;
        return;
    }
    if (!v->open) {
        return;
    }
    out->cap_state    = c->state;
    out->cap_move_t   = c->move_t;
    out->cap_arrive_t = c->arrive_t;
    out->cap_peak_ua  = c->peak_ua;
    out->cap_mean_ua  = c->mean_ua;
    out->cap_samples  = c->samples;
    out->cap_clipped  = c->clipped;
}

/**
 * @brief Fill a snapshot of the service's state.
 *
 * @param v The service.
 * @param out Receives the snapshot.
 */
static void snap(const sense_svc_t *v, sense_snap_t *out)
{
    memset(out, 0, sizeof(*out));
    out->fast    = SENSE_FAST_NONE;
    out->cfg_gen = v->cfg_gen;
    out->run_gen = v->run_gen;
    out->cap_gen = v->cap_gen;
    memcpy(out->over_n, v->over_n, sizeof(out->over_n));
    out->open    = v->open;
    snap_capture(v, out);
    if (!v->open) {
        return;
    }
    const sense_sched_t *s = &v->sched;
    out->setup       = s->gen;
    out->held        = ((uint64_t)1u << v->sda) | ((uint64_t)1u << v->scl);
    out->stuck       = s->bus.stuck;
    out->errors      = s->bus.errors;
    out->present     = (uint16_t)(v->present | online_mask(s));
    out->i228        = ina228_state(&s->i228);
    out->i228_maker  = s->i228.part.id_maker;
    out->i228_device = s->i228.part.id_device;
    for (unsigned a = 0; a < SENSE_I3221_PARTS; ++a) {
        out->i3221[a]       = ina3221_state(&s->i3221[a]);
        out->i3221_maker[a] = s->i3221[a].part.id_maker;
        out->i3221_die[a]   = s->i3221[a].part.id_device;
        out->i3221_resets[a] = s->i3221_resets[a];
        out->i3221_flags[a]   = s->flags[a];
        out->i3221_flags_n[a] = s->flags_n[a];
        if (ina3221_crit_held(&s->i3221[a])) {
            out->i3221_crit |= (uint8_t)(1u << a);
        }
    }
    out->i3221_have_flags = s->have_flags;
    out->fast        = s->cfg.i3221.fast;
    out->have_temp   = s->have_temp;
    out->temp_mdegc  = s->temp_mdegc;
    out->have_diag   = s->have_diag;
    out->diag        = s->diag;
    out->have_win    = s->have_last;
    memcpy(out->win, s->last, sizeof(out->win));
    memcpy(out->ring, s->ring, sizeof(out->ring));
    out->i228_resets  = s->i228_resets;
    out->run         = s->run;
    out->enc         = as5600_state(&s->enc.dev);
    if (s->cfg.as5600_en) {
        out->enc_have_angle = s->enc.have_angle;
        out->enc_status     = s->enc.status;
        out->enc_id         = (uint8_t)s->enc.dev.part.id_device;
        out->enc_raw        = s->enc.raw;
        out->enc_samples    = s->enc.samples;
        out->enc_still_ms   = sense_sched_enc_still_ms(s);
        out->enc_have_mag   = s->enc.have_mag;
        out->enc_agc        = s->enc.agc;
        out->enc_magnitude  = s->enc.magnitude;
    }
}

void sense_svc_step(sense_svc_t *v, const sense_cmd_t *cmd, sense_snap_t *out)
{
    /* A critical limit is written at a part's probe: a changed one is a
     * set-up of its own. */
    if (!v->started || cmd->cfg_gen != v->cfg_gen
        || memcmp(cmd->parts.i3221.crit_ma, v->crit_ma,
                  sizeof(v->crit_ma)) != 0) {
        v->started = true;
        set_up(v, cmd);
    }
    if (v->open) {
        if (cmd->run_gen != v->run_gen) {
            v->run_gen = cmd->run_gen;
            sense_sched_arm(&v->sched);
        }
        capture(v, cmd);
        sense_sched_tick(&v->sched);
        judge(v, cmd);
        scan(v, now_us(v));
    } else {
        /* No bus: a run has nothing to restart, and an arm nothing to
         * read, so it ends at once as lost. */
        v->run_gen = cmd->run_gen;
        if (cmd->cap_gen != v->cap_gen) {
            v->cap_gen = cmd->cap_gen;
            v->refused = cmd->cap_on;
            if (cmd->cap_on) {
                ++v->refusals;
            }
        }
    }
    snap(v, out);
}
