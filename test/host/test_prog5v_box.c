/**
 * @file
 * @brief The PROG 5V box (shared/ui/supply/prog5v_box.c): the programming
 *         ports' own 5V on the rbmod carrier, GPIO 21.
 *
 * Under test: no box without the switch; PROG 5V ON asks ON after a hold of
 * 2,000ms and not after 1,999ms, once, and a release after it asks nothing
 * more; a hold let go early or slid off asks nothing; PROG 5V OFF is a tap
 * that lifts on the button; the button takes no press while the supply is
 * NOT READ or a port holds it, and a port taking it ends a hold; the hold
 * reaches with the read ON and lets go with OFF; an OFF asked stands over
 * an ON in the same poll; leaving the screen that switched it on asks OFF,
 * leaving another does not, and leaving while a port holds it asks OFF as
 * the port lets go or in the gap of a power cycle, which the owner stands
 * over; a 5V a session of SERVO's switched on is SERVO's; the
 * lines in EN and DE, the reading rounded with its watts, a negative
 * current, none; the box drawn inside its rect, under a hold and without
 * the switch; its plot one point a window, drawn inside the box; NULL
 * arguments and a press dropped without its UP; a hold let go at 1,999ms
 * shows HOLD_HINT_PROG5V on the band, one at 2,000ms does not.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "bolt_look.h"
#include "greatest.h"

#include "guard_canvas.h"
#include "prog5v_box.h"
#include "settings.h"
#include "splash_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

enum { ST_UNKNOWN = 1, ST_OFF = 2, ST_ON = 3 };

#define BOX_R ((gfx_rect_t){ 648, 160, 356, PROG5V_BOX_H })

static prog5v_box_t b;

/* The supply read @p state, no port holding it; a fresh box on SERVO. */
static void fresh(uint8_t state)
{
    prog5v_box_reset();
    ui_text_set_language(UI_LANG_EN);
    prog5v_box_publish(state, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_init(&b, BOX_R, PROG5V_BY_SERVO);
}

/* The button's center. */
static int bx(void) { const gfx_rect_t r = prog5v_box_button(&b); return r.x + r.w / 2; }
static int by_(void) { const gfx_rect_t r = prog5v_box_button(&b); return r.y + r.h / 2; }

/* An UP at (@p x, @p y), a tap or not. */
static void lift(prog5v_box_t *bx_, int x, int y, bool tap)
{
    const touch_event_t up = {
        .type  = TOUCH_EVENT_UP,
        .point = { .x = (int16_t)x, .y = (int16_t)y },
        .flags = tap ? 0u : TOUCH_FLAG_NO_TAP,
    };
    prog5v_box_release(bx_, &up);
}

/* Ticks of @p s seconds, @p n of them. */
static void tick_n(int n, float s)
{
    for (int i = 0; i < n; ++i) {
        prog5v_box_tick(&b, s);
    }
}

/* An ON asked and then dropped: the button turns from PROG 5V OFF back to
 * ON, and the box's picture moves with it. */
TEST_CASE(an_on_dropped_redraws_the_button)
{
    fresh(ST_OFF);
    tick_n(1, 0.02f);
    prog5v_box_set_on_coming(true);
    tick_n(1, 0.02f);
    CHECK(prog5v_box_stops());
    const uint32_t rev = b.rev;
    prog5v_box_set_on_coming(false);
    tick_n(1, 0.02f);
    CHECK(!prog5v_box_stops());
    CHECK(b.rev != rev);
}

/* Whether the boxes asked ON (and nothing else) since the last poll. */
static bool asked_on(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.on && !c.off;
}

static bool asked_off(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.off && !c.on;
}

TEST_CASE(no_box_without_the_switch)
{
    fresh(0u);
    CHECK(!prog5v_box_shown());
    CHECK(!prog5v_box_live());
    CHECK(!prog5v_box_press(&b));
    char buf[48];
    CHECK_STR_EQ(prog5v_box_text(0, buf, sizeof(buf)), "");
    CHECK_STR_EQ(prog5v_box_text(0, NULL, 0u), "");
    CHECK(!prog5v_box_press(NULL));
    prog5v_box_init(NULL, BOX_R, PROG5V_BY_SERVO);
    CHECK_EQ(prog5v_box_button(NULL).w, 0);
}

TEST_CASE(on_is_a_hold_of_2000ms_not_1999ms)
{
    fresh(ST_OFF);
    CHECK(prog5v_box_shown());
    CHECK(prog5v_box_press(&b));
    /* 7 frames of 250ms and one of 249ms: 1,999ms. */
    tick_n(7, 0.25f);
    prog5v_box_tick(&b, 0.249f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* 1ms more: 2,000ms, ON once. */
    prog5v_box_tick(&b, 0.001f);
    CHECK(asked_on());
    CHECK(b.hold.flash_ms > 0);               /* fired: the flash */
    tick_n(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* The release of the press that fired asks nothing, ON read or not. */
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(b.hold.flash_ms, 0);             /* reached: no second one */
    lift(&b, bx(), by_(), true);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* A frame counts 250ms at most: one long frame is no hold. */
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    prog5v_box_tick(&b, 5.0f);
    CHECK(!prog5v_box_poll_cmd(NULL));
}

TEST_CASE(a_hold_let_go_or_slid_off_asks_nothing)
{
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    tick_n(7, 0.25f);
    lift(&b, bx(), by_(), true);
    tick_n(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* Slid off the button: over, and back on resumes nothing. */
    CHECK(prog5v_box_press(&b));
    tick_n(4, 0.25f);
    CHECK(!prog5v_box_drag(&b, bx(), by_()));
    CHECK(prog5v_box_drag(&b, bx(), by_() - PROG5V_BOX_H));
    CHECK(!b.pressed);
    tick_n(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* A touch loss drops a hold. */
    CHECK(prog5v_box_press(&b));
    tick_n(7, 0.25f);
    prog5v_box_cancel(&b);
    tick_n(8, 0.25f);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* A hold completed in one frame, a touch loss found in the next before
     * the poll: the ON goes with the gesture. */
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    prog5v_box_cancel(&b);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* An OFF asked stays through a cancel; another screen's ON stays. */
    fresh(ST_ON);
    CHECK(prog5v_box_press(&b));
    lift(&b, bx(), by_(), true);
    prog5v_box_cancel(&b);
    CHECK(asked_off());
    fresh(ST_OFF);
    prog5v_box_t other;
    prog5v_box_init(&other, BOX_R, PROG5V_BY_SUPPLY);
    CHECK(prog5v_box_press(&other));
    for (int i = 0; i < 8; ++i) {
        prog5v_box_tick(&other, 0.25f);
    }
    prog5v_box_cancel(&b);
    CHECK(asked_on());
}

TEST_CASE(off_is_asked_on_the_press)
{
    fresh(ST_ON);
    /* The press asks OFF at once; no hold, and the lift asks nothing. */
    CHECK(prog5v_box_press(&b));
    CHECK(asked_off());
    tick_n(12, 0.25f);
    lift(&b, bx(), by_(), true);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* Lifted off the button, or an UP that is no tap: the OFF of the
     * press stands. */
    CHECK(prog5v_box_press(&b));
    lift(&b, bx(), by_() + PROG5V_BOX_H, true);
    CHECK(asked_off());
    CHECK(prog5v_box_press(&b));
    lift(&b, bx(), by_(), false);
    CHECK(asked_off());
    /* Slid off the button before the lift: the same. */
    CHECK(prog5v_box_press(&b));
    (void)prog5v_box_drag(&b, bx(), by_() + PROG5V_BOX_H);
    lift(&b, bx(), by_() + PROG5V_BOX_H, true);
    CHECK(asked_off());
    /* A port that holds the supply: the press is not taken and asks
     * nothing, the session's own LEAVE switches it. */
    prog5v_box_publish(ST_ON, 21u, 1u);
    CHECK(!prog5v_box_press(&b));
    CHECK(!prog5v_box_poll_cmd(NULL));
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    /* An OFF asked stands over an ON in the same poll. */
    CHECK(prog5v_box_press(&b));
    lift(&b, bx(), by_(), true);
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    CHECK(asked_off());
}

TEST_CASE(the_button_is_locked_while_not_read_or_held)
{
    /* NOT READ: no press. */
    fresh(ST_UNKNOWN);
    CHECK(prog5v_box_shown());
    CHECK(!prog5v_box_live());
    CHECK(!prog5v_box_press(&b));
    /* A port holds it, off or on: no press, the line says which port. */
    fresh(ST_OFF);
    prog5v_box_publish(ST_OFF, 21u, 2u);
    CHECK(!prog5v_box_press(&b));
    prog5v_box_publish(ST_ON, 21u, 0u);
    CHECK(!prog5v_box_press(&b));
    char buf[48];
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "HELD BY PROG PORT 1");
    prog5v_box_publish(ST_ON, 21u, 3u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "HELD BY PROG PORT 4");
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_SOME);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "HELD BY A PROG PORT");
    ui_text_set_language(UI_LANG_DE);
    prog5v_box_publish(ST_ON, 21u, 1u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)),
                 "BELEGT VON PROG-PORT 2");
    ui_text_set_language(UI_LANG_EN);
    /* A port taking the supply under a hold ends it: no ON. */
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    tick_n(7, 0.25f);
    prog5v_box_publish(ST_OFF, 21u, 0u);
    tick_n(8, 0.25f);
    CHECK(!b.pressed);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* The supply going off under the finger (an error, a lost heartbeat)
     * ends the press of an OFF, whose OFF went on the press. */
    fresh(ST_ON);
    CHECK(prog5v_box_press(&b));
    CHECK(asked_off());
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    lift(&b, bx(), by_(), true);
    CHECK(!prog5v_box_poll_cmd(NULL));
}

