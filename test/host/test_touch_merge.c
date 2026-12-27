/**
 * @file
 * @brief The glass's contacts and a touch injector's, merged (shared/touch,
 *         touch_merge.h), and what the merge must never do: hide or delay a
 *         STOP pressed on the glass, or keep touch healthy while the injector
 *         is silent.
 *
 * The panel's path is the same as here: the merged frame goes through the
 * tracker, and the tracker's events to ui_router_event().  Touch health is
 * firmware/panel/main/main.c's rule: touch_age_ms() under 200ms counts as
 * touch seen, and arming.h takes it from there.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "heartbeat.h"
#include "splash_screen.h"
#include "touch_map.h"
#include "touch_merge.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_theme.h"

/* panel_control.c: touch younger than this is touch seen. */
#define PANEL_TOUCH_FRESH_MS ARMING_TOUCH_FRESH_MS

static touch_point_t pt(uint8_t id, int x, int y)
{
    return (touch_point_t){ .id = id, .x = (int16_t)x, .y = (int16_t)y,
                            .strength = 24 };
}

/* --------------------------------------------------------- the merge */

TEST_CASE(glass_first_and_injected_ids_marked)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    const touch_point_t g[2] = { pt(0, 10, 10), pt(1, 20, 20) };
    const touch_point_t i[1] = { pt(0, 300, 300) };
    touch_merge_glass(&m, g, 2);
    CHECK(touch_merge_inject(&m, i, 1, true, 0));

    touch_point_t out[TOUCH_MAX_POINTS];
    CHECK_EQ(touch_merge_frame(&m, out, TOUCH_MAX_POINTS), 3);
    CHECK_EQ(out[0].id, 0);
    CHECK_EQ(out[0].x, 10);
    CHECK_EQ(out[1].id, 1);
    CHECK_EQ(out[2].id, 0x80);
    CHECK_EQ(out[2].x, 300);
    CHECK_EQ(out[2].strength, 24);
}

/* Five points fill a frame: the injector's are the ones left out. */
TEST_CASE(a_full_frame_drops_injected_points_never_glass)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    touch_point_t g[TOUCH_MAX_POINTS];
    touch_point_t inj[TOUCH_MAX_POINTS];
    for (int k = 0; k < TOUCH_MAX_POINTS; ++k) {
        g[k] = pt((uint8_t)k, 10 * k, 10);
        inj[k] = pt((uint8_t)k, 10 * k, 300);
    }
    touch_point_t out[TOUCH_MAX_POINTS];

    touch_merge_glass(&m, g, TOUCH_MAX_POINTS);
    (void)touch_merge_inject(&m, inj, TOUCH_MAX_POINTS, true, 0);
    CHECK_EQ(touch_merge_frame(&m, out, TOUCH_MAX_POINTS), 5);
    for (int k = 0; k < TOUCH_MAX_POINTS; ++k) {
        CHECK_EQ(out[k].y, 10);
        CHECK(out[k].id < 0x80);
    }

    /* Cut, they stay out when the glass makes room, until the injector
     * lifts them; reported again after that, they are new contacts. */
    touch_merge_glass(&m, g, 1);
    CHECK_EQ(touch_merge_frame(&m, out, TOUCH_MAX_POINTS), 1);
    (void)touch_merge_inject(&m, inj, TOUCH_MAX_POINTS, true, 0);
    CHECK_EQ(touch_merge_frame(&m, out, TOUCH_MAX_POINTS), 1);
    (void)touch_merge_inject(&m, inj, 0, true, 0);
    CHECK(touch_merge_inject(&m, inj, TOUCH_MAX_POINTS, true, 0));
    CHECK_EQ(touch_merge_frame(&m, out, TOUCH_MAX_POINTS), 5);
    CHECK_EQ(out[0].y, 10);
    for (int k = 1; k < TOUCH_MAX_POINTS; ++k) {
        CHECK_EQ(out[k].y, 300);
    }

    /* A small buffer, a count past the limit, and nothing at all. */
    CHECK_EQ(touch_merge_frame(&m, out, 2), 2);
    CHECK_EQ(touch_merge_frame(&m, out, 0), 0);
    CHECK_EQ(touch_merge_frame(&m, NULL, 5), 0);
    CHECK_EQ(touch_merge_frame(NULL, out, 5), 0);
    touch_merge_glass(&m, g, 99);
    CHECK_EQ(m.glass_n, TOUCH_MAX_POINTS);
    touch_merge_glass(&m, g, -3);
    CHECK_EQ(m.glass_n, 0);
    touch_merge_glass(&m, NULL, 2);
    CHECK_EQ(m.glass_n, 0);
}

TEST_CASE(a_source_with_no_report_keeps_its_set)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    const touch_point_t i[1] = { pt(0, 50, 60) };
    CHECK(touch_merge_inject(&m, i, 1, true, 0));
    /* Answered, nothing new: unchanged. */
    CHECK(!touch_merge_inject(&m, NULL, 0, false, 10));
    CHECK_EQ(m.inject_n, 1);
    /* The same point again: no change either. */
    CHECK(!touch_merge_inject(&m, i, 1, true, 20));
    /* Moved, or lifted: a change. */
    const touch_point_t j[1] = { pt(0, 51, 60) };
    CHECK(touch_merge_inject(&m, j, 1, true, 30));
    CHECK(touch_merge_inject(&m, NULL, 0, true, 40));
    CHECK_EQ(m.inject_n, 0);
}

