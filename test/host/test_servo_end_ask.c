/**
 * @file
 * @brief LIMIT RUN's question on an end near the center, on the LIMIT RUN
 *         screen (shared/ui/servo_run/servo_end_ask.c): its buttons and what
 *         each press does, the supply while it stands, a PD mini's and the
 *         rbmod carrier's, and what the card says after it.
 *
 * The bench is kst_limrun_rig.h; a Hitec servo and a supply from elsewhere are
 * in test_servo_limit_hitec.c, the core's half in test_servo_limrun_near.c.
 *
 *
 * The failures this is about: a supply that comes on, or a value written,
 * without a 2s hold; an answer from a finger that left its button, from a
 * press that began at another question, or from a contact that is lost; a
 * STOP that does not act.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_limrun_rig.h"

#include "link_pages_prog.h"
#include "servo_active.h"
#include "servo_end_ask.h"
#include "servo_limit_state.h"
#include "../../shared/ui/frame/ui_text_test.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"
#include "../../shared/ui/supply/prog5v_box_test.h"
#include "../../shared/ui/supply/prog_choice_test.h"

enum { LO = SERVO_LIMRUN_LO, HI = SERVO_LIMRUN_HI };

/** @brief How often the PD mini's output came on since the question. */
static struct { unsigned ons; bool was; } g_pd;

/** @brief @p ms of the bench, the PD mini doing what SUPPLY is asked. */
static void run_ms(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += 20u) {
        supply_cmd_t c;
        lr_ms(20u);
        if (supply_screen_poll_cmd(&c) && c.off) {
            g_rig.sup_on = false;
        }
        if (g_rig.sup_on != g_pd.was) {
            g_pd.was = g_rig.sup_on;
            g_pd.ons += g_pd.was ? 1u : 0u;
            lr_pd_reading(g_pd.was);
        }
    }
}

/** @brief A bench whose stops lie @p lo and @p hi from the center, us of the
 *         horn's 600us, a run started and at its question. */
static void asked(uint16_t lo, uint16_t hi)
{
    memset(&g_pd, 0, sizeof(g_pd));
    g_pd.was = true;
    lr_fresh(false);
    (void)servo_active_clear(false);
    lr.sv.cfg.stop_lo_us = (uint16_t)(1500u - lo);
    lr.sv.cfg.stop_hi_us = (uint16_t)(1500u + hi);
    lr_start();
    for (int i = 0; i < 6000 && servo_screen_limit_running() && !ea_shown();
         ++i) {
        run_ms(100u);
    }
    CHECK(ea_shown());
    g_pd.ons = 0u;
    run_ms(1000u);
}

/** @brief The run to its end, nobody at the panel. */
static void run_out(void)
{
    for (int i = 0; i < 6000 && servo_screen_limit_running(); ++i) {
        run_ms(100u);
    }
    CHECK(!servo_screen_limit_running());
    run_ms(2000u);
}

/** @brief A failed run before told the sides: LEFT ANGLE limits the low one. */
static void know_sides(void)
{
    servo_limrun_servo_t *sv = &limit_state()->servo;
    sv->base[0] = sv->base[1] = 150u;
    sv->base_side[0] = (int8_t)LO;
    sv->base_side[1] = (int8_t)HI;
}

/** @brief A button's rectangle, on the screen's left column. */
static gfx_rect_t at(ea_part_t part, unsigned side)
{
    return ea_rect(AREA, part, side);
}

/** @brief A press of @p ms on it, contact @p id. */
static void press(ea_part_t part, unsigned side, uint32_t ms, uint8_t id)
{
    const gfx_rect_t r = at(part, side);
    CHECK(r.w > 0);
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, id);
    run_ms(ms);
    ev(cx(r), cy(r), TOUCH_EVENT_UP, id);
    run_ms(20u);
}

/** @brief The values in the servo are those of the start. */
static bool untouched(void)
{
    return servo(KST_F_LEFT_ANGLE) == 150u && servo(KST_F_RIGHT_ANGLE) == 150u;
}

/* One end near: WRITE IT and DO NOT WRITE for that side alone, the supply
 * off, nothing written.  A tap and 1.8s on WRITE IT do nothing; 2s write it,
 * the supply comes on, and the run passes. */