TEST_CASE(leaving_the_screen_that_switched_it_on_switches_it_off)
{
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    CHECK(asked_on());
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    lift(&b, bx(), by_(), true);
    /* SUPPLY left: not its. */
    prog5v_box_left(PROG5V_BY_SUPPLY);
    prog5v_box_left(PROG5V_BY_NONE);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* SERVO left while a port holds it: the port's. */
    prog5v_box_publish(ST_ON, 21u, 0u);
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(!prog5v_box_poll_cmd(NULL));
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(asked_off());
    /* Once left, a second leave asks nothing. */
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* An ON collected and on its way, still read OFF: left, it is asked
     * off all the same. */
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    CHECK(asked_on());
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(asked_off());
    /* An ON asked and not yet read is left as well. */
    fresh(ST_OFF);
    prog5v_box_init(&b, BOX_R, PROG5V_BY_SUPPLY);
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    prog5v_box_left(PROG5V_BY_SUPPLY);
    CHECK(asked_off());
    /* Read OFF since (a programmer's session ended it): nobody's. */
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    CHECK(asked_on());
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(!prog5v_box_poll_cmd(NULL));
}

TEST_CASE(the_lines_name_the_pin_and_the_reading)
{
    char buf[48];
    fresh(ST_OFF);
    CHECK_STR_EQ(prog5v_box_text(0, buf, sizeof(buf)),
                 "PROG PORTS 5V, GPIO 21: OFF");
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "--V  --A");
    prog5v_box_reading(true, 5024u, 120, 1u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "5.02V  0.120A  0.60W");
    prog5v_box_reading(true, 4995u, -3, 2u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "5.00V  -0.003A  -0.01W");
    prog5v_box_reading(true, 0u, 0, 3u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "0.00V  0.000A  0.00W");
    prog5v_box_reading(true, 32767u, 32767, 4u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "32.77V  32.767A  1073.68W");
    prog5v_box_reading(false, 5000u, 1, 5u);
    CHECK_STR_EQ(prog5v_box_text(1, buf, sizeof(buf)), "--V  --A");
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    CHECK_STR_EQ(prog5v_box_text(0, buf, sizeof(buf)),
                 "PROG PORTS 5V, GPIO 21: ON");
    prog5v_box_publish(ST_UNKNOWN, 21u, (uint8_t)PROG5V_HELD_NONE);
    CHECK_STR_EQ(prog5v_box_text(0, buf, sizeof(buf)),
                 "PROG PORTS 5V, GPIO 21: UNKNOWN");
    ui_text_set_language(UI_LANG_DE);
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    CHECK_STR_EQ(prog5v_box_text(0, buf, sizeof(buf)),
                 "PROG-PORTS 5V, GPIO 21: AUS");
    CHECK_STR_EQ(TR(P5_ON), "PROG 5V EIN");
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(TR(P5_ON), "PROG 5V ON");
    CHECK_STR_EQ(TR(P5_OFF), "PROG 5V OFF");
}

