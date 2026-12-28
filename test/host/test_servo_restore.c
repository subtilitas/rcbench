/**
 * @file
 * @brief SERVO's question after a programming port let go of a live output
 *        at its own set points: the operator's set points from before the
 *        session back onto it, YES or NO (supply_screen_restore_offer(),
 *        servo_screen_asks_restore()).
 *
 * Cases:
 * - a_leave_with_the_output_on_asks_after_kst_and_hitec
 * - yes_applies_the_operators_set_points
 * - no_keeps_the_sessions_until_the_off
 * - yes_past_6_v_takes_the_hv_warning_and_its_hold
 * - the_hv_warning_after_yes_names_the_change_and_the_live_output
 * - no_question_while_a_port_holds_the_supply
 * - the_question_waits_for_servos_own_panels
 * - no_question_after_an_off_an_error_or_a_stop
 * - an_off_asked_ends_the_question_before_the_output_reads_off
 * - no_question_when_nothing_differs_or_a_set_point_moved
 * - the_question_draws_its_frame_title_yes_and_no
 * - no_question_when_the_ports_run_from_their_own_supply
 * - only_a_leave_ends_the_hold_with_the_question
 * - a_leave_counts_for_its_own_programmers_hold
 * - ports_turning_to_their_own_supply_ask_nothing
 * - the_supply_pages_word_after_the_ports_keeps_what_ended_it
 *
 * SPDX-License-Identifier: MIT
 */

/* KST's screen, where a programmer's LEAVE leaves the output on. */
#define SERVO_RIG_FN SERVO_FN_KST
#include "servo_screen_rig.h"

/* ---------------------------------------------------------------- helpers */

/* The port's set points: the programming voltage and current limit. */
#define PORT_V 5.0f
#define PORT_I 1.0f

/* A frame of the screen. */
static void frame_tick(void) { scr->tick(0.025f); }

/* Whether the supply's set points are @p v and @p i. */
static bool set_at(float v, float i)
{
    return fabsf(supply_screen_set_v() - v) < 1e-4f
           && fabsf(supply_screen_set_i() - i) < 1e-4f;
}

/* A fresh SERVO screen with the operator's set points @p v and @p i, the
 * caps up to 8.4V. */
static void own(float v, float i)
{
    fresh();
    settings_set(SET_SUPPLY_V_MAX, 8.4f);
    supply_screen_limits_changed();
    supply_screen_put(v, i);
    frame_tick();
}

/* A programming port's word on the supply: the KST programmer's, or the
 * Hitec programmer's. */
static void port_holds(bool kst, bool held)
{
    if (kst) {
        supply_screen_set_held(SUPPLY_HOLD_KST, held);
    } else {
        supply_screen_set_held(SUPPLY_HOLD_HITEC, held);
    }
}

/* A session takes the supply, sets PORT_V and PORT_I with the output on,
 * and is still held. */
static void session_on(bool kst)
{
    port_holds(kst, true);
    supply_screen_adopt(PORT_V, PORT_I);
    supply_screen_set_output(true);
    frame_tick();
}

/* A programmer's LEAVE ends: told first, then its word lets go of the
 * supply, as kpn_supply_sync() and hpn_supply_sync() tell them. */
static void port_leaves(bool kst)
{
    if (kst) {
        supply_screen_leave_done(SUPPLY_HOLD_KST);
    } else {
        supply_screen_leave_done(SUPPLY_HOLD_HITEC);
    }
    port_holds(kst, false);
}

/* As session_on(), then the LEAVE: the port lets go, the output stays on. */
static void left_on(bool kst)
{
    session_on(kst);
    port_leaves(kst);
}

/* The question's frame, title and buttons, as servo_settings_draw.c places
 * them: the left column's panel, the title 20px in and 20px down, YES
 * bottom left, 240 x 56px, NO bottom right, 180 x 56px. */
#define Q_BTN_Y   (436 - 8 - 56)
#define Q_TITLE_Y (OV_Y0 + 20)