TEST_CASE(two_seconds_write_an_end_and_nothing_shorter)
{
    asked(100u, 380u);
    CHECK(at(EA_WRITE, LO).w > 0 && at(EA_LEAVE, LO).w > 0);
    CHECK(at(EA_WRITE, HI).w == 0 && at(EA_LEAVE, HI).w == 0);
    CHECK(at(EA_GO, 0u).w == 0);
    CHECK(!lr.armed && !g_rig.sup_on);
    press(EA_WRITE, LO, 60u, 1u);
    press(EA_WRITE, LO, 1800u, 1u);
    run_ms(3000u);
    CHECK(ea_shown() && untouched());
    CHECK_EQ(g_pd.ons, 0u);
    press(EA_WRITE, LO, 2100u, 1u);
    CHECK(!ea_shown());
    run_out();
    CHECK(strstr(lr.report, "asked: written") != NULL);
    CHECK(strstr(lr.report, "Result:         PASS\n") != NULL);
    CHECK(servo(KST_F_LEFT_ANGLE) < 150u);
}

/* DO NOT WRITE is a tap that lifts on it; with nothing else to write, the
 * other side free, the run ends there, the supply stays off, and the card's
 * first line is the person's choice. */
TEST_CASE(a_tap_leaves_an_end_as_it_is)
{
    char want[96];
    asked(100u, 900u);
    const gfx_rect_t r = at(EA_LEAVE, LO);
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);         /* slides off */
    ev(cx(r), r.y - 30, TOUCH_EVENT_MOVE, 1u);
    ev(cx(r), cy(r), TOUCH_EVENT_MOVE, 1u);
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 1u);
    run_ms(40u);
    CHECK(ea_shown());
    press(EA_LEAVE, LO, 60u, 1u);
    CHECK(!ea_shown());
    run_ms(3000u);
    CHECK(!servo_screen_limit_running());
    CHECK(untouched());
    CHECK_EQ(g_pd.ons, 0u);
    CHECK(strstr(lr.report, "asked: not written") != NULL);
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        snprintf(want, sizeof(want), TR(SV_LIM_LEFT_AS), TR(LR_LOW_END),
                 (unsigned)limit_state()->end[LO].pct);
        char b[96];
        CHECK_STR_EQ(servo_screen_limit_line(0, b, sizeof(b)), want);
    }
    ui_text_set_language(UI_LANG_EN);
}

/* Both near and no run before told which value limits which side: the page
 * says from the start that one end left leaves both, and has no GO ON.  With
 * one held and one left the run ends, nothing written and no supply, and the
 * card names both reasons and what LEFT and RIGHT hold. */
TEST_CASE(one_end_left_leaves_both_while_the_sides_are_not_known)
{
    for (unsigned no = 0u; no < 2u; ++no) {
        asked(100u, 110u);
        CHECK(servo_limrun_all_or_none(limit_state()));
        CHECK(at(EA_WRITE, LO).y >= 184 + 26 + 44);
        press(EA_WRITE, 1u - no, 2100u, 1u);
        CHECK(ea_shown());
        press(EA_LEAVE, no, 60u, 1u);
        CHECK(!ea_shown());
        run_ms(3000u);
        CHECK(!servo_screen_limit_running());
        CHECK(untouched() && !g_rig.sup_on);
        CHECK_EQ(g_pd.ons, 0u);
        char want[2][96], b[96];
        const char *side[2] = { TR(LR_LOW_END), TR(LR_HIGH_END) };
        snprintf(want[no], sizeof(want[no]), TR(SV_LIM_LEFT_AS), side[no],
                 (unsigned)limit_state()->end[no].pct);
        snprintf(want[1u - no], sizeof(want[0]), TR(SV_LIM_NO_SIDE),
                 side[1u - no]);
        CHECK_STR_EQ(servo_screen_limit_line(0, b, sizeof(b)), want[0]);
        CHECK_STR_EQ(servo_screen_limit_line(1, b, sizeof(b)), want[1]);
        snprintf(want[0], sizeof(want[0]), TR(SV_LIM_SAME), 150u, 150u);
        CHECK(lr_card_line(want[0]));
        CHECK(strstr(lr.report, "Servo holds:    LEFT ANGLE 150 -> 150, "
                                "RIGHT ANGLE 150 -> 150\n") != NULL);
    }
}

/* Both near, in each order: after a last answer without a hold the run waits
 * for GO ON's 2s, and the supply with it. */