/* The narrowest box, RECEIVER's: in every state and both languages the line
 * and the bolt of ON end 4px or more before the button, without the pin
 * where it has no room.  A wide box names the pin in every state. */
TEST_CASE(the_first_line_ends_before_the_button)
{
    static const unsigned k_states[] = { ST_UNKNOWN, ST_OFF, ST_ON };
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (size_t i = 0; i < sizeof(k_states) / sizeof(k_states[0]); ++i) {
            char buf[48];
            prog5v_box_t n;
            fresh((uint8_t)k_states[i]);
            ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
            prog5v_box_init(&n, (gfx_rect_t){ 15, 380, PROG5V_BOX_MIN_W,
                                              PROG5V_BOX_H },
                            PROG5V_BY_NONE);
            const int w = (k_states[i] == ST_ON ? UI_BOLT_W : 0)
                          + gfx_text_width(UI_FONT_FINE,
                                           prog5v_box_head(&n, buf,
                                                           sizeof(buf)), 1);
            CHECK(n.r.x + w + 4 <= prog5v_box_button(&n).x);
            CHECK_EQ(strstr(buf, "GPIO") != NULL, k_states[i] == ST_OFF);
            n.r.w = 500;
            CHECK(strstr(prog5v_box_head(&n, buf, sizeof(buf)), "GPIO 21")
                  != NULL);
        }
        char buf[48];
        prog5v_box_publish(0u, 0u, (uint8_t)PROG5V_HELD_NONE);
        CHECK_STR_EQ(prog5v_box_head(&b, buf, sizeof(buf)), "");
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_box_is_drawn_inside_its_rect)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(1024, 600)];
    guard_canvas_t g;
    gfx_canvas_t c;
    guard_canvas_init(&g, &c, px, 1024, 600);
    fresh(ST_OFF);
    prog5v_box_reading(true, 5010u, 80, 6u);
    prog5v_box_render(&b, &c);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    const uint32_t off = guard_canvas_sum(&g);
    prog5v_box_publish(ST_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    prog5v_box_render(&b, &c);
    CHECK(guard_canvas_sum(&g) != off);
    /* On: the bolt before its line, none while it is off. */
    const gfx_rect_t first = { BOX_R.x, BOX_R.y, 40, 24 };
    CHECK_EQ(bolts_in(&c, first), 1);
    /* Under a hold the button's fill moves toward the danger colour. */
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_tick(&b, 0.02f);
    prog5v_box_render(&b, &c);
    CHECK_EQ(bolts_in(&c, first), 0);
    const uint32_t idle = guard_canvas_sum(&g);
    CHECK(prog5v_box_press(&b));
    tick_n(4, 0.25f);
    CHECK(b.hold.held_s > 0.0f);
    prog5v_box_render(&b, &c);
    CHECK(guard_canvas_sum(&g) != idle);
    prog5v_box_cancel(&b);
    /* Held by a port: the second line in the warning colour. */
    prog5v_box_publish(ST_ON, 21u, 1u);
    prog5v_box_render(&b, &c);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    /* Without the switch: the ground only. */
    prog5v_box_publish(0u, 0u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_render(&b, &c);
    const gfx_rect_t btn = prog5v_box_button(&b);
    CHECK_EQ(gfx_pixel_get(&c, btn.x + btn.w / 2, btn.y + btn.h / 2),
             ui_theme_color(UI_C_PANEL));
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    /* The width the lines and the button need. */
    CHECK(BOX_R.w >= PROG5V_BOX_MIN_W);
    prog5v_box_render(NULL, &c);
    prog5v_box_render(&b, NULL);
}

/* The box's plot takes one point a window, a repeated value included,
 * none for a window it has, and draws right of the second line inside the
 * box. */
TEST_CASE(the_plot_takes_a_point_a_window)
{
    static ui_plot_t plot;
    static gfx_color_t px[GUARD_CANVAS_PIXELS(1024, 600)];
    guard_canvas_t g;
    gfx_canvas_t c;
    guard_canvas_init(&g, &c, px, 1024, 600);
    fresh(ST_ON);
    prog5v_box_plot_init(&plot);
    CHECK_EQ(plot.count, 3);
    prog5v_box_reading(true, 5000u, 200, 7u);
    prog5v_box_set_plot(&b, &plot);     /* window 7 is known: no point */
    uint32_t rev = b.rev;
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(plot.filled, 0);
    prog5v_box_reading(true, 5000u, 200, 8u);
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(plot.filled, 1);
    CHECK(b.rev != rev);
    CHECK_NEAR(ui_plot_sample(&plot, 0, 0), 5.0f, 0.001f);
    CHECK_NEAR(ui_plot_sample(&plot, 1, 0), 0.2f, 0.001f);
    CHECK_NEAR(ui_plot_sample(&plot, 2, 0), 1.0f, 0.001f);
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(plot.filled, 1);           /* the same window: no point */
    prog5v_box_reading(true, 5000u, 200, 9u);
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(plot.filled, 2);           /* the same value, a new window */
    /* No reading: no point. */
    prog5v_box_reading(false, 0u, 0, 10u);
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(plot.filled, 2);
    /* The plot inside SUPPLY's 392px box, right of line 2, left of the
     * button: 72 x 20px.  SERVO's 356px leaves it 36px, under the 48px it
     * takes. */
    const gfx_rect_t wide = { 226, 116, 392, PROG5V_BOX_H };
    prog5v_box_init(&b, wide, PROG5V_BY_SUPPLY);
    prog5v_box_set_plot(&b, &plot);
    prog5v_box_reading(true, 5000u, 900, 11u);
    prog5v_box_tick(&b, 0.02f);
    gfx_fill_rect(&c, 0, 0, 1024, 600, 0u);
    prog5v_box_render(&b, &c);
    const gfx_rect_t btn = prog5v_box_button(&b);
    CHECK_EQ(btn.x - 8 - (wide.x + PROG5V_BOX_PLOT_DX), 72);
    int lit = 0;
    for (int x = wide.x + PROG5V_BOX_PLOT_DX; x < btn.x - 8; ++x) {
        for (int y = wide.y + 26; y < wide.y + 46; ++y) {
            const gfx_color_t v = gfx_pixel_get(&c, x, y);
            lit += v == ui_theme_color(UI_C_VOLT)
                   || v == ui_theme_color(UI_C_CURR)
                   || v == ui_theme_color(UI_C_POWER);
        }
    }
    CHECK(lit > 0);
    /* German's input warning, 27 cells, leaves the plot 24px: none drawn,
     * nothing over the line. */
    ui_text_set_language(UI_LANG_DE);
    prog5v_box_publish_input(5100u);
    gfx_fill_rect(&c, 0, 0, 1024, 600, 0u);
    prog5v_box_render(&b, &c);
    lit = 0;
    for (int x = wide.x + PROG5V_BOX_PLOT_DX; x < btn.x - 8; ++x) {
        for (int y = wide.y + 26; y < wide.y + 46; ++y) {
            const gfx_color_t v = gfx_pixel_get(&c, x, y);
            lit += v == ui_theme_color(UI_C_VOLT)
                   || v == ui_theme_color(UI_C_POWER)
                   || v == ui_theme_color(UI_C_EDGE);
        }
    }
    CHECK_EQ(lit, 0);
    prog5v_box_publish_input(0u);
    ui_text_set_language(UI_LANG_EN);
    /* Without a plot or a box: nothing. */
    prog5v_box_set_plot(&b, NULL);
    prog5v_box_reading(true, 5000u, 900, 12u);
    prog5v_box_tick(&b, 0.02f);
    CHECK_EQ(plot.filled, 3);
    uint16_t seen = 0u;
    CHECK(!prog5v_box_follow(&plot, NULL));
    CHECK(prog5v_box_follow(NULL, &seen));
    CHECK_EQ(seen, 12u);
    prog5v_box_plot_init(NULL);
    prog5v_box_set_plot(NULL, &plot);
}

TEST_CASE(an_on_carries_the_cuts_published_as_its_hold_began)
{
    fresh(ST_OFF);
    prog5v_box_publish_cuts(7u);
    CHECK(prog5v_box_press(&b));
    tick_n(7, 0.25f);
    prog5v_box_publish_cuts(8u);              /* an error during the hold */
    prog5v_box_tick(&b, 0.25f);               /* 2,000ms */
    prog5v_cmd_t c;
    CHECK(prog5v_box_poll_cmd(&c));
    CHECK(c.on);
    CHECK_EQ(c.cuts, 7u);                     /* refused by the link */
    lift(&b, bx(), by_(), true);
    /* A hold begun after it carries the new count. */
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    CHECK(prog5v_box_poll_cmd(&c));
    CHECK_EQ(c.cuts, 8u);
}

/* The bench's own OFF (an aborted limit run on the carrier's port): posted
 * with no owner and while a port holds the supply, and over an ON. */
TEST_CASE(the_benchs_off_goes_out_whoever_switched_it_on)
{
    prog5v_cmd_t c;

    fresh(3u);
    prog5v_box_publish(3u, 21u, 1u);         /* port 1 holds it */
    prog5v_box_ask_off(PROG5V_BY_SERVO);
    CHECK(prog5v_box_poll_cmd(&c));
    CHECK(c.off && !c.on);
    CHECK_EQ(c.by, PROG5V_BY_SERVO);
    CHECK(!prog5v_box_poll_cmd(&c));
}

TEST_CASE(the_holding_port_is_the_sessions_else_some)
{
    CHECK_EQ(prog5v_box_held_port(-1, -1, false), PROG5V_HELD_NONE);
    CHECK_EQ(prog5v_box_held_port(0, -1, false), 0u);
    CHECK_EQ(prog5v_box_held_port(3, 1, true), 3u);   /* KST's first */
    CHECK_EQ(prog5v_box_held_port(-1, 2, false), 2u);
    CHECK_EQ(prog5v_box_held_port(-1, 3, true), 3u);
    CHECK_EQ(prog5v_box_held_port(-1, -1, true), PROG5V_HELD_SOME);
    CHECK_EQ(prog5v_box_held_port(4, -1, false), PROG5V_HELD_SOME);
    CHECK_EQ(prog5v_box_held_port(-1, 4, false), PROG5V_HELD_SOME);
    CHECK_EQ(prog5v_box_held_port(4, 1, false), 1u);
}

TEST_CASE(nothing_happens_without_a_box)
{
    fresh(ST_OFF);
    CHECK(!prog5v_box_drag(NULL, 0, 0));
    CHECK(!prog5v_box_drag(&b, bx(), by_()));     /* nothing pressed */
    prog5v_box_release(NULL, NULL);
    lift(&b, bx(), by_(), true);                 /* nothing pressed */
    prog5v_box_cancel(NULL);
    prog5v_box_tick(NULL, 0.25f);
    prog5v_box_init(NULL, BOX_R, PROG5V_BY_SERVO);
    CHECK_EQ(prog5v_box_button(NULL).w, 0);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* A press on OFF dropped without its UP: the OFF went on the press,
     * and the drop asks nothing more. */
    fresh(ST_ON);
    CHECK(prog5v_box_press(&b));
    CHECK(asked_off());
    prog5v_box_release(&b, NULL);
    CHECK(!prog5v_box_poll_cmd(NULL));
}

/* The router on SUPPLY, the splash done: the band shows notices. */
static void router_on_supply(void)
{
    ui_theme_set(UI_THEME_DARK);
    settings_set_store(NULL);
    settings_init();
    ui_text_set_language(UI_LANG_EN);
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_SUPPLY);
    ui_router_set_alert(NULL);
}

