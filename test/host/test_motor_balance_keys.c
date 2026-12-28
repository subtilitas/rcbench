/**
 * @file
 * @brief MOTOR & ESC > BALANCE's blade count, rotor and step line on the
 *        screen (motor_balance.h): one count and one rotor with BALANCE,
 *        the band's word when a change clears runs, the keypad SAFE only
 *        and over the body, the next key in the OK colour.
 *
 * Cases:
 * - the_new_keys_sit_in_the_pane_apart
 * - minus_and_plus_set_balances_count_on_the_press
 * - the_rotor_keys_set_balances_rotor
 * - a_change_with_runs_taken_says_they_clear
 * - a_tap_on_the_count_opens_its_keypad_while_safe
 * - the_counts_keypad_leaves_no_guide
 * - armed_the_count_opens_no_keypad_and_says_why
 * - the_keypad_closes_on_cancel_back_and_arm
 * - the_next_key_is_drawn_in_the_ok_colour
 * - three_runs_need_two_blades
 * - an_arm_from_elsewhere_leaves_disarm_free_in_its_frame
 * - balance_node_is_grey_while_armed
 *
 * SPDX-License-Identifier: MIT
 */

#include "motor_rig.h"

#include "balance_screen.h"
#include "instruments_spots.h"
#include "motor_balance.h"
#include "node_balance.h"
#include "ui_widgets.h"
#include "../../shared/ui/motor/motor_balance_test.h"
#include "../../shared/ui/motor/motor_screen_test.h"

/** @brief BALANCE's pane, in screen coordinates. */
static const gfx_rect_t k_area = { MO_BAL_X, MO_BAL_Y, MO_BAL_W, MO_BAL_H };

/** @brief A steady report: valid, the index seen, quality 94%. */
static rcnode_bal_report_t rep(void)
{
    rcnode_bal_report_t r;
    memset(&r, 0, sizeof r);
    r.hdr.type = RCNODE_T_BAL_REPORT;
    r.flags = RCNODE_BF_VALID | RCNODE_BF_INDEX_SEEN | RCNODE_BF_DC_OK
              | RCNODE_BF_QUALITY;
    r.quality = 94u;
    r.rpm = 8000u;
    r.mag_1x = 420u;
    r.phase_1x = 2650u;
    return r;
}

/** @brief The centre of key @p k. @param x @param y Receive it. */
static void key_mid(int k, int *x, int *y)
{
    const gfx_rect_t r = mbal_key_rect(k, k_area);
    CHECK(r.w > 0);
    *x = r.x + r.w / 2;
    *y = r.y + r.h / 2;
}

/** @brief A tap on key @p k of the pane. */
static void tap_key(int k)
{
    int x, y;
    key_mid(k, &x, &y);
    tap(x, y);
}

/** @brief The bench screen fresh, no node, BALANCE shown, 2 blades, a
 *         propeller. */
static void fresh_tab(void)
{
    settings_reset_all();
    node_balance_reset();
    (void)balance_screen_set_blades(2);
    (void)balance_screen_set_rotor(ROTOR_PROP);
    fresh();
    tap(MO_BAL_TAB_X, MO_PANE_Y);
    ui_router_set_alert(NULL);
}

