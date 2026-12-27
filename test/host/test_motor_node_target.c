/**
 * @file
 * @brief MOTOR & ESC's TARGET with motors on the servo node (motor_workbench.c,
 *         motor_screen.c): the node's throttle outputs named as `NODE S3`
 *         (`MODUL S3`), several with `+N`, both boards in the warning colour,
 *         and the bench's own names back once the node's outputs go.
 *
 * The failures this is about: a TARGET that says NO MOTOR PIN while the
 * node drives a motor (and ARM locked for it), or one that names the
 * node's outputs as the bench's GPIOs; two boards shown as a plain target.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "motor_screen.h"
#include "node_motor.h"
#include "settings.h"
#include "ui_text.h"

#include <string.h>

/** @brief S3 and S5. @{ */
#define S3 0x0004u
#define S5 0x0010u
/** @} */

/** @brief The TARGET value in @p cells; its warning in @p warn. */
static const char *target(unsigned cells, bool *warn)
{
    static char out[64];
    *warn = motor_throttle_target(out, sizeof out, 0u, 0x1u, true, cells);
    return out;
}

TEST_CASE(target_names_the_node_s_outputs_and_warns_on_two_boards)
{
    settings_init();
    ui_text_set_language(UI_LANG_EN);
    bool warn = false;
    /* The bench's GPIO 0 alone: as ever. */
    motor_screen_set_node(0u, NMOT_LOCAL);
    CHECK_STR_EQ(target(25u, &warn), "GPIO 0");
    CHECK(!warn);
    /* The node's S3 alone. */
    motor_screen_set_node(S3, NMOT_NODE);
    CHECK_EQ(motor_node_mask(), S3);
    char out[64];
    CHECK(!motor_throttle_target(out, sizeof out, 0u, 0u, true, 25u));
    CHECK_STR_EQ(out, "NODE S3");
    /* Two, and the room for one: `+N`. */
    motor_screen_set_node((uint16_t)(S3 | S5), NMOT_NODE);
    CHECK(!motor_throttle_target(out, sizeof out, 0u, 0u, true, 25u));
    CHECK_STR_EQ(out, "NODE S3 NODE S5");
    CHECK(!motor_throttle_target(out, sizeof out, 0u, 0u, true, 10u));
    CHECK_STR_EQ(out, "NODE S3 +1");
    /* Both boards: the warning colour. */
    motor_screen_set_node(S3, NMOT_BOTH);
    CHECK_STR_EQ(target(25u, &warn), "GPIO 0 NODE S3");
    CHECK(warn);
    /* The bench's binding not read: the node's outputs still named. */
    (void)motor_throttle_target(out, sizeof out, 0u, 0u, false, 25u);
    CHECK_STR_EQ(out, "NODE S3");
    /* German. */
    ui_text_set_language(UI_LANG_DE);
    motor_screen_set_node(S3, NMOT_NODE);
    CHECK(!motor_throttle_target(out, sizeof out, 0u, 0u, true, 25u));
    CHECK_STR_EQ(out, "MODUL S3");
    ui_text_set_language(UI_LANG_EN);
    /* The node's outputs gone: NO MOTOR PIN again. */
    motor_screen_set_node(0u, NMOT_NONE);
    CHECK_EQ(motor_node_mask(), 0u);
    CHECK(motor_throttle_target(out, sizeof out, 0u, 0u, true, 25u));
    CHECK_STR_EQ(out, TR(MO_TGT_NONE));
}

int main(void)
{
    RUN(target_names_the_node_s_outputs_and_warns_on_two_boards);
    return test_summary("motor_node_target");
}