/* Buffer 0 drawn, and whether the question shows OUTPUT IS ON over a
 * frame in the warning colour, and YES and NO, @p yes_down and @p no_down
 * pressed. */
static bool question_drawn(bool yes_down, bool no_down)
{
    const gfx_rect_t yes = { OV_X0 + 20, Q_BTN_Y, 240, 56 };
    const gfx_rect_t no = { OV_X0 + OV_W0 - 20 - 180, Q_BTN_Y, 180, 56 };

    scr->render(&cv, 0);
    want_fresh();
    memcpy(want_fb, fb, (size_t)W * H * sizeof(gfx_color_t));
    ui_button_font(&want_cv, yes, TR(SV_ASK_YES),
                   ui_theme_color(UI_C_PANEL_HI),
                   yes_down, true, &gfx_font_10x20);
    ui_button_font(&want_cv, no, TR(SV_ASK_NO),
                   ui_theme_color(UI_C_PANEL_SUNK), no_down, true,
                   &gfx_font_10x20);
    /* The title blends into what is under it: drawn on the panel's
     * ground, as the screen draws it. */
    gfx_fill_rect(&want_cv, OV_X0 + 20, Q_TITLE_Y,
                  gfx_text_width(&gfx_font_20x36, TR(SUP_OUTPUT_IS_ON), 1), 36,
                  fb[(size_t)(OV_Y0 + 4) * W + OV_X0 + 24]);
    gfx_text(&want_cv, OV_X0 + 20, Q_TITLE_Y, TR(SUP_OUTPUT_IS_ON),
             &gfx_font_20x36, ui_theme_color(UI_C_WARN), 1);
    return fb[(size_t)OV_Y0 * W + OV_X0 + OV_W0 / 2]
               == ui_theme_color(UI_C_WARN)
           && same_in(fb, want_fb, 0, 0, W, H);
}

/* ------------------------------------------------------------- the cases */

/* A LEAVE that ends with the output on: the question, at the next frame,
 * after the KST programmer's and the Hitec programmer's alike.  Nothing
 * changes before the answer. */
TEST_CASE(a_leave_with_the_output_on_asks_after_kst_and_hitec)
{
    for (int kst = 0; kst < 2; ++kst) {
        own(5.5f, 1.5f);
        left_on(kst != 0);
        CHECK(!servo_screen_asks_restore());
        frame_tick();
        CHECK(servo_screen_asks_restore());
        CHECK(servo_screen_output_held());
        CHECK(set_at(PORT_V, PORT_I));
        CHECK(!supply_cmd(NULL));
        /* Once: asked, the offer is gone. */
        CHECK(!supply_screen_restore_offer(NULL, NULL));
    }
}

/* YES: the operator's set points on the live output, both of them. */
TEST_CASE(yes_applies_the_operators_set_points)
{
    own(5.5f, 1.5f);
    left_on(false);
    frame_tick();
    CHECK(servo_screen_asks_restore());
    tap(WARN_APPLY_X, WARN_Y);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(5.5f, 1.5f));
    frame_tick();
    CHECK(!servo_screen_asks_restore());
    /* The change stands at the OFF: nothing goes back over it. */
    supply_screen_set_output(false);
    supply_screen_port_done(true);
    CHECK(set_at(5.5f, 1.5f));
}

/* NO: the session's set points stay on the live output; the operator's
 * come back at its OFF, as without the question. */
TEST_CASE(no_keeps_the_sessions_until_the_off)
{
    own(5.5f, 1.5f);
    left_on(true);
    frame_tick();
    CHECK(servo_screen_asks_restore());
    tap(WARN_CANCEL_X, WARN_Y);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(PORT_V, PORT_I));
    for (int i = 0; i < 40; ++i) {
        frame_tick();
    }
    CHECK(!servo_screen_asks_restore());   /* asked once */
    supply_screen_port_done(true);          /* on: nothing */
    CHECK(set_at(PORT_V, PORT_I));
    supply_screen_set_output(false);
    supply_screen_port_done(true);
    CHECK(set_at(5.5f, 1.5f));
}