/** @brief A tap on keypad key @p key. */
static void kp_tap(ui_key_t key)
{
    const gfx_rect_t r = ui_keypad_key_rect(mbal_keypad(), key);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

TEST_CASE(the_new_keys_sit_in_the_pane_apart)
{
    fresh_tab();
    for (int a = 0; a < MBAL_KEY_COUNT; ++a) {
        const gfx_rect_t ra = mbal_key_rect(a, k_area);
        if (ra.w == 0) {
            continue;
        }
        CHECK(ra.h >= UI_TAP_MIN);
        CHECK(ra.w >= UI_TAP_MIN);
        CHECK(ra.x >= k_area.x && ra.x + ra.w <= k_area.x + k_area.w);
        CHECK(ra.y >= k_area.y + 40 && ra.y + ra.h <= k_area.y + k_area.h);
        for (int b = a + 1; b < MBAL_KEY_COUNT; ++b) {
            const gfx_rect_t rb = mbal_key_rect(b, k_area);
            if (rb.w == 0) {
                continue;
            }
            const bool apart = ra.x + ra.w <= rb.x || rb.x + rb.w <= ra.x
                               || ra.y + ra.h <= rb.y || rb.y + rb.h <= ra.y;
            if (!apart) {
                T_FAIL("keys %d and %d overlap", a, b);
            }
        }
    }
}

TEST_CASE(minus_and_plus_set_balances_count_on_the_press)
{
    fresh_tab();
    int x, y;
    key_mid(MBAL_KEY_BL_UP, &x, &y);
    ev(x, y, TOUCH_EVENT_DOWN, 1);
    CHECK_EQ(balance_screen_blades(), 3);       /* on the press */
    ev(x, y, TOUCH_EVENT_UP, 1);
    CHECK_EQ(balance_screen_blades(), 3);
    for (int i = 0; i < 12; ++i) {
        tap_key(MBAL_KEY_BL_UP);
    }
    CHECK_EQ(balance_screen_blades(), 12);
    for (int i = 0; i < 12; ++i) {
        tap_key(MBAL_KEY_BL_DN);
    }
    CHECK_EQ(balance_screen_blades(), BALANCE_BLADES_MIN);
    /* No run taken: nothing cleared, nothing to say. */
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(the_rotor_keys_set_balances_rotor)
{
    fresh_tab();
    tap_key(MBAL_KEY_EDF);
    CHECK_EQ(balance_screen_rotor(), ROTOR_EDF);
    tap_key(MBAL_KEY_EDF);
    CHECK_EQ(balance_screen_rotor(), ROTOR_EDF);
    tap_key(MBAL_KEY_PROP);
    CHECK_EQ(balance_screen_rotor(), ROTOR_PROP);
    /* The pane draws the change: EDF selected looks different. */
    scr->render(&cv, 0);
    const gfx_rect_t e = mbal_key_rect(MBAL_KEY_EDF, k_area);
    const gfx_color_t before = fb[(size_t)(e.y + 4) * W + e.x + 6];
    tap_key(MBAL_KEY_EDF);
    scr->render(&cv, 0);
    CHECK(fb[(size_t)(e.y + 4) * W + e.x + 6] != before);
    (void)balance_screen_set_rotor(ROTOR_PROP);
}

TEST_CASE(a_change_with_runs_taken_says_they_clear)
{
    fresh_tab();
    nb_context_t ctx = { .on = true, .addr = "aa:bb", .boots = 0u,
                         .blades = 2, .rotor = ROTOR_PROP };
    node_balance_context(&ctx);
    rcnode_bal_report_t r = rep();
    node_balance_feed(true, &r, 10u);
    tap_key(MBAL_KEY_TAKE0);
    CHECK_EQ(node_balance_session()->cap[0].state, NB_CAP_TAKING);
    /* "+" and "-" in one frame: the count the runs were taken with, no
     * clear and no word. */
    tap_key(MBAL_KEY_BL_UP);
    tap_key(MBAL_KEY_BL_DN);
    ctx.blades = balance_screen_blades();
    node_balance_context(&ctx);
    CHECK_EQ(node_balance_session()->cap[0].state, NB_CAP_TAKING);
    CHECK(ui_router_alert() == NULL);
    /* "+": the panel's frame passes the count on, the runs clear and the
     * band says so. */
    tap_key(MBAL_KEY_BL_UP);
    CHECK(ui_router_alert() == NULL);
    ctx.blades = balance_screen_blades();
    node_balance_context(&ctx);
    CHECK_EQ(node_balance_session()->cap[0].state, NB_CAP_EMPTY);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(MB_CLEARED_BLADES));
    }
    /* The rotor the same way. */
    ui_router_set_alert(NULL);
    tap_key(MBAL_KEY_TAKE0);
    tap_key(MBAL_KEY_EDF);
    ctx.rotor = balance_screen_rotor();
    node_balance_context(&ctx);
    CHECK_EQ(node_balance_session()->cap[0].state, NB_CAP_EMPTY);
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(MB_CLEARED_ROTOR));
    }
    /* Nothing taken: a change says nothing. */
    ui_router_set_alert(NULL);
    tap_key(MBAL_KEY_PROP);
    ctx.rotor = balance_screen_rotor();
    node_balance_context(&ctx);
    CHECK(ui_router_alert() == NULL);
    ui_router_set_alert(NULL);
    (void)balance_screen_set_rotor(ROTOR_PROP);
    node_balance_reset();
}

