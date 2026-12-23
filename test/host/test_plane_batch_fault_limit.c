/**
 * @file test_plane_batch_fault_limit.c
 * @brief The faults of plane_batch_fault_rig.h in CENTER's row and in LIMIT
 *        RUN's phases.
 *
 * The failures this is about: an output that stays on after a STOP or an
 * error, a batch that goes on by itself, and a GO on a servo that stands
 * where the fault left it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_fault_rig.h"

TEST_CASE(a_fault_while_the_row_is_centered_switches_all_off)
{
    every_phase(PLANE_RUN_LIMIT_RUN, true);
}

TEST_CASE(a_fault_in_limit_run_switches_all_off)
{
    every_phase(PLANE_RUN_LIMIT_RUN, false);
}

int main(void)
{
    RUN(a_fault_while_the_row_is_centered_switches_all_off);
    RUN(a_fault_in_limit_run_switches_all_off);
    return test_summary("plane_batch_fault_limit");
}
