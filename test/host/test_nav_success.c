/**
 * @file
 * @brief The alert band's success (ui_router_set_success()): its colour, its
 *        time, and the alert and the notice that go before it.
 *
 * Cases:
 * - a_success_is_green_and_neither_an_alert_nor_a_notice
 * - the_text_reads_on_the_green_the_amber_and_the_red
 * - a_success_shows_for_4_s_and_a_tap_clears_it
 * - an_alert_and_a_notice_replace_a_success
 * - a_success_waits_for_an_alert_and_for_a_notice
 * - a_waiting_notice_keeps_its_place_before_a_success
 * - a_newer_alert_or_notice_drops_a_waiting_success
 * - a_held_alert_covers_a_success_and_drops_the_one_waiting
 * - a_held_alert_leaves_a_passing_alert
 * - a_long_success_shows_for_30_s_and_only_an_alert_ends_it
 * - a_long_success_goes_on_after_what_covers_it
 * - a_success_from_the_slot_never_touches_its_alert
 * - stop_a_fault_and_a_switch_to_safe_clear_a_success
 * - a_success_leaves_the_status_band_as_it_is
 * - in_any_order_no_success_hides_an_alert_or_follows_a_newer_one
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>

#include "link_pages_status.h"
#include "nav_rig.h"

/** @brief A tap on the alert band: 4px under its top edge. */
#define BAND_TAP_Y (UI_ALERT_Y + 4)

/** @brief The menu with no text on the alert band. */
static void menu(void)
{
    fresh();
    to_overview();
}

/** @brief The alert band's fill in a whole frame. */
static gfx_color_t band_fill(void)
{
    ui_router_invalidate();
    ui_router_render(&cv, 0);
    return fb[(size_t)(H - UI_ALERT_H + 2) * W + 4];
}

/** @brief Whether the band shows @p text as a success. */
static bool success_is(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, text) == 0 && ui_router_alert_is_success();
}

/** @brief Whether the band shows @p text as a notice. */
static bool notice_is(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, text) == 0 && ui_router_alert_is_notice();
}

/** @brief Whether the band shows @p text as an alert. */
static bool alert_is(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, text) == 0 && !ui_router_alert_is_notice()
        && !ui_router_alert_is_success();
}

TEST_CASE(a_success_is_green_and_neither_an_alert_nor_a_notice)
{
    menu();
    CHECK(!ui_router_alert_is_success());
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        ui_theme_set((ui_theme_id_t)th);
        ui_router_set_success("ASW 28 SAVED");
        CHECK(success_is("ASW 28 SAVED"));
        CHECK(!ui_router_alert_is_notice());
        CHECK_EQ(band_fill(), ui_theme_color(UI_C_OK));
        /* Its text is in the ink of a fill, none in the page's. */
        int dark = 0;
        int light = 0;
        for (int y = UI_ALERT_Y; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                const gfx_color_t p = fb[(size_t)y * W + x];
                dark += (p == ui_theme_color(UI_C_TEXT_ON_FILL));
                light += (p == ui_theme_color(UI_C_TEXT));
            }
        }
        CHECK(dark > 100);
        CHECK_EQ(light, 0);
        ui_router_set_notice("a notice");
        CHECK(notice_is("a notice"));
        CHECK_EQ(band_fill(), ui_theme_color(UI_C_WARN_FILL));
        ui_router_set_alert("an alert");
        CHECK(alert_is("an alert"));
        CHECK_EQ(band_fill(), ui_theme_color(UI_C_DANGER_FILL));
        ui_router_set_alert(NULL);
    }
    ui_theme_set(UI_THEME_DARK);
    ui_router_set_success(NULL);
    CHECK(ui_router_alert() == NULL);
}

/** @brief The WCAG relative luminance of 0xRRGGBB, 0 to 1. */
static double luminance(uint32_t rgb)
{
    static const double k_w[3] = { 0.2126, 0.7152, 0.0722 };
    double sum = 0.0;
    for (int i = 0; i < 3; ++i) {
        const double c = (double)((rgb >> (16 - 8 * i)) & 0xFFu) / 255.0;
        sum += k_w[i] * ((c <= 0.03928) ? c / 12.92
                                        : pow((c + 0.055) / 1.055, 2.4));
    }
    return sum;
}

