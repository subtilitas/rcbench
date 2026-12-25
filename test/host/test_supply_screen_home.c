/**
 * @file test_supply_screen_home.c
 * @brief The supply screen's drags, the home tag and the supply held by a
 * programming port: what each ends, answers or draws dimmed.
 *
 * Cases:
 * - a_drag_moves_the_set_point_by_the_distance_dragged
 * - a_typed_cap_rounds_down_and_a_typed_trip_stays_a_trip
 * - discard_gives_back_the_set_points_a_typed_cap_brought_down
 * - discard_on_a_live_output_gives_the_set_points_back_at_the_off
 * - a_set_point_chosen_after_the_clamp_survives_discard
 * - a_cap_saved_at_another_value_gives_nothing_back
 * - discard_under_a_port_or_an_on_on_its_way_says_nothing
 * - a_drag_on_a_live_output_changes_nothing_until_it_is_answered
 * - the_output_switch_works_under_every_overlay
 * - a_second_finger_on_a_track_changes_nothing_while_off_is_held
 * - leaving_drops_the_question_and_the_overlays
 * - the_home_tag_answers_supplys_question_cancel_first
 * - the_home_tag_closes_a_set_point_keypad_first
 * - the_home_tag_closes_a_settings_keypad_then_the_list
 * - a_drag_the_home_tag_releases_opens_no_question
 * - a_trip_shows_on_the_mode_card
 * - a_supply_held_by_a_port_takes_off_and_no_other_press
 * - a_port_that_takes_the_supply_ends_what_was_under_way
 * - caps_reach_the_set_points_when_the_port_lets_go
 * - the_operators_set_points_come_back_when_the_port_is_done
 * - a_held_supply_is_drawn_dimmed_and_says_who_holds_it
 * - the_pd_minis_rate_is_shown_after_online
 * - an_output_of_nobodys_goes_off_with_the_screen_and_the_band_says_so
 * - an_output_of_nobodys_stays_under_pass_through
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "supply_screen_rig.h"

#include "rx_pass_map.h"
#include "settings_screen.h"

TEST_CASE(a_drag_moves_the_set_point_by_the_distance_dragged)
{
    /* Many small moves, as a finger makes them: the set point follows the
     * finger and does not run ahead of it.  17.7V over 413px is about
     * 43mV a pixel. */
    fresh();
    const float per_px = (21.0f - 3.3f) / (float)(TRACK_W - 1);
    ev(TRACK_X + 100, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    const float start = supply_screen_set_v();
    for (int k = 1; k <= 20; ++k) {
        ev(TRACK_X + 100 + k, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    }
    CHECK_NEAR(supply_screen_set_v(), start + 20.0f * per_px, 0.03f);
    for (int k = 0; k < 5; ++k) {          /* a still finger, jittering in y */
        ev(TRACK_X + 120, V_ROW_Y + (k & 1), TOUCH_EVENT_MOVE, 1);
    }
    CHECK_NEAR(supply_screen_set_v(), start + 20.0f * per_px, 0.03f);
    ev(TRACK_X + 120, V_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK_NEAR(supply_screen_set_v(), start + 20.0f * per_px, 0.03f);

    /* On a live output with the question on, the question offers the
     * distance dragged too. */
    fresh();
    supply_screen_set_output(true);
    ev(TRACK_X + 100, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    for (int k = 1; k <= 10; ++k) {
        ev(TRACK_X + 100 + k, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    }
    ev(TRACK_X + 110, V_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK(supply_screen()->covered());
    tap(APPLY_X, ASK_Y);
    CHECK(!supply_screen()->covered());
    const float at_100 = 3.3f + 100.0f * per_px;
    CHECK_NEAR(supply_screen_set_v(), at_100 + 10.0f * per_px, 0.03f);
}

TEST_CASE(a_typed_cap_rounds_down_and_a_typed_trip_stays_a_trip)
{
    fresh();
    open_settings();
    tap_value(SET_SUPPLY_V_MAX);
    list_keys("12.01");
    CHECK_NEAR(settings_get(SET_SUPPLY_V_MAX), 12.0f, 1e-4f);
    tap_value(SET_SUPPLY_I_MAX);
    list_keys("1.03");
    CHECK_NEAR(settings_get(SET_SUPPLY_I_MAX), 1.0f, 1e-4f);
    tap_value(SET_SUPPLY_TRIP_I);
    list_keys("0.02");
    CHECK_NEAR(settings_get(SET_SUPPLY_TRIP_I), 0.05f, 1e-4f);
    CHECK(supply_screen_limits().trip_i > 0.0f);
}

/*
 * A cap typed under the live set point brings it down at once.  The leave
 * warning's DISCARD puts the cap back and, with the output off, the set
 * point from before the edit too: voltage and current limit alike.
 */
TEST_CASE(discard_gives_back_the_set_points_a_typed_cap_brought_down)
{
    fresh();
    const float vmax = settings_get(SET_SUPPLY_V_MAX);
    const float imax = settings_get(SET_SUPPLY_I_MAX);
    supply_screen_put(9.0f, 2.0f);
    CHECK_NEAR(supply_screen_set_v(), 9.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    open_settings();
    tap_value(SET_SUPPLY_V_MAX);
    list_keys("5");
    tap_value(SET_SUPPLY_I_MAX);
    list_keys("0.5");
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 0.5f, 1e-4f);
    CHECK(scr->back());                      /* the leave warning */
    CHECK(supply_settings_list()->warn);
    ui_router_set_alert(NULL);
    {
        const gfx_rect_t d = ui_setlist_strip_rect(1);      /* DISCARD */
        tap(d.x + d.w / 2, d.y + d.h / 2);
    }
    CHECK(!supply_settings_list()->warn);
    CHECK_NEAR(settings_get(SET_SUPPLY_V_MAX), vmax, 1e-4f);
    CHECK_NEAR(settings_get(SET_SUPPLY_I_MAX), imax, 1e-4f);
    CHECK_NEAR(supply_screen_set_v(), 9.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    CHECK(ui_router_alert() == NULL);
}

/** @brief The band's line, "" for none. */
static const char *band(void)
{
    const char *a = ui_router_alert();

    return a != NULL ? a : "";
}

/*
 * The same DISCARD while the output is on: a live limit is never raised.
 * The set point stays where the cap brought it, the band says so in one
 * line, and the next OFF gives it back.
 */
TEST_CASE(discard_on_a_live_output_gives_the_set_points_back_at_the_off)
{
    char want[96];

    fresh();
    supply_screen_put(9.0f, 2.0f);
    supply_screen_set_output(true);
    settings_set(SET_SUPPLY_I_MAX, 0.5f);
    supply_screen_limits_changed();
    CHECK_NEAR(supply_screen_set_i(), 0.5f, 1e-4f);
    ui_router_set_alert(NULL);
    (void)settings_discard();
    settings_apply_all();
    CHECK_NEAR(supply_screen_set_i(), 0.5f, 1e-4f);
    snprintf(want, sizeof(want), TR(SUP_BACK_I), 0.5);
    CHECK_STR_EQ(band(), "Current limit stays at 0.50A until the output is off.");
    CHECK_STR_EQ(band(), want);
    supply_screen_set_output(true);
    CHECK_NEAR(supply_screen_set_i(), 0.5f, 1e-4f);
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_v(), 9.0f, 1e-4f);

    /* Both caps: one line names both set points. */
    supply_screen_set_output(true);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    settings_set(SET_SUPPLY_I_MAX, 0.5f);
    supply_screen_limits_changed();
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    ui_router_set_alert(NULL);
    (void)settings_discard();
    settings_apply_all();
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 0.5f, 1e-4f);
    snprintf(want, sizeof(want), TR(SUP_BACK_VI), 5.0, 0.5);
    CHECK_STR_EQ(band(), want);
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 9.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
}

/*
 * A set point chosen after the clamp is the operator's: a later DISCARD
 * leaves it, by the keypad's put, by a slider and by a port's set points
 * taken over.  Voltage and current limit alike.
 */
TEST_CASE(a_set_point_chosen_after_the_clamp_survives_discard)
{
    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    settings_set(SET_SUPPLY_I_MAX, 0.5f);
    supply_screen_limits_changed();
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 0.5f, 1e-4f);
    supply_screen_put(3.3f, 0.5f);          /* the operator's own choice */
    CHECK_NEAR(supply_screen_set_v(), 3.3f, 1e-4f);
    (void)settings_discard();
    settings_apply_all();
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 3.3f, 1e-4f);
    /* The current limit, not written, comes back. */
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);

    /* Written away and back to the clamp's value: still the operator's. */
    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    supply_screen_limits_changed();
    supply_screen_put(3.3f, 2.0f);
    supply_screen_put(5.0f, 2.0f);
    (void)settings_discard();
    settings_apply_all();
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);

    /* A port's set points taken over, then the operator's own back. */
    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    supply_screen_limits_changed();
    supply_screen_adopt(4.0f, 1.0f);
    (void)settings_discard();
    settings_apply_all();
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 4.0f, 1e-4f);
}

