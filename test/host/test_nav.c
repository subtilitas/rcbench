/**
 * @file
 * @brief The shell: the band, the router, and the two safety properties they carry.
 *
 * STOP has to work from every screen that can have something armed behind it,
 * and no screen may draw over it.  The second is enforced by handing screens a
 * sub-canvas, and this file checks the enforcement.
 *
 * This suite holds the router, the splash, the band and STOP.  The tiles, the
 * alerts, the simulation mark, the owner of a contact and the bubbles are in
 * test_nav_*.c.
 *
 * Cases:
 * - the_navigation_count_sees_away_and_back
 * - the_router_starts_on_the_splash
 * - the_splash_has_no_band_and_everything_else_does
 * - no_screen_can_draw_over_the_band
 * - stop_latches_and_clears_when_read
 * - stop_works_from_every_screen_that_has_a_band
 * - stop_takes_the_edges_of_the_glass_on_every_screen
 * - a_press_on_stop_stops_wherever_it_lifts
 * - the_home_tag_returns_to_the_overview
 * - the_overview_has_no_home_tag
 * - a_second_contact_cannot_steal_the_release
 * - an_unknown_screen_id_falls_back_to_the_overview
 * - the_splash_holds_then_hands_over
 * - a_tap_skips_the_splash_hold
 * - a_failed_step_is_drawn_in_its_own_colour
 * - the_alert_band_renders_at_the_bottom
 *
 * SPDX-License-Identifier: MIT
 */

#include "nav_rig.h"
#include "../../shared/ui/frame/ui_screen_test.h"

/* The count moves on every switch to another screen, so away and back to the
 * same screen reads as a change although the screen is the same. */
TEST_CASE(the_navigation_count_sees_away_and_back)
{
    fresh();
    const uint32_t n0 = ui_router_navigations();
    ui_router_goto(SCREEN_SPLASH);              /* already there */
    CHECK_EQ(ui_router_navigations(), n0);
    to_overview();
    CHECK(ui_router_navigations() != n0);

    const uint32_t n1 = ui_router_navigations();
    const ui_screen_id_t here = ui_router_current();
    ui_router_goto(SCREEN_MOTOR);
    ui_router_goto(here);
    CHECK_EQ(ui_router_current(), here);
    CHECK_EQ(ui_router_navigations(), n1 + 2u);
}

TEST_CASE(the_router_starts_on_the_splash)
{
    fresh();
    CHECK_EQ(ui_router_current(), SCREEN_SPLASH);
}

/* The splash has nothing to stop and nowhere to go back to, so it owns the
 * whole panel.  Everything else carries the band. */
TEST_CASE(the_splash_has_no_band_and_everything_else_does)
{
    fresh();
    ui_router_render(&cv, 0);
    /* Nothing in the band's rows should look like a STOP button on the
     * splash: the screen painted the whole canvas itself. */
    const gfx_rect_t stop = ui_band_stop_rect();
    const gfx_color_t danger = ui_theme_color(UI_C_DANGER_FILL);
    bool found = false;
    for (int y = stop.y; y < stop.y + stop.h && !found; ++y) {
        for (int x = stop.x; x < stop.x + stop.w; ++x) {
            if (fb[(size_t)y * W + x] == danger) { found = true; break; }
        }
    }
    CHECK(!found);

    to_overview();
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    ui_router_render(&cv, 0);
    found = false;
    for (int y = stop.y; y < stop.y + stop.h && !found; ++y) {
        for (int x = stop.x; x < stop.x + stop.w; ++x) {
            if (fb[(size_t)y * W + x] == danger) { found = true; break; }
        }
    }
    CHECK(found);
}

/*
 * The property the sub-canvas exists for: after a full render, the band is
 * still there.  Every screen begins by clearing its canvas, so a screen handed
 * the panel instead of a window into it erases STOP.
 *
 * The check looks for the band's own pixels.  Comparing two renders of the
 * band region is not sufficient: without the sub-canvas both are wiped
 * identically.
 */