/* YES to 7.4V from 5.0V: the HV warning, whose tap applies nothing and
 * whose two-second hold applies both set points. */
TEST_CASE(yes_past_6_v_takes_the_hv_warning_and_its_hold)
{
    own(7.4f, 1.5f);
    left_on(false);
    frame_tick();
    CHECK(servo_screen_asks_restore());
    tap(WARN_APPLY_X, WARN_Y);
    CHECK(servo_screen_asks_restore());     /* now the HV warning */
    CHECK(set_at(PORT_V, PORT_I));
    tap(WARN_APPLY_X, WARN_Y);              /* a tap is no hold */
    CHECK(set_at(PORT_V, PORT_I));
    hold_apply(1.0f);                       /* too short */
    CHECK(set_at(PORT_V, PORT_I));
    hold_apply(2.3f);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(7.4f, 1.5f));

    /* The output off under the HV warning: it goes, nothing applied. */
    own(7.4f, 1.5f);
    left_on(false);
    frame_tick();
    tap(WARN_APPLY_X, WARN_Y);
    CHECK(servo_screen_asks_restore());
    ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 40; ++i) {
        frame_tick();
    }
    supply_screen_set_output(false);
    for (int i = 0; i < 60; ++i) {
        frame_tick();
    }
    ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_UP, 1);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(PORT_V, PORT_I));

    /* 6.0V is a standard servo's: YES applies it at once. */
    own(6.0f, 1.5f);
    left_on(false);
    frame_tick();
    tap(WARN_APPLY_X, WARN_Y);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(6.0f, 1.5f));
}

/** @brief Pixels of colour @p col in buffer 0 inside the left column's
 *         panel, over its buttons.  @param col the colour
 *  @return their count */
static int px_in_the_panel(ui_color_id_t col)
{
    int n = 0;
    for (int y = OV_Y0 + 4; y < Q_BTN_Y; ++y) {
        for (int x = OV_X0 + 4; x < OV_X0 + OV_W0 - 4; ++x) {
            n += (fb[(size_t)y * W + x] == ui_theme_color(col));
        }
    }
    return n;
}

/* The question draws a change row only for a set point that changes: the
 * voltage's in its colour, and none for a current limit that is the
 * port's own.  After YES past 6.0V the HV warning, in the danger frame,
 * names the voltage from and to, and under its prose says in the warning
 * colour that the output is on and the voltage changes at once. */
TEST_CASE(the_hv_warning_after_yes_names_the_change_and_the_live_output)
{
    own(7.4f, 1.5f);                        /* both set points change */
    left_on(false);
    frame_tick();
    scr->render(&cv, 0);
    CHECK(px_in_the_panel(UI_C_VOLT) > 0);
    CHECK(px_in_the_panel(UI_C_CURR) > 0);

    own(7.4f, PORT_I);                      /* the voltage alone */
    left_on(false);
    frame_tick();
    CHECK(servo_screen_asks_restore());
    scr->render(&cv, 0);
    CHECK(px_in_the_panel(UI_C_VOLT) > 0);
    CHECK_EQ(px_in_the_panel(UI_C_CURR), 0);

    tap(WARN_APPLY_X, WARN_Y);              /* YES: the HV warning */
    CHECK(servo_screen_asks_restore());
    frame_tick();
    scr->render(&cv, 0);
    CHECK_EQ(fb[(size_t)OV_Y0 * W + OV_X0 + OV_W0 / 2],
             ui_theme_color(UI_C_DANGER));
    /* It applies a set point: sunk, not the green of an output's ON. */
    CHECK_EQ(fb[(size_t)WARN_Y * W + WARN_APPLY_X - 112],
             ui_theme_color(UI_C_PANEL_SUNK));
    char what[64];
    snprintf(what, sizeof(what), TR(SV_HV_VOLTAGE), (double)PORT_V, 7.4);
    const int wx = OV_X0 + 20, wy = OV_Y0 + 76;   /* what it asks */
    want_fresh();
    memcpy(want_fb, fb, (size_t)W * H * sizeof(gfx_color_t));
    gfx_fill_rect(&want_cv, wx, wy,
                  gfx_text_width(&gfx_font_12x24, what, 1), 24,
                  fb[(size_t)(wy + 2) * W + wx - 6]);
    gfx_text(&want_cv, wx, wy, what, &gfx_font_12x24,
             ui_theme_color(UI_C_VOLT), 1);
    CHECK(same_in(fb, want_fb, 0, 0, W, H));
    /* The line about the live output: the only warning colour between
     * the prose's first line and the buttons. */
    int live = 0;
    for (int y = OV_Y0 + 120; y < Q_BTN_Y; ++y) {
        for (int x = OV_X0 + 4; x < OV_X0 + OV_W0 - 4; ++x) {
            live += (fb[(size_t)y * W + x] == ui_theme_color(UI_C_WARN));
        }
    }
    CHECK(live > 0);
    CHECK(set_at(PORT_V, PORT_I));          /* nothing applied yet */
}

