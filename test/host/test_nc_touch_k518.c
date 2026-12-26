/*
 * The touch controller of the Guition JC3636K518C (CST816S): nc_touch_check.h
 * with the board's calls.
 *
 * The failure this is about: a part that resets itself 5s or 10s into a
 * touch, so the switch-off's warning and the forget never come.
 *
 * SPDX-License-Identifier: MIT
 */
#define TOUCH_START "out10 io10=0 wait10 io10=1 wait50 " \
                    "add15@400000 FE=1 FB=0 FC=0 rm add15@400000 probe15 "
#define TOUCH_BUS   &g_bus
#include "nc_touch_check.h"

int main(void)
{
    nc_touch_check_run();
    return test_summary("nc_touch_k518");
}