TEST_CASE(three_failed_reads_drop_the_injected_contacts)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    const touch_point_t i[1] = { pt(0, 50, 60) };
    (void)touch_merge_inject(&m, i, 1, true, 0);

    CHECK(touch_merge_inject_due(&m, 10));
    CHECK(!touch_merge_inject_failed(&m, 10));
    CHECK(touch_merge_inject_due(&m, 20));
    CHECK(!touch_merge_inject_failed(&m, 20));
    CHECK(touch_merge_inject_due(&m, 20));   /* two failures: still every poll */
    CHECK_EQ(m.inject_n, 1);
    CHECK(touch_merge_inject_failed(&m, 30));   /* the third */
    CHECK_EQ(m.inject_n, 0);
    CHECK(!touch_merge_inject_failed(&m, 30));   /* nothing left to drop */

    /* Asked again only every 100ms from the last try. */
    CHECK(!touch_merge_inject_due(&m, 31));
    CHECK(!touch_merge_inject_due(&m, 129));
    CHECK(touch_merge_inject_due(&m, 130));
    (void)touch_merge_inject_failed(&m, 130);
    CHECK(!touch_merge_inject_due(&m, 229));
    CHECK(touch_merge_inject_due(&m, 230));

    /* An answer puts it back on every poll. */
    CHECK(touch_merge_inject(&m, i, 1, true, 230));
    CHECK(touch_merge_inject_due(&m, 231));
    CHECK_EQ(m.fails, 0);
}

TEST_CASE(the_retry_timer_survives_the_clock_wrap)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    const uint32_t t = UINT32_MAX - 40u;
    for (int k = 0; k < 3; ++k) {
        (void)touch_merge_inject_failed(&m, t);
    }
    CHECK(!touch_merge_inject_due(&m, t + 50u));
    CHECK(touch_merge_inject_due(&m, t + 100u));
}

TEST_CASE(touch_is_as_old_as_the_older_source)
{
    CHECK_EQ(touch_merge_age(0, 0), 0);
    CHECK_EQ(touch_merge_age(5, 600), 600);
    CHECK_EQ(touch_merge_age(700, 3), 700);
    CHECK_EQ(touch_merge_age(UINT32_MAX, 0), UINT32_MAX);
}

/* A frame shorter than the glass's set holds the first glass points and
 * writes nothing past its end. */
TEST_CASE(a_short_frame_writes_nothing_past_its_end)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    const touch_point_t g[2] = { pt(0, 10, 10), pt(1, 20, 20) };
    touch_merge_glass(&m, g, 2);
    touch_point_t f[3];
    f[1] = pt(9, 999, 999);
    CHECK_EQ(touch_merge_frame(&m, f, 1), 1);
    CHECK_EQ(f[0].x, 10);
    CHECK_EQ(f[1].x, 999);
    CHECK_EQ(touch_merge_frame(&m, f, 0), 0);
    CHECK_EQ(touch_merge_frame(&m, f, -1), 0);
}

/* A count past TOUCH_MAX_POINTS keeps the first five; a negative one is
 * none. */
TEST_CASE(counts_are_clamped_to_the_frame)
{
    touch_merge_t m;
    touch_merge_reset(&m);
    touch_point_t six[TOUCH_MAX_POINTS + 1];
    for (int k = 0; k <= TOUCH_MAX_POINTS; ++k) {
        six[k] = pt((uint8_t)k, 10 * k, 10);
    }
    touch_merge_glass(&m, six, TOUCH_MAX_POINTS + 1);
    CHECK_EQ(m.glass_n, TOUCH_MAX_POINTS);
    (void)touch_merge_inject(&m, six, TOUCH_MAX_POINTS + 1, true, 0);
    CHECK_EQ(m.inject_n, TOUCH_MAX_POINTS);
    touch_merge_glass(&m, six, TOUCH_MAX_POINTS);
    CHECK_EQ(m.glass_n, TOUCH_MAX_POINTS);
    touch_merge_glass(&m, six, -1);
    CHECK_EQ(m.glass_n, 0);
    /* All five were cut for the glass's five: their lift changes the
     * injector's set and not the merged one. */
    CHECK(!touch_merge_inject(&m, six, -1, true, 10));
    CHECK_EQ(m.inject_n, 0);
}

TEST_CASE(null_merges_are_harmless)
{
    touch_merge_reset(NULL);
    touch_merge_glass(NULL, NULL, 1);
    CHECK(!touch_merge_inject_due(NULL, 0));
    CHECK(!touch_merge_inject(NULL, NULL, 0, true, 0));
    CHECK(!touch_merge_inject_failed(NULL, 0));
}

/* ------------------------------------------- STOP, through the router */

static touch_merge_t   mg;
static touch_tracker_t trk;

static void panel_fresh(void)
{
    ui_theme_set(UI_THEME_DARK);
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    touch_merge_reset(&mg);
    touch_tracker_reset(&trk);
    (void)ui_router_take_stop();
}

/* The merged frame, through the tracker, to the router: touch.c's path. */
static void publish(void)
{
    touch_point_t f[TOUCH_MAX_POINTS];
    const int n = touch_merge_frame(&mg, f, TOUCH_MAX_POINTS);
    touch_event_t ev[TOUCH_MAX_POINTS * 2];
    const int k = touch_tracker_update(&trk, f, n, ev,
                                       (int)(sizeof(ev) / sizeof(ev[0])));
    for (int i = 0; i < k; ++i) {
        ui_router_event(&ev[i]);
    }
}

