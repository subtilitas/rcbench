/**
 * @file test_analyser_supply_disarm.c
 * @brief DISARM on RECEIVER switches the servo rail off and leaves no supply
 *        coming on: whoever switched it on, in a hold on either ON, and with
 *        an ON on its way (analyser_supply_all_off()).
 *
 * Cases:
 * - disarm_switches_the_servo_supply_off_whoever_switched_it_on
 * - disarm_takes_back_a_hold_and_an_on_on_its_way
 * - disarm_switches_prog_5v_off_and_asks_nothing_of_what_is_off
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_supply_rig.h"

/* The bench ARMED from RECEIVER by the 2s hold, the finger lifted. */
static void arm_here(void)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_SETTINGS);

    at_mid(TOUCH_EVENT_DOWN, r, 1u);
    frames(104u);
    at_mid(TOUCH_EVENT_UP, r, 1u);
    frames(3u);
    CHECK(outputs_armed_roles(&g_o) != 0u);
}

/* DISARM's press, no lift: SAFE and the PD mini off whoever switched it on,
 * on both boards; the pass-through stays on and nothing comes on again. */
TEST_CASE(disarm_switches_the_servo_supply_off_whoever_switched_it_on)
{
    static const supply_by_t by[] = { SUPPLY_BY_RECEIVER, SUPPLY_BY_SUPPLY,
                                      SUPPLY_BY_NONE };

    for (int carrier = 0; carrier < 2; ++carrier) {
        for (size_t k = 0u; k < sizeof(by) / sizeof(by[0]); ++k) {
            start(carrier == 1);
            pass_on();
            if (by[k] == SUPPLY_BY_RECEIVER) {
                supply_on();
            } else {
                pd.on = true;
                publish();
                supply_screen_claim(by[k]);
            }
            arm_here();
            CHECK(pd.on);
            at_mid(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_SETTINGS), 2u);
            frame();
            CHECK_EQ(outputs_armed_roles(&g_o), 0u);
            CHECK(!pd.on);
            CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
            frames(150u);                       /* the finger stays */
            CHECK(!pd.on);
            CHECK_EQ(outputs_armed_roles(&g_o), 0u);
            CHECK(g_enabled && rxp_ui_state()->enabled);
            at_mid(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_SETTINGS), 2u);
        }
    }
}

/* PROG 5V as the IOmcu runs it: an ON lands after pd.delay frames, an OFF
 * at once and takes back an ON on its way. */
static struct {
    bool on;
    int  coming;        /* frames until an ON taken lands, or -1 */
} p5v;

/* A frame, and PROG 5V's part of it. */
static void frame_p5(void)
{
    prog5v_cmd_t c;

    frame();
    if (p5v.coming >= 0 && p5v.coming-- == 0) {
        p5v.on = true;
    }
    if (prog5v_box_poll_cmd(&c)) {
        if (c.off) {
            p5v.on = false;
            p5v.coming = -1;
        } else if (c.on) {
            p5v.coming = pd.delay;
        }
    }
    prog5v_box_publish((uint8_t)(p5v.on ? PROG_SUPPLY_ON : PROG_SUPPLY_OFF),
                       21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_set_on_coming(p5v.on || p5v.coming >= 0);
}

/* DISARM by a second finger, 1 to 114 frames into a hold on either ON, the
 * servo supply's and PROG 5V's: the hold ends, and an ON 0 to 3 frames on its
 * way goes back.  Both supplies are off in the frame after and stay off. */
TEST_CASE(disarm_takes_back_a_hold_and_an_on_on_its_way)
{
    for (int p5 = 0; p5 < 2; ++p5) {
        for (int delay = 0; delay < 4; ++delay) {
            /* The delay counts once the hold is complete, at 2s. */
            for (unsigned at = delay == 0 ? 1u : 98u; at < 115u; ++at) {
                start(true);
                pass_on();
                arm_here();
                pd.delay = delay;
                p5v.on = false;
                p5v.coming = -1;
                const gfx_rect_t r = p5 != 0 ? p5_button()
                                             : analyser_supply_button();

                at_mid(TOUCH_EVENT_DOWN, r, 1u);
                CHECK(analyser_supply_held());
                for (unsigned n = 0u; n < at; ++n) {
                    frame_p5();
                }
                if (delay == 0 && at == 114u) {     /* it does switch on */
                    CHECK(p5 != 0 ? p5v.on : pd.on);
                }
                at_mid(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_SETTINGS),
                       2u);
                for (unsigned n = 0u; n < 120u; ++n) {
                    frame_p5();
                    CHECK(!pd.on && !p5v.on);
                }
                at_mid(TOUCH_EVENT_UP, r, 1u);
                at_mid(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_SETTINGS), 2u);
                CHECK_EQ(outputs_armed_roles(&g_o), 0u);
            }
        }
    }
}

/* PROG 5V, which feeds the receiver on the carrier: on, or its ON asked by
 * a hold and not read back, DISARM asks it off; off, it asks nothing of
 * either supply. */
TEST_CASE(disarm_switches_prog_5v_off_and_asks_nothing_of_what_is_off)
{
    const gfx_rect_t arm_r = ui_footer_rect(UI_FOOTER_SETTINGS);
    prog5v_cmd_t p5;

    for (int st = 0; st < 3; ++st) {
        start(true);
        pass_on();
        arm_here();
        if (st == 1) {
            prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u,
                               (uint8_t)PROG5V_HELD_NONE);
        } else if (st == 2) {
            prog5v_box_ask_on(PROG5V_BY_RECEIVER);
        }
        frame();
        at_mid(TOUCH_EVENT_DOWN, arm_r, 2u);
        const bool asked = prog5v_box_poll_cmd(&p5);

        CHECK_EQ(asked, st != 0);
        if (asked) {
            CHECK(p5.off && !p5.on);
        }
        frames(4u);
        CHECK_EQ(outputs_armed_roles(&g_o), 0u);
        CHECK_EQ(pd.offs, 0u);
        at_mid(TOUCH_EVENT_UP, arm_r, 2u);
    }
}

int main(void)
{
    RUN(disarm_switches_the_servo_supply_off_whoever_switched_it_on);
    RUN(disarm_takes_back_a_hold_and_an_on_on_its_way);
    RUN(disarm_switches_prog_5v_off_and_asks_nothing_of_what_is_off);
    return test_summary("analyser_supply_disarm");
}
