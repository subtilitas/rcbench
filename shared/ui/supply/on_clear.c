/**
 * @file
 * @brief FAILSAFE CLEAR ahead of a supply's own ON.  See on_clear.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "on_clear.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "link_msg.h"
#include "link_pages_status.h"
#include "prog5v_box.h"
#include "prog_registry.h"
#include "servo_start_seq.h"
#include "settings.h"
#include "start_clear.h"
#include "supply_refusal.h"
#include "supply_screen.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief The two waits; UI task only. */
typedef struct {
    servo_seq_t seq[ON_CLEAR_COUNT]; /**< a supply's steps              */
    uint32_t    stops;   /**< supply_screen_stops() as the wait began   */
    float       now_ms;  /**< the frames' clock, ms, from the ask       */
    bool        begun;   /**< the ask was made in this frame            */
    bool        owed;    /**< a CLEAR to write                          */
} on_clear_state_t;

/** @brief The state of the waits. */
static on_clear_state_t g;

void on_clear_reset(void)
{
    memset(&g, 0, sizeof(g));
}

/**
 * @brief Whether supply @p k's screen still holds its ON.
 * @param k the supply
 * @return true while it does
 */
static bool screen_waits(on_clear_supply_t k)
{
    return k == ON_CLEAR_PD ? supply_screen_on_waits()
                            : prog5v_box_on_waits();
}

/**
 * @brief Supply @p k's ON goes, and with it a CLEAR asked and not yet
 *        written: nobody is asked for either any more.
 * @param k the supply
 */
static void drop_on(on_clear_supply_t k)
{
    g.owed = false;
    start_clear_withdraw();
    if (k == ON_CLEAR_PD) {
        supply_screen_on_drop();
    } else {
        prog5v_box_on_drop();
    }
}

bool on_clear_waits(on_clear_supply_t k)
{
    return k < ON_CLEAR_COUNT && servo_seq_busy(&g.seq[k]);
}

/**
 * @brief Whether the bench lets a CLEAR be asked: the link up, SAFE, no
 *        fault but the failsafe, and no port held, whose session goes on
 *        where the failsafe cut it.
 * @param st The bench as the band has it.
 * @return true when the bench lets a CLEAR be asked.
 */
static bool bench_ok(const ui_bench_status_t *st)
{
    return st->link_up && !st->armed
           && (st->faults & (uint16_t)~(unsigned)LINK_FAULT_LINK_SILENT) == 0u
           && st->prog_port == 0u && !prog_reg_servo_holds();
}

/**
 * @brief Say why supply @p k stays off.
 * @param k   The supply.
 * @param why Why the steps ended; SERVO_SEQ_WHY_FAILSAFE names their time.
 */
static void say(on_clear_supply_t k, servo_seq_why_t why)
{
    const ui_bench_status_t *st = ui_router_status();
    const uint16_t faults =
        (uint16_t)(st->faults | (unsigned)LINK_FAULT_LINK_SILENT);

    if ((st->faults & (uint16_t)LINK_FAULT_HEARTBEAT) == 0u
        && (why == SERVO_SEQ_WHY_FAILSAFE || !st->link_up)) {
        char cause[60];
        char line[128];

        if (st->link_up) {
            (void)snprintf(cause, sizeof(cause), TR(SQ_STILL_LATCHED),
                           (unsigned)SERVO_SEQ_CLEAR_MS);
        } else {
            (void)snprintf(cause, sizeof(cause), "%s", TR(RXP_WHY_LINK));
        }
        (void)snprintf(line, sizeof(line), TR(SQ_FAILED), TR(SQ_CLEAR),
                       cause);
        ui_router_set_alert(line);
        return;
    }
    ui_router_set_alert(
        k == ON_CLEAR_PD
            ? supply_refusal_pd(supply_link_refused_by(faults),
                                settings_get_bool(SET_HW_STOP))
            : supply_refusal_p5((int)LINK_NACK_NOT_ARMED, faults));
}

/**
 * @brief One step of supply @p k's wait, and what it asks done.
 * @param k The supply.
 */
static void step(on_clear_supply_t k)
{
    const ui_bench_status_t *st = ui_router_status();
    const servo_seq_in_t in = {
        .refused  = !bench_ok(st),
        .latched  = (st->faults & (uint16_t)LINK_FAULT_LINK_SILENT) != 0u,
        .line_out = (st->faults & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u,
    };
    servo_seq_do_t d;

    servo_seq_step(&g.seq[k], (uint32_t)g.now_ms, &in, &d);
    if (d.clear) {
        g.owed = true;
    }
    if (d.all_off) {
        drop_on(k);
        say(k, servo_seq_why(&g.seq[k]));
    }
}

void on_clear_ask(on_clear_supply_t k)
{
    const ui_bench_status_t *st = ui_router_status();

    if (k >= ON_CLEAR_COUNT || st->stop_latched
        || (st->faults & (uint16_t)LINK_FAULT_LINK_SILENT) == 0u) {
        return;
    }
    const servo_seq_need_t need = { .prog_5v = k == ON_CLEAR_P5,
                                    .pd_mini = k == ON_CLEAR_PD,
                                    .clear = true, .on_only = true };
    if (!on_clear_waits(ON_CLEAR_PD) && !on_clear_waits(ON_CLEAR_P5)) {
        g.now_ms = 0.0f;
        g.stops  = supply_screen_stops();
    }
    if (servo_seq_begin(&g.seq[k], &need, (uint32_t)g.now_ms)) {
        g.begun = true;
        step(k);
    }
}

void on_clear_tick(float dt_s)
{
    /* The frame an ask is made in lay before it. */
    if (g.begun) {
        g.begun = false;
    } else if (dt_s > 0.0f) {
        g.now_ms += dt_s * 1000.0f;
    }
    for (int i = 0; i < (int)ON_CLEAR_COUNT; ++i) {
        const on_clear_supply_t k = (on_clear_supply_t)i;
        servo_seq_do_t d;

        if (!on_clear_waits(k)) {
            continue;
        }
        if (!screen_waits(k) || ui_router_status()->stop_latched
            || supply_screen_stops() != g.stops) {
            servo_seq_abort(&g.seq[k], SERVO_SEQ_WHY_STOP, &d);
            drop_on(k);
            continue;
        }
        step(k);
    }
}

bool on_clear_take(void)
{
    const bool owed = g.owed;

    g.owed = false;
    return owed;
}
