/**
 * @file stop_latch_rig.h
 * @brief A rig for the reset of the panel's STOP: the policy (arming.h) and
 * the machine (stop_latch.h) together, with an IOmcu of registers behind the
 * machine's reads.  start() gives a fresh panel, pass() one pass of the
 * control task, touch_stop() a STOP, stop_and_hold() a STOP and its hold.
 * Header-only, for the tests of shared/safety/stop_latch.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "arming.h"
#include "heartbeat.h"
#include "link_page_ids.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "stop_latch.h"

/** @brief The settle the panel passes. */
#define SETTLE_MS HEARTBEAT_SETTLE_MS

static arming_t     a;
static stop_latch_t l;

/** @brief The world around the machine: the IOmcu's registers and what the
 *         machine did through its io. */
static struct {
    uint32_t t;             /**< the clock, ms                            */
    uint32_t press_ms;      /**< when the latest STOP was applied         */
    uint32_t press_hidden;  /**< STOPs the count does not show            */
    uint32_t breaks;        /**< contact breaks counted                   */
    uint32_t break_ms;      /**< when the latest was counted              */
    bool     link_up;       /**< the link answers                         */
    bool     local_on;      /**< something on at this end                 */
    bool     supply_page;   /**< the IOmcu serves SUPPLY                  */
    bool     prog_page;     /**< the IOmcu serves PROG_SUPPLY             */
    bool     answers;       /**< the IOmcu answers reads                  */
    uint16_t state;         /**< STATUS LINK_ST_STATE                     */
    uint16_t sp_flags;      /**< SUPPLY LINK_SP_FLAGS                     */
    uint16_t ps_flags;      /**< PROG_SUPPLY LINK_PS_FLAGS                */
    bool     stop_in_read;  /**< the next read lands a STOP               */
    int      reads;         /**< reads made                               */
    int      clears;        /**< CLEARs written                           */
    int      resumes;       /**< heartbeats given back                    */
    bool     beat_at_clear; /**< the heartbeat went at the last CLEAR     */
} w;

/** @brief The inputs as the control task reads them now. */
static void read_in(stop_latch_in_t *in)
{
    in->now_ms      = w.t;
    in->pressed     = arming_pressed_count(&a) - w.press_hidden;
    in->press_ms    = w.press_ms;
    in->breaks      = w.breaks;
    in->break_ms    = w.break_ms;
    in->held        = arming_held(&a);
    in->link_up     = w.link_up;
    in->local_on    = w.local_on;
    in->supply_page = w.supply_page;
    in->prog_page   = w.prog_page;
}

/** @brief An operator's STOP, applied at the clock. */
static void stop_now(void)
{
    arming_stop_pressed(&a);
    w.press_ms = w.t;
}

static bool io_read(void *ctx, uint8_t page, uint8_t reg, uint16_t *out)
{
    (void)ctx;
    ++w.reads;
    if (w.stop_in_read) {
        w.stop_in_read = false;
        stop_now();
    }
    if (!w.answers) {
        return false;
    }
    if (page == LINK_PAGE_STATUS && reg == LINK_ST_STATE) {
        *out = w.state;
    } else if (page == LINK_PAGE_SUPPLY && reg == LINK_SP_FLAGS) {
        *out = w.sp_flags;
    } else if (page == LINK_PAGE_PROG_SUPPLY && reg == LINK_PS_FLAGS) {
        *out = w.ps_flags;
    } else {
        return false;
    }
    return true;
}

static void io_resume(void *ctx)
{
    (void)ctx;
    ++w.resumes;
    arming_stop_release(&a);
}

static void io_clear(void *ctx)
{
    (void)ctx;
    ++w.clears;
    w.beat_at_clear = arming_heartbeat(&a, w.t);
}

static void io_refresh(void *ctx, stop_latch_in_t *in)
{
    (void)ctx;
    read_in(in);
}

static const stop_latch_io_t io = {
    .ctx = NULL, .read = io_read, .resume = io_resume, .clear = io_clear,
    .refresh = io_refresh,
};

/** @brief A fresh panel at @p t, the link up, the IOmcu answering SAFE with
 *         everything off. */
static void start(uint32_t t)
{
    memset(&w, 0, sizeof(w));
    w.t       = t;
    w.link_up = true;
    w.answers = true;
    arming_init(&a, t, SETTLE_MS);
    arming_touch_seen(&a, t);
    stop_latch_in_t in = { 0 };
    read_in(&in);
    stop_latch_init(&l, &in);
}

/** @brief One pass at @p t; @p hold_ms is a completed hold's stamp, or
 *         UINT32_MAX for none. */
static stop_latch_act_t pass_hold(uint32_t t, uint32_t hold_ms)
{
    w.t = t;
    arming_touch_seen(&a, t);
    stop_latch_in_t in = { 0 };
    read_in(&in);
    in.hold_done = hold_ms != UINT32_MAX;
    in.hold_ms   = in.hold_done ? hold_ms : 0u;
    const stop_latch_act_t act = stop_latch_run(&l, &in, &io);
    (void)arming_step(&a, w.t);
    return act;
}

/** @brief One pass at @p t with no hold. */
static stop_latch_act_t pass(uint32_t t)
{
    return pass_hold(t, UINT32_MAX);
}

/** @brief A STOP at @p t, seen by the pass at @p t. */
static void touch_stop(uint32_t t)
{
    w.t = t;
    stop_now();
    (void)pass(t);
}

/** @brief Passes every 5ms from @p t until the machine is in @p s, for at
 *         most 3000ms.  Returns the time of the pass that reached it, or
 *         @p t + 3000 when none did. */
static uint32_t run_to(uint32_t t, stop_latch_state_t s)
{
    const uint32_t end = t + 3000u;
    for (; t != end && stop_latch_state(&l) != s; t += 5u) {
        (void)pass(t);
        if (stop_latch_state(&l) == s) {
            return t;
        }
    }
    return t;
}

/** @brief A STOP at @p t and a hold that completed 2000ms later, taken.
 *         Returns the time of that pass. */
static uint32_t stop_and_hold(uint32_t t)
{
    touch_stop(t);
    (void)pass_hold(t + 2000u, t + 2000u);
    return t + 2000u;
}

/** @brief Passes every 5ms from @p from to @p to, both included. */
static void passes(uint32_t from, uint32_t to)
{
    for (uint32_t t = from; t != to + 5u; t += 5u) {
        (void)pass(t);
    }
}
