/**
 * @file ncore_latch.c
 * @brief The power of a node board with a latch (ncore_latch.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ncore_latch.h"

#include <stdio.h>
#include <string.h>

#include "dial_face.h"
#include "dial_text.h"

/** @brief The stages. @{ */
#define ST_RUN   0u  /**< running */
#define ST_EMPTY 1u  /**< the cutoff's BATTERY EMPTY, before the release */
#define ST_GONE  2u  /**< the latch released: dark on the cell */
#define ST_USB   3u  /**< still running after the release: on USB */
/** @} */

/** @brief ms in a minute and in a second. @{ */
#define MS_PER_MIN 60000u /**< a minute */
#define MS_PER_S   1000u  /**< a second */
/** @} */

bool ncore_auto_off_ok(uint8_t min)
{
    return min == 0u || min == 5u || min == 10u || min == 30u;
}

bool ncore_dim_ok(uint8_t s)
{
    return s == 0u || s == 10u || s == 30u || s == 60u;
}

void ncore_latch_cfg(ncore_latch_cfg_t *cfg, uint8_t auto_off_min,
                     uint8_t dim_s, bool touch)
{
    const uint32_t off = ncore_auto_off_ok(auto_off_min)
                         ? auto_off_min : NCORE_AUTO_OFF_MIN_DEFAULT;
    const uint32_t dim = ncore_dim_ok(dim_s) ? dim_s : NCORE_DIM_S_DEFAULT;
    cfg->auto_off_ms = off * MS_PER_MIN;
    cfg->dim_ms = dim * MS_PER_S;
    cfg->full_pct = NCORE_LATCH_FULL_PCT;
    cfg->dim_pct = NCORE_LATCH_DIM_PCT;
    cfg->touch = touch;
}

void ncore_latch_init(ncore_latch_t *l, uint32_t now_ms)
{
    memset(l, 0, sizeof *l);
    dial_button_init(&l->btn);
    ncore_policy_init(&l->pol, now_ms, 0u);
    l->stage = ST_RUN;
    l->stage_ms = now_ms;
    l->act_ms = now_ms;
    l->bat_mv = NCORE_BAT_ERR;
}

ncore_lcause_t ncore_latch_cause(const ncore_latch_t *l)
{
    return (ncore_lcause_t)l->cause;
}

/**
 * @brief Begin the off: the link ends and the latch is released now.
 * @param l     the state
 * @param cause NCORE_LC_*
 * @param now   the time, ms
 * @param out   the step's output
 */
static void go_off(ncore_latch_t *l, ncore_lcause_t cause, uint32_t now,
                   ncore_latch_out_t *out)
{
    if (l->stage == ST_RUN) {
        out->end_link = true;   /* the cutoff ended it at ST_EMPTY */
    }
    l->stage = ST_GONE;
    l->stage_ms = now;
    if (l->cause == NCORE_LC_NONE) {
        l->cause = (uint8_t)cause;
    }
    l->armed = false;   /* a restart takes a press begun after this */
    out->release = true;
}

/**
 * @brief The cell's reading of this step: cutoff and auto off.
 * @param l   the state
 * @param cfg the board's values
 * @param in  what the node sees
 * @param out the step's output
 */
static void cell_step(ncore_latch_t *l, const ncore_latch_cfg_t *cfg,
                      const ncore_latch_in_t *in, ncore_latch_out_t *out)
{
    const ncore_policy_cfg_t pc = {
        .idle_ms = cfg->auto_off_ms,
        .off_mv = NCORE_BAT_OFF_MV,
        .upd_off_mv = NCORE_UPD_OFF_MV,
        .off_reads = NCORE_OFF_READS,
        .usb_holds = false,   /* the board cannot tell USB */
    };
    const ncore_inputs_t pi = {
        .now_ms = in->now_ms,
        .link = in->link,
        .pack = dial_button_local(&l->btn),
        .stay = in->stay,
        .bat_mv = in->bat_mv,
        .update = in->update,
        .usb = false,
    };
    l->bat_mv = in->bat_mv;
    const ncore_act_t act = ncore_policy_step(&l->pol, &pc, &pi);
    if (act == NCORE_OFF) {
        l->stage = ST_EMPTY;
        l->stage_ms = in->now_ms;
        l->cause = NCORE_LC_CUTOFF;
        out->end_link = true;
    } else if (act == NCORE_SLEEP) {
        go_off(l, NCORE_LC_AUTO, in->now_ms, out);
    }
}

