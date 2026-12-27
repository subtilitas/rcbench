/**
 * @file
 * @brief The touch controller of the LCDWIKI ES3C28P (FT6336G):
 *         nc_touch_check.h with the board's calls and its glass.
 *
 * SPDX-License-Identifier: MIT
 */
#define TOUCH_START "out18 io18=0 wait10 io18=1 wait300 bus16/15 pull0 add38@400000 probe38 "
#define TOUCH_BUS   nc_touch_bus("t")
#include "nc_touch_check.h"

TEST_CASE(the_glass_lies_on_the_frame)
{
    CHECK(start());
    /* Portrait glass, 240 x 320, on the landscape frame of 320 x 240. */
    lands(0u, 0u, 0, 239);
    lands(239u, 319u, 319, 0);
    lands(0u, 319u, 319, 239);
    lands(100u, 50u, 50, 139);
    lands(400u, 900u, 319, 0);
}

int main(void)
{
    nc_touch_check_run();
    RUN(the_glass_lies_on_the_frame);
    return test_summary("nc_touch_es3c28p");
}
