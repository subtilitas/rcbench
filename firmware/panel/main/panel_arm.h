/**
 * @file panel_arm.h
 * @brief panel_arm.c: arming, the arm watch, the commands' drain and the
 *        bench's totals.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "telemetry_sim.h"

/**
 * @brief Whether a disarm is pending for the arm in force (any screen's, or
 *        the RECEIVER's cancellation of the arm it owns): what the
 *        heartbeat's inhibit and service_disarm() both read.
 * @return true while one is pending.
 */
bool panel_disarm_pending(void);

/**
 * @brief The number of the last binding a full s_cmd_q dropped, 0 for none.
 *
 * Written by the render loop, read by the control task
 * (outputs_lost_service()); atomic.
 */
extern atomic_uint s_outputs_lost;

/**
 * @brief Set up the bench's own state before the control loop; ends by
 *        setting s_pump_live.
 * @param sim the bench model
 * @param bench the bench sample
 */
void control_setup(telemetry_sim_t *sim, bench_state_t *bench);

/** @brief The bench's totals.  Control task only. */
extern bench_totals_t s_totals;

/** @brief When the totals last counted, now_ms().  Control task only. */
extern uint32_t s_totals_ms;

/**
 * @brief The run's totals of the supply's readings since the arm (log_rail_t,
 *        panel_poll.c).
 *
 * Control task only.
 */
extern bench_totals_t s_rail_totals;

/**
 * @brief A touch loss before the render side has seen an arm: arming_stop()
 *        and ALERT_TOUCH_LOST_ARMING.  Control task only; called inside
 *        every exchange's wait and once a pass.
 */
void arm_watch_look(void);

/**
 * @brief Look at the touch stream for an arm being handed over, once a pass
 *        after the snapshot, and end the watch on a bench that is not armed.
 */
void arm_watch_service(void);

/* The latched stop, and the act the arming policy asks for. */
void service_arming(bool link_up);

/**
 * @brief Disarm the bench, and tell the far end while there is a link.
 * @param link_up whether the link to the IOmcu answers
 * @return true when a disarm was applied
 */
bool disarm_here(bool link_up);

/** @brief A drive the drain refused as its target moved, once: the SERVO
 *         screen shows none then.  Render loop.
 *  @return true once for each refusal */
bool drive_moved_take(void);

/**
 * @brief What the screens asked for, in the order they asked it.
 * @param link_up whether the link to the IOmcu answers
 * @param bench the bench sample
 */
void drain_commands(bool link_up, bench_state_t *bench);

/**
 * @brief Count the ARMs drain_commands() dealt with in this pass as taken;
 *        control task, after publish_snapshot().
 */
void arms_taken_publish(void);