TEST_CASE(a_last_tap_waits_for_go_on)
{
    for (unsigned no = 0u; no < 2u; ++no) {
        asked(100u, 110u);
        know_sides();
        CHECK(at(EA_LEAVE, LO).y < at(EA_LEAVE, HI).y);
        press(EA_WRITE, 1u - no, 2100u, 1u);
        CHECK(ea_shown());
        CHECK_EQ(g_pd.ons, 0u);             /* the other one still waits */
        press(EA_LEAVE, no, 60u, 1u);
        CHECK(ea_shown() && at(EA_GO, 0u).w > 0);
        CHECK(at(EA_WRITE, 0u).w == 0 && at(EA_WRITE, 1u).w == 0);
        press(EA_GO, 0u, 1800u, 1u);
        run_ms(5000u);
        CHECK(ea_shown() && untouched());
        CHECK_EQ(g_pd.ons, 0u);
        press(EA_GO, 0u, 2100u, 1u);
        CHECK(!ea_shown());
        run_out();
        CHECK(g_pd.ons > 0u);
        CHECK(servo(no == LO ? KST_F_LEFT_ANGLE : KST_F_RIGHT_ANGLE) == 150u);
        CHECK(servo(no == LO ? KST_F_RIGHT_ANGLE : KST_F_LEFT_ANGLE) < 150u);
        CHECK(strstr(lr.report, "Result:         FAIL") != NULL);
    }
    /* The tap first, the hold last: the hold goes on by itself. */
    asked(100u, 110u);
    know_sides();
    press(EA_LEAVE, HI, 60u, 1u);
    CHECK(ea_shown() && at(EA_GO, 0u).w == 0);
    CHECK_EQ(g_pd.ons, 0u);
    press(EA_WRITE, LO, 2100u, 1u);
    CHECK(!ea_shown());
    run_out();
    CHECK(servo(KST_F_LEFT_ANGLE) < 150u);
}

/* A hold ends without an answer: the finger off its button, or lifted early
 * with a second finger's press beside it; touches lost, the screen left and a
 * STOP end the run with it. */
TEST_CASE(a_hold_that_ends_early_answers_nothing)
{
    for (int c = 0; c < 5; ++c) {
        asked(100u, 110u);
        const gfx_rect_t r = at(EA_WRITE, LO), o = at(EA_LEAVE, HI);
        ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);
        run_ms(1500u);
        if (c == 0) {
            ev(cx(r), r.y - 30, TOUCH_EVENT_MOVE, 1u);
        } else if (c == 1) {
            /* The other contact presses nothing, the first one goes on. */
            ev(cx(o), cy(o), TOUCH_EVENT_DOWN, 2u);
            ev(cx(o), cy(o), TOUCH_EVENT_UP, 2u);
            CHECK_EQ(limit_state()->end[HI].asked,
                     SERVO_LIMRUN_END_WAITS);
            ev(cx(r), cy(r), TOUCH_EVENT_UP, 1u);
        } else if (c == 2) {
            scr->cancel();
        } else if (c == 3) {
            scr->leave();
        } else {
            servo_screen_cancel_arm();
        }
        run_ms(3000u);
        CHECK_EQ(ea_shown(), c < 2);
        CHECK_EQ(servo_screen_limit_running(), c < 2);
        CHECK_EQ(limit_state()->end[LO].asked,
                 SERVO_LIMRUN_END_WAITS);
        CHECK(untouched());
        CHECK_EQ(g_pd.ons, 0u);
        CHECK(c < 2 || strstr(lr.report, "asked: no answer") != NULL);
        servo_screen_cancel_arm();
        run_ms(3000u);
    }
}

/* The footer's STOP RUN acts on the press while the question stands, also
 * with a finger on WRITE IT. */
TEST_CASE(the_footer_stops_the_run_on_the_press)
{
    for (int held = 0; held < 2; ++held) {
        asked(100u, 380u);
        const gfx_rect_t r = at(EA_WRITE, LO);
        if (held != 0) {
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);
            run_ms(500u);
        }
        ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_DOWN, 2u);
        CHECK(!servo_screen_limit_running());
        CHECK(!ea_shown());
        ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_UP, 2u);
        run_ms(3000u);
        CHECK(untouched() && !g_rig.sup_on);
        CHECK_EQ(g_pd.ons, 0u);
    }
}