/** @brief The WCAG contrast of an ink on a fill of a theme. */
static double text_on(ui_theme_id_t th, ui_color_id_t fill, ui_color_id_t ink)
{
    const double a = luminance(ui_theme_rgb24(th, fill)) + 0.05;
    const double b = luminance(ui_theme_rgb24(th, ink)) + 0.05;
    return (a > b) ? a / b : b / a;
}

/* Each of the band's three fills under its ink: dark in the dark theme, white
 * in the light one, and dark on the amber in both. */
TEST_CASE(the_text_reads_on_the_green_the_amber_and_the_red)
{
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        const ui_color_id_t amber = th == (int)UI_THEME_DARK
                                        ? UI_C_TEXT_ON_FILL : UI_C_TEXT;
        CHECK(text_on((ui_theme_id_t)th, UI_C_OK, UI_C_TEXT_ON_FILL) >= 4.5);
        CHECK(text_on((ui_theme_id_t)th, UI_C_WARN_FILL, amber) >= 4.5);
        CHECK(text_on((ui_theme_id_t)th, UI_C_DANGER_FILL,
                      UI_C_TEXT_ON_FILL) >= 4.5);
    }
}

TEST_CASE(a_success_shows_for_4_s_and_a_tap_clears_it)
{
    menu();
    ui_router_set_success("ASW 28 SAVED");
    ui_router_tick(1.0f);           /* the frame it arrives in: no time */
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_set_success("Bixler SAVED");      /* a later one starts anew */
    ui_router_tick(1.0f);
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(success_is("Bixler SAVED"));
    ui_router_tick(0.5f);
    CHECK(ui_router_alert() == NULL);

    ui_router_set_success("ASW 28 SAVED");
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

TEST_CASE(an_alert_and_a_notice_replace_a_success)
{
    menu();
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_notice("a notice");
    CHECK(notice_is("a notice"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);       /* it does not come back */

    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_alert("an alert");
    CHECK(alert_is("an alert"));
    ui_router_tick(0.0f);
    ui_router_tick(UI_NOTICE_SHOW_S + 1.0f);
    CHECK(alert_is("an alert"));            /* with the alert's own 30s */
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_success_waits_for_an_alert_and_for_a_notice)
{
    menu();
    ui_router_set_alert("an alert");
    ui_router_set_success("ASW 28 SAVED");
    CHECK(alert_is("an alert"));
    tap(400, BAND_TAP_Y);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_set_alert(NULL);

    ui_router_set_notice("a notice");
    ui_router_tick(0.0f);
    ui_router_set_success("ASW 28 SAVED");
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(notice_is("a notice"));
    ui_router_tick(0.5f);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_tick(0.0f);
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(success_is("ASW 28 SAVED"));      /* its own 4s */
    ui_router_tick(0.5f);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_waiting_notice_keeps_its_place_before_a_success)
{
    menu();
    ui_router_set_alert("an alert");
    ui_router_set_notice("a notice");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_alert(NULL);
    CHECK(notice_is("a notice"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);

    ui_router_set_alert("an alert");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_notice("a notice");
    ui_router_set_alert(NULL);
    CHECK(notice_is("a notice"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);
}

/* An alert is up, a save works, the next one fails: closing the failure
 * shows no green after it. */
TEST_CASE(a_newer_alert_or_notice_drops_a_waiting_success)
{
    menu();
    ui_router_set_alert("an older alert");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_alert("The card is full.");
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);

    ui_router_set_notice("a notice");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_notice("a newer refusal");
    CHECK(notice_is("a newer refusal"));
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);

    /* A waiting notice stays through a newer alert. */
    ui_router_set_alert("an older alert");
    ui_router_set_notice("a notice");
    ui_router_set_alert("The card is full.");
    tap(400, BAND_TAP_Y);
    CHECK(notice_is("a notice"));
}

TEST_CASE(a_held_alert_covers_a_success_and_drops_the_one_waiting)
{
    menu();
    ui_router_set_success("ASW 28 SAVED");
    ui_router_hold_alert("a held alert");
    CHECK(alert_is("a held alert"));
    ui_router_hold_alert(NULL);
    CHECK(ui_router_alert() == NULL);

    /* Set while only the held alert is up, it waits for its end. */
    ui_router_hold_alert("a held alert");
    ui_router_set_success("ASW 28 SAVED");
    CHECK(alert_is("a held alert"));
    ui_router_tick(1.0f);
    CHECK(alert_is("a held alert"));
    ui_router_hold_alert(NULL);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_set_alert(NULL);

    /* One that waits behind the notice a held alert replaces is dropped. */
    ui_router_set_notice("a notice");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_hold_alert("a held alert");
    CHECK(alert_is("a held alert"));
    CHECK_EQ(band_fill(), ui_theme_color(UI_C_DANGER_FILL));
    ui_router_hold_alert(NULL);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_held_alert_leaves_a_passing_alert)
{
    menu();
    ui_router_set_alert("an alert");
    const uint32_t n = ui_router_alert_number();
    ui_router_hold_alert("a held alert");
    CHECK(alert_is("an alert"));
    CHECK_EQ(ui_router_alert_number(), n);
    tap(400, BAND_TAP_Y);
    CHECK(alert_is("a held alert"));
    ui_router_hold_alert(NULL);
}

/** @brief The bench's status: the link up, @p faults, ARMED or SAFE. */
static void status(uint16_t faults, bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.armed = armed;
    st.faults = faults;
    ui_router_set_status(&st);
}

TEST_CASE(stop_a_fault_and_a_switch_to_safe_clear_a_success)
{
    const gfx_rect_t stop = ui_band_stop_rect();
    for (int waits = 0; waits < 2; ++waits) {
        for (int by = 0; by < 3; ++by) {
            menu();
            status(0u, by == 2);
            (void)ui_router_take_stop();
            if (waits != 0) {
                ui_router_set_notice("a notice");
            }
            ui_router_set_success("ASW 28 SAVED");
            CHECK(ui_router_alert() != NULL);
            if (by == 0) {
                touch(stop.x + stop.w / 2, stop.y + stop.h / 2,
                      TOUCH_EVENT_DOWN, 1);
                CHECK(ui_router_take_stop());       /* the press acts */
            } else {
                status((by == 1) ? LINK_FAULT_HEARTBEAT : 0u, false);
            }
            ui_router_tick(0.016f);
            CHECK(ui_router_alert() == NULL);
        }
    }
    status(0u, false);
}

/* What is ARMED, what is on and STOP stand in the status band at the top;
 * the alert band's fill covers none of it. */
TEST_CASE(a_success_leaves_the_status_band_as_it_is)
{
    menu();
    status(0u, true);
    (void)band_fill();
    const size_t n = (size_t)(H - UI_ALERT_H) * W;
    gfx_color_t *was = malloc(n * sizeof(*was));
    REQUIRE_ALLOC(was);
    memcpy(was, fb, n * sizeof(*was));
    ui_router_set_success("ASW 28 SAVED");
    CHECK_EQ(band_fill(), ui_theme_color(UI_C_OK));
    CHECK(memcmp(was, fb, n * sizeof(*was)) == 0);
    free(was);
    status(0u, false);
}

/* The end of an update: 30s, or until the tap on the band. */
TEST_CASE(a_long_success_shows_for_30_s_and_only_an_alert_ends_it)
{
    menu();
    status(0u, true);
    ui_router_set_success_long(NULL);
    CHECK(ui_router_alert() == NULL);
    ui_router_set_success_long("IOmcu updated");
    CHECK_EQ(band_fill(), ui_theme_color(UI_C_OK));
    ui_router_tick(0.0f);
    const gfx_rect_t stop = ui_band_stop_rect();
    touch(stop.x + stop.w / 2, stop.y + stop.h / 2, TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_take_stop());
    touch(stop.x + stop.w / 2, stop.y + stop.h / 2, TOUCH_EVENT_UP, 1);
    status(LINK_FAULT_HEARTBEAT, false);
    ui_router_goto(SCREEN_LOGS);
    ui_router_tick(UI_ALERT_SHOW_S - 0.5f);
    CHECK(success_is("IOmcu updated"));
    ui_router_tick(0.5f);
    CHECK(ui_router_alert() == NULL);
    status(0u, false);

    ui_router_set_success_long("IOmcu updated");
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);

    ui_router_set_success_long("IOmcu updated");
    ui_router_set_alert("an alert");
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);

    /* Behind an alert it waits, through STOP and a change of screen, and a
     * short one does not take its place. */
    ui_router_set_alert("an alert");
    ui_router_set_success_long("IOmcu updated");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_goto(SCREEN_OVERVIEW);
    tap(400, BAND_TAP_Y);
    CHECK(success_is("IOmcu updated"));
}