/** @brief A store that takes every save. */
static bool store_takes(const float *v, int n)
{
    (void)v;
    (void)n;
    return true;
}

/** @brief The store store_takes() is. */
static const settings_store_t k_store = { .save = store_takes };

/*
 * A cap saved at another value gives nothing back: neither the save of the
 * lowered cap nor of one raised again but under the kept set point, nor a
 * DISCARD after the save.
 */
TEST_CASE(a_cap_saved_at_another_value_gives_nothing_back)
{
    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    supply_screen_limits_changed();
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    settings_set(SET_SUPPLY_V_MAX, 8.0f);
    supply_screen_limits_changed();
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    settings_set_store(&k_store);
    CHECK(settings_save());
    CHECK(!settings_differs(SET_SUPPLY_V_MAX));
    supply_screen_set_output(false);        /* the next supply report */
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    (void)settings_discard();
    settings_apply_all();
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);

    /* Saved at the lowered value itself. */
    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    supply_screen_limits_changed();
    settings_set_store(&k_store);
    CHECK(settings_save());
    settings_set(SET_SUPPLY_V_MAX, 21.0f);
    supply_screen_limits_changed();
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    settings_set_store(NULL);
}

/*
 * DISCARD while a programming port holds the supply, or while an ON is on
 * its way: the output is not on, so the band says nothing; the set point
 * waits and comes back at the first supply report with the output off and
 * the supply free.
 */