/* Nobody at the panel for 5 minutes. */
TEST_CASE(five_minutes_without_an_answer_write_nothing)
{
    asked(100u, 380u);
    run_ms(SERVO_ASK_END_MS - 5000u);
    CHECK(ea_shown());
    run_ms(8000u);
    CHECK(!servo_screen_limit_running());
    CHECK(untouched() && !g_rig.sup_on);
    CHECK_EQ(g_pd.ons, 0u);
    char want[96];
    snprintf(want, sizeof(want), TR(SV_LIM_NO_WORD), TR(LR_LOW_END),
             (unsigned)limit_state()->end[LO].pct);
    char b[96];
    CHECK_STR_EQ(servo_screen_limit_line(0, b, sizeof(b)), want);
}

/* The rbmod carrier's port: the question asks its PROG 5V off, not the PD
 * mini of the servo rails, and the session of the yes switches it on. */
TEST_CASE(the_carriers_prog_5v_goes_off_for_the_question)
{
    for (int yes = 0; yes < 2; ++yes) {
        lr_fresh(false);
        g_rig.fixed = true;
        ui_board_set(OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
        prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
        lr_ms(200u);
        lr.sv.cfg.stop_lo_us = 1400u;
        lr_start();
        (void)prog5v_box_poll_cmd(NULL);
        for (int i = 0; i < 6000 && servo_screen_limit_running()
                        && !ea_shown(); ++i) {
            lr_ms(100u);
        }
        CHECK(ea_shown());
        prog5v_cmd_t p5;
        CHECK(prog5v_box_poll_cmd(&p5));
        CHECK(p5.off && !p5.on);
        CHECK(!supply_screen_off_pending());
        g_rig.sup_on = false;
        CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_GOING));
        prog5v_box_publish(2u, 21u, PROG5V_HELD_NONE);
        lr_ms(3000u);
        CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_OFF));
        CHECK(ea_shown());
        CHECK(!prog5v_box_poll_cmd(&p5) || !p5.on);
        CHECK(!g_rig.sup_on);
        const gfx_rect_t r = at(yes != 0 ? EA_WRITE : EA_LEAVE, LO);
        ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);
        lr_ms(yes != 0 ? 2100u : 60u);
        ev(cx(r), cy(r), TOUCH_EVENT_UP, 1u);
        lr_ms(20u);
        if (yes != 0) {
            CHECK(!ea_shown());
            lr_ms(1500u);
            prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
            lr_run_out();
            CHECK(servo(KST_F_LEFT_ANGLE) < 150u);
        } else {
            servo_screen_cancel_arm();
            lr_ms(3000u);
            CHECK(untouched());
            CHECK(!g_rig.sup_on);
        }
        g_rig.fixed = false;
        prog5v_box_reset();
        prog_choice_reset();
        ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    }
}

/* --- the page as it is drawn --- */

/** @brief The page as it should be. */
static struct {
    gfx_color_t *px; /**< its pixels */
    gfx_canvas_t c;  /**< over them  */
} page;

/** @brief Whether the drawn page and @c page agree there.
 *  @param r The rectangle.  @return true then */
static bool agree(gfx_rect_t r)
{
    for (int y = r.y; y < r.y + r.h; ++y) {
        if (memcmp(&fb[y * W + r.x], &page.px[y * W + r.x],
                   (size_t)r.w * sizeof(gfx_color_t)) != 0) {
            return false;
        }
    }
    return true;
}

/** @brief The page drawn, and @c page with the page's own fill. */
static void draw(void)
{
    if (page.px == NULL) {
        page.px = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(page.px);
        gfx_canvas_init(&page.c, page.px, W, H, W);
    }
    if (ea_shown()) {
        ea_render(&cv, AREA);
    }
    gfx_fill_rect(&page.c, AREA.x, AREA.y, AREA.w, AREA.h,
                  ui_theme_color(UI_C_PANEL));
}

/** @brief Whether the page's title and paragraphs are these, the time left
 *         last.  @param title Its text.  @param t The paragraphs over
 *         EA_CHECK and under it, NULL for none.  @return true then */
static bool says(const char *title, const char *const t[2])
{
    char left[96];
    draw();
    gfx_text(&page.c, AREA.x + 10, AREA.y + 8, title, &gfx_font_20x36,
             ui_theme_color(UI_C_WARN), 1);
    (void)snprintf(left, sizeof(left), TR(PB_ENDS_IN),
                   (unsigned)(servo_limrun_ask_left(limit_state(), g_rig.ms)
                              + 999u) / 1000u);
    const char *const all[4] = { t[0], TR(EA_CHECK), t[1], left };
    static const ui_color_id_t k_col[4] = { UI_C_TEXT, UI_C_WARN, UI_C_TEXT,
                                            UI_C_TEXT_DIM };
    int y = AREA.y + 50;
    for (int i = 0; i < 4; ++i) {
        if (all[i] != NULL) {
            y += 22 * ui_text_wrap(&page.c,
                                   gfx_rect_make(AREA.x + 10, y,
                                                 AREA.w - 20, 22),
                                   22, all[i], &gfx_font_10x20,
                                   ui_theme_color(k_col[i]));
        }
    }
    return agree(gfx_rect_make(AREA.x + 10, AREA.y + 8, AREA.w - 20, 170));
}