TEST_CASE(no_screen_can_draw_over_the_band)
{
    fresh();
    to_overview();

    const gfx_rect_t stop = ui_band_stop_rect();
    const gfx_color_t danger = ui_theme_color(UI_C_DANGER_FILL);

    for (int id = SCREEN_OVERVIEW; id < SCREEN_COUNT; ++id) {
        ui_router_goto((ui_screen_id_t)id);
        if (id == SCREEN_UPDATE || id == SCREEN_COPROC_UPDATE) {
            /* The firmware write and the IOmcu's update draw the whole
             * panel and offer no STOP: asserted, not skipped. */
            CHECK(!ui_router_stop_live());
            continue;
        }
        memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
        ui_router_render(&cv, 0);

        int lit = 0;
        for (int y = stop.y; y < stop.y + stop.h; ++y) {
            for (int x = stop.x; x < stop.x + stop.w; ++x) {
                if (fb[(size_t)y * W + x] == danger) {
                    ++lit;
                }
            }
        }
        if (lit < 200) {
            T_FAIL("screen %d left only %d STOP pixels standing", id, lit);
        }
    }
}

/* STOP is latched rather than dispatched, so the loop that owns the heartbeat
 * drains it: a stop stops the line as well as sending the command. */
TEST_CASE(stop_latches_and_clears_when_read)
{
    fresh();
    to_overview();
    CHECK(!ui_router_take_stop());

    const gfx_rect_t r = ui_band_stop_rect();
    tap(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(ui_router_take_stop());
    CHECK(!ui_router_take_stop());   /* read once, gone */
}

/* Every screen that can have something armed behind it. */
TEST_CASE(stop_works_from_every_screen_that_has_a_band)
{
    fresh();
    to_overview();
    const gfx_rect_t r = ui_band_stop_rect();

    for (int id = SCREEN_OVERVIEW; id < SCREEN_COUNT; ++id) {
        /*
         * The bus-fault screen is the one exception, and it is asserted
         * rather than skipped: it has no band because nothing can be armed
         * behind it -- the panel is on a bus that does not carry frames --
         * and a STOP there would offer to stop something that is not
         * running.
         */
        if (id == SCREEN_BUSFAULT || id == SCREEN_UPDATE
            || id == SCREEN_COPROC_UPDATE) {
            /* The firmware write likewise: the bench is SAFE and the
             * IOmcu in failsafe while the panel writes its flash; and the
             * IOmcu's update, which refuses ARM for the whole session. */
            ui_router_goto((ui_screen_id_t)id);
            CHECK(!ui_router_stop_live());
            (void)ui_router_take_stop();
            tap(r.x + r.w / 2, r.y + r.h / 2);
            if (ui_router_take_stop()) {
                T_FAIL("screen %d latched a stop it does not draw", id);
                return;
            }
            continue;
        }
        ui_router_goto((ui_screen_id_t)id);
        (void)ui_router_take_stop();
        tap(r.x + r.w / 2, r.y + r.h / 2);
        if (!ui_router_take_stop()) {
            T_FAIL("STOP did nothing on screen %d", id);
            return;
        }
    }
}

/** @brief One second finger's press at (@p x, @p y) while a first one is down
 *         in the body, and whether it stopped. */
static bool edge_stops(int x, int y, uint8_t id)
{
    (void)ui_router_take_stop();
    const uint32_t handed = ui_router_dispatched();
    touch(x, y, TOUCH_EVENT_DOWN, id);
    const bool stopped = ui_router_take_stop();
    touch(x, y, TOUCH_EVENT_UP, id);
    if (ui_router_stop_live() && ui_router_dispatched() != handed) {
        T_FAIL("screen %d was handed the touch at %d, %d",
               (int)ui_router_current(), x, y);
    }
    return stopped;
}

/*
 * STOP takes the glass above it and right of it: the panel's corner pixel,
 * the last pixel of the top edge over it and of the right edge beside it,
 * for one finger and for a second one beside a finger in the body, whose
 * contact ends with the press.  The press opens and closes nothing else.  One
 * pixel left of the area and one below it stop nothing.
 */
TEST_CASE(stop_takes_the_edges_of_the_glass_on_every_screen)
{
    fresh();
    to_overview();
    const gfx_rect_t r = ui_band_stop_rect();
    const gfx_rect_t a = ui_band_stop_area();
    CHECK_EQ(a.y, 0);
    CHECK_EQ(a.x + a.w, W);
    CHECK_EQ(a.x, r.x);
    CHECK_EQ(a.y + a.h, r.y + r.h);
    CHECK(!ui_band_guide_at(a.x, 0));

    const int k_at[][2] = {
        { W - 1, 0 },             /* the corner of the glass */
        { r.x, 0 },               /* the top edge, over STOP's left end */
        { r.x + r.w / 2, 0 },     /* the top edge, over its middle */
        { W - 1, r.y + r.h / 2 }, /* the right edge, beside its middle */
        { W - 1, r.y + r.h - 1 }, /* the right edge, beside its foot */
        { r.x + r.w - 1, r.y },   /* the drawn button's own corner */
    };
    int seen = 0;
    for (int id = SCREEN_OVERVIEW; id < SCREEN_COUNT; ++id) {
        for (size_t k = 0; k < sizeof(k_at) / sizeof(k_at[0]); ++k) {
            const int x = k_at[k][0], y = k_at[k][1];
            ui_router_goto((ui_screen_id_t)id);
            const ui_screen_id_t here = ui_router_current();
            if (!ui_router_stop_live()) {
                CHECK(!edge_stops(x, y, 1));
                continue;
            }
            ++seen;
            if (!edge_stops(x, y, 1)) {
                T_FAIL("screen %d: no STOP at %d, %d", id, x, y);
            }
            CHECK_EQ(ui_router_current(), here);
            touch(2, 300, TOUCH_EVENT_DOWN, 1);
            const uint32_t up = ui_router_dispatched();
            (void)ui_router_take_stop();
            touch(x, y, TOUCH_EVENT_DOWN, 2);
            if (!ui_router_take_stop()) {
                T_FAIL("screen %d: no STOP at %d, %d for a second finger",
                       id, x, y);
            }
            /* The first finger's release at most, never the press. */
            CHECK(ui_router_dispatched() <= up + 1u);
            touch(x, y, TOUCH_EVENT_UP, 2);
            touch(2, 300, TOUCH_EVENT_UP, 1);
            /* Over the open guide too, which the press closes. */
            if (ui_router_guide_shown()) {
                const gfx_rect_t g = ui_band_guide_rect();
                tap(g.x + g.w / 2, g.y + g.h / 2);
                CHECK(ui_router_guide_open());
                CHECK(edge_stops(x, y, 3));
                CHECK(!ui_router_guide_open());
            }
        }
        if (ui_router_stop_live()) {
            CHECK(!edge_stops(a.x - 1, 0, 1));
            CHECK(!edge_stops(W - 1, a.y + a.h, 1));
        }
        to_overview();
    }
    CHECK(seen > 0);
}

/* A press on STOP stops at the press.  Sliding off and lifting elsewhere
 * takes nothing back and taps nothing it slid onto. */
TEST_CASE(a_press_on_stop_stops_wherever_it_lifts)
{
    fresh();
    to_overview();
    ui_router_goto(SCREEN_MOTOR);
    const gfx_rect_t r = ui_band_stop_rect();

    touch(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_take_stop());
    touch(20, 300, TOUCH_EVENT_MOVE, 1);
    touch(20, 300, TOUCH_EVENT_UP, 1);
    CHECK(!ui_router_take_stop());
    CHECK_EQ(ui_router_current(), SCREEN_MOTOR);
}

TEST_CASE(the_home_tag_returns_to_the_overview)
{
    fresh();
    to_overview();
    ui_router_goto(SCREEN_ANALYSER);
    CHECK_EQ(ui_router_current(), SCREEN_ANALYSER);
    tap(UI_TAG_X + 20, UI_TAG_Y + UI_TAG_H / 2);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

/* The overview is where the home tag would take you, so it does not draw one:
 * an identity mark rather than a control. */
TEST_CASE(the_overview_has_no_home_tag)
{
    fresh();
    to_overview();
    tap(UI_TAG_X + 20, UI_TAG_Y + UI_TAG_H / 2);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

/* A STOP press stops once, at its press.  Neither a second contact's
 * release nor its own stops the bench again. */
TEST_CASE(a_stop_press_stops_once)
{
    fresh();
    to_overview();
    const gfx_rect_t r = ui_band_stop_rect();

    touch(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_take_stop());
    touch(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 2);   /* not ours */
    CHECK(!ui_router_take_stop());
    touch(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
    CHECK(!ui_router_take_stop());
}

/* The splash holds until every step has answered, then hands over.  A tap
 * skips the hold, but only once there is something to have read. */
TEST_CASE(the_splash_holds_then_hands_over)
{
    fresh();
    CHECK(!splash_screen_done());

    ui_router_tick(5.0f);
    CHECK(!splash_screen_done());        /* nothing has answered yet */

    tap(400, 300);
    CHECK(!splash_screen_done());        /* and a tap does not skip that */

    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "ok");
    }
    ui_router_render(&cv, 0);
    CHECK(!splash_screen_done());        /* answered, but not yet held */

    ui_router_tick(2.0f);
    CHECK(splash_screen_done());
}

TEST_CASE(a_tap_skips_the_splash_hold)
{
    fresh();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_WARN, "");
    }
    CHECK(!splash_screen_done());
    tap(400, 300);
    CHECK(splash_screen_done());
}

