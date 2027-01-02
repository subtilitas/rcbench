/**
 * @file
 * @brief The settings the control task goes by (firmware/panel/main/
 *         panel_control_settings.c, the panel's own code): published whole,
 *         taken once a pass, SERVO's target never older than an order.
 *
 * Cases:
 * - every_setting_of_the_set_arrives
 * - the_settings_of_one_edit_arrive_together
 * - a_pass_keeps_the_set_it_took
 * - the_target_for_an_order_is_the_one_last_published
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "control_aim.h"
#include "outputs.h"
#include "panel_control_settings.h"
#include "settings.h"

/* The model at its defaults, its edits told as the panel's observer does. */
static void model(void)
{
    settings_set_observer(control_settings_edited);
    settings_init();
    control_settings_publish();
    control_settings_take();
}

TEST_CASE(every_setting_of_the_set_arrives)
{
    /* Each edit alone: one the observer passes over stays unpublished. */
#define ARRIVES(id, to, field, want)            \
    do {                                        \
        model();                                \
        CHECK(control_settings()->field != (want)); \
        settings_set((id), (to));               \
        control_settings_publish();             \
        control_settings_take();                \
        CHECK_EQ(control_settings()->field, (want)); \
    } while (0)
    model();
    const bool clip = control_settings()->sense_clip;
    const bool stop = control_settings()->hw_stop;
    ARRIVES(SET_HW_STOP, stop ? 0.0f : 1.0f, hw_stop, !stop);
    ARRIVES(SET_LIPO_WATCH, 1.0f, lipo_watch, true);
    ARRIVES(SET_SENSE_CLIP, clip ? 0.0f : 1.0f, sense_clip, !clip);
    ARRIVES(SET_I228_SRC, (float)I228_SRC_SERVO_NODE, i228_node, true);
    ARRIVES(SET_SBUS_CH17, 1.0f, sbus_ch17, true);
    ARRIVES(SET_SBUS_CH18, 1.0f, sbus_ch18, true);
    ARRIVES(SET_SBUS_IN_SCALE, 1.0f, sbus_in, 1u);
    ARRIVES(SET_SBUS_OUT_SCALE, 1.0f, sbus_out, 1u);
    ARRIVES(SET_SBUS_ID, 3.0f, sbus_id, 3u);
    ARRIVES(SET_SERVO_TARGET, 2.0f, servo_target, 2);
    ARRIVES(SET_OUT_RAMP, 200.0f, ramp, 2u * OUT_SPAN);
    ARRIVES(SET_BAL_LIMIT, 0.0f, bal_limit, false);
#undef ARRIVES
}

/* A backup loaded sets one after the other: a pass between two of them goes
 * by none of them. */
TEST_CASE(the_settings_of_one_edit_arrive_together)
{
    model();
    settings_set(SET_SBUS_ID, 5.0f);
    control_settings_take();
    CHECK_EQ(control_settings()->sbus_id, 0u);
    CHECK_EQ(control_servo_target(), 0);
    settings_set(SET_SERVO_TARGET, 3.0f);
    control_settings_take();
    CHECK_EQ(control_settings()->sbus_id, 0u);
    CHECK_EQ(control_settings()->servo_target, 0);
    control_settings_publish();
    control_settings_take();
    CHECK_EQ(control_settings()->sbus_id, 5u);
    CHECK_EQ(control_settings()->servo_target, 3);
}

TEST_CASE(a_pass_keeps_the_set_it_took)
{
    model();
    const bool stop = control_settings()->hw_stop;
    settings_set(SET_HW_STOP, stop ? 0.0f : 1.0f);
    control_settings_publish();
    CHECK_EQ(control_settings()->hw_stop, stop);
    control_settings_take();
    CHECK_EQ(control_settings()->hw_stop, !stop);
}

TEST_CASE(the_target_for_an_order_is_the_one_last_published)
{
    model();
    control_aim(4);
    CHECK_EQ(control_servo_target(), 4);
    CHECK_EQ(control_settings()->servo_target, 0);
    /* A value lent to a run counts, and its end. */
    CHECK(settings_lend(SET_SERVO_TARGET, 2.0f));
    control_settings_publish();
    CHECK_EQ(control_servo_target(), 2);
    settings_lend_end();
    control_settings_publish();
    CHECK_EQ(control_servo_target(), 4);
}

int main(void)
{
    RUN(every_setting_of_the_set_arrives);
    RUN(the_settings_of_one_edit_arrive_together);
    RUN(a_pass_keeps_the_set_it_took);
    RUN(the_target_for_an_order_is_the_one_last_published);
    return test_summary("panel_control_settings");
}