static touch_point_t stop_point(void)
{
    const gfx_rect_t r = ui_band_stop_rect();
    return pt(0, r.x + r.w / 2, r.y + r.h / 2);
}

/* The router latches STOP on the release of a press that came down on it
 * and is still on it (ui_router.c): each case lifts the finger. */
static void glass_lift(void)
{
    touch_merge_glass(&mg, NULL, 0);
    publish();
}

/* An injected hold is under way on a screen; the operator presses STOP on
 * the glass.  The router latches it. */
TEST_CASE(stop_on_the_glass_wins_over_an_injected_hold)
{
    panel_fresh();
    const touch_point_t hold[1] = { pt(0, 400, 300) };
    CHECK(touch_merge_inject(&mg, hold, 1, true, 0));
    publish();
    CHECK(!ui_router_take_stop());

    const touch_point_t stop[1] = { stop_point() };
    touch_merge_glass(&mg, stop, 1);
    publish();
    glass_lift();
    CHECK(ui_router_take_stop());
}

/* Five injected contacts, then STOP on the glass: the glass's point is in
 * the frame and an injected one makes room. */
TEST_CASE(stop_on_the_glass_wins_over_five_injected_contacts)
{
    panel_fresh();
    touch_point_t inj[TOUCH_MAX_POINTS];
    for (int k = 0; k < TOUCH_MAX_POINTS; ++k) {
        inj[k] = pt((uint8_t)k, 100 + 60 * k, 300);
    }
    (void)touch_merge_inject(&mg, inj, TOUCH_MAX_POINTS, true, 0);
    publish();
    const touch_point_t stop[1] = { stop_point() };
    touch_merge_glass(&mg, stop, 1);
    publish();
    glass_lift();
    CHECK(ui_router_take_stop());
}

/* The injector fails while STOP is pressed: the drop of its contacts does
 * not take the glass's with it. */
TEST_CASE(stop_survives_an_injector_that_fails)
{
    panel_fresh();
    const touch_point_t hold[1] = { pt(0, 400, 300) };
    (void)touch_merge_inject(&mg, hold, 1, true, 0);
    publish();
    const touch_point_t stop[1] = { stop_point() };
    touch_merge_glass(&mg, stop, 1);
    for (uint32_t t = 10; t <= 30; t += 10) {
        if (touch_merge_inject_failed(&mg, t)) {
            publish();
        }
    }
    CHECK_EQ(mg.inject_n, 0);
    publish();
    touch_point_t f[TOUCH_MAX_POINTS];
    CHECK_EQ(touch_merge_frame(&mg, f, TOUCH_MAX_POINTS), 1);
    CHECK_EQ(f[0].x, stop[0].x);
    glass_lift();
    CHECK(ui_router_take_stop());
}

/* The injector at STOP: a STOP pressed by a recipe is a STOP too. */
TEST_CASE(an_injected_stop_stops)
{
    panel_fresh();
    const touch_point_t stop[1] = { stop_point() };
    (void)touch_merge_inject(&mg, stop, 1, true, 0);
    publish();
    CHECK(ui_router_take_stop());       /* on the press */
    (void)touch_merge_inject(&mg, NULL, 0, true, 10);
    publish();
    CHECK(!ui_router_take_stop());
}

/* ---------------------------------------- injector silence is SAFE */

/* What the panel passes: four good intervals, plus one (test_arming.c). */
#define SETTLE_MS (HEARTBEAT_GOOD_RUN * HEARTBEAT_PERIOD_MS + HEARTBEAT_PERIOD_MS)

/* The two numbers that make touch dead, written out: the panel reads a
 * poll's age against the first and the policy counts the second. */
TEST_CASE(the_touch_windows_are_200ms_and_500ms)
{
    CHECK_EQ(ARMING_TOUCH_FRESH_MS, 200u);
    CHECK_EQ(ARMING_TOUCH_DEAD_MS, 500u);
}

/*
 * The glass answers every 10ms throughout; the injector stops at 1000ms.
 * Touch reads as seen until its age reaches 200ms, and ARMING_TOUCH_DEAD_MS
 * (500ms) after the last time it was seen the bench disarms: at most
 * 700ms after the injector's last answer, the bound the glass has.
 */
TEST_CASE(a_silent_injector_takes_the_bench_to_safe)
{
    arming_t a;
    arming_init(&a, 0, SETTLE_MS);
    arming_touch_seen(&a, 0);
    arming_request_arm(&a, 0);
    uint32_t disarmed_at = 0;
    const uint32_t inj_stops = 1000;
    uint32_t inj_ok = 0;
    for (uint32_t t = 10; t <= 3000; t += 10) {
        if (t < inj_stops) {
            inj_ok = t;
        }
        const uint32_t age = touch_merge_age(0, t - inj_ok);
        if (age < PANEL_TOUCH_FRESH_MS) {
            arming_touch_seen(&a, t);
        }
        arming_touch_poll(&a, t);
        const arming_action_t act = arming_step(&a, t);
        if (t < inj_stops && t > SETTLE_MS + 20u) {
            CHECK(a.armed);
        }
        if (act == ARMING_ACT_DISARM && disarmed_at == 0u) {
            disarmed_at = t;
        }
    }
    const uint32_t last_ok = inj_stops - 10u;
    CHECK(disarmed_at > last_ok + ARMING_TOUCH_DEAD_MS);
    CHECK(disarmed_at <= last_ok + PANEL_TOUCH_FRESH_MS + ARMING_TOUCH_DEAD_MS);
    CHECK(!a.armed);
    CHECK(!arming_heartbeat(&a, 3000));
}

