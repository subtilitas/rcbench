/**
 * @file test_kst_connect_grey.c
 * @brief CONNECT of KST's session is green only where its press starts: with
 *        a reason that stands before anything is sent the button is grey, the
 *        press puts the reason in the alert band, no hold begins and the
 *        IOmcu gets nothing; the READY card's PORT row is red with no pin.
 *
 * Cases:
 * - no_green_connect_whose_first_check_fails
 * - a_pin_lost_under_the_hold_ends_it_with_the_reason
 * - the_ready_cards_port_row_is_red_without_a_pin
 *
 * SPDX-License-Identifier: MIT
 */

#include "kst_panel_screen_rig.h"

#include "servo_ready_int.h"
#include "band_rig.h"

/** @brief The fill of CONNECT, 3px in at its left edge.  @return the pixel */
static gfx_color_t connect_px(void)
{
    const gfx_rect_t r = val(PG_SERVO, 0, 0);

    show();
    return fb[(size_t)(r.y + r.h / 2) * W + (size_t)(r.x + 3)];
}

/** @brief What stands against a CONNECT. */
typedef enum {
    WHY_NONE = 0,
    WHY_NO_PIN,
    WHY_ARMED,
    WHY_STOPPED,
    WHY_LOW_SUPPLY,
    WHY_COUNT,
} why_t;

/**
 * @brief A bench with the link up, in PWM, and @p w against a CONNECT.
 * @param w    the reason
 * @param rail whether a PD mini answers: CONNECT is a hold then, else a tap
 */
static void bench(why_t w, bool rail)
{
    fresh();
    g_rig.rail = rail;
    g_rig.no_pin = w == WHY_NO_PIN;
    g_rig.armed = w == WHY_ARMED;
    if (w == WHY_LOW_SUPPLY) {
        g_rig.sup_on = true;
        g_rig.sup_mv = 4000u;
        g_rig.sup_ma = 1000u;
    }
    link_up();
    g_rig.stopped = w == WHY_STOPPED;
    rig_frames(5);
    tick(0.02f);
    ui_router_set_alert(NULL);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
}

/* Each reason, on a hold and on a tap: green goes with a press that starts,
 * grey with a reason in the band and nothing sent. */
TEST_CASE(no_green_connect_whose_first_check_fails)
{
    static const ui_text_id_t k_said[WHY_COUNT] = {
        [WHY_NO_PIN] = TX_KP_R_NO_PIN,
        [WHY_ARMED] = TX_KP_M_NEED_DISARM,
        [WHY_STOPPED] = TX_HP_STOP_LATCHED,
        [WHY_LOW_SUPPLY] = TX_KP_R_SUPPLY_LOW,
    };

    band_live();
    for (int rail = 0; rail < 2; ++rail) {
        for (int w = WHY_NONE; w < WHY_COUNT; ++w) {
            if (w == WHY_LOW_SUPPLY && rail == 0) {
                continue;           /* no supply to read */
            }
            bench((why_t)w, rail != 0);
            CHECK_EQ(connect_holds(), rail != 0);
            const unsigned starts = g_rig.starts;
            const gfx_rect_t r = val(PG_SERVO, 0, 0);

            CHECK_EQ(connect_px(),
                     w == WHY_NONE ? ui_action_fill(UI_ACTION_AVAILABLE)
                                   : ui_button_off_fill());
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
            CHECK_EQ(kst_panel_pressed(), w == WHY_NONE);
            if (w != WHY_NONE) {
                CHECK_STR_EQ(band(), ui_tr(k_said[w]));
                CHECK(ui_router_alert_is_notice());
            }
            ticks(2.5f);
            ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
            rig_frames(5);
            CHECK_EQ(g_rig.starts != starts, w == WHY_NONE);
            CHECK_EQ(kst_prog_state(M) == KST_PROG_PWM, w != WHY_NONE);
        }
    }
}

/* The port's pin goes 1s into the hold: the hold ends, the band has the
 * reason, nothing is sent and the button is grey. */
TEST_CASE(a_pin_lost_under_the_hold_ends_it_with_the_reason)
{
    band_live();
    bench(WHY_NONE, true);
    const unsigned starts = g_rig.starts;
    const gfx_rect_t r = val(PG_SERVO, 0, 0);

    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
    ticks(1.0f);
    CHECK(kst_panel_pressed());
    g_rig.no_pin = true;
    rig_frames(5);
    tick(0.02f);
    CHECK(!kst_panel_pressed());
    CHECK_STR_EQ(band(), TR(KP_R_NO_PIN));
    CHECK_EQ(connect_px(), ui_button_off_fill());
    ticks(2.5f);
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
    rig_frames(5);
    CHECK_EQ(g_rig.starts, starts);
}

/** @brief The READY card's PORT row now.  @return it */
static rdy_row_t port_row(void)
{
    rdy_row_t r;

    memset(&r, 0, sizeof(r));
    CHECK(ready_row(prog_ready_at(PRR_PORT), &r));
    return r;
}

TEST_CASE(the_ready_cards_port_row_is_red_without_a_pin)
{
    fresh_screen();
    CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
    servo_screen_set_drive((uint8_t)(1u + RIG_PORT), RIG_PIN, false);
    go(SERVO_FN_KST);
    rig_frames(5);
    CHECK_EQ(port_row().st, RDY_OK);
    g_rig.no_pin = true;
    rig_frames(5);
    const rdy_row_t r = port_row();

    CHECK_EQ(r.st, RDY_BAD);
    CHECK_STR_EQ(r.value, TR(EW_NO_PIN));
    CHECK(r.why != NULL && strcmp(r.why, TR(KP_R_NO_PIN)) == 0);
}

int main(void)
{
    RUN(no_green_connect_whose_first_check_fails);
    RUN(a_pin_lost_under_the_hold_ends_it_with_the_reason);
    RUN(the_ready_cards_port_row_is_red_without_a_pin);
    free(fb);
    return test_summary("kst_connect_grey");
}
