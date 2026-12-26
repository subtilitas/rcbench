/**
 * @file test_servo_hv_on.c
 * @brief The HV warning before an OUTPUT ON past 6.0V: its hold's label, and
 *        its colour together with its press while the PD mini answers and
 *        while it does not.
 *
 * Cases:
 * - the_hv_warnings_on_is_grey_while_the_pd_mini_does_not_answer
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "band_rig.h"
#include "button_look.h"
#include "servo_screen.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#include "servo_rig.h"

/** @brief LIVE, a PD mini answering at @p v and 1.0A, its output
 *         @p on. */
static void pd_on_live(float v, bool on)
{
    fresh();
    settings_set(SET_SUPPLY_V_MAX, 8.4f);
    supply_screen_limits_changed();
    supply_screen_put(v, 1.0f);
    supply_screen_set_output(on);
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.output = on;
    st.set_v = v;
    st.set_i = 1.0f;
    supply_screen_push(&st);    /* the panel hands it to both */
    servo_screen_supply(&st);
    scr->tick(0.025f);
    supply_cmd_t c;
    while (supply_cmd(&c)) { }
}

/** @brief The PD mini's readings stop or come back.
 *  @param online whether it answers */
static void pd_answers(bool online)
{
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = online;
    st.ok = online ? SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT : 0u;
    st.set_v = 7.4f;
    st.set_i = 1.0f;
    supply_screen_push(&st);    /* the panel hands it to both */
    servo_screen_supply(&st);
    scr->tick(0.025f);
}

/** @brief Whether the warning's hold is drawn as @p label in @p a.
 *  @param label its label  @param a its state  @return true when it is */
static bool apply_reads(const char *label, ui_action_t a)
{
    const gfx_rect_t r = { WARN_APPLY_X - 120, (int16_t)(WARN_Y - 28), 240, 56 };
    scr->render(&cv, 0);
    return button_looks(fb, r, label, a, UI_FONT_BAND);
}

/* The warning before an ON: HOLD 2s: OUTPUT ON, never ARM + START.  While
 * the PD mini does not answer it is grey, a press names the reason and
 * nothing goes; a PD mini lost under the finger ends the hold. */
TEST_CASE(the_hv_warnings_on_is_grey_while_the_pd_mini_does_not_answer)
{
    supply_cmd_t c;
    band_live();
    pd_on_live(7.4f, false);
    tap(SV_RDY_X, SV_DRV_ROW_Y(2));             /* the PD MINI row */
    CHECK(servo_screen_output_held());
    scr->tick(0.025f);
    CHECK(apply_reads("HOLD 2s: OUTPUT ON", UI_ACTION_AVAILABLE));
    ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 40; ++i) {
        scr->tick(1.0f / 40.0f);
    }
    ui_router_set_alert(NULL);
    pd_answers(false);                          /* lost at 1s */
    CHECK_STR_EQ(band(), TR(SUP_ON_NOT_ANSWERING));
    CHECK(apply_reads("HOLD 2s: OUTPUT ON", UI_ACTION_REFUSED));
    for (int i = 0; i < 60; ++i) {
        scr->tick(1.0f / 40.0f);
    }
    ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_UP, 1);
    CHECK(!supply_cmd(&c));
    ui_router_set_alert(NULL);
    hold_apply(2.3f);                           /* grey: the reason */
    CHECK_STR_EQ(band(), TR(SUP_ON_NOT_ANSWERING));
    CHECK(!supply_cmd(&c));
    CHECK(servo_screen_output_held());
    pd_answers(true);
    CHECK(apply_reads("HOLD 2s: OUTPUT ON", UI_ACTION_AVAILABLE));
    hold_apply(2.3f);
    CHECK(supply_cmd(&c));
    CHECK(c.on);
}

int main(void)
{
    RUN(the_hv_warnings_on_is_grey_while_the_pd_mini_does_not_answer);
    return test_summary("servo_hv_on");
}