TEST_CASE(discard_under_a_port_or_an_on_on_its_way_says_nothing)
{
    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    supply_screen_limits_changed();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    ui_router_set_alert(NULL);
    (void)settings_discard();
    settings_apply_all();
    CHECK_STR_EQ(band(), "");
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    supply_screen_set_output(false);
    CHECK_NEAR(supply_screen_set_v(), 9.0f, 1e-4f);

    fresh();
    supply_screen_put(9.0f, 2.0f);
    settings_set(SET_SUPPLY_V_MAX, 5.0f);
    supply_screen_limits_changed();
    supply_screen_ask_on(SUPPLY_BY_SUPPLY);
    CHECK(supply_screen_output_live());
    ui_router_set_alert(NULL);
    (void)settings_discard();
    settings_apply_all();
    CHECK_STR_EQ(band(), "");
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
}

TEST_CASE(a_drag_on_a_live_output_changes_nothing_until_it_is_answered)
{
    fresh();
    supply_screen_set_output(true);
    ev(TRACK_X + 20, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    tap(DISCARD_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);

    /* Without the question it is live as it moves. */
    settings_set(SET_SUPPLY_CONFIRM_SLIDE, 0.0f);
    ev(TRACK_X + 20, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    const float first = supply_screen_set_v();
    ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    CHECK(supply_screen_set_v() > first);
    ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_UP, 1);

    /* And a drag whose release went missing goes back to the set point. */
    settings_set(SET_SUPPLY_CONFIRM_SLIDE, 1.0f);
    const float was = supply_screen_set_v();
    ev(TRACK_X + 20, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    ev(TRACK_X + 300, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    scr->cancel();
    ev(TRACK_X + 300, V_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK_NEAR(supply_screen_set_v(), was, 1e-4f);
    tap(APPLY_X, ASK_Y);                 /* no question was asked */
    CHECK_NEAR(supply_screen_set_v(), was, 1e-4f);
    /* The next step starts from the set point, not from where the lost
     * drag had left the slider. */
    tap(V_UP_X, V_ROW_Y);
    tap(APPLY_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), was + 0.1f, 1e-3f);
}

TEST_CASE(the_output_switch_works_under_every_overlay)
{
    supply_cmd_t c;
    fresh();
    supply_screen_set_output(true);
    tap(CARD_X, CARD_V_Y);               /* the keypad */
    tap(OUT_X, OUT_Y);
    CHECK(supply_screen_poll_cmd(&c) && c.off);
    key(UI_KEY_CANCEL);
    tap(V_UP_X, V_ROW_Y);                /* the question */
    tap(OUT_X, OUT_Y);
    CHECK(supply_screen_poll_cmd(&c) && c.off);
    tap(RESET_X, RESET_Y);
    CHECK(supply_screen_poll_cmd(&c) && c.reset);
    /* While a question is asked, SETTINGS and the cards wait for it. */
    open_settings();
    CHECK_EQ(supply_screen_task(), (int)UI_WB_LIVE);
    tap(CARD_X, CARD_V_Y);
    tap(APPLY_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.1f, 1e-4f);
}

TEST_CASE(a_second_finger_on_a_track_changes_nothing_while_off_is_held)
{
    fresh();
    settings_set(SET_SUPPLY_CONFIRM_SLIDE, 0.0f);
    supply_screen_set_output(true);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_DOWN, 1);
    ev(TRACK_X + TRACK_W - 2, V_ROW_Y, TOUCH_EVENT_DOWN, 2);
    ev(TRACK_X + TRACK_W - 2, V_ROW_Y, TOUCH_EVENT_UP, 2);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_UP, 1);
    supply_cmd_t c;
    CHECK(supply_screen_poll_cmd(&c) && c.off);
}

TEST_CASE(leaving_drops_the_question_and_the_overlays)
{
    fresh();
    supply_screen_set_output(true);
    tap(V_UP_X, V_ROW_Y);
    scr->leave();
    tap(APPLY_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    supply_screen_set_output(false);
    open_settings();
    CHECK(supply_screen_settings_shown());
    scr->leave();
    scr->enter();                        /* a tile's entry: LIVE */
    CHECK_EQ(supply_screen_task(), (int)UI_WB_LIVE);
    settings_set(SET_SUPPLY_CONFIRM_SLIDE, 0.0f);
    tap(V_UP_X, V_ROW_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.1f, 1e-4f);
    tap(CARD_X, CARD_V_Y);
    scr->leave();
    tap(V_UP_X, V_ROW_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.2f, 1e-4f);
}

/* ------------------------------------------------------ the home tag */

/*
 * The home tag climbs one level (ui_screen_t.back): a question about a live
 * output is answered CANCEL and the screen stays.  The output this screen
 * switched on stays on and owned; with nothing open the tag leaves.
 */
TEST_CASE(the_home_tag_answers_supplys_question_cancel_first)
{
    fresh();
    hold_on();
    drain();
    supply_screen_set_output(true);
    tap(V_UP_X, V_ROW_Y);                    /* the question */
    CHECK(scr->back());
    tap(APPLY_X, ASK_Y);                     /* no question to answer */
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    CHECK(!supply_screen_poll_cmd(NULL));
    CHECK(supply_screen_output_on());
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_SUPPLY);
    CHECK(!scr->back());
    /* And the set points are the screen's again: the next step asks. */
    tap(V_UP_X, V_ROW_Y);
    tap(APPLY_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.1f, 1e-4f);
}

/* A set point's keypad closes with nothing typed kept. */
TEST_CASE(the_home_tag_closes_a_set_point_keypad_first)
{
    fresh();
    tap(CARD_X, CARD_V_Y);
    key(UI_KEY_7);
    CHECK(scr->back());
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    tap(V_UP_X, V_ROW_Y);                    /* the keypad is gone */
    CHECK_NEAR(supply_screen_set_v(), 6.1f, 1e-4f);
    CHECK(!scr->back());
    CHECK(!supply_screen_poll_cmd(NULL));
}

/*
 * SETTINGS' list, and a keypad over it: the keypad closes first, with the
 * setting typed into it unchanged, and the list stays.  The list is a level
 * of its own: with a change nobody asked to save, the tag shows the leave
 * warning, the next tag closes the warning, and after SAVE the tag closes
 * the list.  On LIVE with nothing open the tag leaves the screen.
 */
TEST_CASE(the_home_tag_closes_a_settings_keypad_then_the_list)
{
    fresh();
    const float vmax = settings_get(SET_SUPPLY_V_MAX);
    open_settings();
    tap_value(SET_SUPPLY_V_MAX);             /* VOLTAGE MAX's keypad */
    list_key(UI_KEY_8);
    CHECK(scr->back());
    CHECK_NEAR(settings_get(SET_SUPPLY_V_MAX), vmax, 1e-4f);
    CHECK_EQ(supply_screen_task(), (int)UI_WB_SETTINGS);
    tap_value(SET_SUPPLY_V_MAX);             /* the list again, no keypad */
    list_keys("9");
    CHECK_NEAR(settings_get(SET_SUPPLY_V_MAX), 9.0f, 1e-4f);
    CHECK(scr->back());                      /* the leave warning */
    CHECK(supply_settings_list()->warn);
    CHECK(scr->back());                      /* the warning closes */
    CHECK(!supply_settings_list()->warn);
    CHECK_EQ(supply_screen_task(), (int)UI_WB_SETTINGS);
    list_save();
    CHECK(scr->back());                      /* the list closes */
    CHECK_EQ(supply_screen_task(), (int)UI_WB_LIVE);
    CHECK(!scr->back());                     /* LIVE: the tag leaves */
    CHECK(!supply_screen_poll_cmd(NULL));
    settings_cancel_save();
}

/*
 * The router releases a drag before it asks back() (ui_router.c,
 * router_back()), with a release the finger did not make.  That release
 * opens no question, so the home tag finds nothing open and leaves.  With
 * the question on and the output live the drag changed nothing; otherwise
 * it moved the set point live and keeps that.
 */
TEST_CASE(a_drag_the_home_tag_releases_opens_no_question)
{
    for (int k = 0; k < 4; ++k) {
        const bool ask  = (k & 1) != 0;
        const bool live = (k & 2) != 0;
        fresh();
        settings_set(SET_SUPPLY_CONFIRM_SLIDE, ask ? 1.0f : 0.0f);
        supply_screen_set_output(live);
        const float was = supply_screen_set_v();
        ev(TRACK_X + 10, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
        ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
        const touch_event_t up = { .type = TOUCH_EVENT_UP,
                                   .point = { .id = 1, .x = TRACK_X + 200,
                                              .y = V_ROW_Y, .strength = 40 },
                                   .flags = TOUCH_FLAG_NO_TAP };
        scr->event(&up);
        if (scr->back()) {
            T_FAIL("ask %d live %d: a question was open", ask, live);
        }
        if (ask && live) {
            CHECK_NEAR(supply_screen_set_v(), was, 1e-4f);
        } else {
            CHECK(fabsf(supply_screen_set_v() - was) > 0.05f);
        }
        const float now = supply_screen_set_v();
        tap(APPLY_X, ASK_Y);                 /* no question to answer */
        CHECK_NEAR(supply_screen_set_v(), now, 1e-4f);
        settings_cancel_save();
    }
}

/*
 * The rate AUTO found is in the header, after ONLINE, and not in the alert
 * band, which stays until another alert replaces it.  A change redraws the
 * header without anything else moving.
 */
TEST_CASE(the_pd_minis_rate_is_shown_after_online)
{
    fresh();
    supply_screen_set_model(false);
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = true;
    supply_screen_push(&st);
    supply_screen_set_baud(0u);
    scr->render(&cv, 0);
    memcpy(fb2, fb, (size_t)W * H * sizeof(gfx_color_t));

    supply_screen_set_baud(38400u);
    scr->render(&cv, 0);
    CHECK(header_differs() > 0);

    /* The same rate again changes nothing. */
    memcpy(fb2, fb, (size_t)W * H * sizeof(gfx_color_t));
    supply_screen_set_baud(38400u);
    scr->render(&cv, 0);
    CHECK_EQ(header_differs(), 0);

    /* Not while the module does not answer: NOT ANSWERING alone. */
    st.online = false;
    supply_screen_push(&st);
    supply_screen_set_baud(0u);
    scr->render(&cv, 0);
    memcpy(fb2, fb, (size_t)W * H * sizeof(gfx_color_t));
    supply_screen_set_baud(38400u);
    scr->render(&cv, 0);
    CHECK_EQ(header_differs(), 0);

    /* Nor for the model. */
    supply_screen_set_model(true);
    st.online = true;
    supply_screen_push(&st);
    supply_screen_set_baud(0u);
    scr->render(&cv, 0);
    memcpy(fb2, fb, (size_t)W * H * sizeof(gfx_color_t));
    supply_screen_set_baud(38400u);
    scr->render(&cv, 0);
    CHECK_EQ(header_differs(), 0);
}

TEST_CASE(a_trip_shows_on_the_mode_card)
{
    fresh();
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.mode = SUPPLY_MODE_OFF;
    supply_screen_push(&st);
    supply_invalidate();
    scr->render(&cv, 0);
    st.trip = SUPPLY_TRIP_CURRENT;
    supply_screen_push(&st);
    supply_invalidate();
    scr->render(&cv2, 0);
    /* The MODE card, the rail's fourth. */
    int differ = 0;
    for (int y = SU_CARD_T(3); y < SU_CARD_T(3) + 64; ++y) {
        for (int x = SU_CARD_L; x < SU_CARD_R; ++x) {
            differ += (fb[y * W + x] != fb2[y * W + x]) ? 1 : 0;
        }
    }
    CHECK(differ > 0);
    /* And the voltage trip reads differently from the current trip. */
    memcpy(fb, fb2, (size_t)W * H * sizeof(gfx_color_t));
    st.trip = SUPPLY_TRIP_VOLTAGE;
    supply_screen_push(&st);
    supply_invalidate();
    scr->render(&cv2, 0);
    differ = 0;
    for (int y = SU_CARD_T(3); y < SU_CARD_T(3) + 64; ++y) {
        for (int x = SU_CARD_L; x < SU_CARD_R; ++x) {
            differ += (fb[y * W + x] != fb2[y * W + x]) ? 1 : 0;
        }
    }
    CHECK(differ > 0);
}

/* -------------------------------------------- held by a programming port */

/* Pixels that differ between the two frames inside a rectangle. */
static int differ_in(int x0, int y0, int x1, int y1)
{
    int n = 0;
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            n += (fb[y * W + x] != fb2[y * W + x]) ? 1 : 0;
        }
    }
    return n;
}

