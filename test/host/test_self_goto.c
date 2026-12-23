/*
 * The screens the panel opens by itself, and a contact on the glass
 * (ui_router_goto_self()).
 *
 * Under test, each through the driver that asks for the screen: the
 * IOmcu's offer, the release reminder and the update run open nothing while
 * STOP is held for its 2s reset, while a STOP is latched or while any
 * contact is on the glass; the reset completes, and the screen opens on the
 * first frame after it with the glass clear.  A reason that goes meanwhile
 * opens nothing later.  The screens that follow what the bench did -- the
 * IOmcu update's progress, IOMCU under the logic analyser image, the
 * reminder's way back -- wait for the glass and not for the latch.  The
 * reminder takes no answer while it waits to go.  The progress's end goes
 * to UPDATES under a contact: STOP comes back with it.  So does the end of a
 * KST session, to SERVO's hub.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "coproc_update_screen.h"
#include "link_pages.h"
#include "stop_hold.h"
#include "upd_run.h"
#include "upd_screen.h"
#include "upd_spots.h"
#include "upd_wizard.h"

/** @brief A condition the rest of the case stands on: fail and return. */
#define REQUIRE(c)                                                            \
    do {                                                                      \
        if (!(c)) {                                                           \
            T_FAIL("required %s", #c);                                        \
            return;                                                           \
        }                                                                     \
    } while (0)

/** @brief One frame at 60 frames a second, s. */
#define FRAME_S (1.0f / 60.0f)

/** @brief A place on OVERVIEW between its tiles and the band. */
#define SPOT_X 512
#define SPOT_Y 590

static cu_driver_t    g_cu;
static cu_feed_t      g_cuf;
static cu_hand_t      g_hand;
static upd_driver_t   g_rem;
static upd_feed_t     g_remf;
static upd_run_t      g_run;
static upd_run_feed_t g_runf;

/** @brief The IOmcu's offer, a frame. */
static void offer_frame(void)
{
    coproc_update_drive(&g_cu, &g_cuf, false, &g_hand);
}

/** @brief The reminder, a frame. */
static void remind_frame(void) { upd_remind_drive(&g_rem, &g_remf); }

/** @brief The update run, a frame. */
static void run_frame(void) { (void)upd_run_drive(&g_run, &g_runf); }

/** @brief The offer's reason goes, or comes back. */
static void offer_reason(bool on) { g_cuf.offered = on; }

/** @brief The reminder's reason goes, or comes back. */
static void remind_reason(bool on) { g_remf.newer = on; }

/** @brief The run's reason goes, or comes back. */
static void run_reason(bool on) { g_runf.run = on; }

/** @brief A question the panel puts over the menu. */
typedef struct {
    const char     *name;
    void          (*frame)(void);        /**< its driver, one frame */
    void          (*reason)(bool on);    /**< what it stands on */
    ui_screen_id_t  to;                  /**< the screen it opens */
} opener_t;

static const opener_t k_openers[] = {
    { "the IOmcu's offer", offer_frame, offer_reason, SCREEN_UPDATES },
    { "the reminder", remind_frame, remind_reason, SCREEN_UPD_REMIND },
    { "the update run", run_frame, run_reason, SCREEN_UPDATES },
};
#define OPENERS (sizeof(k_openers) / sizeof(k_openers[0]))

/** @brief The band's STOP latched, or not; @p caps the IOmcu's. */
static void status(bool latched, uint16_t caps)
{
    const ui_bench_status_t st = { .link_up = true, .stop_latched = latched,
                                   .capabilities = caps };
    ui_router_set_status(&st);
}

/** @brief OVERVIEW, and each opener with its reason standing. */
static void start(void)
{
    fresh();
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_set_alert(NULL);
    status(false, 0u);
    (void)upd_screen_take_left();
    memset(&g_cu, 0, sizeof(g_cu));
    g_cuf = (cu_feed_t){ .offered = true, .offer_gen = 1u, .have_image = true,
                         .reachable = true, .check = CU_CHECK_DIFFERENT };
    memset(&g_rem, 0, sizeof(g_rem));
    g_remf = (upd_feed_t){ .remind = true, .available = true,
                           .have_net = true, .gate_open = true,
                           .newer = true };
    memset(&g_run, 0, sizeof(g_run));
    g_runf = (upd_run_feed_t){ .run = true };
}

/** @brief Contact 1 down on STOP while a STOP is latched: the 2s hold. */
static void hold_stop(void)
{
    const gfx_rect_t stop = ui_band_stop_rect();
    const touch_event_t down = {
        .type = TOUCH_EVENT_DOWN, .flags = TOUCH_FLAG_STOP_LATCHED,
        .point = { .id = 1, .x = (int16_t)(stop.x + 10), .y = 30,
                   .strength = 40 } };
    ui_router_event(&down);
}

/** @brief Contact 1 lifts from STOP. */
static void lift_stop(void)
{
    touch(ui_band_stop_rect().x + 10, 30, TOUCH_EVENT_UP, 1);
}

/* ------------------------------------------------- the reset of a STOP */

TEST_CASE(a_question_waits_for_the_2s_reset_of_a_stop)
{
    for (size_t i = 0u; i < OPENERS; ++i) {
        const opener_t *o = &k_openers[i];
        printf("    %s\n", o->name);
        start();
        status(true, 0u);
        hold_stop();
        bool reset = false, stayed = true;
        for (int f = 0; f < 150; ++f) {
            o->frame();
            ui_router_tick(FRAME_S);
            if (stop_hold_take_reset()) {
                reset = true;
                status(false, 0u);
            }
            stayed = stayed && ui_router_current() == SCREEN_OVERVIEW;
        }
        CHECK(stayed);
        CHECK(reset);
        lift_stop();
        o->frame();
        CHECK_EQ(ui_router_current(), o->to);
    }
}

TEST_CASE(a_question_waits_while_a_stop_is_latched)
{
    for (size_t i = 0u; i < OPENERS; ++i) {
        const opener_t *o = &k_openers[i];
        printf("    %s\n", o->name);
        start();
        status(true, 0u);
        for (int f = 0; f < 10; ++f) {
            o->frame();
        }
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        status(false, 0u);
        o->frame();
        CHECK_EQ(ui_router_current(), o->to);
    }
}

/* ---------------------------------------------------------- any contact */

TEST_CASE(a_question_waits_for_every_contact_and_opens_once)
{
    for (size_t i = 0u; i < OPENERS; ++i) {
        const opener_t *o = &k_openers[i];
        printf("    %s\n", o->name);
        start();
        touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
        touch(SPOT_X + 40, SPOT_Y, TOUCH_EVENT_DOWN, 0x80u);
        o->frame();
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
        o->frame();
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        touch(SPOT_X + 40, SPOT_Y, TOUCH_EVENT_UP, 0x80u);
        o->frame();
        CHECK_EQ(ui_router_current(), o->to);
    }
    /* The offer and the run open UPDATES once each. */
    start();
    offer_frame();
    ui_router_goto(SCREEN_OVERVIEW);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

TEST_CASE(a_tap_under_way_lands_where_it_was_meant)
{
    start();
    /* The first tile: its screen opens, not the question. */
    touch(150, 150, TOUCH_EVENT_DOWN, 1);
    offer_frame();
    remind_frame();
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    touch(150, 150, TOUCH_EVENT_UP, 1);
    const ui_screen_id_t at = ui_router_current();
    CHECK(at != SCREEN_OVERVIEW && at != SCREEN_UPDATES
          && at != SCREEN_UPD_REMIND);
    offer_frame();
    remind_frame();
    CHECK_EQ(ui_router_current(), at);
    ui_router_goto(SCREEN_OVERVIEW);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
}

TEST_CASE(a_reason_that_goes_while_the_question_waits_opens_nothing)
{
    for (size_t i = 0u; i < OPENERS; ++i) {
        const opener_t *o = &k_openers[i];
        printf("    %s\n", o->name);
        start();
        touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
        o->frame();
        o->reason(false);
        o->frame();
        touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
        o->frame();
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        /* Back: it had not counted as shown. */
        o->reason(true);
        o->frame();
        CHECK_EQ(ui_router_current(), o->to);
    }
}

TEST_CASE(the_run_still_holds_the_offer_while_it_waits)
{
    start();
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    run_frame();
    CHECK(upd_run_waits(&g_run, &g_runf));
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    run_frame();
    CHECK(!upd_run_waits(&g_run, &g_runf));
}

/* ------------------------------- the screens that follow what happened */

TEST_CASE(the_progress_of_a_switch_waits_for_the_glass_and_not_for_the_latch)
{
    start();
    ui_router_goto(SCREEN_IOMCU);
    status(true, 0u);
    g_cuf.active = true;
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);
    /* Its end goes back at once: STOP is on UPDATES, not here. */
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    g_cuf.active = false;
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_UPDATES);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
}