/* While a port holds the supply there is no question; a port that takes it
 * again before the next frame, or while the question stands, ends it. */
TEST_CASE(no_question_while_a_port_holds_the_supply)
{
    own(5.5f, 1.5f);
    session_on(false);
    for (int i = 0; i < 40; ++i) {
        frame_tick();
    }
    CHECK(!servo_screen_asks_restore());
    port_leaves(false);
    port_holds(false, true);                /* CONNECT again */
    frame_tick();
    CHECK(!servo_screen_asks_restore());
    port_leaves(false);                     /* and its LEAVE */
    frame_tick();
    CHECK(servo_screen_asks_restore());

    own(5.5f, 1.5f);
    left_on(false);
    frame_tick();
    CHECK(servo_screen_asks_restore());
    port_holds(true, true);                 /* the KST port takes it */
    frame_tick();
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(PORT_V, PORT_I));

    /* The KST port and the Hitec port: held while either holds. */
    own(5.5f, 1.5f);
    session_on(true);
    port_holds(false, true);
    port_leaves(true);
    frame_tick();
    CHECK(!servo_screen_asks_restore());
}

/* A panel of SERVO's own, RUDDER's LENGTH keypad, stands first: the
 * question waits for it and follows once it closes. */
TEST_CASE(the_question_waits_for_servos_own_panels)
{
    own(5.5f, 1.5f);
    go(SERVO_FN_RUDDER);
    tap(SV_RUD_LEN_X, SV_RUD_LEN_Y);        /* LENGTH's keypad */
    CHECK(servo_screen_keypad()->open);
    left_on(false);
    frame_tick();
    CHECK(!servo_screen_asks_restore());
    key(UI_KEY_CANCEL);
    CHECK(!servo_screen_keypad()->open);
    CHECK(set_at(PORT_V, PORT_I));
    frame_tick();
    CHECK(servo_screen_asks_restore());
}

/* An OFF, an error that switched the output off, a stop, or an output off
 * at the LEAVE: no question, now or after a new ON.  The operator's set
 * points come back at the OFF as before. */