/* While a servo programming port is out of PWM the screen offers what the
 * IOmcu takes: off, and nothing else. */
TEST_CASE(a_supply_held_by_a_port_takes_off_and_no_other_press)
{
    supply_cmd_t c;

    fresh();
    CHECK(!supply_screen_port_held());
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    CHECK(supply_screen_port_held());
    /* No ON: not by the hold, not asked by another screen. */
    hold_on();
    CHECK(!supply_screen_poll_cmd(&c));
    supply_screen_ask_on(SUPPLY_BY_SERVO);
    CHECK(!supply_screen_poll_cmd(&c));
    CHECK(!supply_screen_output_live());
    CHECK(!supply_screen_output_held());
    /* No set point: steps, tracks, cards, values, another screen's put. */
    tap(V_UP_X, V_ROW_Y);
    tap(V_DOWN_X, I_ROW_Y);
    tap(TRACK_X + TRACK_W / 2, V_ROW_Y);
    tap(TRACK_X + TRACK_W - 1, I_ROW_Y);
    ev(TRACK_X + 10, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    ev(TRACK_X + 200, V_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    tap(CARD_X, CARD_V_Y);
    keys("7.4");
    tap(CARD_X, CARD_I_Y);
    keys("1.5");
    tap(TEXT_X, TEXT_V_Y);
    keys("9");
    tap(TEXT_X, TEXT_I_Y);
    keys("1");
    supply_screen_put(8.0f, 3.0f);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    /* What the port set is shown. */
    supply_screen_adopt(5.0f, 1.0f);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 1.0f, 1e-4f);
    /* RESET PEAKS works. */
    tap(RESET_X, RESET_Y);
    CHECK(supply_screen_poll_cmd(&c));
    CHECK(c.reset && !c.on && !c.off);
    /* OUTPUT OFF works, and no question is asked on the way. */
    supply_screen_set_output(true);
    tap(V_UP_X, V_ROW_Y);
    tap(APPLY_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    tap(OUT_X, OUT_Y);
    CHECK(supply_screen_poll_cmd(&c));
    CHECK(c.off && !c.on);
    supply_screen_set_output(false);
    /* Let go, everything takes a press again. */
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    tap(V_UP_X, V_ROW_Y);
    CHECK_NEAR(supply_screen_set_v(), 5.1f, 1e-4f);
    supply_screen_put(8.0f, 3.0f);
    CHECK_NEAR(supply_screen_set_v(), 8.0f, 1e-4f);
    hold_on();
    CHECK(supply_screen_poll_cmd(&c));
    CHECK(c.on);
}

/* On a board whose programming ports have their own supply (the rbmod
 * carrier), neither programmer's port holds the screen: the PD mini takes
 * set points and OUTPUT ON through a session.  On any other board it is
 * held.  The board's word arriving or going moves the hold at once. */
TEST_CASE(a_port_holds_the_screen_only_where_the_ports_use_the_pd_mini)
{
    supply_cmd_t c;

    for (int k = 0; k < 4; ++k) {
        const bool own = (k & 1) != 0;

        fresh();
        supply_screen_set_ports_own(own);
        if ((k & 2) != 0) {
            supply_screen_set_held(SUPPLY_HOLD_HITEC, true);
        } else {
            supply_screen_set_held(SUPPLY_HOLD_KST, true);
        }
        CHECK_EQ(supply_screen_port_held(), !own);
        tap(V_UP_X, V_ROW_Y);
        CHECK_NEAR(supply_screen_set_v(), own ? 6.1f : 6.0f, 1e-4f);
        hold_on();
        CHECK_EQ(supply_screen_poll_cmd(&c) && c.on, own);
        supply_screen_set_ports_own(!own);
        CHECK_EQ(supply_screen_port_held(), own);
    }
}

/* The SUPPLY page's word on a carrier is an ESC session's: it locks there too. */
TEST_CASE(an_esc_sessions_word_holds_the_screen_on_every_board)
{
    supply_cmd_t c;

    for (int k = 0; k < 2; ++k) {
        fresh();
        supply_screen_set_ports_own(k != 0);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, true);
        CHECK(supply_screen_port_held());
        tap(V_UP_X, V_ROW_Y);
        CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
        hold_on();
        CHECK(!supply_screen_poll_cmd(&c) || !c.on);
        supply_screen_set_held(SUPPLY_HOLD_PAGE, false);
        supply_screen_set_ports_own(false);
    }
}

/* What was under way when the port left PWM ends with nothing asked. */
TEST_CASE(a_port_that_takes_the_supply_ends_what_was_under_way)
{
    supply_cmd_t c;

    /* A hold on OUTPUT ON. */
    fresh();
    ev(OUT_X, OUT_Y, TOUCH_EVENT_DOWN, 1);
    tick_for(HOLD_TICKS / 2);
    CHECK(supply_screen_output_held());
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    CHECK(!supply_screen_output_held());
    tick_for(HOLD_TICKS);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_UP, 1);
    CHECK(!supply_screen_poll_cmd(&c));

    /* An ON posted and not collected. */
    fresh();
    hold_on();
    CHECK(supply_screen_output_live());
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    CHECK(!supply_screen_output_live());
    CHECK(!supply_screen_poll_cmd(&c));

    /* A set point being typed: the keypad goes, and its keys with it. */
    fresh();
    tap(CARD_X, CARD_V_Y);
    key(UI_KEY_7);
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    key(UI_KEY_OK);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    key(UI_KEY_OK);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);

    /* A drag. */
    fresh();
    ev(TRACK_X + 10, V_ROW_Y, TOUCH_EVENT_DOWN, 1);
    ev(TRACK_X + 100, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    const float before = supply_screen_set_v();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    ev(TRACK_X + 300, V_ROW_Y, TOUCH_EVENT_MOVE, 1);
    ev(TRACK_X + 300, V_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK_NEAR(supply_screen_set_v(), before, 1e-4f);

    /* A question about a live output: APPLY applies nothing after it. */
    fresh();
    supply_screen_set_output(true);
    tap(V_UP_X, V_ROW_Y);
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    tap(APPLY_X, ASK_Y);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    tap(APPLY_X, ASK_Y);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);

    /* A settings keypad is not the supply's command and stays. */
    fresh();
    open_settings();
    tap_value(SET_SUPPLY_V_MAX);
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    list_keys("12");
    CHECK_NEAR(supply_screen_caps().v_max, 12.0f, 1e-4f);
}

