/**
 * @file
 * @brief The ports' 5V on SERVO, which shows no PROG 5V box: KST's supply
 *        row switches it off or names the lock; the ON RUDDER AUTO's ARM +
 *        START asks (prog5v_box_ask_on()) is SERVO's until SERVO is left;
 *        the hub names it and its reading in its footer.  The box's hold,
 *        lock, slide and
 *        stop are SUPPLY's (test_prog5v_supply, test_prog5v_box); ARM's
 *        5V across SERVO's screens is test_servo_drive_ready's.
 *
 * Cases:
 * - kst_supply_row_switches_the_5v_off_or_says_why
 * - an_output_that_is_on_goes_off_at_the_press_with_outputs_chosen
 * - the_5v_rudder_autos_hold_asks_is_servos_and_goes_with_the_hub
 * - the_hub_names_prog_5v_on_in_its_footer
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_screen_rig.h"

#include "out_bind.h"
#include "prog5v_box.h"
#include "servo_ready_int.h"
#include "supply_screen.h"
#include "ui_board.h"
#include "ui_footer.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

enum { ST_OFF = 2, ST_ON = 3 };

/* SERVO fresh on a board that switches the ports' 5V, which reads
 * @p state with no port holding it. */
static void fresh_p5(uint8_t state)
{
    prog5v_box_reset();
    ui_text_set_language(UI_LANG_EN);
    prog5v_box_publish(state, 21u, (uint8_t)PROG5V_HELD_NONE);
    fresh();
    ui_router_set_alert(NULL);
}

static bool asked_off(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.off && !c.on;
}

static bool asked_on(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.on && !c.off && c.by == PROG5V_BY_SERVO;
}

/* KST's READY card row @p i: its middle tapped. */
static void tap_kst_row(int i)
{
    const gfx_rect_t r = ready_row_rect(i);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

/*
 * No SERVO screen shows the PROG 5V box.  On the rbmod carrier KST's
 * supply row names PROG 5V: read ON it is a safe control and a tap asks
 * OFF; held by a port a tap says why and asks nothing; read OFF it reads
 * ON AT CONNECT and a tap switches nothing on.
 */
TEST_CASE(kst_supply_row_switches_the_5v_off_or_says_why)
{
    fresh_p5(ST_ON);
    ui_board_set(OUTBIND_BOARD_RBMOD);
    servo_screen_set_drive(1u, 13u, false);
    go(SERVO_FN_KST);
    scr->tick(0.02f);
    rdy_row_t r;
    CHECK(ready_row((int)PRR_SUPPLY, &r));
    CHECK_STR_EQ(r.label, "PROG 5V");
    CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
    const gfx_rect_t a = ready_row_rect((int)PRR_SUPPLY);
    CHECK(scr->safe_at(a.x + a.w / 2, a.y + a.h / 2));
    while (prog5v_box_poll_cmd(NULL)) { }
    tap_kst_row((int)PRR_SUPPLY);
    CHECK(asked_off());
    /* PROG PORT 1 holds it: the lock's reason, no OFF. */
    prog5v_box_publish(ST_ON, 21u, 0u);
    scr->tick(0.02f);
    ui_router_set_alert(NULL);
    tap_kst_row((int)PRR_SUPPLY);
    CHECK(!prog5v_box_poll_cmd(NULL));
    CHECK(ui_router_alert() != NULL);
    if (ui_router_alert() != NULL) {
        CHECK_STR_EQ(ui_router_alert(), ui_tr(TX_P5_LOCKED));
    }
    /* Read OFF: amber, and a tap asks for nothing. */
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    CHECK(ready_row((int)PRR_SUPPLY, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_SEQ);
    CHECK_STR_EQ(r.value, TR(PRR_AT_CONNECT));
    CHECK(!scr->safe_at(a.x + a.w / 2, a.y + a.h / 2));
    tap_kst_row((int)PRR_SUPPLY);
    CHECK(!prog5v_box_poll_cmd(NULL));
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
}

/**
 * @brief A press on the supply row of @p fn with OUTPUTS chosen: what it
 *        asks of the two outputs before the finger lifts, and that the
 *        release asks nothing.
 * @param pd_off whether the PD mini's OFF is asked
 * @param p5_off whether PROG 5V's OFF is asked
 */
static void outputs_press(bool pd_off, bool p5_off)
{
    const gfx_rect_t a = ready_row_rect(prog_ready_at(PRR_SUPPLY));
    const int x = a.x + a.w / 2, y = a.y + a.h / 2;
    supply_cmd_t sc;

    scr->tick(0.02f);
    CHECK_EQ(scr->safe_at(x, y), pd_off || p5_off);
    while (supply_screen_poll_cmd(NULL)) { }
    while (prog5v_box_poll_cmd(NULL)) { }
    ev(x, y, TOUCH_EVENT_DOWN, 1);
    const bool got = supply_screen_poll_cmd(&sc);
    CHECK_EQ(got, pd_off);
    CHECK(!got || (sc.off && !sc.on));
    CHECK_EQ(asked_off(), p5_off);
    ev(x, y, TOUCH_EVENT_UP, 1);
    CHECK(!supply_screen_poll_cmd(NULL));
    CHECK(!prog5v_box_poll_cmd(NULL));
}

/* OUTPUTS chosen, no session: a supply row that reads ON switches the
 * output it names off at the press, on KST and on HITEC, the PD mini first
 * where both are on; one that is off is named in the band and switches
 * nothing on. */
TEST_CASE(an_output_that_is_on_goes_off_at_the_press_with_outputs_chosen)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_KST, SERVO_FN_HITEC };

    for (size_t i = 0; i < sizeof(k_fn) / sizeof(k_fn[0]); ++i) {
        for (int on = 0; on < 4; ++on) {
            const bool pd = (on & 1) != 0, p5 = (on & 2) != 0;
            rdy_row_t r;

            fresh_p5(p5 ? ST_ON : ST_OFF);
            ui_board_set(OUTBIND_BOARD_RBMOD);
            servo_screen_set_drive(0u, 0u, false);
            go(k_fn[i]);
            supply_screen_set_output(pd);
            CHECK(ready_row(prog_ready_at(PRR_SUPPLY), &r));
            CHECK_STR_EQ(r.label, pd ? "PD MINI" : p5 ? "PROG 5V" : "SUPPLY");
            CHECK_EQ(r.on, on != 0);
            outputs_press(pd, p5 && !pd);
            CHECK_EQ(ui_router_alert() != NULL, on == 0);
        }
    }
    supply_screen_set_output(false);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
}