/* With no injector attached its age is 0: the glass alone decides. */
TEST_CASE(no_injector_leaves_the_glass_alone)
{
    CHECK_EQ(touch_merge_age(150, 0), 150);
    CHECK(touch_merge_age(0, 0) < PANEL_TOUCH_FRESH_MS);
}

/* ------------------------------------------ detach and re-attach */

/* What touch_inject.c does on every poll of the touch task: detach when
 * due; then probe a detached injector, or read an attached one.  @p answers
 * is whether 0x14 answers this time. */
static void inj_poll(touch_merge_t *m, uint32_t t, bool answers)
{
    (void)touch_merge_expire(m, t);
    if (!touch_merge_attached(m)) {
        if (touch_merge_probe_due(m, t)) {
            (void)touch_merge_probe(m, answers, t);
        }
    } else if (touch_merge_inject_due(m, t)) {
        if (answers) {
            (void)touch_merge_inject(m, NULL, 0, false, t);
        } else {
            (void)touch_merge_inject_failed(m, t);
        }
    }
}

/* touch_age_ms() in a build with the injector. */
static uint32_t panel_age(const touch_merge_t *m, uint32_t glass_age,
                          uint32_t t)
{
    return touch_merge_age(glass_age,
                           touch_merge_inject_age(touch_merge_attached(m),
                                                  m->ok_ms, t));
}

/* Silent since its last good read at 0: attached and counting at 999ms,
 * detached at 1000ms and after. */
TEST_CASE(an_injector_silent_for_1000_ms_detaches)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    CHECK(touch_merge_attached(&m));
    CHECK(!touch_merge_expire(&m, 999));
    CHECK(touch_merge_attached(&m));
    CHECK_EQ(touch_merge_inject_age(true, m.ok_ms, 999), 999);
    CHECK_EQ(panel_age(&m, 5, 999), 999);

    CHECK(touch_merge_expire(&m, 1000));
    CHECK(!touch_merge_attached(&m));
    CHECK_EQ(panel_age(&m, 5, 1000), 5);
    CHECK(!touch_merge_expire(&m, 1000));   /* once */

    touch_merge_t late;
    touch_merge_attach(&late, 0);
    CHECK(touch_merge_expire(&late, 1001));
    CHECK(!touch_merge_attached(&late));

    /* The age stops counting at 1000ms even before the touch task has
     * detached it: touch_age_ms() runs in another task. */
    CHECK_EQ(touch_merge_inject_age(true, 0, 999), 999);
    CHECK_EQ(touch_merge_inject_age(true, 0, 1000), 0);
    CHECK_EQ(touch_merge_inject_age(true, 0, 1001), 0);
    CHECK_EQ(touch_merge_inject_age(false, 0, 500), 0);
}

/* The last good read, not the attach, starts the clock. */
TEST_CASE(a_good_read_restarts_the_detach_clock)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    CHECK(!touch_merge_inject(&m, NULL, 0, false, 600));
    CHECK(!touch_merge_expire(&m, 1599));
    CHECK(touch_merge_expire(&m, 1600));
}

/* A detach drops the injected contacts, whether or not three reads failed
 * before it: the glass's poll can stop reading 0x14 altogether. */
TEST_CASE(a_detach_drops_the_injected_contacts)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    const touch_point_t g[1] = { pt(0, 10, 10) };
    const touch_point_t i[2] = { pt(0, 50, 60), pt(1, 70, 80) };
    touch_merge_glass(&m, g, 1);
    CHECK(touch_merge_inject(&m, i, 2, true, 0));
    CHECK(!touch_merge_expire(&m, 999));
    CHECK_EQ(m.inject_n, 2);
    CHECK(touch_merge_expire(&m, 1000));
    CHECK_EQ(m.inject_n, 0);
    touch_point_t f[TOUCH_MAX_POINTS];
    CHECK_EQ(touch_merge_frame(&m, f, TOUCH_MAX_POINTS), 1);
    CHECK_EQ(f[0].x, 10);
}

/* Detached, the glass's age is touch's age, however long the injector
 * stays silent. */
TEST_CASE(a_detached_injector_leaves_the_glass_age)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    for (uint32_t t = 10; t <= 30000; t += 10) {
        inj_poll(&m, t, false);
        if (t >= TOUCH_MERGE_DETACH_MS) {
            CHECK(!touch_merge_attached(&m));
            CHECK_EQ(panel_age(&m, 0, t), 0);
            CHECK_EQ(panel_age(&m, 150, t), 150);
        }
    }
    /* Not due, and a stray report is not taken. */
    CHECK(!touch_merge_inject_due(&m, 30000));
    const touch_point_t i[1] = { pt(0, 50, 60) };
    CHECK(!touch_merge_inject(&m, i, 1, true, 30000));
    CHECK_EQ(m.inject_n, 0);
    CHECK(!touch_merge_inject_failed(&m, 30000));
    CHECK(!touch_merge_attached(&m));
}

/* Detached at 1000ms: probed at 2000ms, again at 3000ms, and the first
 * answer re-attaches it with a fresh age. */