/* Caps that come down while a port holds the supply leave the set points
 * the port's; they come under the caps when it lets go. */
TEST_CASE(caps_reach_the_set_points_when_the_port_lets_go)
{
    const supply_caps_t narrow = { 3.3f, 5.0f, 0.02f, 0.5f, 1.5f, 0.05f };

    fresh();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_set_caps(&narrow);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 1.5f, 1e-4f);
    /* The same flag twice changes nothing. */
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
}

/* A port's set points stand in for the operator's while it holds the
 * supply and while the output it left on stays on; the operator's come
 * back once the port is done and the output reads off and OUTPUT ON is not
 * being held, unless something changed the set points since.  A change
 * between two sessions is the operator's from then on. */
TEST_CASE(the_operators_set_points_come_back_when_the_port_is_done)
{
    const supply_caps_t narrow = { 3.3f, 5.0f, 0.02f, 0.5f, 1.5f, 0.05f };

    fresh();
    supply_screen_port_done(true);                  /* nothing lent */
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_adopt(4.8f, 1.0f);                /* the first keeps them */
    supply_screen_port_done(true);                  /* held: the port's */
    CHECK_NEAR(supply_screen_set_v(), 4.8f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 1.0f, 1e-4f);
    /* LEAVE leaves the output on: the port's stay on it. */
    supply_screen_set_output(true);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    supply_screen_port_done(true);
    supply_screen_port_done(false);
    CHECK_NEAR(supply_screen_set_i(), 1.0f, 1e-4f);
    /* Off on the screen, not yet read off on the page. */
    supply_screen_set_output(false);
    supply_screen_port_done(false);
    CHECK_NEAR(supply_screen_set_i(), 1.0f, 1e-4f);
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-4f);
    /* Given back once: what is set after it stays. */
    tap(V_UP_X, V_ROW_Y);
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 6.1f, 1e-4f);

    /* An ON asked holds them back as an output on does. */
    fresh();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    hold_on();
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_i(), 1.0f, 1e-4f);

    /* A change after the port let go stands, and nothing is kept. */
    fresh();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    tap(V_UP_X, V_ROW_Y);
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 5.1f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 1.0f, 1e-4f);
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    supply_screen_port_done(true);                  /* kept from here on */
    CHECK_NEAR(supply_screen_set_v(), 5.1f, 1e-4f);

    /* Changed while the output a session left on stays on, then a second
     * session: the change is what comes back. */
    fresh();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_output(true);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    supply_screen_put(5.5f, 1.5f);
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_output(false);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 5.5f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 1.5f, 1e-4f);

    /* OUTPUT ON being held: its ON lands at the set points it began on. */
    fresh();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_DOWN, 1);
    tick_for(HOLD_TICKS / 2);
    CHECK(supply_screen_output_held());
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_UP, 1);
    CHECK(!supply_screen_output_held());
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 6.0f, 1e-4f);

    /* Caps lowered meanwhile: the operator's come back under them. */
    fresh();
    supply_screen_set_held(SUPPLY_HOLD_KST, true);
    supply_screen_adopt(5.0f, 1.0f);
    supply_screen_set_caps(&narrow);
    supply_screen_set_held(SUPPLY_HOLD_KST, false);
    supply_screen_port_done(true);
    CHECK_NEAR(supply_screen_set_v(), 5.0f, 1e-4f);
    CHECK_NEAR(supply_screen_set_i(), 1.5f, 1e-4f);
}