/* The ON ARM + START's sequence asks on RUDDER AUTO is SERVO's, as the
 * box's hold: it stays from RUDDER AUTO to the hub and LIVE, and goes off
 * when SERVO is left; an OFF asked in the same poll stands over it. */
TEST_CASE(the_5v_rudder_autos_hold_asks_is_servos_and_goes_with_the_hub)
{
    fresh_p5(ST_OFF);
    ui_router_goto(SCREEN_SERVO_RAUTO);
    scr = servo_fn_screen(SERVO_FN_RAUTO);
    prog5v_box_ask_on(PROG5V_BY_SERVO);
    CHECK(asked_on());
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    static const ui_screen_id_t k_way[] = {
        SCREEN_SERVO, SCREEN_SERVO_LIVE, SCREEN_SERVO, SCREEN_SERVO_RAUTO,
    };
    for (size_t i = 0; i < sizeof(k_way) / sizeof(k_way[0]); ++i) {
        ui_router_goto(k_way[i]);
        CHECK_EQ(ui_router_current(), k_way[i]);
        CHECK(!prog5v_box_poll_cmd(NULL));
    }
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_OVERVIEW);
    CHECK(asked_off());
    /* An OFF and an ON in one poll: the OFF. */
    prog5v_box_ask_off(PROG5V_BY_SERVO);
    prog5v_box_ask_on(PROG5V_BY_SERVO);
    CHECK(asked_off());
}

/* The hub shows no PROG 5V box: while the ports' 5V reads ON, PROG 5V ON
 * and the INA3221 channel's reading stand in the footer's middle slot in
 * red behind a bolt, `--V --A` without one; OFF leaves the slot empty. */
static int hold_slot_red_pixels(void)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_HOLD);
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += gfx_pixel_get(&cv, x, y) == ui_theme_color(UI_C_DANGER);
        }
    }
    return n;
}

/* Whether the slot's red pixels are a bolt's and @p t's, centered in the
 * 12 x 24 face. */
static bool hold_slot_reads(const char *t)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_HOLD);
    want_fresh();
    gfx_fill_rect(&want_cv, r.x, r.y, r.w, r.h, 0u);
    const gfx_color_t red = ui_theme_color(UI_C_DANGER);
    const int x0 = r.x + (r.w - 16 - gfx_text_width(&gfx_font_12x24, t, 1)) / 2;
    ui_bolt(&want_cv, x0 + 5, r.y + r.h / 2, red);
    gfx_text(&want_cv, x0 + 16, r.y + (r.h - 24) / 2, t, &gfx_font_12x24, red,
             1);
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            if ((gfx_pixel_get(&cv, x, y) == red)
                != (gfx_pixel_get(&want_cv, x, y) == red)) {
                return false;
            }
        }
    }
    return true;
}

TEST_CASE(the_hub_names_prog_5v_on_in_its_footer)
{
    fresh_p5(ST_ON);
    go(SERVO_FN_HUB);
    scr->render(&cv, 0);
    CHECK(hold_slot_red_pixels() > 100);
    CHECK(hold_slot_reads("PROG 5V ON --V --A"));
    /* A window: its reading, repainted without a call for it. */
    prog5v_box_reading(true, 5020u, 120, 1u);
    scr->tick(0.02f);
    scr->render(&cv, 0);
    CHECK(hold_slot_reads("PROG 5V ON 5.02V 0.120A"));
    ui_text_set_language(UI_LANG_DE);
    servo_invalidate();
    scr->render(&cv, 0);
    CHECK(hold_slot_reads("PROG 5V EIN 5.02V 0.120A"));
    ui_text_set_language(UI_LANG_EN);
    servo_invalidate();
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    scr->tick(0.02f);
    scr->render(&cv, 0);
    CHECK_EQ(hold_slot_red_pixels(), 0);
}

int main(void)
{
    RUN(kst_supply_row_switches_the_5v_off_or_says_why);
    RUN(an_output_that_is_on_goes_off_at_the_press_with_outputs_chosen);
    RUN(the_5v_rudder_autos_hold_asks_is_servos_and_goes_with_the_hub);
    RUN(the_hub_names_prog_5v_on_in_its_footer);
    return test_summary("prog5v_servo");
}