TEST_CASE(no_question_after_an_off_an_error_or_a_stop)
{
    enum { NONE = 0, OFF_AFTER, OFF_ASKED, STOP, OFF_BEFORE, OFF_OPEN };

    for (int k = NONE; k <= OFF_OPEN; ++k) {
        own(5.5f, 1.5f);
        if (k == OFF_BEFORE) {
            /* The error's OFF read before the port let go. */
            session_on(false);
            supply_screen_set_output(false);
            port_leaves(false);
        } else {
            left_on(false);
        }
        if (k == OFF_AFTER) {
            supply_screen_set_output(false);    /* the error's OFF */
            supply_screen_set_output(true);     /* and a new ON */
        } else if (k == OFF_ASKED) {
            supply_screen_ask_off();            /* OUTPUT OFF tapped */
            CHECK(supply_cmd(NULL));            /* and sent, not yet read */
        } else if (k == STOP) {
            supply_screen_cancel_on();
            servo_screen_cancel_arm();
        } else if (k == OFF_OPEN) {
            frame_tick();
            CHECK(servo_screen_asks_restore());
            supply_screen_set_output(false);
        }
        for (int i = 0; i < 10; ++i) {
            frame_tick();
        }
        CHECK_EQ(servo_screen_asks_restore(), k == NONE);
        if (k == OFF_BEFORE || k == OFF_OPEN) {
            supply_screen_port_done(true);
            CHECK(set_at(5.5f, 1.5f));
        }
    }
}

/* An OFF asked while the question or the HV warning after YES stands --
 * SUPPLY's OUTPUT OFF, or KST's supply row (test_kst_panel_frame): it goes
 * at once, before the supply reports the output off, and nothing is
 * applied, in the same frame as the OFF or after it. */
TEST_CASE(an_off_asked_ends_the_question_before_the_output_reads_off)
{
    for (int same_frame = 0; same_frame < 2; ++same_frame) {
        own(5.5f, 1.5f);
        left_on(false);
        frame_tick();
        CHECK(servo_screen_asks_restore());
        supply_screen_ask_off();                /* OUTPUT OFF */
        supply_cmd_t c;
        CHECK(supply_cmd(&c) && c.off);         /* sent; still reads on */
        if (!same_frame) {
            frame_tick();
            CHECK(!servo_screen_asks_restore());
        }
        tap(WARN_APPLY_X, WARN_Y);
        CHECK(!servo_screen_asks_restore());
        CHECK(set_at(PORT_V, PORT_I));
    }

    own(7.4f, 1.5f);
    left_on(false);
    frame_tick();
    tap(WARN_APPLY_X, WARN_Y);                  /* YES: the HV warning */
    CHECK(servo_screen_asks_restore());
    ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 40; ++i) {
        frame_tick();
    }
    supply_screen_ask_off();
    CHECK(supply_cmd(NULL));
    for (int i = 0; i < 60; ++i) {
        frame_tick();
    }
    ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_UP, 1);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(PORT_V, PORT_I));
}

/* The operator's set points equal to the port's, or a set point moved
 * between the LEAVE and the frame: no question. */
TEST_CASE(no_question_when_nothing_differs_or_a_set_point_moved)
{
    own(PORT_V, PORT_I);
    left_on(false);
    frame_tick();
    CHECK(!servo_screen_asks_restore());

    own(5.0f, 1.5f);                        /* the current differs */
    left_on(false);
    frame_tick();
    CHECK(servo_screen_asks_restore());

    own(5.5f, 1.5f);
    left_on(false);
    supply_screen_put(5.2f, 1.0f);          /* typed on SUPPLY */
    frame_tick();
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(5.2f, 1.0f));

    /* A cap lowered under the operator's voltage: offered as the caps
     * take it. */
    own(7.4f, 1.5f);
    left_on(false);
    settings_set(SET_SUPPLY_V_MAX, 6.0f);
    supply_screen_limits_changed();
    frame_tick();
    CHECK(servo_screen_asks_restore());
    tap(WARN_APPLY_X, WARN_Y);
    CHECK(!servo_screen_asks_restore());
    CHECK(set_at(6.0f, 1.5f));
}

/* The question as drawn: OUTPUT IS ON in its warning frame, YES and NO in
 * each language, each pressed under a finger; NO closes it and the screen
 * draws no frame there any more. */