TEST_CASE(the_first_good_probe_reattaches)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    CHECK(touch_merge_expire(&m, 1000));
    CHECK(!touch_merge_probe_due(&m, 1999));
    CHECK(touch_merge_probe_due(&m, 2000));
    CHECK(!touch_merge_probe(&m, false, 2000));
    CHECK(!touch_merge_attached(&m));
    CHECK(!touch_merge_probe_due(&m, 2999));
    CHECK(touch_merge_probe_due(&m, 3000));
    CHECK(touch_merge_probe(&m, true, 3000));
    CHECK(touch_merge_attached(&m));
    CHECK_EQ(m.ok_ms, 3000);
    CHECK_EQ(m.fails, 0);
    CHECK_EQ(panel_age(&m, 0, 3000), 0);
    CHECK_EQ(panel_age(&m, 0, 3010), 10);
    /* Attached again: read on every poll, no more probes. */
    CHECK(touch_merge_inject_due(&m, 3010));
    CHECK(!touch_merge_probe_due(&m, 9000));
    CHECK(!touch_merge_probe(&m, true, 9000));
    /* A probe of an attached injector changes nothing. */
    CHECK_EQ(m.ok_ms, 3000);
}

/* Reads that fail just after a re-attach do not detach it at once: the
 * 1000ms run from the re-attach, and the next probe 1000ms after that. */
TEST_CASE(a_read_failing_just_after_reattach)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    CHECK(touch_merge_expire(&m, 1000));
    CHECK(touch_merge_probe(&m, true, 2000));
    for (uint32_t t = 2010; t < 3000; t += 10) {
        inj_poll(&m, t, false);
        CHECK(touch_merge_attached(&m));
        CHECK_EQ(panel_age(&m, 0, t), t - 2000u);
    }
    CHECK(touch_merge_expire(&m, 3000));
    CHECK(!touch_merge_probe_due(&m, 3999));
    CHECK(touch_merge_probe_due(&m, 4000));
}

/* An injector that never answers is probed once a second, never more. */
TEST_CASE(no_probe_more_often_than_once_a_second)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    uint32_t probes = 0;
    uint32_t last = 0;
    for (uint32_t t = 1; t <= 20000; ++t) {
        (void)touch_merge_expire(&m, t);
        if (!touch_merge_attached(&m) && touch_merge_probe_due(&m, t)) {
            if (probes > 0u) {
                CHECK(t - last >= TOUCH_MERGE_PROBE_MS);
            }
            CHECK(t >= 2000u);
            last = t;
            ++probes;
            (void)touch_merge_probe(&m, false, t);
        }
    }
    /* Detached at 1000ms, probed at 2000, 3000, ... 20000ms. */
    CHECK_EQ(probes, 19);
}

/* The detach and probe timers across the 32-bit millisecond wrap. */
TEST_CASE(detach_and_probe_survive_the_clock_wrap)
{
    touch_merge_t m;
    const uint32_t t = UINT32_MAX - 500u;
    touch_merge_attach(&m, t);
    CHECK(!touch_merge_expire(&m, t + 999u));
    CHECK_EQ(panel_age(&m, 0, t + 999u), 999);
    CHECK(touch_merge_expire(&m, t + 1000u));
    CHECK(!touch_merge_probe_due(&m, t + 1999u));
    CHECK(touch_merge_probe_due(&m, t + 2000u));
}

/* An injected press held when the injector goes silent is released by the
 * detach and does not come back with the re-attach: not on the probe, not
 * on a read with nothing new, not from a report taken while detached. */
TEST_CASE(no_injected_press_survives_a_detach_and_reattach)
{
    panel_fresh();
    touch_merge_attach(&mg, 0);
    const touch_point_t hold[1] = { pt(0, 400, 300) };
    CHECK(touch_merge_inject(&mg, hold, 1, true, 0));
    publish();
    CHECK_EQ(trk.prev_count, 1);

    CHECK(touch_merge_expire(&mg, 1000));
    publish();
    CHECK_EQ(trk.prev_count, 0);

    CHECK(!touch_merge_inject(&mg, hold, 1, true, 1500));
    CHECK(touch_merge_probe(&mg, true, 2000));
    publish();
    CHECK_EQ(trk.prev_count, 0);
    CHECK(!touch_merge_inject(&mg, NULL, 0, false, 2010));
    publish();
    CHECK_EQ(trk.prev_count, 0);
    touch_point_t f[TOUCH_MAX_POINTS];
    CHECK_EQ(touch_merge_frame(&mg, f, TOUCH_MAX_POINTS), 0);

    /* A press the injector reports after the re-attach is a press. */
    CHECK(touch_merge_inject(&mg, hold, 1, true, 2020));
    publish();
    CHECK_EQ(trk.prev_count, 1);
}

/* The glass answers every 10ms; the injector stops at 1000ms and never
 * comes back.  The bench disarms within 700ms of its last answer, the
 * heartbeat comes back at the detach, and nothing arms again. */
