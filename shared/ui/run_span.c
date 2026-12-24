/**
 * @file
 * @brief Whether a run works off a hold, on any screen.  See run_span.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "run_span.h"

#include "esc_stick_panel.h"
#include "plane_screen.h"
#include "servo_screen.h"
#include "srvn_screen.h"

bool run_span_on(void)
{
    return servo_screen_start_under_way() || srvn_screen_test_watched()
           || plane_screen_batch_driven() || esc_stick_panel_run_on()
           || srvn_screen_read_all_on();
}