TEST_CASE(the_question_draws_its_frame_title_yes_and_no)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        own(5.5f, 1.5f);
        left_on(false);
        frame_tick();
        CHECK(servo_screen_asks_restore());
        CHECK(question_drawn(false, false));
        ev(WARN_APPLY_X, WARN_Y, TOUCH_EVENT_DOWN, 1);
        CHECK(question_drawn(true, false));
        ev(WARN_APPLY_X + 400, WARN_Y - 200, TOUCH_EVENT_UP, 1);
        CHECK(servo_screen_asks_restore());   /* lifted off YES: nothing */
        CHECK(question_drawn(false, false));
        ev(WARN_CANCEL_X, WARN_Y, TOUCH_EVENT_DOWN, 1);
        CHECK(question_drawn(false, true));
        ev(WARN_CANCEL_X, WARN_Y, TOUCH_EVENT_UP, 1);
        CHECK(!servo_screen_asks_restore());
        CHECK(!question_drawn(false, false));
    }
    ui_text_set_language(UI_LANG_EN);
}

/* On a board whose ports run from their own supply (the rbmod carrier's
 * PROG_SUPPLY) a programmer's word holds nothing here: no hold, so no
 * release, and no question at the LEAVE, even with set points from a port
 * on the PD mini. */
TEST_CASE(no_question_when_the_ports_run_from_their_own_supply)
{
    for (int kst = 0; kst < 2; ++kst) {
        own(5.5f, 1.5f);
        supply_screen_set_ports_own(true);
        session_on(kst != 0);
        CHECK(!supply_screen_port_held());
        port_leaves(kst != 0);
        for (int i = 0; i < 5; ++i) {
            frame_tick();
        }
        CHECK(!servo_screen_asks_restore());
        CHECK(!supply_screen_restore_offer(NULL, NULL));
        supply_screen_set_ports_own(false);
    }
}

/* Only a LEAVE asks.  Every other end of a session's hold reaches this
 * screen as the programmer's word let go with no LEAVE told before it:
 * RELEASE PORT, a STOP, an error, a lost link, a restart of the IOmcu.  It
 * asks nothing, now or later, and the session's set points stand until the
 * OFF; the LEAVE of the next session asks again. */
TEST_CASE(only_a_leave_ends_the_hold_with_the_question)
{
    for (int kst = 0; kst < 2; ++kst) {
        own(5.5f, 1.5f);
        session_on(kst != 0);
        port_holds(kst != 0, false);            /* no LEAVE */
        for (int i = 0; i < 10; ++i) {
            frame_tick();
        }
        CHECK(!servo_screen_asks_restore());
        CHECK(!supply_screen_restore_offer(NULL, NULL));
        CHECK(set_at(PORT_V, PORT_I));
        port_holds(kst != 0, true);             /* the next session */
        port_leaves(kst != 0);                  /* and its LEAVE */
        frame_tick();
        CHECK(servo_screen_asks_restore());
    }
}

/* A LEAVE counts for the end of its own programmer's hold.  The KST LEAVE
 * while the Hitec port holds the supply, the Hitec port then let go without
 * a LEAVE: no question.  The other way round, the LEAVE ending the hold:
 * the question.  A LEAVE counts for the one hold it ends, and one told
 * with no hold of its programmer counts for none that begins after it. */
TEST_CASE(a_leave_counts_for_its_own_programmers_hold)
{
    for (int kst = 0; kst < 2; ++kst) {
        own(5.5f, 1.5f);
        session_on(kst != 0);
        port_holds(kst == 0, true);
        port_leaves(kst != 0);
        CHECK(supply_screen_port_held());
        port_holds(kst == 0, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());
        /* That LEAVE ended its own hold: the next session's end without
         * one asks nothing either. */
        port_holds(kst != 0, true);
        port_holds(kst != 0, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());

        own(5.5f, 1.5f);
        session_on(kst != 0);
        port_holds(kst == 0, true);
        port_holds(kst == 0, false);
        port_leaves(kst != 0);
        frame_tick();
        CHECK(servo_screen_asks_restore());

        own(5.5f, 1.5f);
        port_leaves(kst != 0);
        session_on(kst != 0);
        port_holds(kst != 0, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());
    }
}