TEST_CASE(a_detached_injector_gives_the_heartbeat_back)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    arming_t a;
    arming_init(&a, 0, SETTLE_MS);
    arming_touch_seen(&a, 0);
    arming_request_arm(&a, 0);
    const uint32_t inj_stops = 1000;
    uint32_t disarmed_at = 0;
    uint32_t beat_back = 0;
    bool beat_lost = false;
    for (uint32_t t = 10; t <= 5000; t += 10) {
        inj_poll(&m, t, t < inj_stops);
        if (panel_age(&m, 0, t) < PANEL_TOUCH_FRESH_MS) {
            arming_touch_seen(&a, t);
        }
        arming_touch_poll(&a, t);
        const arming_action_t act = arming_step(&a, t);
        if (act == ARMING_ACT_DISARM && disarmed_at == 0u) {
            disarmed_at = t;
        }
        const bool beat = arming_heartbeat(&a, t);
        if (!beat) {
            beat_lost = true;
        } else if (beat_lost && beat_back == 0u) {
            beat_back = t;
        }
        if (t > inj_stops + TOUCH_MERGE_DETACH_MS) {
            CHECK(!a.armed);
            CHECK(beat);
        }
    }
    const uint32_t last_ok = inj_stops - 10u;
    CHECK(disarmed_at > last_ok + ARMING_TOUCH_DEAD_MS);
    CHECK(disarmed_at <= last_ok + PANEL_TOUCH_FRESH_MS + ARMING_TOUCH_DEAD_MS);
    CHECK(beat_lost);
    CHECK(beat_back >= last_ok + TOUCH_MERGE_DETACH_MS);
    CHECK(beat_back <= last_ok + TOUCH_MERGE_DETACH_MS + 10u);
    CHECK(!touch_merge_attached(&m));
}

/*
 * An injector that answers every probe and fails every read: attached for
 * 1000ms, detached for 1000ms, and again.  Its age never reaches
 * TOUCH_MERGE_DETACH_MS, so each loss of the heartbeat lasts at most from
 * 700ms (200ms to lose touch, then ARMING_TOUCH_DEAD_MS) to the detach,
 * plus one poll.  Nothing arms in between.
 */
TEST_CASE(a_flapping_injector_holds_the_heartbeat_no_longer)
{
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    arming_t a;
    arming_init(&a, 0, SETTLE_MS);
    arming_touch_seen(&a, 0);
    arming_request_arm(&a, 0);
    uint32_t low_since = 0;
    uint32_t longest = 0;
    uint32_t reattached = 0;
    bool was_attached = true;
    for (uint32_t t = 10; t <= 20000; t += 10) {
        inj_poll(&m, t, !touch_merge_attached(&m) || t < 500u);
        if (touch_merge_attached(&m) && !was_attached) {
            ++reattached;
        }
        was_attached = touch_merge_attached(&m);
        const uint32_t inj = touch_merge_inject_age(touch_merge_attached(&m),
                                                    m.ok_ms, t);
        CHECK(inj < TOUCH_MERGE_DETACH_MS);
        if (panel_age(&m, 0, t) < PANEL_TOUCH_FRESH_MS) {
            arming_touch_seen(&a, t);
        }
        arming_touch_poll(&a, t);
        (void)arming_step(&a, t);
        /* Last good read at 490ms: lost from 700ms, dead from 1200ms. */
        if (t >= 490u + PANEL_TOUCH_FRESH_MS + ARMING_TOUCH_DEAD_MS + 10u) {
            CHECK(!a.armed);
        }
        if (arming_heartbeat(&a, t)) {
            low_since = 0;
        } else {
            if (low_since == 0u) {
                low_since = t;
            }
            if (t - low_since > longest) {
                longest = t - low_since;
            }
        }
    }
    CHECK(reattached >= 8u);
    CHECK(longest > 0u);
    CHECK(longest <= TOUCH_MERGE_DETACH_MS - PANEL_TOUCH_FRESH_MS
                     - ARMING_TOUCH_DEAD_MS + 10u);
}

/* ---------------------------------------- the start-up-only look */

/* Nothing answered at start-up: whatever the bus does afterwards, the
 * injector is never read, probed or counted, and touch is the glass alone. */
TEST_CASE(nothing_at_start_means_no_probe_ever_later)
{
    touch_merge_t m;
    touch_merge_start(&m, false, 0);
    CHECK(!touch_merge_attached(&m));
    uint32_t probes = 0, reads = 0;
    for (uint32_t t = 0; t <= 60000u; t += 10u) {
        /* The glass reports, fails and goes quiet: none of it touches the
         * injector's state.  0x14 answers throughout. */
        touch_point_t g = pt(1, 100, 100);
        touch_merge_glass(&m, &g, (t / 1000u) % 3u == 0u ? 0 : 1);
        (void)touch_merge_expire(&m, t);
        if (touch_merge_probe_due(&m, t)) {
            ++probes;
        }
        if (touch_merge_probe(&m, true, t)) {
            ++probes;
        }
        if (touch_merge_inject_due(&m, t)) {
            ++reads;
        }
        CHECK(!touch_merge_inject(&m, &g, 1, true, t));
        CHECK(!touch_merge_inject_failed(&m, t));
        CHECK(!touch_merge_attached(&m));
        CHECK_EQ(panel_age(&m, 7, t), 7);
    }
    CHECK_EQ(probes, 0);
    CHECK_EQ(reads, 0);
    /* The merged frame is the glass's alone. */
    touch_point_t out[TOUCH_MAX_POINTS];
    touch_point_t g = pt(2, 5, 6);
    touch_merge_glass(&m, &g, 1);
    CHECK_EQ(touch_merge_frame(&m, out, TOUCH_MAX_POINTS), 1);
    CHECK_EQ(out[0].id, 2);
}

/* Not found at start, found 10s later: ignored until a restart, which
 * starts the merge again. */