/* The held controls are drawn as taking no press, OUTPUT OFF is not, and
 * the MODE card names the holder. */
TEST_CASE(a_held_supply_is_drawn_dimmed_and_says_who_holds_it)
{
    supply_state_t st;

    memset(&st, 0, sizeof(st));
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.mode = SUPPLY_MODE_OFF;
    for (int on = 0; on < 2; ++on) {
        fresh();
        st.output = on != 0;
        st.mode = on != 0 ? SUPPLY_MODE_CV : SUPPLY_MODE_OFF;
        supply_screen_set_output(on != 0);
        supply_screen_push(&st);
        /* Past the flash of an output that came on. */
        for (int f = 0; f < 40; ++f) {
            scr->render(&cv, 0);
            scr->tick(0.02f);
        }
        supply_invalidate();
        scr->render(&cv, 0);
        supply_screen_set_held(SUPPLY_HOLD_KST, true);
        scr->render(&cv2, 0);
        /* The MODE card, the steps and the tracks. */
        CHECK(differ_in(SU_CARD_L, SU_CARD_T(3), SU_CARD_R,
                        SU_CARD_T(3) + 63) > 0);
        CHECK(differ_in(V_DOWN_X - 10, V_ROW_Y - 10, V_DOWN_X + 10,
                        V_ROW_Y + 10) > 0);
        CHECK(differ_in(V_UP_X - 10, I_ROW_Y - 10, V_UP_X + 10,
                        I_ROW_Y + 10) > 0);
        CHECK(differ_in(TRACK_X, V_ROW_Y - 12, TRACK_X + TRACK_W,
                        V_ROW_Y + 12) > 0);
        /* OUTPUT: dimmed where it would switch on, as it was where it
         * switches off. */
        if (on != 0) {
            CHECK_EQ(differ_in(OUT_X - 40, OUT_Y - 10, OUT_X + 40,
                               OUT_Y + 10), 0);
        } else {
            CHECK(differ_in(OUT_X - 40, OUT_Y - 10, OUT_X + 40,
                            OUT_Y + 10) > 0);
        }
        /* RESET PEAKS is as it was. */
        CHECK_EQ(differ_in(RESET_X - 40, RESET_Y - 10, RESET_X + 40,
                           RESET_Y + 10), 0);
        /* And back. */
        supply_screen_set_held(SUPPLY_HOLD_KST, false);
        scr->render(&cv2, 0);
        CHECK_EQ(differ_in(0, 0, W, H), 0);
    }
}

