/**
 * @file test_plane_batch_fault_rauto.c
 * @brief The faults of plane_batch_fault_rig.h in RUDDER AUTO's phases.
 *
 * The failures this is about: an output that stays on after a STOP or an
 * error, a batch that goes on by itself, and a GO on a servo that stands
 * where the fault left it.
 *
 * Three tests take every third fault each: argument 1 is the share, 0 to 2.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_fault_rig.h"

#include <stdlib.h>

TEST_CASE(a_fault_in_rudder_auto_switches_all_off)
{
    every_phase(PLANE_RUN_RUDDER_AUTO, false);
}

int main(int argc, char **argv)
{
    s_parts = 3;
    s_part = argc > 1 ? (int)(strtoul(argv[1], NULL, 10) % 3u) : 0;
    RUN(a_fault_in_rudder_auto_switches_all_off);
    return test_summary("plane_batch_fault_rauto");
}
