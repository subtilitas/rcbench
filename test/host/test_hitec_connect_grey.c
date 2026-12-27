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
 * - an_unread_page_ends_no_hold_and_is_looked_at_again_at_its_end
 * - an_unread_page_greys_connect_without_a_reason
 * - a_reason_that_comes_or_goes_repaints
 * - the_session_names_the_pin_and_the_supply_for_the_card
 * - a_classic_servo_without_a_pd_mini_is_promised_no_voltage
 * - a_session_that_cannot_answer_is_red_on_the_card
 *
 * SPDX-License-Identifier: MIT
 */

#include "hitec_panel_rig.h"

#include "band_rig.h"
#include "link_pages_hitec.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "prog_page_rig.h"
#include "ready_judge.h"
#include "servo_screen.h"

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
    WHY_NO_PORT,        /**< OUTPUTS chosen                 */
    WHY_NO_PIN,         /**< the IOmcu's TARGET reads 0 then */
    WHY_NOT_PWM,        /**< and with another FUNC          */
    WHY_ARMED,
    WHY_STOPPED,
    WHY_COUNT,
} why_t;

/** @brief The page read and what the panel makes of it into the session's
 *         feed.  @param answers false: the read gets no answer */
static void follow(bool answers)
{
    pgr_read(answers);
    g_target = prog_link_target(&pg.link);
    g_pin_known = prog_link_pin(&pg.link, 0u) != PROG_LINK_NO_PIN;
    prun(40u);
}

/** @brief @p w where it lies in the choice or the PROG page.
 *  @param w the reason */
static void page_why(why_t w)
{
    if (w == WHY_NO_PORT) {
        settings_set(SET_SERVO_TARGET, 0.0f);
    } else if (w == WHY_NO_PIN) {
        pgr_change(LINK_PG_REG(0u, LINK_PG_PIN), LINK_PG_PIN_NONE);
    } else if (w == WHY_NOT_PWM) {
        pgr_change(LINK_PG_FUNC(0u), (uint16_t)LINK_PG_FN_NONE);
    }
    follow(true);
}

/**
 * @brief The line the band shows for @p w, "" for none.
 * @param w the reason
 * @return the line, valid until the next call
 */
static const char *said_for(why_t w)
{
    static char line[96];

    switch (w) {
    case WHY_NO_PIN:
        snprintf(line, sizeof(line), TR(PC_NO_PIN), 1u);
        return line;
    case WHY_NOT_PWM:
        snprintf(line, sizeof(line), TR(PC_NOT_PWM), 1u);
        return line;
    case WHY_NO_PORT:
        return TR(KP_NEED_TARGET_2);
    case WHY_ARMED:
        return TR(KP_M_NEED_DISARM);
    case WHY_STOPPED:
        return TR(HP_STOP_LATCHED);
    case WHY_NO_PD:
        return TR(HP_NEED_PD_C);
    default:
        return "";
    }
}

/** @brief A bench of series @p series in PWM, @p w against a CONNECT.
 *  @param w the reason @param series a hitec_family_t */
static void bench(why_t w, uint8_t series)
{
    open_at(w == WHY_NO_PD ? SUPPLY_NONE : SUPPLY_ON, UI_LANG_EN);
    pgr_up(PIN);
    (void)hitec_prog_series_set(model(), series);
    g_armed = w == WHY_ARMED;
    g_stopped = w == WHY_STOPPED;
    page_why(w);
    hitec_panel_tick(0.02f);
    ui_router_set_alert(NULL);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
}

/** @brief The READY card beside CONNECT: a red row where CONNECT refuses a
 *         press and none where it takes one.  @param w the reason */
static void card_judge(why_t w)
{
    servo_screen_show_fn(SERVO_FN_HITEC);
    CHECK_EQ(ready_start_why() != NULL, w != WHY_NONE);
    CHECK_EQ(ready_reds(), w == WHY_NONE ? 0u : 1u);
    ready_judge();
}

/* Each reason with both series: green goes with a press that starts, grey
 * with a reason in the band and the port still in PWM. */