/** @brief The output reads on after a panel restart: nobody's. */
static void nobodys_output(void)
{
    fresh();
    supply_screen_set_output(true);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
    ui_router_set_notice(NULL);
    ui_router_set_alert(NULL);
}

/** @brief Whether the band shows the line about it. */
static bool says_so(void)
{
    const char *t = ui_router_alert();
    return t != NULL && strcmp(t, TR(SUP_NOBODYS_OFF)) == 0;
}

/** @brief Whether an OFF was asked since the last call. */
static bool off_asked(void)
{
    supply_cmd_t c;
    memset(&c, 0, sizeof(c));
    return supply_screen_poll_cmd(&c) && c.off;
}

TEST_CASE(an_output_of_nobodys_goes_off_with_the_screen_and_the_band_says_so)
{
    static const supply_by_t k_by[] = { SUPPLY_BY_SUPPLY, SUPPLY_BY_SERVO,
                                        SUPPLY_BY_STICK, SUPPLY_BY_RECEIVER };
    for (size_t i = 0; i < sizeof(k_by) / sizeof(k_by[0]); ++i) {
        nobodys_output();
        /* Only as the screen is left: not at its entry, not in it. */
        supply_screen_entered(k_by[i]);
        tick_for(100);
        CHECK(!off_asked());
        supply_screen_left(k_by[i]);
        CHECK(off_asked());
        CHECK(!says_so());              /* it reads on still */
        supply_screen_set_output(false);
        CHECK(says_so());
    }
    /* The operator's own OFF, and a screen's own output, have no line. */
    nobodys_output();
    supply_screen_ask_off();
    CHECK(off_asked());
    supply_screen_left(SUPPLY_BY_SUPPLY);
    supply_screen_set_output(false);
    CHECK(!says_so());
    fresh();
    ui_router_set_notice(NULL);
    supply_screen_ask_on(SUPPLY_BY_SERVO);
    drain();
    supply_screen_set_output(true);
    supply_screen_left(SUPPLY_BY_SERVO);
    CHECK(off_asked());
    supply_screen_set_output(false);
    CHECK(!says_so());
    /* A stop in between has its own word. */
    nobodys_output();
    supply_screen_left(SUPPLY_BY_SUPPLY);
    supply_screen_cancel_on();
    supply_screen_set_output(false);
    CHECK(!says_so());
}