/**
 * @brief The key and the touches while running.
 * @param l   the state
 * @param cfg the board's values
 * @param in  what the node sees
 * @param out the step's output
 */
static void key_step(ncore_latch_t *l, const ncore_latch_cfg_t *cfg,
                     const ncore_latch_in_t *in, ncore_latch_out_t *out)
{
    const bool down = in->key && l->armed;
    if (down && !l->btn.down) {
        /* A press that begins on a dimmed screen only brings it back. */
        l->wake_press = !l->screen_off && cfg->dim_ms != 0u
                        && in->now_ms - l->act_ms >= cfg->dim_ms;
    }
    if (down != l->btn.down || in->touch || in->turns != 0) {
        l->act_ms = in->now_ms;
        l->pol.busy_ms = in->now_ms;
    }
    unsigned act = dial_button_step(&l->btn, down, in->turns, in->now_ms);
    if (in->pick != NCORE_PICK_NONE) {
        act |= dial_button_pick(&l->btn, in->pick == NCORE_PICK_OFF,
                                in->now_ms);
    }
    if (!cfg->touch && l->btn.stage == DIAL_OFF_ASK && !l->btn.focus_off) {
        /* No touch zone moves the focus: the choice opens on OFF. */
        act |= dial_button_step(&l->btn, down, 1, in->now_ms);
    }
    if ((act & DIAL_BTN_PRESS) != 0u && !l->wake_press) {
        l->screen_off = !l->screen_off;
    }
    if ((act & DIAL_BTN_OFF) != 0u && !in->update) {
        go_off(l, NCORE_LC_KEY, in->now_ms, out);
    }
    if ((act & DIAL_BTN_FORGET) != 0u) {
        out->unbind = true;
    }
}

/**
 * @brief The backlight and the message of this step.
 * @param l   the state
 * @param cfg the board's values
 * @param now the time, ms
 * @param out the step's output
 */
static void show(const ncore_latch_t *l, const ncore_latch_cfg_t *cfg,
                 uint32_t now, ncore_latch_out_t *out)
{
    const uint32_t in_stage = now - l->stage_ms;
    out->screen_off = l->screen_off;
    out->low = ncore_cell(l->bat_mv) == NCORE_CELL_LOW;
    if (l->stage == ST_EMPTY) {
        out->msg = NCORE_LM_EMPTY;
        out->backlight = cfg->full_pct;
    } else if (l->stage == ST_GONE) {
        out->msg = NCORE_LM_OFF;
        out->backlight = 0u;
    } else if (l->stage == ST_USB) {
        out->msg = NCORE_LM_ON_USB;
        out->backlight = in_stage < NCORE_LATCH_USB_LIT_MS ? cfg->dim_pct : 0u;
    } else if (dial_button_local(&l->btn)) {
        dial_face_view_t v;
        memset(&v, 0, sizeof v);
        dial_button_view(&l->btn, now, &v);
        out->msg = l->btn.stage == DIAL_OFF_WARN ? NCORE_LM_WARN
                                                 : NCORE_LM_ASK;
        out->focus_off = v.off_focus;
        out->secs = v.off_secs;
        out->backlight = cfg->full_pct;
    } else if (l->screen_off) {
        out->backlight = 0u;
    } else if (cfg->dim_ms != 0u && now - l->act_ms >= cfg->dim_ms) {
        out->backlight = cfg->dim_pct;
    } else {
        out->backlight = cfg->full_pct;
    }
}

