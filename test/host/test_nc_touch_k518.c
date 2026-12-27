/**
 * @file
 * @brief The touch controller of the Guition JC3636K518C (CST816S):
 *         nc_touch_check.h with the board's calls.
 *
 * The failure this is about: a part that resets itself 5s or 10s into a
 * touch, so the switch-off's warning and the forget never come; and a part
 * that is reset without its settings, or added to the bus a second time.
 *
 * SPDX-License-Identifier: MIT
 */
#define TOUCH_START "out10 io10=0 wait10 io10=1 wait50 " \
                    "add15@400000 FE=1 FB=0 FC=0 rm add15@400000 probe15 "
#define TOUCH_BUS   &g_bus
#include "nc_touch_check.h"

TEST_CASE(a_reset_part_gets_its_settings_again)
{
    CHECK(start());
    g_log[0] = '\0';
    CHECK(nc_touch_again(&g_bus, "t"));
    CHECK_STR_EQ(g_log, "out10 io10=0 wait10 io10=1 wait50 "
                        "FE=1 FB=0 FC=0 ");
    g_write_err = -1;
    CHECK(!nc_touch_again(&g_bus, "t"));
    g_write_err = ESP_OK;
    /* One the bus refused at the start is started. */
    g_add_err = -1;
    CHECK(!start());
    CHECK(!nc_touch_again(&g_bus, "t"));
    g_add_err = ESP_OK;
    g_log[0] = '\0';
    CHECK(nc_touch_again(&g_bus, "t"));
    CHECK_STR_EQ(g_log, TOUCH_START);
}

int main(void)
{
    nc_touch_check_run();
    RUN(a_reset_part_gets_its_settings_again);
    return test_summary("nc_touch_k518");
}