TEST_CASE(an_update_over_before_the_finger_lifts_shows_no_progress)
{
    start();
    ui_router_goto(SCREEN_IOMCU);
    g_cuf.active = true;
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    offer_frame();
    g_cuf.active = false;
    offer_frame();
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
}

TEST_CASE(the_logic_analyser_image_takes_the_screen_once_the_glass_is_clear)
{
    const uint16_t la = (uint16_t)LINK_CAP_LA_IMAGE;
    start();
    ui_router_goto(SCREEN_SUPPLY);
    status(true, 0u);
    hold_stop();
    bool reset = false, stayed = true;
    for (int f = 0; f < 150; ++f) {
        status(!reset, la);
        ui_router_tick(FRAME_S);
        reset = stop_hold_take_reset() || reset;
        stayed = stayed && ui_router_current() == SCREEN_SUPPLY;
    }
    CHECK(stayed);
    CHECK(reset);
    lift_stop();
    status(true, la);
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
}

TEST_CASE(the_reminder_gives_way_with_the_finger_and_takes_no_answer_before)
{
    start();
    remind_frame();
    REQUIRE(ui_router_current() == SCREEN_UPD_REMIND);
    /* NOT NOW is down as the bench arms. */
    touch(UP_R_IGNORE_X, UI_BAND_H + UP_R_ROW_Y, TOUCH_EVENT_DOWN, 1);
    g_remf.unsafe = true;
    remind_frame();
    CHECK_EQ(ui_router_current(), SCREEN_UPD_REMIND);
    touch(UP_R_IGNORE_X, UI_BAND_H + UP_R_ROW_Y, TOUCH_EVENT_UP, 1);
    status(true, 0u);                      /* a latch does not keep it */
    remind_frame();
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    CHECK(!g_rem.dismissed);
    status(false, 0u);
    g_remf.unsafe = false;
    remind_frame();
    CHECK_EQ(ui_router_current(), SCREEN_UPD_REMIND);
}