TEST_CASE(a_tap_on_the_count_opens_its_keypad_while_safe)
{
    fresh_tab();
    CHECK(!scr->covered());
    int x, y;
    key_mid(MBAL_KEY_BL_VAL, &x, &y);
    ev(x, y, TOUCH_EVENT_DOWN, 1);
    CHECK(!mbal_kp_shown());                    /* on the tap's release */
    ev(x, y, TOUCH_EVENT_UP, 1);
    CHECK(mbal_kp_shown());
    CHECK(scr->covered());
    const ui_keypad_t *k = mbal_keypad();
    CHECK_STR_EQ(k->title, TR(BAL_BLADES));
    CHECK_NEAR(k->min, 2.0f, 1e-6f);
    CHECK_NEAR(k->max, 12.0f, 1e-6f);
    CHECK(k->area.y + k->area.h <= UI_BODY_H - UI_ALERT_H);
    /* Drawn over the body; the canvas painted whole. */
    scr->render(&cv, 0);
    const gfx_rect_t ok = ui_keypad_key_rect(k, UI_KEY_OK);
    CHECK_EQ(fb[(size_t)(ok.y + ok.h / 2) * W + ok.x + 4],
             ui_theme_color(UI_C_ACCENT));
    /* 13 is refused, 11 taken: an 11-blade EDF. */
    kp_tap(UI_KEY_1);
    kp_tap(UI_KEY_3);
    kp_tap(UI_KEY_OK);
    CHECK(mbal_kp_shown());
    CHECK_EQ(balance_screen_blades(), 2);
    kp_tap(UI_KEY_CLR);
    kp_tap(UI_KEY_1);
    kp_tap(UI_KEY_1);
    kp_tap(UI_KEY_OK);
    CHECK(!mbal_kp_shown());
    CHECK_EQ(balance_screen_blades(), 11);
    /* Closed, the screen paints whole again with the pane. */
    scr->render(&cv, 0);
    CHECK(!scr->covered());
    /* A press that slides off the count opens nothing. */
    ev(x, y, TOUCH_EVENT_DOWN, 1);
    ev(x + 200, y, TOUCH_EVENT_UP, 1);
    CHECK(!mbal_kp_shown());
    (void)balance_screen_set_blades(2);
}

/* The keypad covers what the guide's marks point at: no page, so the band
 * has no "?" until it closes. */
TEST_CASE(the_counts_keypad_leaves_no_guide)
{
    fresh_tab();
    CHECK_EQ(scr->help_count(), 2);
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(mbal_kp_shown());
    CHECK_EQ(scr->help_count(), 0);
    kp_tap(UI_KEY_CANCEL);
    CHECK(!mbal_kp_shown());
    CHECK_EQ(scr->help_count(), 2);
}

TEST_CASE(armed_the_count_opens_no_keypad_and_says_why)
{
    fresh_tab();
    motor_screen_set_armed(true);
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(!mbal_kp_shown());
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), TR(MB_KP_ARMED));
    }
    /* "-" and "+" work ARMED: they drive nothing. */
    tap_key(MBAL_KEY_BL_UP);
    CHECK_EQ(balance_screen_blades(), 3);
    motor_cmd_t c;
    CHECK(!motor_screen_poll_cmd(&c) || c.kind != MOTOR_CMD_THROTTLE);
    motor_screen_set_armed(false);
    ui_router_set_alert(NULL);
    (void)balance_screen_set_blades(2);
}

TEST_CASE(the_keypad_closes_on_cancel_back_and_arm)
{
    fresh_tab();
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(mbal_kp_shown());
    kp_tap(UI_KEY_4);
    kp_tap(UI_KEY_CANCEL);
    CHECK(!mbal_kp_shown());
    CHECK_EQ(balance_screen_blades(), 2);
    /* The home tag is CANCEL over it. */
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(mbal_kp_shown());
    CHECK(scr->back());
    CHECK(!mbal_kp_shown());
    /* A bench that leaves SAFE under it closes it: DISARM shows again. */
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(mbal_kp_shown());
    CHECK(!scr->safe_at(MO_ARM_X, MO_ARM_Y));
    motor_screen_set_armed(true);
    scr->tick(TICK_S);
    CHECK(!mbal_kp_shown());
    motor_screen_set_armed(false);
    /* Leaving the screen closes it. */
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(mbal_kp_shown());
    scr->leave();
    CHECK(!mbal_kp_shown());
    CHECK_EQ(balance_screen_blades(), 2);
}

TEST_CASE(the_next_key_is_drawn_in_the_ok_colour)
{
    fresh_tab();
    /* No node: BALANCE NODE in the TAKE keys' row. */
    CHECK_EQ(mbal_next_key(), MBAL_KEY_BIND);
    CHECK_EQ(mbal_key_rect(MBAL_KEY_TAKE0, k_area).w, 0);
    scr->render(&cv, 0);
    const gfx_rect_t b = mbal_key_rect(MBAL_KEY_BIND, k_area);
    CHECK_EQ(fb[(size_t)(b.y + 4) * W + b.x + 8], ui_theme_color(UI_C_OK));
    rcnode_bal_report_t r = rep();
    node_balance_feed(true, &r, 10u);
    CHECK_EQ(mbal_next_key(), MBAL_KEY_TAKE0);
    scr->render(&cv, 0);
    const gfx_rect_t t0 = mbal_key_rect(MBAL_KEY_TAKE0, k_area);
    const gfx_rect_t t1 = mbal_key_rect(MBAL_KEY_TAKE1, k_area);
    CHECK_EQ(fb[(size_t)(t0.y + 4) * W + t0.x + 8], ui_theme_color(UI_C_OK));
    CHECK(fb[(size_t)(t1.y + 4) * W + t1.x + 8] != ui_theme_color(UI_C_OK));
    /* Reports without the index on two runs: 4 RUNS. */
    r.flags &= (uint16_t)~RCNODE_BF_INDEX_SEEN;
    r.flags |= RCNODE_BF_NO_INDEX;
    ++r.hdr.seq;
    node_balance_feed(true, &r, 10u);
    CHECK_EQ(mbal_next_key(), MBAL_KEY_FOUR);
    scr->render(&cv, 0);
    const gfx_rect_t f = mbal_key_rect(MBAL_KEY_FOUR, k_area);
    CHECK_EQ(fb[(size_t)(f.y + 4) * W + f.x + 8], ui_theme_color(UI_C_OK));
    tap_key(MBAL_KEY_FOUR);
    CHECK_EQ(node_balance_session()->method, NB_FOUR_RUNS);
    CHECK_EQ(mbal_next_key(), MBAL_KEY_TAKE0);
    node_balance_reset();
}

