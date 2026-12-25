/**
 * @file test_hitec_connect_grey.c
 * @brief CONNECT of HITEC's session is green only where its press starts:
 *        with a reason that stands before anything is sent, a classic servo
 *        without a PD mini among them, the button is grey, the press puts
 *        the reason in the alert band, no hold begins and the port stays in
 *        PWM; the READY card's session names the pin and the supply.
 *
 * Cases:
 * - no_green_connect_whose_first_check_fails
 * - a_pd_mini_lost_under_the_hold_ends_it_with_the_reason
 * - the_session_names_the_pin_and_the_supply_for_the_card
 *
 * SPDX-License-Identifier: MIT
 */

#include "hitec_panel_rig.h"

#include "band_rig.h"

/** @brief The fill of CONNECT, 3px in at its left edge.  @return the pixel */
static gfx_color_t connect_px(void)
{
    const gfx_rect_t r = val(HITEC_PANEL_SERVO, 0, 0);

    show();
    return fb[(size_t)(r.y + r.h / 2) * UI_PANEL_W + (size_t)(r.x + 3)];
}

/** @brief The overlay's and the bench's frames for @p secs, 20ms each.
 *  @param secs s */
static void frames(float secs)
{
    for (int i = 0; i < (int)(secs * 50.0f + 0.5f); ++i) {
        hitec_panel_tick(0.02f);
        prun(20u);
    }
}

/** @brief What stands against a CONNECT. */
typedef enum {
    WHY_NONE = 0,
    WHY_NO_PD,          /**< the classic series, no PD mini */
    WHY_NO_TARGET,
    WHY_NO_PIN,
    WHY_ARMED,
    WHY_STOPPED,
    WHY_COUNT,
} why_t;

/** @brief A bench of series @p series in PWM, @p w against a CONNECT.
 *  @param w the reason @param series a hitec_family_t */
static void bench(why_t w, uint8_t series)
{
    open_at(w == WHY_NO_PD ? SUPPLY_NONE : SUPPLY_ON, UI_LANG_EN);
    (void)hitec_prog_series_set(model(), series);
    g_target = w == WHY_NO_TARGET ? 0u : g_target;
    g_pin_known = w != WHY_NO_PIN;
    g_armed = w == WHY_ARMED;
    g_stopped = w == WHY_STOPPED;
    prun(40u);
    hitec_panel_tick(0.02f);
    ui_router_set_alert(NULL);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
}

/* Each reason with both series: green goes with a press that starts, grey
 * with a reason in the band and the port still in PWM. */
TEST_CASE(no_green_connect_whose_first_check_fails)
{
    static const ui_text_id_t k_said[WHY_COUNT] = {
        [WHY_NO_PD] = TX_HP_NEED_PD_C,
        [WHY_NO_TARGET] = TX_KP_NEED_TARGET,
        [WHY_NO_PIN] = TX_KP_R_NO_PIN,
        [WHY_ARMED] = TX_KP_M_NEED_DISARM,
        [WHY_STOPPED] = TX_HP_STOP_LATCHED,
    };
    static const uint8_t k_series[] = { (uint8_t)HITEC_D,
                                        (uint8_t)HITEC_CLASSIC };

    band_live();
    for (int n = 0; n < 2; ++n) {
        for (int w = WHY_NONE; w < WHY_COUNT; ++w) {
            if (w == WHY_NO_PD && k_series[n] == (uint8_t)HITEC_D) {
                continue;       /* a D series servo takes a tap there */
            }
            bench((why_t)w, k_series[n]);
            const gfx_rect_t r = val(HITEC_PANEL_SERVO, 0, 0);

            CHECK_EQ(connect_px(),
                     w == WHY_NONE ? ui_action_fill(UI_ACTION_AVAILABLE)
                                   : ui_button_off_fill());
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN);
            CHECK_EQ(hitec_panel_pressed(), w == WHY_NONE);
            if (w != WHY_NONE) {
                CHECK_STR_EQ(band(), ui_tr(k_said[w]));
                CHECK(ui_router_alert_is_notice());
            }
            frames(2.2f);
            ev(cx(r), cy(r), TOUCH_EVENT_UP);
            CHECK_EQ(pstate() == HITEC_PROG_PWM, w != WHY_NONE);
        }
    }
}

/* The PD mini goes quiet 1s into a classic CONNECT: the hold ends, the band
 * has the reason and the port stays in PWM. */
TEST_CASE(a_pd_mini_lost_under_the_hold_ends_it_with_the_reason)
{
    band_live();
    bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
    const gfx_rect_t r = val(HITEC_PANEL_SERVO, 0, 0);

    ev(cx(r), cy(r), TOUCH_EVENT_DOWN);
    frames(1.0f);
    CHECK(hitec_panel_pressed());
    g_hw.v.online = false;
    g_hw.has_supply = false;
    prun(600u);             /* over HITEC_LINK_IDLE_MS, the idle poll */
    hitec_panel_tick(0.02f);
    CHECK(!hitec_panel_pressed());
    CHECK_STR_EQ(band(), TR(HP_NEED_PD_C));
    frames(2.2f);
    ev(cx(r), cy(r), TOUCH_EVENT_UP);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
}

TEST_CASE(the_session_names_the_pin_and_the_supply_for_the_card)
{
    prog_session_t ps;

    bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
    hitec_panel_session(&ps);
    CHECK(ps.port_why == NULL && ps.supply_why == NULL);
    bench(WHY_NO_PIN, (uint8_t)HITEC_CLASSIC);
    hitec_panel_session(&ps);
    CHECK(ps.port_why != NULL && strcmp(ps.port_why, TR(KP_R_NO_PIN)) == 0);
    CHECK(ps.supply_why == NULL);
    bench(WHY_NO_PD, (uint8_t)HITEC_CLASSIC);
    hitec_panel_session(&ps);
    CHECK(ps.port_why == NULL);
    CHECK(ps.supply_why != NULL
          && strcmp(ps.supply_why, TR(HP_NEED_PD_C)) == 0);
}

int main(void)
{
    RUN(no_green_connect_whose_first_check_fails);
    RUN(a_pd_mini_lost_under_the_hold_ends_it_with_the_reason);
    RUN(the_session_names_the_pin_and_the_supply_for_the_card);
    free(fb);
    return test_summary("hitec_connect_grey");
}