/* The ports turning to their own supply while a session holds the PD mini
 * let go of this screen with no LEAVE: no question, then or at the LEAVE
 * that follows, which holds nothing here any more, nor at the end of a
 * hold of the SUPPLY page's word alone after it.  The same where the
 * SUPPLY page's word still holds after the LEAVE. */
TEST_CASE(ports_turning_to_their_own_supply_ask_nothing)
{
    for (int kst = 0; kst < 2; ++kst) {
        own(5.5f, 1.5f);
        session_on(kst != 0);
        supply_screen_set_ports_own(true);
        CHECK(!supply_screen_port_held());
        frame_tick();
        CHECK(!servo_screen_asks_restore());
        port_leaves(kst != 0);
        for (int i = 0; i < 5; ++i) {
            frame_tick();
        }
        CHECK(!servo_screen_asks_restore());
        CHECK(!supply_screen_restore_offer(NULL, NULL));
        supply_screen_set_ports_own(false);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());

        own(5.5f, 1.5f);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        session_on(kst != 0);
        port_leaves(kst != 0);
        CHECK(supply_screen_port_held());
        supply_screen_set_ports_own(true);
        /* The IOmcu's next read: on such a board the word is an ESC session's alone. */
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        CHECK(!supply_screen_port_held());
        frame_tick();
        CHECK(!servo_screen_asks_restore());
        supply_screen_set_ports_own(false);
    }
}

/* The SUPPLY page's own word (LINK_SP_PORT) holds the supply for a port of
 * either programmer and may let go a read after the programmer's word.  Its
 * release asks after a LEAVE, once, and after nothing else; a session that
 * begins meanwhile and ends without a LEAVE asks nothing. */
TEST_CASE(the_supply_pages_word_after_the_ports_keeps_what_ended_it)
{
    for (int kst = 0; kst < 2; ++kst) {
        own(5.5f, 1.5f);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        session_on(kst != 0);
        port_leaves(kst != 0);
        CHECK(supply_screen_port_held());
        frame_tick();
        CHECK(!servo_screen_asks_restore());
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        frame_tick();
        CHECK(servo_screen_asks_restore());
        /* A hold of the page's word alone takes the question, and its end
         * is no LEAVE's: the LEAVE was spent on the release it ended. */
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        frame_tick();
        CHECK(!servo_screen_asks_restore());
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());

        own(5.5f, 1.5f);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        session_on(kst != 0);
        port_holds(kst != 0, false);            /* no LEAVE */
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());

        own(5.5f, 1.5f);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        session_on(kst != 0);
        port_leaves(kst != 0);
        port_holds(kst != 0, true);             /* CONNECT again */
        port_holds(kst != 0, false);            /* and no LEAVE */
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        frame_tick();
        CHECK(!servo_screen_asks_restore());
    }
}

int main(void)
{
    RUN(a_leave_with_the_output_on_asks_after_kst_and_hitec);
    RUN(yes_applies_the_operators_set_points);
    RUN(no_keeps_the_sessions_until_the_off);
    RUN(yes_past_6_v_takes_the_hv_warning_and_its_hold);
    RUN(the_hv_warning_after_yes_names_the_change_and_the_live_output);
    RUN(no_question_while_a_port_holds_the_supply);
    RUN(the_question_waits_for_servos_own_panels);
    RUN(no_question_after_an_off_an_error_or_a_stop);
    RUN(an_off_asked_ends_the_question_before_the_output_reads_off);
    RUN(no_question_when_nothing_differs_or_a_set_point_moved);
    RUN(the_question_draws_its_frame_title_yes_and_no);
    RUN(no_question_when_the_ports_run_from_their_own_supply);
    RUN(only_a_leave_ends_the_hold_with_the_question);
    RUN(a_leave_counts_for_its_own_programmers_hold);
    RUN(ports_turning_to_their_own_supply_ask_nothing);
    RUN(the_supply_pages_word_after_the_ports_keeps_what_ended_it);
    return test_summary("servo_restore");
}