TEST_CASE(no_green_connect_whose_first_check_fails)
{
    static const uint8_t k_series[] = { (uint8_t)HITEC_D,
                                        (uint8_t)HITEC_CLASSIC };

    band_live();
    for (int n = 0; n < 2; ++n) {
        for (int w = WHY_NONE; w < WHY_COUNT; ++w) {
            if (w == WHY_NO_PD && k_series[n] == (uint8_t)HITEC_D) {
                /* A D series servo takes a tap there, and the label says
                 * no hold. */
                bench((why_t)w, k_series[n]);
                CHECK_STR_EQ(hitec_panel_value(HITEC_PANEL_SERVO, 0, 0),
                             "CONNECT");
                continue;
            }
            bench((why_t)w, k_series[n]);
            const gfx_rect_t r = val(HITEC_PANEL_SERVO, 0, 0);

            /* The label says the hold. */
            CHECK_STR_EQ(hitec_panel_value(HITEC_PANEL_SERVO, 0, 0),
                         "HOLD 2s: CONNECT");
            CHECK_EQ(connect_px(),
                     w == WHY_NONE ? ui_action_fill(UI_ACTION_AVAILABLE)
                                   : ui_button_off_fill());
            card_judge((why_t)w);
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN);
            CHECK_EQ(hitec_panel_pressed(), w == WHY_NONE);
            if (w != WHY_NONE) {
                CHECK_STR_EQ(band(), said_for((why_t)w));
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

/* A read of the page without an answer under the hold: it goes on, the band
 * says nothing, and its end connects once the page is read again.  Still
 * unread at its end nothing is sent, and the band says so. */
TEST_CASE(an_unread_page_ends_no_hold_and_is_looked_at_again_at_its_end)
{
    for (int back = 0; back < 2; ++back) {
        band_live();
        bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
        const gfx_rect_t r = val(HITEC_PANEL_SERVO, 0, 0);

        ev(cx(r), cy(r), TOUCH_EVENT_DOWN);
        frames(1.0f);
        follow(false);
        CHECK_EQ(g_target, 0u);
        frames(0.5f);
        CHECK(hitec_panel_pressed());
        CHECK_STR_EQ(band(), "");
        if (back != 0) {
            follow(true);
        }
        frames(1.0f);
        ev(cx(r), cy(r), TOUCH_EVENT_UP);
        CHECK_EQ(pstate() != HITEC_PROG_PWM, back != 0);
        CHECK_STR_EQ(band(), back != 0 ? "" : TR(OUT_PORT_NOT_READ));
    }
}

/* Unread with no finger down: grey, and a press begins nothing and names no
 * reason that is not known. */
TEST_CASE(an_unread_page_greys_connect_without_a_reason)
{
    band_live();
    bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
    follow(false);
    hitec_panel_tick(0.02f);
    const gfx_rect_t r = val(HITEC_PANEL_SERVO, 0, 0);

    CHECK_EQ(connect_px(), ui_button_off_fill());
    servo_screen_show_fn(SERVO_FN_HITEC);
    CHECK_STR_EQ(ready_start_why(), TR(OUT_PORT_NOT_READ));
    CHECK_EQ(ready_reds(), 1u);
    ready_judge();
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN);
    CHECK(!hitec_panel_pressed());
    CHECK_STR_EQ(band(), "");
    ev(cx(r), cy(r), TOUCH_EVENT_UP);
}

/* ARMED changes nothing else the overlay shows: the button alone is drawn
 * again as its reason comes and goes. */
TEST_CASE(a_reason_that_comes_or_goes_repaints)
{
    bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
    show();
    for (int armed = 1; armed >= 0; --armed) {
        const uint32_t rev = hitec_panel_revision();

        prun(40u);
        hitec_panel_tick(0.02f);
        CHECK_EQ(hitec_panel_revision(), rev);
        g_armed = armed != 0;
        prun(40u);
        hitec_panel_tick(0.02f);
        CHECK(hitec_panel_revision() != rev);
    }
}

TEST_CASE(the_session_names_the_pin_and_the_supply_for_the_card)
{
    prog_session_t ps;

    bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
    hitec_panel_session(&ps);
    CHECK(ps.port_why == NULL && ps.supply_why == NULL);
    bench(WHY_NO_PIN, (uint8_t)HITEC_CLASSIC);
    hitec_panel_session(&ps);
    CHECK(ps.port_why != NULL
          && strcmp(ps.port_why, said_for(WHY_NO_PIN)) == 0);
    CHECK(ps.supply_why == NULL);
    bench(WHY_NO_PD, (uint8_t)HITEC_CLASSIC);
    hitec_panel_session(&ps);
    CHECK(ps.port_why == NULL);
    CHECK(ps.supply_why != NULL
          && strcmp(ps.supply_why, TR(HP_NEED_PD_C)) == 0);
}

/* No PD mini: neither the head nor the state line names a voltage CONNECT
 * would set. */
TEST_CASE(a_classic_servo_without_a_pd_mini_is_promised_no_voltage)
{
    char want[96];

    bench(WHY_NONE, (uint8_t)HITEC_CLASSIC);
    CHECK(strstr(hitec_panel_port_line(1), "mA") != NULL);
    CHECK(strstr(hitec_panel_note(0), "mA") != NULL);
    bench(WHY_NO_PD, (uint8_t)HITEC_CLASSIC);
    CHECK_STR_EQ(hitec_panel_port_line(1), TR(HP_SUPPLY_KEPT));
    snprintf(want, sizeof(want), TR(KP_STATE_PWM_AS_IS),
             "GPIO 13 PROG PORT 1");
    CHECK_STR_EQ(hitec_panel_note(0), want);
}

/** @brief The card's SERVO row, red with @p why, and START's own word for
 *         it.  @param why the text @param st the state behind it */
static void servo_red(const char *why, hitec_prog_state_t st)
{
    rdy_row_t r;

    CHECK_EQ(pstate(), st);
    CHECK(ready_row(prog_ready_at(PRR_SERVO), &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(r.why, why);
    CHECK_STR_EQ(ready_start_why(), why);
    CHECK_EQ(ready_reds(), 1u);
    ready_judge();
}

/* No link, an IOmcu without the page, the page not read yet, the port held
 * by a session this panel did not begin: CONNECT is grey with each, so
 * SERVO is red; on OUTPUTS PORT is red beside it. */
TEST_CASE(a_session_that_cannot_answer_is_red_on_the_card)
{
    bench(WHY_NONE, (uint8_t)HITEC_D);
    servo_screen_show_fn(SERVO_FN_HITEC);
    hitec_link_lost(&g_l);
    g_link = false;
    until(HITEC_PROG_DOWN);
    servo_red(TR(KP_ST_DOWN), HITEC_PROG_DOWN);
    hitec_link_came_up(&g_l, LINK_MINOR_HITEC - 1u);
    g_link = true;
    until(HITEC_PROG_NO_PAGE);
    servo_red(TR(HP_NO_PAGE), HITEC_PROG_NO_PAGE);
    hitec_link_lost(&g_l);
    hitec_link_came_up(&g_l, LINK_PROTOCOL_MINOR);
    publish(&g_f);
    frame();
    servo_red(TR(KP_STATE_SYNC), HITEC_PROG_SYNC);
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK_STR_EQ(ready_start_why(), TR(KP_NEED_TARGET_2));
    CHECK_EQ(ready_reds(), 2u);
    ready_judge();

    bench(WHY_NONE, (uint8_t)HITEC_D);
    servo_d485();
    press_port();
    until(HITEC_PROG_HELD);
    hitec_panel_init(AREA);
    hitec_panel_open();
    panel_restart();
    until(HITEC_PROG_OTHER);
    servo_screen_show_fn(SERVO_FN_HITEC);
    servo_red(TR(HP_HELD_OTHER), HITEC_PROG_OTHER);
}

int main(void)
{
    RUN(no_green_connect_whose_first_check_fails);
    RUN(a_pd_mini_lost_under_the_hold_ends_it_with_the_reason);
    RUN(an_unread_page_ends_no_hold_and_is_looked_at_again_at_its_end);
    RUN(an_unread_page_greys_connect_without_a_reason);
    RUN(a_reason_that_comes_or_goes_repaints);
    RUN(the_session_names_the_pin_and_the_supply_for_the_card);
    RUN(a_classic_servo_without_a_pd_mini_is_promised_no_voltage);
    RUN(a_session_that_cannot_answer_is_red_on_the_card);
    free(fb);
    return test_summary("hitec_connect_grey");
}