/**
 * @brief The stages after the release: on USB once the board still runs,
 *        and the press that restarts it there.
 * @param l   the state
 * @param in  what the node sees
 * @param out the step's output
 */
static void after_off(ncore_latch_t *l, const ncore_latch_in_t *in,
                      ncore_latch_out_t *out)
{
    if (in->key && !l->was_down) {
        l->armed = true;   /* a press begun after the off */
    } else if (!in->key && l->was_down && l->armed && l->stage == ST_USB) {
        out->restart = true;
    }
    if (l->stage == ST_GONE
        && in->now_ms - l->stage_ms >= NCORE_LATCH_GONE_MS) {
        l->stage = ST_USB;
        l->stage_ms = in->now_ms;
    }
}

void ncore_latch_step(ncore_latch_t *l, const ncore_latch_cfg_t *cfg,
                      const ncore_latch_in_t *in, ncore_latch_out_t *out)
{
    memset(out, 0, sizeof *out);
    if (l->stage == ST_GONE || l->stage == ST_USB) {
        after_off(l, in, out);
    } else if (l->stage == ST_EMPTY) {
        if (in->now_ms - l->stage_ms >= NCORE_LATCH_EMPTY_MS) {
            go_off(l, NCORE_LC_CUTOFF, in->now_ms, out);
        }
    } else {
        if (!in->key) {
            l->armed = true;
        }
        key_step(l, cfg, in, out);
        if (l->stage == ST_RUN && in->off) {
            go_off(l, NCORE_LC_ASKED, in->now_ms, out);
        }
        if (l->stage == ST_RUN && in->bat_new) {
            cell_step(l, cfg, in, out);
        }
    }
    l->was_down = in->key;
    show(l, cfg, in->now_ms, out);
}

bool ncore_latch_text(const ncore_latch_out_t *o, bool touch,
                      uint8_t lang, ncore_latch_text_t *t)
{
    memset(t, 0, sizeof *t);
    switch (o->msg) {
    case NCORE_LM_WARN:
        t->title = dial_text(lang, DIAL_B_ASK);
        t->line1 = dial_text(lang, DIAL_B_RELEASE);
        (void)snprintf(t->line2, sizeof t->line2, "%s",
                       dial_text(lang, DIAL_B_TO_OFF));
        return true;
    case NCORE_LM_ASK:
        t->title = dial_text(lang, DIAL_B_ASK);
        t->line1 = dial_text(lang, !touch         ? DIAL_B_PRESS
                                   : o->focus_off ? DIAL_B_PICK_OFF
                                                  : DIAL_B_PICK_ON);
        (void)snprintf(t->line2, sizeof t->line2, "%s %us",
                       dial_text(lang, DIAL_B_STAYS),
                       (unsigned)(o->secs % 100u));
        return true;
    case NCORE_LM_EMPTY:
        t->title = dial_text(lang, DIAL_EMPTY);
        t->line1 = dial_text(lang, DIAL_N_BATT_EMPTY);
        (void)snprintf(t->line2, sizeof t->line2, "%s",
                       dial_text(lang, DIAL_N_SWITCHING_OFF));
        return true;
    case NCORE_LM_OFF:
        t->title = dial_text(lang, DIAL_SWOFF_OFF);
        t->line1 = dial_text(lang, DIAL_N_SWITCHING_OFF);
        return true;
    case NCORE_LM_ON_USB:
        t->title = dial_text(lang, DIAL_B_USB);
        t->line1 = dial_text(lang, DIAL_B_UNPLUG);
        (void)snprintf(t->line2, sizeof t->line2, "%s",
                       dial_text(lang, DIAL_B_TO_OFF));
        return true;
    default:
        return false;
    }
}