TEST_CASE(three_runs_need_two_blades)
{
    fresh_tab();
    tap_key(MBAL_KEY_BL_UP);
    tap_key(MBAL_KEY_THREE);
    CHECK(node_balance_session()->method != NB_THREE_RUNS);
    tap_key(MBAL_KEY_BL_DN);
    tap_key(MBAL_KEY_THREE);
    CHECK_EQ(node_balance_session()->method, NB_THREE_RUNS);
    node_balance_reset();
}

/** @brief A DOWN on DISARM right after an arm reported from elsewhere,
 *         before any tick: DISARM is posted.  @return It was. */
static bool disarm_in_the_arms_frame(void)
{
    motor_cmd_t c;
    while (motor_screen_poll_cmd(&c)) { }
    motor_screen_set_armed(true);               /* web, app or Dial */
    ev(ARM_X, ARM_Y, TOUCH_EVENT_DOWN, 2);
    ev(ARM_X, ARM_Y, TOUCH_EVENT_UP, 2);
    bool disarm = false;
    while (motor_screen_poll_cmd(&c)) {
        disarm = disarm || c.kind == MOTOR_CMD_DISARM;
    }
    motor_screen_set_armed(false);
    return disarm;
}

/* An arm from elsewhere closes every cover of DISARM at once: the blade
 * count's keypad, the SETTINGS list and RENAME LOG's keyboard. */
TEST_CASE(an_arm_from_elsewhere_leaves_disarm_free_in_its_frame)
{
    fresh_tab();
    tap_key(MBAL_KEY_BL_VAL);
    CHECK(mbal_kp_shown());
    CHECK(disarm_in_the_arms_frame());
    CHECK(!mbal_kp_shown());

    fresh_tab();
    tap(MO_SETTINGS_X, MO_SETTINGS_Y);
    CHECK(motor_screen_settings_shown());
    CHECK(disarm_in_the_arms_frame());
    CHECK(!motor_screen_settings_shown());

    fresh_tab();
    motor_screen_set_last_log("MOTOR042.CSV", true, false);
    scr->tick(TICK_S);
    tap(MO_LOGBTN_X, MO_TAB_Y);
    CHECK(motor_screen_logname_shown());
    CHECK(disarm_in_the_arms_frame());
    CHECK(!motor_screen_logname_shown());
}

/* ARMED, BALANCE NODE is drawn as a key that takes no press, not green. */
TEST_CASE(balance_node_is_grey_while_armed)
{
    fresh_tab();
    scr->render(&cv, 0);
    const gfx_rect_t b = mbal_key_rect(MBAL_KEY_BIND, k_area);
    CHECK_EQ(fb[(size_t)(b.y + 4) * W + b.x + 8], ui_theme_color(UI_C_OK));
    motor_screen_set_armed(true);
    scr->render(&cv, 0);
    CHECK_EQ(fb[(size_t)(b.y + 4) * W + b.x + 8], ui_button_off_fill());
    motor_screen_set_armed(false);
}

int main(void)
{
    RUN(the_new_keys_sit_in_the_pane_apart);
    RUN(minus_and_plus_set_balances_count_on_the_press);
    RUN(the_rotor_keys_set_balances_rotor);
    RUN(a_change_with_runs_taken_says_they_clear);
    RUN(a_tap_on_the_count_opens_its_keypad_while_safe);
    RUN(the_counts_keypad_leaves_no_guide);
    RUN(armed_the_count_opens_no_keypad_and_says_why);
    RUN(the_keypad_closes_on_cancel_back_and_arm);
    RUN(the_next_key_is_drawn_in_the_ok_colour);
    RUN(three_runs_need_two_blades);
    RUN(an_arm_from_elsewhere_leaves_disarm_free_in_its_frame);
    RUN(balance_node_is_grey_while_armed);
    free(fb);
    return test_summary("motor_balance_keys");
}