TEST_CASE(an_injector_appearing_after_start_is_ignored_until_restart)
{
    touch_merge_t m;
    touch_merge_start(&m, false, 0);
    for (uint32_t t = 0; t < 10000u; t += 10u) {
        inj_poll(&m, t, false);
    }
    for (uint32_t t = 10000u; t < 30000u; t += 10u) {
        inj_poll(&m, t, true);           /* it answers now */
        CHECK(!touch_merge_attached(&m));
        CHECK(m.detached);
        CHECK_EQ(panel_age(&m, 3, t), 3);
    }
    touch_merge_start(&m, true, 30000u);  /* the next start finds it */
    CHECK(touch_merge_attached(&m));
    CHECK(!touch_merge_expire(&m, 30999u));
    CHECK(touch_merge_expire(&m, 31000u));
}

/* An injector that answered at start-up keeps today's behaviour: detached
 * after 1000ms silent, probed once a second, back on the first answer. */
TEST_CASE(present_at_start_detaches_and_reattaches_as_before)
{
    touch_merge_t m;
    touch_merge_start(&m, true, 0);
    CHECK(touch_merge_attached(&m));
    uint32_t t = 0;
    for (; t < 1000u; t += 10u) {
        inj_poll(&m, t, false);
    }
    inj_poll(&m, 1000u, false);
    CHECK(!touch_merge_attached(&m));
    CHECK(!touch_merge_probe_due(&m, 1999u));
    CHECK(touch_merge_probe_due(&m, 2000u));
    CHECK(!touch_merge_probe(&m, false, 2000u));
    CHECK(touch_merge_probe_due(&m, 3000u));
    CHECK(touch_merge_probe(&m, true, 3000u));
    CHECK(touch_merge_attached(&m));
    /* Silent once more: detached 1000ms after the re-attach. */
    CHECK(!touch_merge_expire(&m, 3999u));
    CHECK(touch_merge_expire(&m, 4000u));
}

TEST_CASE(null_detach_calls_are_harmless)
{
    touch_merge_start(NULL, true, 0);
    touch_merge_start(NULL, false, 0);
    touch_merge_attach(NULL, 0);
    CHECK(!touch_merge_attached(NULL));
    CHECK(!touch_merge_expire(NULL, 5000));
    CHECK(!touch_merge_probe_due(NULL, 5000));
    CHECK(!touch_merge_probe(NULL, true, 5000));
}

/* --------------------------------------- each source with its own map */

/*
 * The 7-inch ESP32-P4 board's two maps, as firmware/panel/components/gt911
 * builds them: the glass reports 1024 x 600 and is mirrored in x and y
 * (BOARD_TOUCH_MIRROR_X/Y); the injector sends panel pixels of the UI's
 * 1024 x 600 area, the whole glass, unmirrored (touch_inject_map()).
 */
static const touch_map_t k_glass_map = {
    .src_w = 1024, .src_h = 600, .mirror_x = true, .mirror_y = true,
    .rotation = TOUCH_ROTATION_0,
};
static const touch_map_t k_inject_map = {
    .src_w = 1024, .src_h = 600, .mirror_x = false, .mirror_y = false,
    .rotation = TOUCH_ROTATION_0,
};

/* The touch task's order: each source mapped with its own map, merged,
 * then cropped to the UI's 1024 x 600. */
static int panel_frame(const touch_point_t *glass, int ng,
                       const touch_point_t *inj, int ni, touch_point_t *out)
{
    touch_point_t g[TOUCH_MAX_POINTS];
    touch_point_t i[TOUCH_MAX_POINTS];
    if (ng > 0) {
        memcpy(g, glass, sizeof(g[0]) * (size_t)ng);
    }
    if (ni > 0) {
        memcpy(i, inj, sizeof(i[0]) * (size_t)ni);
    }
    touch_map_points(&k_glass_map, g, ng);
    touch_map_points(&k_inject_map, i, ni);
    touch_merge_t m;
    touch_merge_attach(&m, 0);
    touch_merge_glass(&m, g, ng);
    (void)touch_merge_inject(&m, i, ni, true, 0);
    const int n = touch_merge_frame(&m, out, TOUCH_MAX_POINTS);
    return touch_map_crop(out, n, 1024, 600);
}

TEST_CASE(an_injected_point_lands_on_the_pixel_it_names)
{
    static const int k[][2] = {
        { 0, 0 }, { 1023, 0 }, { 0, 599 }, { 1023, 599 }, { 512, 300 },
        { 100, 50 },
    };
    for (size_t c = 0; c < sizeof(k) / sizeof(k[0]); ++c) {
        const touch_point_t inj = pt(0, k[c][0], k[c][1]);
        touch_point_t out[TOUCH_MAX_POINTS];
        CHECK_EQ(panel_frame(NULL, 0, &inj, 1, out), 1);
        CHECK_EQ(out[0].x, k[c][0]);
        CHECK_EQ(out[0].y, k[c][1]);
        CHECK_EQ(out[0].id, 0x80);
    }
}

TEST_CASE(an_injected_point_past_the_ui_is_clamped_to_its_edge)
{
    const touch_point_t inj = pt(0, 1024, 600);
    touch_point_t out[TOUCH_MAX_POINTS];
    CHECK_EQ(panel_frame(NULL, 0, &inj, 1, out), 1);
    CHECK_EQ(out[0].x, 1023);
    CHECK_EQ(out[0].y, 599);
}

