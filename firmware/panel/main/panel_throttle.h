/**
 * @file
 * @brief panel_throttle.c: the throttle asked, the limit while balancing
 *        (rpm_limit.h) and the throttle sent.
 *
 * s_throttle_hundredths and the bank's throttle channel carry what is sent:
 * the IOmcu's control page, a motor on the servo node, the modelled bench
 * and the log all read one of the two.  s_throttle_ask carries what the
 * screen asked.  Both are the control task's.
 *
 * The output is set where a throttle command is carried out and once at the
 * top of each pass, never inside an exchange's wait: the write that is under
 * way records s_throttle_hundredths as the throttle in force once it is
 * acknowledged (control_throttle_written()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rpm_limit.h"

/** @brief No limit and no run.  Control task, before the loop. */
void throttle_limit_init(void);

/**
 * @brief A throttle command: what is asked, and what is sent for it.
 *        Control task only.
 * @param pct   The throttle asked, percent; clamped to 0 to 100.
 * @param whole The limit does not hold it: ESC STICK's positions
 *              (motor_cmd_t.whole).
 */
void throttle_ask(float pct, bool whole);

/**
 * @brief The limit on this pass: the BASELINE run last handed over, the
 *        option and the arm as they are now.  Control task only, once a
 *        pass before anything is sent.
 */
void throttle_limit_service(void);

/**
 * @brief What is sent and the limit in force, for the snapshot; out is 0
 *        while the throttle's outputs are not ARMED.  Control task only.
 * @param out Receives it.
 */
void throttle_limit_view(rpm_limit_out_t *out);

/**
 * @brief The BASELINE run that stands, once a frame
 *        (node_balance_reference()).  Render loop only; the control task
 *        takes it whole, under a spinlock.
 * @param ref The run, seq 0 for none.
 */
void throttle_limit_reference(const rpm_limit_ref_t *ref);
