/**
 * @file
 * @brief The touch controller of the Waveshare ESP32-S3-Touch-LCD-1.85
 *         (CST816): nc_touch_check.h with the board's calls and its glass.
 *
 * SPDX-License-Identifier: MIT
 */
#define TOUCH_START "bus1/3 pull1 add15@400000 FE=1 rm add15@400000 probe15 "
#define TOUCH_BUS   nc_touch_bus("t")
#include "nc_touch_check.h"

TEST_CASE(the_glass_lies_on_the_frame)
{
    CHECK(start());
    /* 360 x 360, unturned. */
    lands(0u, 0u, 0, 0);
    lands(359u, 359u, 359, 359);
    lands(100u, 50u, 100, 50);
    lands(360u, 900u, 359, 359);
}

int main(void)
{
    nc_touch_check_run();
    RUN(the_glass_lies_on_the_frame);
    return test_summary("nc_touch_ws185");
}
