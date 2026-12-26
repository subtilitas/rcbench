/**
 * @file run_span.h
 * @brief Whether a run works off a hold, on any screen.
 *
 * A run asks its ONs and ARMs seconds after the hold that began it.  They go
 * back to that hold: the panel stamps a command with the count of errors
 * from before its hold ended, and holds that count still from a run's hold
 * to its end (flush_screen_commands()).  An error in between refuses every
 * later ON and ARM of the run.  A run that asks an ON or an ARM of its own
 * belongs on this list.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Whether one is under way: SERVO's start steps, automatic test,
 *        LIMIT RUN and RUDDER AUTO (servo_screen_start_under_way()), SERVO
 *        NODE > TEST past PREP (srvn_screen_test_watched()), a batch over
 *        its ports (plane_screen_batch_driven()), an ESC STICK run
 *        (esc_stick_panel_run_on()), SERVO NODE's READ ALL 9
 *        (srvn_screen_read_all_on()).
 * @return true from the hold to the run's end.
 */
bool run_span_on(void);

#ifdef __cplusplus
}
#endif