TEST_CASE(the_glass_lands_mirrored_on_the_ui_corners_and_center)
{
    /* Raw glass -> panel pixel: x' = 1023 - x, y' = 599 - y.  The UI is
     * the whole glass, so every corner of the glass is a corner of it. */
    static const int k[][4] = {
        { 1023, 599, 0, 0 },     /* the UI's top-left */
        { 0, 599, 1023, 0 },     /* top-right */
        { 1023, 0, 0, 599 },     /* bottom-left */
        { 0, 0, 1023, 599 },     /* bottom-right */
        { 511, 299, 512, 300 },  /* center */
    };
    for (size_t c = 0; c < sizeof(k) / sizeof(k[0]); ++c) {
        const touch_point_t g = pt(3, k[c][0], k[c][1]);
        touch_point_t out[TOUCH_MAX_POINTS];
        CHECK_EQ(panel_frame(&g, 1, NULL, 0, out), 1);
        CHECK_EQ(out[0].x, k[c][2]);
        CHECK_EQ(out[0].y, k[c][3]);
        CHECK_EQ(out[0].id, 3);
    }
}

TEST_CASE(no_point_of_the_glass_is_dropped)
{
    /* Raw (0, 0) is panel pixel (1023, 599); raw (223, 359) is (800, 240),
     * a column the 800 x 480 area of a smaller UI would drop. */
    const touch_point_t g[2] = { pt(0, 0, 0), pt(1, 223, 359) };
    touch_point_t out[TOUCH_MAX_POINTS];
    CHECK_EQ(panel_frame(g, 2, NULL, 0, out), 2);
    CHECK_EQ(out[0].x, 1023);
    CHECK_EQ(out[0].y, 599);
    CHECK_EQ(out[1].x, 800);
    CHECK_EQ(out[1].y, 240);
}

TEST_CASE(both_sources_at_once_keep_their_own_maps)
{
    /* The glass at the center, the injector at (100, 50): each where it
     * means, not the injector mirrored to (923, 549). */
    const touch_point_t g = pt(0, 511, 299);
    const touch_point_t inj = pt(0, 100, 50);
    touch_point_t out[TOUCH_MAX_POINTS];
    CHECK_EQ(panel_frame(&g, 1, &inj, 1, out), 2);
    CHECK_EQ(out[0].x, 512);
    CHECK_EQ(out[0].y, 300);
    CHECK_EQ(out[1].x, 100);
    CHECK_EQ(out[1].y, 50);
    CHECK_EQ(out[1].id, 0x80);
}

TEST_CASE(mapping_no_points_or_no_map_changes_nothing)
{
    touch_point_t p = pt(0, 5, 6);
    touch_map_points(&k_glass_map, &p, 0);
    touch_map_points(&k_glass_map, &p, -1);
    touch_map_points(NULL, &p, 1);
    touch_map_points(&k_glass_map, NULL, 1);
    CHECK_EQ(p.x, 5);
    CHECK_EQ(p.y, 6);
}

int main(void)
{
    RUN(glass_first_and_injected_ids_marked);
    RUN(the_touch_windows_are_200ms_and_500ms);
    RUN(a_full_frame_drops_injected_points_never_glass);
    RUN(a_source_with_no_report_keeps_its_set);
    RUN(three_failed_reads_drop_the_injected_contacts);
    RUN(the_retry_timer_survives_the_clock_wrap);
    RUN(touch_is_as_old_as_the_older_source);
    RUN(a_short_frame_writes_nothing_past_its_end);
    RUN(counts_are_clamped_to_the_frame);
    RUN(null_merges_are_harmless);
    RUN(stop_on_the_glass_wins_over_an_injected_hold);
    RUN(stop_on_the_glass_wins_over_five_injected_contacts);
    RUN(stop_survives_an_injector_that_fails);
    RUN(an_injected_stop_stops);
    RUN(a_silent_injector_takes_the_bench_to_safe);
    RUN(no_injector_leaves_the_glass_alone);
    RUN(an_injector_silent_for_1000_ms_detaches);
    RUN(a_good_read_restarts_the_detach_clock);
    RUN(a_detach_drops_the_injected_contacts);
    RUN(a_detached_injector_leaves_the_glass_age);
    RUN(the_first_good_probe_reattaches);
    RUN(a_read_failing_just_after_reattach);
    RUN(no_probe_more_often_than_once_a_second);
    RUN(detach_and_probe_survive_the_clock_wrap);
    RUN(no_injected_press_survives_a_detach_and_reattach);
    RUN(a_detached_injector_gives_the_heartbeat_back);
    RUN(a_flapping_injector_holds_the_heartbeat_no_longer);
    RUN(nothing_at_start_means_no_probe_ever_later);
    RUN(an_injector_appearing_after_start_is_ignored_until_restart);
    RUN(present_at_start_detaches_and_reattaches_as_before);
    RUN(null_detach_calls_are_harmless);
    RUN(an_injected_point_lands_on_the_pixel_it_names);
    RUN(an_injected_point_past_the_ui_is_clamped_to_its_edge);
    RUN(the_glass_lands_mirrored_on_the_ui_corners_and_center);
    RUN(no_point_of_the_glass_is_dropped);
    RUN(both_sources_at_once_keep_their_own_maps);
    RUN(mapping_no_points_or_no_map_changes_nothing);
    return test_summary("touch_merge");
}
