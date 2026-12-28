/**
 * @file
 * @brief The PROG 5V box on SUPPLY's LIVE task: drawn in the output card's
 *        head, its hold, its lock, a stop, a port taking the 5V and
 *        leaving the screen.
 *
 * Cases:
 * - the_box_draws_on_live_and_its_hold_asks_on_at_2000ms
 * - a_press_while_a_port_holds_the_5v_says_why
 * - a_slide_off_a_stop_or_a_port_taking_it_ends_the_hold
 * - leaving_supply_switches_off_what_its_box_switched_on
 * - a_5v_of_nobodys_goes_off_as_a_page_of_it_is_left
 * - what_works_off_a_5v_of_nobodys_keeps_it_on
 * - a_5v_that_goes_off_with_a_leave_is_asked_once
 * - both_supplies_of_nobodys_are_named_in_one_line
 *
 * SPDX-License-Identifier: MIT
 */

#include "supply_screen_rig.h"

#include "prog5v_box.h"
#include "rx_pass_map.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

/* PROG 5V's button, mirrored from supply_screen_int.h: the box ends at the
 * left card's inner edge, x 618, and stands PROG5V_BOX_H over the legend
 * at y 126; the button is its right end. */
#define P5_BTN_X (618 - PROG5V_BOX_BTN_W / 2)
#define P5_BTN_Y (126 - PROG5V_BOX_H / 2)

enum { ST_UNKNOWN = 1, ST_OFF = 2, ST_ON = 3 };

/* SUPPLY fresh on a board that switches the ports' 5V, which reads
 * @p state with no port holding it. */
static void fresh_p5(uint8_t state)
{
    prog5v_box_reset();
    ui_text_set_language(UI_LANG_EN);
    prog5v_box_publish(state, 21u, (uint8_t)PROG5V_HELD_NONE);
    fresh();
    ui_router_set_alert(NULL);
    scr->tick(0.02f);
}

static int p5x(void) { return P5_BTN_X; }
static int p5y(void) { return P5_BTN_Y; }

static void ticks(int n, float dt_s)
{
    for (int i = 0; i < n; ++i) {
        scr->tick(dt_s);
    }
}

static bool asked_on(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.on && !c.off
           && c.by == PROG5V_BY_SUPPLY;
}

static bool asked_off(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.off && !c.on;
}

