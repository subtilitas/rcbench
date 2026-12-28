/**
 * @file
 * @brief CONNECT of KST's session is green only where its press starts: with
 *        a reason that stands before anything is sent the button is grey, the
 *        press puts the reason in the alert band, no hold begins and the
 *        IOmcu gets nothing; the READY card's PORT row is red with no pin.
 *
 * Cases:
 * - no_green_connect_whose_first_check_fails
 * - a_pin_lost_under_the_hold_ends_it_with_the_reason
 * - an_unread_page_ends_no_hold_and_is_looked_at_again_at_its_end
 * - an_unread_page_greys_connect_without_a_reason
 * - an_ask_for_the_ports_function_is_named_while_it_waits
 * - a_reason_that_comes_or_goes_repaints
 * - the_ready_cards_port_row_is_red_without_a_pin
 * - a_session_that_cannot_answer_is_red_on_the_card
 * - a_supply_that_is_on_says_so_though_it_is_refused
 *
 * SPDX-License-Identifier: MIT
 */

#include "kst_panel_screen_rig.h"

#include "servo_ready_int.h"
#include "band_rig.h"
#include "prog_page_rig.h"
#include "ready_judge.h"
#include "servo_screen.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "../../shared/ui/outputs/port_view_test.h"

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
    WHY_NO_PIN,         /**< the IOmcu's TARGET reads 0 then */
    WHY_NOT_PWM,        /**< and with another FUNC           */
    WHY_NO_PORT,        /**< OUTPUTS chosen                  */
    WHY_ARMED,
    WHY_STOPPED,
    WHY_LOW_SUPPLY,
    WHY_COUNT,
} why_t;

/** @brief The page read and what the panel makes of it into the session's
 *         feed.  @param answers false: the read gets no answer */
static void follow(bool answers)
{
    pgr_read(answers);
    g_rig.target = prog_link_target(&pg.link);
    g_rig.no_pin = prog_link_pin(&pg.link, 0u) == PROG_LINK_NO_PIN;
    rig_frames(5);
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
    case WHY_LOW_SUPPLY:
        return TR(KP_R_SUPPLY_LOW);
    default:
        return "";
    }
}

/**
 * @brief A bench with the link up, in PWM, and @p w against a CONNECT.
 * @param w    the reason
 * @param rail whether a PD mini answers: CONNECT is a hold then, else a tap
 */
static void bench(why_t w, bool rail)
{
    fresh();
    pgr_up(RIG_PIN);
    g_rig.rail = rail;
    g_rig.armed = w == WHY_ARMED;
    if (w == WHY_LOW_SUPPLY) {
        g_rig.sup_on = true;
        g_rig.sup_mv = 4000u;
        g_rig.sup_ma = 1000u;
    }
    link_up();
    g_rig.stopped = w == WHY_STOPPED;
    page_why(w);
    tick(0.02f);
    ui_router_set_alert(NULL);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
    CHECK_EQ(g_rig.target, w == WHY_NO_PIN || w == WHY_NOT_PWM
                                   || w == WHY_NO_PORT ? 0u : 1u);
}

/** @brief The READY card beside CONNECT: a red row where CONNECT refuses a
 *         press and none where it takes one.  @param w the reason */
static void card_judge(why_t w)
{
    servo_screen_show_fn(SERVO_FN_KST);
    CHECK_EQ(ready_start_why() != NULL, w != WHY_NONE);
    CHECK_EQ(ready_reds(), w == WHY_NONE ? 0u : 1u);
    ready_judge();
}

/* Each reason, on a hold and on a tap: green goes with a press that starts,
 * grey with a reason in the band and nothing sent. */