TEST_CASE(a_long_success_goes_on_after_what_covers_it)
{
    for (int by = 0; by < 2; ++by) {
        menu();
        ui_router_set_success_long("IOmcu updated");
        ui_router_tick(0.0f);
        ui_router_tick(20.0f);
        if (by == 0) {
            ui_router_set_notice("DIAL LOST");
            ui_router_set_notice("a hint");     /* a second one keeps it */
            CHECK(notice_is("a hint"));
        } else {
            ui_router_set_success("ASW 28 SAVED");
            CHECK(success_is("ASW 28 SAVED"));
        }
        ui_router_tick(0.0f);
        ui_router_tick(UI_NOTICE_SHOW_S);
        CHECK(success_is("IOmcu updated"));
        ui_router_tick(0.0f);
        ui_router_tick(9.5f);                   /* 29.5s of its 30s */
        CHECK(success_is("IOmcu updated"));
        ui_router_tick(0.5f);
        CHECK(ui_router_alert() == NULL);
    }
    /* A newer update's end takes the place of the one a notice covers. */
    ui_router_set_success_long("IOmcu updated");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_success_long("Dial updated");
    CHECK(success_is("Dial updated"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);
}

/** @brief One frame of the render loop over the control task's slot. */
static void slot_frame(ui_alert_slot_t *slot, ui_alert_band_t *band)
{
    char text[UI_ALERT_MAX];
    char done[UI_ALERT_MAX];
    const bool have = ui_alert_slot_take(slot, text, sizeof(text));
    const bool have_done = ui_alert_slot_take_done(slot, done, sizeof(done));
    (void)ui_alert_band_update(band, have ? text : NULL, slot->taken,
                               slot->withdrawn);
    ui_router_set_success_long(have_done ? done : NULL);
}

TEST_CASE(a_success_from_the_slot_never_touches_its_alert)
{
    menu();
    ui_alert_slot_t slot = {0};
    ui_alert_band_t band = {0};
    ui_alert_slot_post_done(&slot, "IOmcu updated");
    slot_frame(&slot, &band);
    CHECK(success_is("IOmcu updated"));
    tap(400, BAND_TAP_Y);
    slot_frame(&slot, &band);                   /* once */
    CHECK(ui_router_alert() == NULL);

    /* An alert before it in the same frame shows first, red. */
    const uint32_t n = ui_alert_slot_post(&slot, "an alert");
    ui_alert_slot_post_done(&slot, "IOmcu updated");
    CHECK(slot.pending);
    CHECK_EQ(slot.posted, n);
    slot_frame(&slot, &band);
    CHECK(alert_is("an alert"));
    CHECK_EQ(band_fill(), ui_theme_color(UI_C_DANGER_FILL));
    ui_alert_slot_withdraw(&slot, n);
    slot_frame(&slot, &band);
    CHECK(success_is("IOmcu updated"));
    ui_router_set_alert(NULL);

    /* An alert after it in the same frame drops it. */
    ui_alert_slot_post_done(&slot, "IOmcu updated");
    (void)ui_alert_slot_post(&slot, "a newer alert");
    slot_frame(&slot, &band);
    CHECK(alert_is("a newer alert"));
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);
}