TEST_CASE(an_output_of_nobodys_stays_under_pass_through)
{
    rx_pass_feed_t f;
    for (int may = 0; may < 2; ++may) {
        nobodys_output();
        memset(&f, 0, sizeof(f));
        f.enabled = may == 0;           /* on, waiting for its line or LIVE */
        f.fed_may = may != 0 ? 1u : 0u; /* or not known to have stopped */
        rxp_ui_feed(&f);
        supply_screen_left(SUPPLY_BY_RECEIVER);
        CHECK(!off_asked());
        memset(&f, 0, sizeof(f));
        rxp_ui_feed(&f);
        supply_screen_left(SUPPLY_BY_RECEIVER);
        CHECK(off_asked());
        supply_screen_set_output(false);
        CHECK(says_so());
    }
}

int main(void)
{
    RUN(an_output_of_nobodys_goes_off_with_the_screen_and_the_band_says_so);
    RUN(an_output_of_nobodys_stays_under_pass_through);
    RUN(a_drag_moves_the_set_point_by_the_distance_dragged);
    RUN(a_typed_cap_rounds_down_and_a_typed_trip_stays_a_trip);
    RUN(discard_gives_back_the_set_points_a_typed_cap_brought_down);
    RUN(discard_on_a_live_output_gives_the_set_points_back_at_the_off);
    RUN(a_set_point_chosen_after_the_clamp_survives_discard);
    RUN(a_cap_saved_at_another_value_gives_nothing_back);
    RUN(discard_under_a_port_or_an_on_on_its_way_says_nothing);
    RUN(a_drag_on_a_live_output_changes_nothing_until_it_is_answered);
    RUN(the_output_switch_works_under_every_overlay);
    RUN(a_second_finger_on_a_track_changes_nothing_while_off_is_held);
    RUN(leaving_drops_the_question_and_the_overlays);
    RUN(the_home_tag_answers_supplys_question_cancel_first);
    RUN(the_home_tag_closes_a_set_point_keypad_first);
    RUN(the_home_tag_closes_a_settings_keypad_then_the_list);
    RUN(a_drag_the_home_tag_releases_opens_no_question);
    RUN(a_trip_shows_on_the_mode_card);
    RUN(a_supply_held_by_a_port_takes_off_and_no_other_press);
    RUN(a_port_holds_the_screen_only_where_the_ports_use_the_pd_mini);
    RUN(an_esc_sessions_word_holds_the_screen_on_every_board);
    RUN(a_port_that_takes_the_supply_ends_what_was_under_way);
    RUN(caps_reach_the_set_points_when_the_port_lets_go);
    RUN(the_operators_set_points_come_back_when_the_port_is_done);
    RUN(a_held_supply_is_drawn_dimmed_and_says_who_holds_it);
    RUN(the_pd_minis_rate_is_shown_after_online);
    free(fb);
    free(fb2);
    return test_summary("supply_screen_home");
}
