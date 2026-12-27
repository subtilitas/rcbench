/**
 * @file
 * @brief The target a SERVO command carries (servo_cmd_t.at): the one of its
 *         press, and for an ARM that of its hold's beginning, on the whole
 *         SERVO screen.
 *
 * That no command of a run whose target nobody changes is refused is held by
 * every suite on this rig (order_stamp.h).
 *
 *
 * Cases:
 * - an_arm_carries_the_target_its_hold_began_on
 * - an_arm_after_a_move_carries_the_new_target
 * - a_tap_carries_the_target_it_was_tapped_on
 * - a_run_ended_leaves_no_target_behind
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"

#include "srvn_screen.h"
#include "wireless_srv.h"

void reissue(void);
void post(servo_cmd_kind_t kind, uint16_t us);

/** @brief The bench SAFE on @p fn, its target the standard outputs. */
static void setup(servo_fn_t fn)
{
    order_moves = false;
    settings_set(SET_SERVO_TARGET, 0.0f);
    ra_setup(true, true);
    ra.armed = false;
    servo_screen_set_armed(false);
    g_rig.sup_on = true;
    ra_pd_reading(true);
    go(fn);
    ra_ms(100u);
    memset(&order_last, 0, sizeof order_last);
}

/** @brief The command that waits, taken off the screen. */
static servo_cmd_t waiting(void)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    CHECK(servo_screen_take(&c));
    return c;
}

/** @brief The last command's target is not SERVO's any more. */
static bool last_moved(void)
{
    const order_target_t now = servo_order_now(0u);
    return order_target_moved(&order_last.at, &now);
}

/* A settings backup loaded in the frame the hold completes: the ARM is the
 * old target's, and the judge refuses it. */
TEST_CASE(an_arm_carries_the_target_its_hold_began_on)
{
    setup(SERVO_FN_LIVE);
    order_moves = true;
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_DOWN, 1);
    ra_ms(1900u);
    CHECK(order_last.kind != SERVO_CMD_ARM);
    settings_set(SET_SERVO_TARGET, 2.0f);
    ra_ms(400u);
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_UP, 1);
    ra_ms(1000u);
    CHECK_EQ(order_last.kind, SERVO_CMD_ARM);
    CHECK(last_moved());
    CHECK_EQ(order_last.at.port, 0u);
}

TEST_CASE(an_arm_after_a_move_carries_the_new_target)
{
    setup(SERVO_FN_LIVE);
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_DOWN, 1);
    ra_ms(500u);
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_UP, 1);     /* let go early */
    ra_ms(100u);
    settings_set(SET_SERVO_TARGET, 1.0f);
    post(SERVO_CMD_ARM, 0u);
    CHECK_EQ(waiting().at.port, 1u);
    settings_set(SET_SERVO_TARGET, 0.0f);
}

TEST_CASE(a_tap_carries_the_target_it_was_tapped_on)
{
    setup(SERVO_FN_LIVE);
    post(SERVO_CMD_CENTER, 1500u);
    settings_set(SET_SERVO_TARGET, 3.0f);
    const order_target_t at = waiting().at;
    CHECK_EQ(at.port, 0u);
    CHECK_EQ(at.node, 0u);
    post(SERVO_CMD_CENTER, 1500u);
    CHECK_EQ(waiting().at.port, 3u);
    settings_set(SET_SERVO_TARGET, 0.0f);
}

TEST_CASE(a_run_ended_leaves_no_target_behind)
{
    ra_setup(true, true);
    order_moves = false;
    ra_hold_start();
    CHECK(servo_screen_rauto_running());
    ra_run_out();
    CHECK(!servo_screen_rauto_running());
    ra_ms(100u);
    settings_set(SET_SERVO_TARGET, 4.0f);
    CHECK_EQ(svs_order_at().port, 4u);
    settings_set(SET_SERVO_TARGET, 0.0f);
}

/* The board of a node's port and the pin of a programming port go with the
 * press where they are known. */
TEST_CASE(a_tap_carries_the_board_and_the_pin_that_are_known)
{
    static srv_view_t v;
    setup(SERVO_FN_LIVE);
    settings_set(SET_SERVO_TARGET, 7.0f);           /* S3 */
    memset(&v, 0, sizeof v);
    v.fresh = true;
    v.f.board = 4u;
    wireless_pane_set_srv(&v);
    CHECK_EQ(svs_order_at().node, 3u);
    CHECK_EQ(svs_order_at().board, 4u);
    CHECK_EQ(svs_order_at().pin, ORDER_PIN_UNKNOWN);
    v.fresh = false;                                /* an old frame */
    wireless_pane_set_srv(&v);
    CHECK_EQ(svs_order_at().board, 0u);

    kst_prog_feed_t *const f = &kst_panel_model()->f;
    const kst_prog_feed_t was = *f;
    settings_set(SET_SERVO_TARGET, 2.0f);
    f->node = 0u;
    f->port_pin_known = 0x02u;
    f->port_pin[1] = 13u;
    CHECK_EQ(svs_order_at().port, 2u);
    CHECK_EQ(svs_order_at().pin, 13u);
    CHECK_EQ(svs_order_at().board, 0u);
    f->port_pin_known = 0x01u;                      /* PORT 2's is not */
    CHECK_EQ(svs_order_at().pin, ORDER_PIN_UNKNOWN);
    f->port_pin_known = 0x02u;
    f->node = 3u;                                   /* the node's pins */
    CHECK_EQ(svs_order_at().pin, ORDER_PIN_UNKNOWN);
    *f = was;
    settings_set(SET_SERVO_TARGET, 0.0f);
}

/* A drive refused: the screen drives nothing, so a change of profile says
 * nothing again. */
TEST_CASE(a_refused_drive_is_not_said_again)
{
    servo_cmd_t c;
    setup(SERVO_FN_LIVE);
    ra.armed = true;
    servo_screen_set_armed(true);
    while (servo_screen_take(&c)) { }
    post(SERVO_CMD_POSITION, 1700u);
    CHECK(servo_screen_take(&c));
    reissue();
    CHECK(servo_screen_take(&c));                   /* it is driving */
    servo_screen_drive_refused();
    reissue();
    CHECK(!servo_screen_take(&c) || !servo_cmd_targets(&c));
}

int main(void)
{
    RUN(an_arm_carries_the_target_its_hold_began_on);
    RUN(an_arm_after_a_move_carries_the_new_target);
    RUN(a_tap_carries_the_target_it_was_tapped_on);
    RUN(a_run_ended_leaves_no_target_behind);
    RUN(a_tap_carries_the_board_and_the_pin_that_are_known);
    RUN(a_refused_drive_is_not_said_again);
    return test_summary("servo_order_at");
}
