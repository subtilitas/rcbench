/**
 * @file
 * @brief The browser simulator's bench: the part of the panel's control task
 *        (firmware/panel/main/panel_control.c) that a panel without an IOmcu
 *        runs, on one thread.
 *
 * The arming policy (arming.c), the output bank (outputs.c), the STOP latch's
 * reset (stop_latch.c), the SERVO screen's link (servo_link.c) and the
 * bench model (telemetry_sim.c) are the panel's own modules.  The link is
 * down for good: no IOmcu answers, so every exchange is unanswered and the
 * bench numbers are the model's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "cmd_judge.h"
#include "servo_cmd.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The control task's period, ms, as CONTROL_PERIOD_MS on the panel. */
#define SIM_CONTROL_PERIOD_MS 5u

/** @brief What the render side reads of the bench once a frame, as the
 *         panel's snapshot (panel_snap.h) carries it. */
typedef struct {
    bool     armed;        /**< the output bank is armed               */
    uint8_t  armed_roles;  /**< its OUT_ROLE_BIT() roles while armed   */
    bool     arm_wanted;   /**< an arm waits for its settle            */
    bool     held;         /**< an operator's STOP stands              */
    uint32_t stops;        /**< arming_stop_count()                    */
    uint32_t pressed;      /**< arming_pressed_count()                 */
    uint32_t resets;       /**< STOP resets completed                  */
    uint32_t errors;       /**< errors found (s_errors_found)          */
    uint32_t lets_go;      /**< disarms and releases asked (s_lets_go) */
    uint32_t arm_refused;  /**< arming_refused_ask()                   */
    uint32_t run_seconds;  /**< arming_run_seconds()                   */
    bench_state_t bench;   /**< the model's last sample                */
} sim_snap_t;

/**
 * @brief Start the bench SAFE with nothing on, as control_setup() does.
 * @param now_ms the clock, ms
 */
void sim_bench_init(uint32_t now_ms);

/**
 * @brief One pass of the control task at @p now_ms: the stop backstop, the
 *        let-go every stop owes, the STOP's reset, the arm or the disarm,
 *        the output bank and the model.
 * @param now_ms the clock, ms
 */
void sim_bench_pass(uint32_t now_ms);

/**
 * @brief A DOWN on STOP, applied at the press as control_pump() applies it.
 * @return true when a STOP already stood: the press is the reset's hold too
 */
bool sim_bench_stop_press(void);

/**
 * @brief The router latched a STOP (ui_router_take_stop()): applied unless
 *        the press was applied at its DOWN already.
 */
void sim_bench_stop_request(void);

/**
 * @brief A press applied at its DOWN will not reach the router, its event
 *        dropped: the router's next STOP is another one and counts
 *        (touch_stream_broke(), panel_render.c).
 */
void sim_bench_stop_dropped(void);

/** @brief The STOP's 2s hold completed (stop_hold_take_reset()). */
void sim_bench_reset_request(void);

/**
 * @brief A command of the SERVO screen, queued for the next pass as
 *        send_cmd() (panel_render.c) queues it: a DISARM, a RELEASE and a
 *        HOLD act through their flags at once.
 * @param sv    the command
 * @param asked the bench as the frame that posted it read it: the counts
 *              the command is held against
 */
void sim_bench_servo(const servo_cmd_t *sv, const sim_snap_t *asked);

/**
 * @brief The bench as the render side reads it.
 * @param out takes it
 */
void sim_bench_snap(sim_snap_t *out);

/**
 * @brief The alert the bench raised since the last call, as control_alert()
 *        raises one; NULL for none.
 * @param stop_kept takes whether the alert goes with the STOP that stands
 *        (control_alert_keep()): the band takes it back at the reset
 * @return the text, or NULL
 */
const char *sim_bench_take_alert(bool *stop_kept);

/**
 * @brief Whether an operator's STOP stands or its reset is under way, as
 *        stop_reset_service() (panel_stop.c) asks before it takes the
 *        STOP's alert back.
 * @return true then
 */
bool sim_bench_stop_stands(void);

/**
 * @brief The counts an ON of the supply is held against, now.
 * @param out takes them
 */
void sim_bench_on_counts(cmd_on_counts_t *out);

#ifdef __cplusplus
}
#endif