TEST_CASE(no_green_connect_whose_first_check_fails)
{
    band_live();
    for (int rail = 0; rail < 2; ++rail) {
        for (int w = WHY_NONE; w < WHY_COUNT; ++w) {
            if (w == WHY_LOW_SUPPLY && rail == 0) {
                continue;           /* no supply to read */
            }
            bench((why_t)w, rail != 0);
            CHECK_EQ(connect_holds(), rail != 0);
            /* The label says the gesture where it is one. */
            CHECK_STR_EQ(ui_tr(kst_panel_port_text()),
                         rail != 0 ? "HOLD 2s: CONNECT" : "CONNECT");
            const unsigned starts = g_rig.starts;
            const gfx_rect_t r = val(PG_SERVO, 0, 0);

            CHECK_EQ(connect_px(),
                     w == WHY_NONE ? ui_action_fill(UI_ACTION_AVAILABLE)
                                   : ui_button_off_fill());
            card_judge((why_t)w);
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
            CHECK_EQ(kst_panel_pressed(), w == WHY_NONE);
            if (w != WHY_NONE) {
                CHECK_STR_EQ(band(), said_for((why_t)w));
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

/* The port's pin goes 1s into the hold, and the IOmcu's TARGET with it: the
 * hold ends, the band has the reason, nothing is sent, the button is grey. */
TEST_CASE(a_pin_lost_under_the_hold_ends_it_with_the_reason)
{
    band_live();
    bench(WHY_NONE, true);
    const unsigned starts = g_rig.starts;
    const gfx_rect_t r = val(PG_SERVO, 0, 0);

    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
    ticks(1.0f);
    CHECK(kst_panel_pressed());
    page_why(WHY_NO_PIN);
    tick(0.02f);
    CHECK(!kst_panel_pressed());
    CHECK_STR_EQ(band(), said_for(WHY_NO_PIN));
    CHECK_EQ(connect_px(), ui_button_off_fill());
    CHECK_STR_EQ(status(0), said_for(WHY_NO_PIN));
    ticks(2.5f);
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
    rig_frames(5);
    CHECK_EQ(g_rig.starts, starts);
}

/* A read of the page without an answer under the hold: it goes on, the band
 * says nothing, and its end connects once the page is read again.  Still
 * unread at its end nothing is sent, and the band says so. */
TEST_CASE(an_unread_page_ends_no_hold_and_is_looked_at_again_at_its_end)
{
    for (int back = 0; back < 2; ++back) {
        band_live();
        bench(WHY_NONE, true);
        const unsigned starts = g_rig.starts;
        const gfx_rect_t r = val(PG_SERVO, 0, 0);

        ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
        ticks(1.0f);
        follow(false);
        CHECK_EQ(g_rig.target, 0u);
        ticks(0.5f);
        CHECK(kst_panel_pressed());
        CHECK_STR_EQ(band(), "");
        if (back != 0) {
            follow(true);
        }
        ticks(1.0f);
        ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
        rig_frames(5);
        CHECK_EQ(g_rig.starts != starts, back != 0);
        CHECK_STR_EQ(band(), back != 0 ? "" : TR(OUT_PORT_NOT_READ));
    }
}

/* Unread with no finger down: grey, and a press begins nothing and names no
 * reason that is not known. */
TEST_CASE(an_unread_page_greys_connect_without_a_reason)
{
    band_live();
    bench(WHY_NONE, true);
    follow(false);
    tick(0.02f);
    const gfx_rect_t r = val(PG_SERVO, 0, 0);

    CHECK_EQ(connect_px(), ui_button_off_fill());
    servo_screen_show_fn(SERVO_FN_KST);
    CHECK_STR_EQ(ready_start_why(), TR(OUT_PORT_NOT_READ));
    CHECK_EQ(ready_reds(), 1u);
    ready_judge();
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
    CHECK(!kst_panel_pressed());
    CHECK_STR_EQ(band(), "");
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
    CHECK_STR_EQ(status(0), TR(OUT_PORT_NOT_READ));
}

/* The port's FUNC asked for and not written yet: the IOmcu's TARGET is 0
 * meanwhile, and the press names what the ask waits on. */
TEST_CASE(an_ask_for_the_ports_function_is_named_while_it_waits)
{
    band_live();
    bench(WHY_NONE, true);
    CHECK(port_view_ask(0u, PROG_LINK_ASK_FUNC, LINK_PG_FN_DSHOT150));
    follow(true);                       /* the control task takes it */
    follow(true);                       /* TARGET goes to 0 for it   */
    CHECK_EQ(g_rig.target, 0u);
    tick(0.02f);
    const gfx_rect_t r = val(PG_SERVO, 0, 0);

    CHECK_EQ(connect_px(), ui_button_off_fill());
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1);
    CHECK_STR_EQ(band(), TR(OUT_PORT_ASK_WAIT));
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 1);
    CHECK_STR_EQ(status(0), TR(OUT_PORT_ASK_WAIT));
    prog_session_t ps;
    char tag[96];

    kst_panel_session(&ps);
    CHECK(ps.port_why != NULL);
    (void)ready_tag(ps.port_why, tag, sizeof(tag));
    CHECK_STR_EQ(tag, TR(RDY_TAG_WAIT_SAFE));
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
}

/* ARMED changes nothing else the overlay shows: the button alone is drawn
 * again as its reason comes and goes. */
TEST_CASE(a_reason_that_comes_or_goes_repaints)
{
    bench(WHY_NONE, true);
    show();
    for (int armed = 1; armed >= 0; --armed) {
        const uint32_t rev = kst_panel_revision();

        rig_frames(5);
        tick(0.02f);
        CHECK_EQ(kst_panel_revision(), rev);
        g_rig.armed = armed != 0;
        rig_frames(5);
        tick(0.02f);
        CHECK(kst_panel_revision() != rev);
    }
}

/** @brief The READY card's PORT row now.  @return it */
static rdy_row_t port_row(void)
{
    rdy_row_t r;

    memset(&r, 0, sizeof(r));
    CHECK(ready_row(prog_ready_at(PRR_PORT), &r));
    return r;
}

/** @brief The drive as the control task tells the screen. */
static void drive(void)
{
    const prog_link_drive_t d = prog_link_drive(&pg.link);

    servo_screen_set_drive(d.target, d.pin, d.pwm);
}

/* The drive names the port chosen, with its pin gone as with it. */
TEST_CASE(the_ready_cards_port_row_is_red_without_a_pin)
{
    char tag[32];

    fresh_screen();
    pgr_up(RIG_PIN);
    CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
    follow(true);
    drive();
    go(SERVO_FN_KST);
    rig_frames(5);
    CHECK_EQ(port_row().st, RDY_OK);
    page_why(WHY_NO_PIN);
    drive();
    const rdy_row_t r = port_row();

    CHECK_EQ(r.st, RDY_BAD);
    snprintf(tag, sizeof(tag), "%s", TR(RDY_TAG_NO_PIN));
    CHECK_STR_EQ(r.value, tag);
    CHECK(r.why != NULL && strcmp(r.why, said_for(WHY_NO_PIN)) == 0);
}

/** @brief The card's SERVO row, red with @p why, and START's own word for
 *         it.  @param why the text @param st the state behind it */
static void servo_red(const char *why, kst_prog_state_t st)
{
    rdy_row_t r;

    CHECK_EQ(kst_prog_state(M), st);
    CHECK(ready_row(PRR_SERVO, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(r.why, why);
    CHECK_STR_EQ(ready_start_why(), why);
    CHECK_EQ(ready_reds(), 1u);
    ready_judge();
}

/* No link, the page not read yet and an IOmcu without the page: CONNECT is
 * grey with each, so SERVO is red; on OUTPUTS PORT is red beside it. */
TEST_CASE(a_session_that_cannot_answer_is_red_on_the_card)
{
    fresh();
    pgr_up(RIG_PIN);
    follow(true);
    servo_screen_show_fn(SERVO_FN_KST);
    servo_red(TR(KP_ST_DOWN), KST_PROG_DOWN);
    kst_link_came_up(&g_rig.link, LINK_PROTOCOL_MINOR);
    kst_prog_feed_t f;
    rig_feed_now(&f);           /* before the first exchange */
    kst_panel_feed(&f);
    servo_red(TR(KP_STATE_SYNC), KST_PROG_SYNC);
    fresh();
    pgr_up(RIG_PIN);
    CHECK(rig_link_up((uint16_t)(LINK_MINOR_KST - 1u)));
    follow(true);
    servo_screen_show_fn(SERVO_FN_KST);
    servo_red(TR(KP_ST_NO_PAGE), KST_PROG_NO_PAGE);
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK_STR_EQ(ready_start_why(), TR(KP_NEED_TARGET_2));
    CHECK_EQ(ready_reds(), 2u);
    ready_judge();
}

/* The PD mini on at 4.00V: red for CONNECT, and it says that it is on; a tap
 * still switches it off.  On OUTPUTS the row waits on PORT and says so
 * too. */
TEST_CASE(a_supply_that_is_on_says_so_though_it_is_refused)
{
    rdy_row_t r;

    bench(WHY_LOW_SUPPLY, true);
    servo_screen_show_fn(SERVO_FN_KST);
    supply_screen_set_output(true);
    CHECK(ready_row(PRR_SUPPLY, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(r.value, "ON: BELOW 4.8V");
    CHECK(r.on);
    CHECK(r.taps_off);
    ready_judge();
    settings_set(SET_SERVO_TARGET, 0.0f);
    servo_screen_set_drive(0u, 0u, false);
    CHECK(ready_row(PRR_SUPPLY, &r));
    CHECK_STR_EQ(r.label, "PD MINI");
    CHECK(strncmp(r.value, "ON", 2u) == 0);
    CHECK(r.on);
    supply_screen_set_output(false);
    CHECK(ready_row(PRR_SUPPLY, &r));
    CHECK(!r.on);
}

int main(void)
{
    RUN(no_green_connect_whose_first_check_fails);
    RUN(a_pin_lost_under_the_hold_ends_it_with_the_reason);
    RUN(an_unread_page_ends_no_hold_and_is_looked_at_again_at_its_end);
    RUN(an_unread_page_greys_connect_without_a_reason);
    RUN(an_ask_for_the_ports_function_is_named_while_it_waits);
    RUN(a_reason_that_comes_or_goes_repaints);
    RUN(the_ready_cards_port_row_is_red_without_a_pin);
    RUN(a_session_that_cannot_answer_is_red_on_the_card);
    RUN(a_supply_that_is_on_says_so_though_it_is_refused);
    free(fb);
    return test_summary("kst_connect_grey");
}