/** @brief Whether a line of the page reads so.  @param y Its top.
 *  @param text The text.  @param col Its colour.  @return true then */
static bool reads(int y, const char *text, ui_color_id_t col)
{
    draw();
    gfx_text(&page.c, AREA.x + 10, y, text, &gfx_font_10x20,
             ui_theme_color(col), 1);
    return agree(gfx_rect_make(AREA.x + 10, y, AREA.w - 20, 20));
}

/** @brief Whether a side's line names it so.  @param y Its top.
 *  @param k The side.  @param name The name.  @return true then */
static bool names(int y, unsigned k, const char *name)
{
    const servo_limrun_end_t *e = &limit_state()->end[k];
    char b[96];
    (void)snprintf(b, sizeof(b), TR(EA_END), name, (unsigned)e->us,
                   (unsigned)e->value, (unsigned)e->of, (unsigned)e->pct);
    return reads(y, b, UI_C_TEXT);
}

/** @brief A sum of a button's pixels as drawn.  @param r The button.
 *  @return it */
static uint32_t look(gfx_rect_t r)
{
    uint32_t h = 2166136261u;
    draw();
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            h = (h ^ (uint32_t)fb[y * W + x]) * 16777619u;
        }
    }
    return h;
}

/* The page in both languages: what it says while no run has told the sides,
 * with them known, and at the question after a trial write; each side's name,
 * and the answer in the place of its buttons. */
TEST_CASE(the_page_says_what_it_asks)
{
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        asked(100u, 110u);
        servo_limrun_t *r = limit_state();
        ui_text_set_language((ui_lang_t)l);
        CHECK(says(TR(EA_TITLE_TWO), (const char *const[2]){
                       TR(EA_SUP_OFF), TR(EA_ALL_OR_NONE) }));
        r->off_seen = false;
        CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_GOING));
        r->own_off = false;
        CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_STAYS));
        r->off_seen = r->own_off = true;
        const int y = AREA.y + 184;
        CHECK(names(y + 44, LO, TR(LR_LOW_END)));
        CHECK(names(y + 44 + 94, HI, TR(LR_HIGH_END)));
        know_sides();
        CHECK(says(TR(EA_TITLE_TWO),
                   (const char *const[2]){ TR(EA_SUP_OFF), NULL }));
        r->end[LO].known = r->end[HI].known = true;
        r->end[LO].reg = (uint8_t)SERVO_LIMRUN_LEFT;
        r->end[HI].reg = (uint8_t)SERVO_LIMRUN_RIGHT;
        CHECK(names(y, LO, TR(EA_LEFT)));
        CHECK(names(y + 94, HI, TR(EA_RIGHT)));
        r->trial = true;                /* LOW END's went before */
        r->side = HI;
        r->end[LO].asked = SERVO_LIMRUN_END_WRITE;
        CHECK(says(TR(EA_TITLE),
                   (const char *const[2]){ TR(EA_SUP_OFF), TR(EA_TRIAL) }));
        CHECK(names(y, HI, TR(EA_RIGHT)));
        CHECK(at(EA_WRITE, LO).w == 0);
        r->trial = false;
        r->end[LO].asked = SERVO_LIMRUN_END_WAITS;
        press(EA_WRITE, HI, 2100u, 1u);
        CHECK(reads(y + 94 + 26 + 18, TR(EA_IS_WRITE), UI_C_ACCENT));
        press(EA_LEAVE, LO, 60u, 1u);
        CHECK(reads(y + 26 + 18, TR(EA_IS_LEFT), UI_C_ACCENT));
        CHECK(at(EA_GO, 0u).w > 0);
        ui_text_set_language(UI_LANG_EN);
        servo_screen_cancel_arm();
        run_ms(3000u);
    }
    /* No question, no page: the screen draws its card. */
    asked(100u, 110u);
    scr->render(&cv, 0);
    CHECK(names(AREA.y + 184 + 44, LO, TR(LR_LOW_END)));
    servo_screen_cancel_arm();
    run_ms(3000u);
    scr->render(&cv, 0);
    CHECK(!names(AREA.y + 184 + 44, LO, TR(LR_LOW_END)));
    memcpy(page.px, fb, (size_t)W * H * sizeof(gfx_color_t));
    ea_render(&cv, AREA);
    CHECK(agree(AREA));
}