/* A change that must not wait: the page has lost its session. */
TEST_CASE(a_session_that_ends_goes_to_the_hub_under_a_contact)
{
    start();
    ui_router_goto(SCREEN_SERVO_KST);
    ui_router_tick(FRAME_S);
    REQUIRE(ui_router_current() == SCREEN_SERVO_KST);
    REQUIRE(kst_panel_is_open());
    status(true, 0u);
    hold_stop();
    kst_panel_close();
    ui_router_tick(FRAME_S);
    CHECK_EQ(ui_router_current(), SCREEN_SERVO);
    lift_stop();
}

int main(void)
{
    RUN(a_question_waits_for_the_2s_reset_of_a_stop);
    RUN(a_question_waits_while_a_stop_is_latched);
    RUN(a_question_waits_for_every_contact_and_opens_once);
    RUN(a_tap_under_way_lands_where_it_was_meant);
    RUN(a_reason_that_goes_while_the_question_waits_opens_nothing);
    RUN(the_run_still_holds_the_offer_while_it_waits);
    RUN(the_progress_of_a_switch_waits_for_the_glass_and_not_for_the_latch);
    RUN(an_update_over_before_the_finger_lifts_shows_no_progress);
    RUN(the_logic_analyser_image_takes_the_screen_once_the_glass_is_clear);
    RUN(the_reminder_gives_way_with_the_finger_and_takes_no_answer_before);
    RUN(a_session_that_ends_goes_to_the_hub_under_a_contact);
    return test_summary("self_goto");
}