/* The published state with a port holding it or not, and a frame. */
static void frame(uint8_t state, bool port)
{
    prog5v_box_publish(state, 21u, port ? 0u : (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_set_on_coming(false);
}

/* An OFF, and nothing after it. */
static bool one_off(void)
{
    prog5v_cmd_t c;
    return prog5v_box_poll_cmd(&c) && c.off && !c.on
           && !prog5v_box_poll_cmd(NULL);
}

/* The owner stands over a power cycle: the OFF read under a port's hold
 * lets nobody go.  An OFF read with no port does: the 5V on after it is
 * nobody's, and the band says so as it goes. */
TEST_CASE(the_owner_stands_over_a_power_cycle)
{
    for (int cycled = 0; cycled < 2; ++cycled) {
        fresh(ST_OFF);
        prog5v_box_entered(PROG5V_BY_SERVO);
        prog5v_box_ask_on(PROG5V_BY_SERVO);
        CHECK(asked_on());
        frame(ST_ON, false);
        frame(ST_ON, cycled != 0);
        frame(ST_OFF, cycled != 0);
        frame(ST_ON, false);
        prog5v_box_left(PROG5V_BY_SERVO);
        CHECK(one_off());               /* its own, or nobody's */
        ui_router_set_notice(NULL);
        ui_router_set_alert(NULL);
        frame(ST_OFF, false);
        CHECK_EQ(ui_router_alert() == NULL, cycled != 0);
    }
    /* An ON asked again before the first OFF has been read stays owned. */
    fresh(ST_ON);
    frame(ST_ON, false);
    prog5v_box_ask_off(PROG5V_BY_SERVO);
    CHECK(one_off());
    prog5v_box_ask_on(PROG5V_BY_SERVO);
    frame(ST_OFF, false);
    CHECK(asked_on());
    prog5v_box_publish(ST_OFF, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_set_on_coming(true);
    frame(ST_ON, false);
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(one_off());
}

/* Left under a hold: the OFF goes when the port lets go, or in the gap of a
 * cycle, once under a hold, and again as the port lets go; the screen
 * entered again takes it back. */
TEST_CASE(an_off_owed_goes_as_the_port_lets_go_or_in_a_cycles_gap)
{
    static const prog5v_by_t k_by[] = { PROG5V_BY_SERVO, PROG5V_BY_SUPPLY };
    for (size_t i = 0; i < 2u; ++i) {
        for (int how = 0; how < 3; ++how) {
            fresh(ST_OFF);
            prog5v_box_entered(k_by[i]);
            prog5v_box_ask_on(k_by[i]);
            CHECK(asked_on());
            frame(ST_ON, true);
            prog5v_box_left(k_by[i]);
            frame(ST_ON, true);
            CHECK(!prog5v_box_poll_cmd(NULL));
            if (how == 1) {
                frame(ST_OFF, true);
                CHECK(one_off());
                frame(ST_OFF, true);
                CHECK(!prog5v_box_poll_cmd(NULL));
            } else if (how == 2) {
                prog5v_box_entered(PROG5V_BY_RECEIVER);
                prog5v_box_entered(k_by[i]);
            }
            frame(ST_ON, false);
            CHECK_EQ(one_off(), how != 2);
            CHECK(!prog5v_box_poll_cmd(NULL));
        }
    }
}

/* A session that switched the 5V on makes it SERVO's; with SERVO left by
 * then, its OFF is owed.  A CONNECT given up is cut with the 5V on. */
TEST_CASE(a_sessions_5v_is_servos)
{
    for (int shown = 0; shown < 2; ++shown) {
        for (int ses = 0; ses < (int)PROG5V_SES_COUNT; ++ses) {
            fresh(ST_OFF);
            if (shown != 0) {
                prog5v_box_entered(PROG5V_BY_SERVO);
            }
            prog5v_box_set_session((prog5v_ses_t)ses, true);
            frame(ST_ON, true);
            prog5v_box_set_session((prog5v_ses_t)ses, false);
            frame(ST_ON, false);
            CHECK_EQ(one_off(), shown == 0);
            prog5v_box_left(PROG5V_BY_SERVO);
            CHECK_EQ(one_off(), shown != 0);
        }
    }
    /* No session of SERVO's: a held 5V that is on is nobody's. */
    fresh(ST_OFF);
    prog5v_box_set_session(PROG5V_SES_COUNT, true);
    frame(ST_ON, true);
    prog5v_box_left(PROG5V_BY_SERVO);
    prog5v_box_left(PROG5V_BY_NONE);
    frame(ST_ON, false);
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* Given up before the port holds it: cut as the hold begins. */
    fresh(ST_OFF);
    prog5v_box_entered(PROG5V_BY_SERVO);
    prog5v_box_set_session(PROG5V_SES_KST, true);
    prog5v_box_left(PROG5V_BY_SERVO);
    prog5v_box_give_up();
    frame(ST_ON, false);
    CHECK(!prog5v_box_poll_cmd(NULL));
    frame(ST_ON, true);
    CHECK(one_off());
    prog5v_box_set_session(PROG5V_SES_KST, false);
    frame(ST_OFF, false);
    CHECK(one_off());
}

/* An ON written and not read back yet: the page's OFF is the one from
 * before it, and the owner stays. */
TEST_CASE(an_off_read_before_the_first_on_leaves_the_owner)
{
    fresh(ST_OFF);
    prog5v_box_entered(PROG5V_BY_SERVO);
    prog5v_box_ask_on(PROG5V_BY_SERVO);
    CHECK(asked_on());
    frame(ST_OFF, false);
    frame(ST_ON, false);
    prog5v_box_left(PROG5V_BY_SERVO);
    CHECK(one_off());
}

/* Each hold has its own gap: SERVO entered again after an OFF in the first
 * one's, a second hold's gap takes the OFF owed too. */
TEST_CASE(a_second_holds_gap_takes_its_off_too)
{
    fresh(ST_OFF);
    prog5v_box_entered(PROG5V_BY_SERVO);
    prog5v_box_set_session(PROG5V_SES_KST, true);
    for (int k = 0; k < 2; ++k) {
        frame(ST_ON, true);
        prog5v_box_left(PROG5V_BY_SERVO);
        frame(ST_OFF, true);
        CHECK(one_off());
        prog5v_box_entered(PROG5V_BY_SERVO);
        frame(ST_ON, false);
        CHECK(!prog5v_box_poll_cmd(NULL));
    }
}

/* A new CONNECT before the port of the one given up reads free: its own
 * give-up asks the OFF again. */
TEST_CASE(a_connect_before_the_port_reads_free_has_its_own_off)
{
    fresh(ST_OFF);
    prog5v_box_entered(PROG5V_BY_SERVO);
    for (int i = 0; i < 2; ++i) {
        prog5v_box_set_session(PROG5V_SES_KST, true);
        frame(ST_ON, true);
        CHECK(!prog5v_box_poll_cmd(NULL));
        prog5v_box_left(PROG5V_BY_SERVO);
        prog5v_box_give_up();
        frame(ST_ON, true);
        CHECK(one_off());
        frame(ST_ON, true);
        CHECK(!prog5v_box_poll_cmd(NULL));
        /* The model lets go; the page read last still names the port. */
        prog5v_box_set_session(PROG5V_SES_KST, false);
        frame(ST_ON, true);
        CHECK(!prog5v_box_poll_cmd(NULL));
        prog5v_box_entered(PROG5V_BY_SERVO);
    }
}

/* A CONNECT given up with nothing owed is forgotten as SERVO is shown: the
 * next leave waits for the port. */
TEST_CASE(a_connect_given_up_does_not_cut_the_next_leave)
{
    fresh(ST_OFF);
    prog5v_box_entered(PROG5V_BY_SERVO);
    prog5v_box_set_session(PROG5V_SES_KST, true);
    frame(ST_ON, true);
    prog5v_box_give_up();
    CHECK(!prog5v_box_poll_cmd(NULL));
    prog5v_box_entered(PROG5V_BY_SERVO);
    prog5v_box_left(PROG5V_BY_SERVO);
    frame(ST_ON, true);
    CHECK(!prog5v_box_poll_cmd(NULL));
    prog5v_box_set_session(PROG5V_SES_KST, false);
    frame(ST_ON, false);
    CHECK(one_off());
}

TEST_CASE(a_hold_let_go_at_1999ms_shows_its_hint)
{
    router_on_supply();
    fresh(ST_OFF);
    CHECK(prog5v_box_press(&b));
    tick_n(7, 0.25f);
    prog5v_box_tick(&b, 0.249f);
    CHECK(ui_router_alert() == NULL);
    lift(&b, bx(), by_(), true);
    CHECK(ui_router_alert() != NULL);
    CHECK_STR_EQ(ui_router_alert(), ui_tr(TX_HOLD_HINT_PROG5V));
    CHECK(!prog5v_box_poll_cmd(NULL));
    /* At 2,000ms: ON, no hint. */
    ui_router_set_alert(NULL);
    CHECK(prog5v_box_press(&b));
    tick_n(8, 0.25f);
    lift(&b, bx(), by_(), true);
    CHECK(ui_router_alert() == NULL);
    CHECK(asked_on());
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_tr(TX_HOLD_HINT_PROG5V),
                 "Halte 2s, um die 5V der Programmierports einzuschalten.");
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(no_box_without_the_switch);
    RUN(on_is_a_hold_of_2000ms_not_1999ms);
    RUN(a_hold_let_go_or_slid_off_asks_nothing);
    RUN(an_on_dropped_redraws_the_button);
    RUN(off_is_asked_on_the_press);
    RUN(the_button_is_locked_while_not_read_or_held);
    RUN(leaving_the_screen_that_switched_it_on_switches_it_off);
    RUN(the_lines_name_the_pin_and_the_reading);
    RUN(the_first_line_ends_before_the_button);
    RUN(the_box_is_drawn_inside_its_rect);
    RUN(the_plot_takes_a_point_a_window);
    RUN(an_on_carries_the_cuts_published_as_its_hold_began);
    RUN(the_benchs_off_goes_out_whoever_switched_it_on);
    RUN(the_holding_port_is_the_sessions_else_some);
    RUN(nothing_happens_without_a_box);
    RUN(the_owner_stands_over_a_power_cycle);
    RUN(an_off_owed_goes_as_the_port_lets_go_or_in_a_cycles_gap);
    RUN(a_sessions_5v_is_servos);
    RUN(an_off_read_before_the_first_on_leaves_the_owner);
    RUN(a_second_holds_gap_takes_its_off_too);
    RUN(a_connect_given_up_does_not_cut_the_next_leave);
    RUN(a_connect_before_the_port_reads_free_has_its_own_off);
    RUN(a_hold_let_go_at_1999ms_shows_its_hint);
    return test_summary("prog5v_box");
}
