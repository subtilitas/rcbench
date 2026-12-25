/**
 * @file test_servo_limit_hitec_stop.c
 * @brief The panel's STOP at any moment of a limit run's sessions with a
 *        Hitec servo (hitec_limit_panel_rig.h).
 *
 * The failures this is about: a port the programmer holds after the STOP is
 * lifted, a supply on, a start refused after it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "hitec_limit_panel_rig.h"

/* The panel's STOP in the first two sessions of a run that programs, on a
 * 200ms grid, and its reset 3s later: the port is given back. */
TEST_CASE(a_stop_in_a_hitec_session_gives_the_port_back)
{
    hl_fresh(false);
    hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
    hl_hold_start();
    hl_ms(1u);
    for (uint32_t at = 0u; at < 16000u; at += 200u) {
        if (!branch()) {
            hl_ms(200u);
            continue;
        }
        CHECK(servo_screen_limit_running());
        press_stop();
        servo_screen_cancel_arm();
        hlp.armed = false;
        servo_screen_set_armed(false);
        hl_ms(3000u);
        CHECK(!servo_screen_limit_running());
        g_stopped = false;          /* STOP held 2s: the latch reset */
        g_safe = true;
        hl_ms(10000u);
        if (hitec_prog_state(model()) != HITEC_PROG_PWM || hlp.pd_out) {
            T_FAIL("stopped at %ums: programmer %d, supply %d", (unsigned)at,
                   (int)hitec_prog_state(model()), hlp.pd_out);
        }
        hl_fresh(false);                /* and the next one starts */
        hl_settings(SERVO_LIMRUN_FAM_HITEC_D, true);
        hl_hold_start();
        hl_ms(1u);
        CHECK(servo_screen_limit_running());
        branch_end();
    }
}

int main(void)
{
    RUN(a_stop_in_a_hitec_session_gives_the_port_back);
    return test_summary("servo_limit_hitec_stop");
}
