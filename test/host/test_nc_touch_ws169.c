/**
 * @file
 * @brief The touch controller of the Waveshare ESP32-S3-Touch-LCD-1.69
 *         (CST816): nc_touch_check.h with the board's calls and its glass.
 *
 * SPDX-License-Identifier: MIT
 */
#define TOUCH_START "out13 io13=0 wait10 io13=1 wait50 add15@400000 FE=1 rm add15@400000 probe15 "
#define TOUCH_BUS   &g_bus
#include "nc_touch_check.h"

TEST_CASE(the_glass_lies_on_the_frame)
{
    CHECK(start());
    /* Portrait glass, 240 x 280, on the landscape frame of 280 x 240. */
    lands(0u, 0u, 0, 239);
    lands(239u, 279u, 279, 0);
    lands(0u, 279u, 279, 239);
    lands(100u, 50u, 50, 139);
    lands(400u, 900u, 279, 0);
}

int main(void)
{
    nc_touch_check_run();
    RUN(the_glass_lies_on_the_frame);
    return test_summary("nc_touch_ws169");
}