/* A failure is still reported: it renders, and it renders in its own colour,
 * so it can be read on the way past rather than stranding anyone. */
TEST_CASE(a_failed_step_is_drawn_in_its_own_colour)
{
    fresh();
    splash_screen_set(SPLASH_STEP_LINK, SPLASH_FAIL, "no answer");
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    ui_router_render(&cv, 0);

    int danger = 0;
    for (int i = 0; i < W * H; ++i) {
        if (fb[i] == ui_theme_color(UI_C_DANGER)) { ++danger; }
    }
    CHECK(danger > 0);
}

/* The alert is drawn across the bottom, over controls that are not working
 * anyway rather than over the numbers. */
TEST_CASE(the_alert_band_renders_at_the_bottom)
{
    fresh();
    to_overview();
    ui_router_set_alert("touch controller stopped answering");
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    ui_router_render(&cv, 0);

    int danger_bottom = 0;
    for (int y = H - 34; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (fb[(size_t)y * W + x] == ui_theme_color(UI_C_DANGER_FILL)) {
                ++danger_bottom;
            }
        }
    }
    CHECK(danger_bottom > 5000);
    ui_router_set_alert(NULL);
}

/* An id that names no screen draws the overview and can not be navigated to. */
TEST_CASE(an_unknown_screen_id_falls_back_to_the_overview)
{
    fresh();
    to_overview();
    CHECK_STR_EQ(ui_router_title(SCREEN_COUNT), ui_router_title(SCREEN_OVERVIEW));
    CHECK_STR_EQ(ui_router_title((ui_screen_id_t)-1),
                 ui_router_title(SCREEN_OVERVIEW));
    CHECK(ui_router_title(SCREEN_COUNT)[0] != '\0');

    ui_router_goto(SCREEN_COUNT);
    ui_router_goto((ui_screen_id_t)-1);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

int main(void)
{
    RUN(the_navigation_count_sees_away_and_back);
    RUN(the_router_starts_on_the_splash);
    RUN(the_splash_has_no_band_and_everything_else_does);
    RUN(no_screen_can_draw_over_the_band);
    RUN(stop_latches_and_clears_when_read);
    RUN(stop_works_from_every_screen_that_has_a_band);
    RUN(stop_takes_the_edges_of_the_glass_on_every_screen);
    RUN(a_press_on_stop_stops_wherever_it_lifts);
    RUN(the_home_tag_returns_to_the_overview);
    RUN(the_overview_has_no_home_tag);
    RUN(a_stop_press_stops_once);
    RUN(an_unknown_screen_id_falls_back_to_the_overview);
    RUN(the_splash_holds_then_hands_over);
    RUN(a_tap_skips_the_splash_hold);
    RUN(a_failed_step_is_drawn_in_its_own_colour);
    RUN(the_alert_band_renders_at_the_bottom);
    return test_summary("nav");
}
