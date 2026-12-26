/**
 * @file panel_poll.h
 * @brief panel_poll.c: the poll of the IOmcu, the snapshot's publication and
 *        the log's bench rows.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "link_update_host.h"
#include "log_cadence.h"
#include "telemetry_sim.h"

/**
 * @brief Control task, at an ARMED run's start: the run's servo node ports
 *        for its file's node columns (log_node.h), a SERVO run's target
 *        port or a MOTOR run's throttle outputs on the node; the node's
 *        stream at 20 packets a second while they are not 0, and the
 *        windows that came before the run passed.  LOG_RUN_NONE and a
 *        supply run take none.
 * @param kind The run that starts.
 */
void log_node_run_start(log_run_kind_t kind);

/**
 * @brief GPIOs of the throttle's slots, packed in one word.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_ullong s_throttle_pins;

/**
 * @brief Whether a binding was read.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_bool s_throttle_pins_known;

/**
 * @brief The protocol the throttle is bound as (outbind_role_proto()).
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_throttle_proto;

/**
 * @brief The protocol the surface pins are bound as (outbind_role_proto()).
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_uint s_servo_proto;

/**
 * @brief The THROTTLE in force at the IOmcu, for the log's rows.
 *
 * Control task only.
 */
extern bench_throttle_t s_bench_throttle;

/**
 * @brief The OUTPUTS page as the IOmcu holds it; the OUTPUTS screen's write
 *        asks for one straight afterwards.
 */
void read_outputs_binding(void);

/** @brief Tell the screens no reading is to be had: the link is down. */
void post_no_reading(void);

/**
 * @brief One pass of the poll: the bench page while the far end answers, the
 *        identity page while it does not.
 * @param link_up in: whether the link is up; out: whether it is after the
 *        pass
 * @param bench takes the bench sample
 * @param last_poll the bench poll gate's clock
 * @param last_status the status gate's clock
 * @return true when this pass produced a bench sample
 */
bool poll_far_end(bool *link_up, bench_state_t *bench,
                  uint32_t *last_poll, uint32_t *last_status);

/**
 * @brief Step the model, count the run's totals and post the bench log's rows
 *        for this pass.
 * @param link_up whether the link is up
 * @param emitted the command the model follows
 * @param sim the bench model
 * @param bench the sample; totals are written into it
 * @param new_sample in: a sample arrived from the far end; out: this pass
 *        produced one
 */
void advance_model_and_log(bool link_up, float emitted,
                           telemetry_sim_t *sim, bench_state_t *bench,
                           bool *new_sample);

/**
 * @brief Publish the numbers under the snapshot's lock and queue the sample
 *        for the renderer.
 * @param bench the bench sample
 * @param link_up whether the link is up
 * @param new_sample whether the sample is new
 */
void publish_snapshot(const bench_state_t *bench, bool link_up,
                      bool new_sample);

/* The IOmcu's STATUS fault bitmap at its last read, LINK_FAULT_* bits.
 * Control task only. */
uint16_t far_end_faults(void);

/**
 * @brief The bitmap as the band shows it: far_end_faults() with the STOP
 *        latch's grace applied (stop_latch_faults()).  Control task only.
 * @return LINK_FAULT_* bits
 */
uint16_t far_end_faults_shown(void);

/**
 * @brief STATUS read now, outside the poll's 500ms period: after a CLEAR,
 *        so the bitmap the screens see follows it, and after a refusal of
 *        the ARM write (far_end_refused_here()).  Control task only.
 * @return true when STATUS answered; far_end_faults() then holds its
 *         bitmap.
 */
bool far_end_status_now(void);

/**
 * @brief The SERVO screen's pulse and angle for a SERVO run's rows, packed
 *        (log_servo_pack()).
 *
 * Written by the render loop each frame, read by the control task; atomic.
 */
extern atomic_uint s_servo_log;

/**
 * @brief An IOmcu of another protocol major answering the probe.
 *
 * Control task only.
 */
extern link_uph_mismatch_t s_mismatch;