/* A finger on a button shows on it, and on none of the others. */
TEST_CASE(a_press_shows_on_its_button)
{
    asked(100u, 110u);
    know_sides();
    static const ea_part_t k_part[2] = { EA_WRITE, EA_LEAVE };
    for (unsigned i = 0u; i < 4u; ++i) {
        const gfx_rect_t r = at(k_part[i % 2u], i / 2u);
        const gfx_rect_t o = at(k_part[i % 2u], 1u - i / 2u);
        const uint32_t was = look(r), other = look(o), sig = ea_signature();
        ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);
        run_ms(1000u);
        CHECK(look(r) != was);
        CHECK_EQ(look(o), other);
        CHECK(ea_signature() != sig);
        ev(cx(r), r.y - 12, TOUCH_EVENT_MOVE, 1u);
        ev(cx(r), r.y - 12, TOUCH_EVENT_UP, 1u);
        run_ms(20u);
        CHECK_EQ(look(r), was);
    }
    press(EA_WRITE, LO, 2100u, 1u);
    press(EA_LEAVE, HI, 60u, 1u);
    run_ms(1000u);                      /* the flash is over */
    const gfx_rect_t on = at(EA_GO, 0u);
    const uint32_t was = look(on);
    ev(cx(on), cy(on), TOUCH_EVENT_DOWN, 1u);
    run_ms(1000u);
    CHECK(look(on) != was);
    CHECK(ea_shown());
    servo_screen_cancel_arm();
    run_ms(3000u);
}

/** @brief The lines a text takes on the page.  @param l the language
 *  @param id the text  @return how many */
static int lines_of(int l, ui_text_id_t id)
{
    const gfx_rect_t line = { 0, 0, 600, 22 };
    char b[256];
    (void)snprintf(b, sizeof(b), "%s", ui_tr_in((ui_lang_t)l, id));
    char *u = strstr(b, "%u");
    if (u != NULL) {
        memcpy(u, "300", 2u);           /* two digits are as wide as %u */
    }
    return ui_text_wrap(NULL, line, 22, b, &gfx_font_10x20, 0);
}

/* The page's paragraphs end above the first side in both languages, the most
 * of them together: seven lines of 22px from y 50, 184 or 228 below.  The
 * trial value and the sides not known never stand together, nor do the two
 * and a servo node's line with the first. */
TEST_CASE(the_text_ends_above_the_first_side)
{
    static const ui_text_id_t k_sup[] = {
        TX_EA_SUP_NODE, TX_EA_SUP_GO, TX_EA_SUP_STAYS, TX_EA_SUP_GOING,
        TX_EA_SUP_OFF,
    };
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        for (unsigned i = 0u; i < sizeof(k_sup) / sizeof(k_sup[0]); ++i) {
            const int n = lines_of(l, k_sup[i]) + lines_of(l, TX_EA_CHECK)
                          + lines_of(l, TX_PB_ENDS_IN);
            const int trial = n + lines_of(l, TX_EA_TRIAL);
            const int all = n + lines_of(l, TX_EA_ALL_OR_NONE);
            if (trial > 6 || all > 8) {
                T_FAIL("%s in language %d: %d and %d lines",
                       ui_text_name(k_sup[i]), l, trial, all);
            }
        }
    }
}

int main(void)
{
    RUN(the_text_ends_above_the_first_side);
    RUN(the_page_says_what_it_asks);
    RUN(a_press_shows_on_its_button);
    RUN(two_seconds_write_an_end_and_nothing_shorter);
    RUN(a_tap_leaves_an_end_as_it_is);
    RUN(one_end_left_leaves_both_while_the_sides_are_not_known);
    RUN(a_last_tap_waits_for_go_on);
    RUN(a_hold_that_ends_early_answers_nothing);
    RUN(the_footer_stops_the_run_on_the_press);
    RUN(five_minutes_without_an_answer_write_nothing);
    RUN(the_carriers_prog_5v_goes_off_for_the_question);
    return test_summary("servo_end_ask");
}