/** @brief xorshift32: the walk's numbers, the same on every run. */
static uint32_t rnd(uint32_t *s)
{
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

/** @brief What the walk knows of the band: when each kind was last set, as
 *         step numbers, and the alert that has to show. */
typedef struct {
    unsigned alert;     /**< the last alert's step, passing or held */
    unsigned notice;    /**< the last notice's step                 */
    unsigned drop;      /**< the last STOP, SAFE or fault's step    */
    unsigned red;       /**< the passing alert's step, 0 none       */
    unsigned held;      /**< the held alert's step, 0 none          */
    float    red_age;   /**< how long the passing one has shown, s  */
    bool     red_fresh; /**< set since the last tick                */
} walk_t;

/** @brief The step in a text "A12"; 0 when its letter is not @p kind. */
static unsigned step_of(const char *text, char kind)
{
    return (text != NULL && text[0] == kind)
        ? (unsigned)strtoul(text + 1, NULL, 10) : 0u;
}

/** @brief One random call on the router, and the same in the walk. */
static void walk_step(walk_t *m, uint32_t *seed, unsigned step)
{
    char text[16];
    const uint32_t op = rnd(seed) % 14u;
    const float dt = (float)(rnd(seed) % 5u) * 1.25f;
    switch (op) {
    case 0:
        (void)snprintf(text, sizeof(text), "A%u", step);
        ui_router_set_alert(text);
        m->alert = m->red = step;
        m->red_age = 0.0f;
        m->red_fresh = true;
        break;
    case 1: case 2:
        (void)snprintf(text, sizeof(text), "N%u", step);
        ui_router_set_notice(text);
        m->notice = step;
        break;
    case 3: case 4:
        (void)snprintf(text, sizeof(text), "S%u", step);
        ui_router_set_success(text);
        break;
    case 5:
        (void)snprintf(text, sizeof(text), "L%u", step);
        ui_router_set_success_long(text);
        break;
    case 6:
        (void)snprintf(text, sizeof(text), "H%u", step);
        ui_router_hold_alert(text);
        m->alert = m->held = step;
        break;
    case 7:
        ui_router_hold_alert(NULL);
        m->held = 0u;
        break;
    case 8:
        ui_router_set_alert(NULL);
        m->red = 0u;
        break;
    case 9:
        status(0u, true);
        status(0u, false);
        m->drop = step;
        break;
    case 10:
        if (ui_router_withdraw_alert(ui_router_alert_number())) {
            m->red = 0u;
        }
        break;
    default:
        ui_router_tick(dt);
        if (m->red_fresh) {
            m->red_fresh = false;
        } else if (m->red != 0u) {
            m->red_age += dt;
            if (m->red_age >= UI_ALERT_SHOW_S) {
                m->red = 0u;
            }
        }
        break;
    }
}

/* Alerts, notices, successes, held alerts, clears, SAFE and time in any
 * order: an alert shows, red, for exactly its time; no success shows once
 * a newer alert was set, nor a short one after a newer notice or SAFE. */
TEST_CASE(in_any_order_no_success_hides_an_alert_or_follows_a_newer_one)
{
    unsigned greens = 0u;
    unsigned longs = 0u;
    for (uint32_t run = 1u; run <= 8u; ++run) {
        uint32_t seed = 0x9E3779B9u * run;
        walk_t m = {0};
        menu();
        status(0u, false);
        for (unsigned step = 1u; step <= 10000u; ++step) {
            walk_step(&m, &seed, step);
            const char *a = ui_router_alert();
            bool ok = true;
            if (m.red != 0u) {
                ok = step_of(a, 'A') == m.red;
            } else if (m.held != 0u) {
                ok = step_of(a, 'H') == m.held;
            } else if (a != NULL && a[0] == 'S') {
                const unsigned n = step_of(a, 'S');
                ok = n > m.alert && n > m.notice && n > m.drop;
                ++greens;
            } else if (a != NULL && a[0] == 'L') {
                ok = step_of(a, 'L') > m.alert;
                ++longs;
            } else {
                ok = a == NULL || a[0] == 'N';
            }
            ok = ok && ui_router_alert_is_success()
                           == (a != NULL && (a[0] == 'S' || a[0] == 'L'))
                 && ui_router_alert_is_notice() == (a != NULL && a[0] == 'N');
            if (!ok) {
                T_FAIL("run %u step %u: \"%s\", alert %u held %u",
                       (unsigned)run, step, a != NULL ? a : "", m.red, m.held);
                return;
            }
        }
    }
    CHECK(greens > 100u);
    CHECK(longs > 100u);
}

int main(void)
{
    RUN(a_success_is_green_and_neither_an_alert_nor_a_notice);
    RUN(the_text_reads_on_the_green_the_amber_and_the_red);
    RUN(a_success_shows_for_4_s_and_a_tap_clears_it);
    RUN(an_alert_and_a_notice_replace_a_success);
    RUN(a_success_waits_for_an_alert_and_for_a_notice);
    RUN(a_waiting_notice_keeps_its_place_before_a_success);
    RUN(a_newer_alert_or_notice_drops_a_waiting_success);
    RUN(a_held_alert_covers_a_success_and_drops_the_one_waiting);
    RUN(a_held_alert_leaves_a_passing_alert);
    RUN(a_long_success_shows_for_30_s_and_only_an_alert_ends_it);
    RUN(a_long_success_goes_on_after_what_covers_it);
    RUN(a_success_from_the_slot_never_touches_its_alert);
    RUN(stop_a_fault_and_a_switch_to_safe_clear_a_success);
    RUN(a_success_leaves_the_status_band_as_it_is);
    RUN(in_any_order_no_success_hides_an_alert_or_follows_a_newer_one);
    return test_summary("nav_success");
}