TEST_CASE(the_box_draws_on_live_and_its_hold_asks_on_at_2000ms)
{
    fresh_p5(ST_OFF);
    scr->render(&cv, 0);
    CHECK_EQ(gfx_pixel_get(&cv, p5x() - 50, p5y() - 20),
             ui_theme_color(UI_C_OK));
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    ticks(7, 0.25f);
    scr->tick(0.249f);                        /* 1,999ms */
    CHECK(!prog5v_box_poll_cmd(NULL));
    scr->tick(0.001f);                        /* 2,000ms */
    CHECK(asked_on());
    ev(p5x(), p5y(), TOUCH_EVENT_UP, 1);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* Read ON: a tap asks OFF. */
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    tap(p5x(), p5y());
    CHECK(asked_off());
    /* The switch gone: the card is drawn again without the box. */
    prog5v_box_publish(0u, 0u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    scr->render(&cv, 0);
    CHECK(gfx_pixel_get(&cv, p5x() - 50, p5y() - 20)
          != ui_theme_color(UI_C_OK));
}

TEST_CASE(a_press_while_a_port_holds_the_5v_says_why)
{
    fresh_p5(ST_ON);
    prog5v_box_publish(ST_ON, 21u, 3u);       /* PROG PORT 4 holds it */
    scr->tick(0.02f);
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_alert() != NULL);
    CHECK_STR_EQ(ui_router_alert(), ui_tr(TX_P5_LOCKED));
    ev(p5x(), p5y(), TOUCH_EVENT_UP, 1);
    ticks(10, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* Not read, with no port on it: that reason, not a programmer's. */
    ui_router_set_alert(NULL);
    prog5v_box_publish(ST_UNKNOWN, 21u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_alert() != NULL);
    CHECK_STR_EQ(ui_router_alert(), ui_tr(TX_P5_NOT_READ));
    ev(p5x(), p5y(), TOUCH_EVENT_UP, 1);
    ticks(10, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
}

TEST_CASE(a_slide_off_a_stop_or_a_port_taking_it_ends_the_hold)
{
    fresh_p5(ST_OFF);
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    ticks(4, 0.25f);
    ev(p5x(), p5y() + PROG5V_BOX_H, TOUCH_EVENT_MOVE, 1);
    ticks(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    ev(p5x(), p5y() + PROG5V_BOX_H, TOUCH_EVENT_UP, 1);
    /* A stop under the hold. */
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    ticks(4, 0.25f);
    supply_screen_cancel_on();
    ticks(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    ev(p5x(), p5y(), TOUCH_EVENT_UP, 1);
    /* A port takes the 5V under the hold. */
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    ticks(4, 0.25f);
    prog5v_box_publish(ST_OFF, 21u, 1u);
    scr->tick(0.02f);
    ticks(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    ev(p5x(), p5y(), TOUCH_EVENT_UP, 1);
}

TEST_CASE(leaving_supply_switches_off_what_its_box_switched_on)
{
    fresh_p5(ST_OFF);
    ev(p5x(), p5y(), TOUCH_EVENT_DOWN, 1);
    ticks(8, 0.25f);
    CHECK(asked_on());
    ev(p5x(), p5y(), TOUCH_EVENT_UP, 1);
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    scr->leave();
    CHECK(asked_off());
}

/** @brief A panel started again beside a 5V that is on: nobody's. */
static void nobodys_5v(void)
{
    fresh_p5(ST_ON);
    prog5v_box_set_on_coming(false);        /* the application's frame */
    ui_router_set_notice(NULL);
}

/** @brief The IOmcu took the OFF, and the frame after. */
static void reads(uint8_t state, uint8_t held)
{
    prog5v_box_publish(state, 21u, held);
    prog5v_box_set_on_coming(false);
}

/** @brief Whether the band shows the text. */
static bool says(const char *text)
{
    const char *t = ui_router_alert();
    return t != NULL && strcmp(t, text) == 0;
}

TEST_CASE(a_5v_of_nobodys_goes_off_as_a_page_of_it_is_left)
{
    static const prog5v_by_t k_by[] = { PROG5V_BY_SUPPLY, PROG5V_BY_SERVO,
                                        PROG5V_BY_RECEIVER };
    for (size_t i = 0u; i < sizeof(k_by) / sizeof(k_by[0]); ++i) {
        nobodys_5v();
        prog5v_box_entered(k_by[i]);
        ticks(5, 0.02f);
        CHECK(!prog5v_box_poll_cmd(NULL));  /* not at its entry, not in it */
        prog5v_box_left(k_by[i]);
        CHECK(asked_off());
        reads(ST_ON, (uint8_t)PROG5V_HELD_NONE);
        CHECK(!says(TR(P5_NOBODYS_OFF)));   /* it reads on still */
        reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE);
        CHECK(says(TR(P5_NOBODYS_OFF)));
    }
    /* The screen itself, both languages. */
    nobodys_5v();
    ui_text_set_language(UI_LANG_DE);
    scr->leave();
    CHECK(asked_off());
    reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE);
    CHECK(says(TR(P5_NOBODYS_OFF)));
    ui_text_set_language(UI_LANG_EN);
    /* A screen's own 5V: gone with its screen, without the line, and left
     * alone by another's leave. */
    fresh_p5(ST_OFF);
    ui_router_set_notice(NULL);
    prog5v_box_ask_on(PROG5V_BY_SERVO);
    CHECK(prog5v_box_poll_cmd(NULL));
    reads(ST_ON, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_left(PROG5V_BY_SUPPLY);
    CHECK(!prog5v_box_poll_cmd(NULL));
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(asked_off());
    reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE);
    CHECK(!says(TR(P5_NOBODYS_OFF)));
}

/* A port that holds it, a session, PASS-THROUGH on or not known to have
 * ended, a board whose 5V is fixed or not read, a 5V that is off: no OFF.
 * The next leave after it switches it off. */
TEST_CASE(what_works_off_a_5v_of_nobodys_keeps_it_on)
{
    rx_pass_feed_t none;
    memset(&none, 0, sizeof(none));
    for (int k = 0; k < 7; ++k) {
        nobodys_5v();
        rx_pass_feed_t f = none;
        f.enabled = k == 2;
        f.fed_may = k == 3 ? 1u : 0u;
        rxp_ui_feed(&f);
        switch (k) {
        case 0: reads(ST_ON, 1u); break;
        case 1: reads(ST_ON, (uint8_t)PROG5V_HELD_SOME); break;
        case 4: reads(0u, (uint8_t)PROG5V_HELD_NONE); break;
        case 5: reads(1u, (uint8_t)PROG5V_HELD_NONE); break;
        case 6: reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE); break;
        default: break;
        }
        prog5v_box_left(PROG5V_BY_SUPPLY);
        reads(k >= 4 ? ST_OFF : ST_ON, (uint8_t)PROG5V_HELD_NONE);
        if (prog5v_box_poll_cmd(NULL) || says(TR(P5_NOBODYS_OFF))) {
            T_FAIL("%d: switched off", k);
        }
        rxp_ui_feed(&none);
        reads(ST_ON, (uint8_t)PROG5V_HELD_NONE);
        prog5v_box_left(PROG5V_BY_SUPPLY);
        CHECK(asked_off());
    }
    /* A session makes it SERVO's as it is seen, whichever page is left. */
    nobodys_5v();
    prog5v_box_set_session(PROG5V_SES_KST, true);
    prog5v_box_left(PROG5V_BY_SUPPLY);
    CHECK(!prog5v_box_poll_cmd(NULL));
}

TEST_CASE(a_5v_that_goes_off_with_a_leave_is_asked_once)
{
    nobodys_5v();
    prog5v_box_left(PROG5V_BY_SUPPLY);
    CHECK(asked_off());
    reads(ST_ON, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_left(PROG5V_BY_RECEIVER);
    CHECK(!prog5v_box_poll_cmd(NULL));      /* on its way */
    reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE);
    /* On again by another hand: the next leave asks again. */
    reads(ST_ON, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_left(PROG5V_BY_RECEIVER);
    CHECK(asked_off());
    /* A stop in between has its own word. */
    ui_router_set_notice(NULL);
    ui_router_set_alert(NULL);
    supply_screen_cancel_on();
    reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE);
    CHECK(!says(TR(P5_NOBODYS_OFF)));
}

TEST_CASE(both_supplies_of_nobodys_are_named_in_one_line)
{
    for (int first = 0; first < 2; ++first) {
        nobodys_5v();
        supply_screen_set_output(true);
        ui_router_set_notice(NULL);
        scr->leave();
        CHECK(asked_off());
        for (int k = 0; k < 2; ++k) {
            if (k == first) {
                supply_screen_set_output(false);
            } else {
                reads(ST_OFF, (uint8_t)PROG5V_HELD_NONE);
            }
        }
        CHECK(says(TR(SUP_P5_NOBODYS_OFF)));
    }
    /* One alone afterwards has its own line again. */
    supply_screen_set_output(true);
    supply_screen_left(SUPPLY_BY_SUPPLY);
    supply_screen_set_output(false);
    CHECK(says(TR(SUP_NOBODYS_OFF)));
}

int main(void)
{
    RUN(the_box_draws_on_live_and_its_hold_asks_on_at_2000ms);
    RUN(a_press_while_a_port_holds_the_5v_says_why);
    RUN(a_slide_off_a_stop_or_a_port_taking_it_ends_the_hold);
    RUN(leaving_supply_switches_off_what_its_box_switched_on);
    RUN(a_5v_of_nobodys_goes_off_as_a_page_of_it_is_left);
    RUN(what_works_off_a_5v_of_nobodys_keeps_it_on);
    RUN(a_5v_that_goes_off_with_a_leave_is_asked_once);
    RUN(both_supplies_of_nobodys_are_named_in_one_line);
    return test_summary("prog5v_supply");
}
