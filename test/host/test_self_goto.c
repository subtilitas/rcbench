/**
 * @file
 * @brief The screens the panel opens by itself, and a contact on the glass
 *         (ui_router_goto_self()).
 *
 * Under test, each through the driver that asks for the screen: the
 * IOmcu's offer, the release reminder and the update run open nothing while
 * STOP is held for its 2s reset, while a STOP is latched or while any
 * contact is on the glass; the reset completes, and the screen opens on the
 * first frame after it with the glass clear.  A reason that goes meanwhile
 * opens nothing later.  The screens that follow what the bench did -- the
 * IOmcu update's progress, IOMCU under the logic analyser image, the
 * reminder's way back -- wait for the glass and not for the latch.  The
 * reminder takes no answer while it waits to go.  A contact older than 10s
 * holds nothing back, but for a STOP pressed or latched.  An offer takes no
 * press for its first 700ms.  The progress waits for IOMCU's hold alone,
 * 1s at most.  A press on STOP, and the reset's hold, go on between two
 * screens with the band and end on one without.  The progress's end goes
 * to UPDATES under a contact: STOP comes back with it.  So does the end of a
 * KST session, to SERVO's hub.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "board_ask.h"
#include "busfault_screen.h"
#include "coproc_update_screen.h"
#include "iomcu_screen.h"
#include "link_pages_identity.h"
#include "shot_hold.h"
#include "stop_hold.h"
#include "ui_footer.h"
#include "upd_run.h"
#include "upd_screen.h"
#include "upd_spots.h"
#include "upd_wizard.h"
#include "../../shared/ui/update/iomcu_screen_test.h"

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

/** @brief IOMCU on top, INSTALL's hold done by contact @p id, still down,
 *         and the view on the switch it asked for. */
static void hold_install(uint8_t id)
{
    ui_router_goto(SCREEN_IOMCU);
    iomcu_view_t v;
    memset(&v, 0, sizeof(v));
    v.link_up = true;
    v.la_carried = true;
    iomcu_screen_set_view(&v);
    const gfx_rect_t r = iomcu_screen_part(IOMCU_PART_INSTALL);
    touch(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2, TOUCH_EVENT_DOWN, id);
    CHECK(!iomcu_screen_held());
    for (int f = 0; f < 130; ++f) {
        ui_router_tick(FRAME_S);
    }
    iomcu_cmd_t cmd;
    CHECK(iomcu_screen_take(&cmd) && cmd.op == IOMCU_CMD_INSTALL);
    v.switching = true;
    iomcu_screen_set_view(&v);
    ui_router_tick(FRAME_S);
    CHECK(iomcu_screen_held());
}

/** @brief Contact @p id lifts from INSTALL. */
static void lift_install(uint8_t id)
{
    const gfx_rect_t r = iomcu_screen_part(IOMCU_PART_INSTALL);
    touch(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2, TOUCH_EVENT_UP, id);
}

TEST_CASE(the_progress_of_a_switch_waits_for_its_hold_alone)
{
    /* A stuck contact and a latched STOP hold nothing back. */
    start();
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    hold_install(2);
    status(true, 0u);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    CHECK(iomcu_screen_held());          /* another contact's lift is none */
    g_cuf.active = true;
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    lift_install(2);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);

    /* The hold's own finger rests: 1s from the first ask. */
    start();
    hold_install(2);
    g_cuf.active = true;
    offer_frame();
    ui_router_tick(0.99f);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);
    ui_router_tick(0.02f);
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);

    /* Frames with no update count nothing. */
    start();
    hold_install(2);
    g_cuf.active = true;
    offer_frame();
    ui_router_tick(0.9f);
    g_cuf.active = false;
    ui_router_tick(0.9f);
    g_cuf.active = true;
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_IOMCU);

    /* Lost touch events and a change of screen end it. */
    start();
    hold_install(2);
    ui_router_cancel_gestures();
    CHECK(!iomcu_screen_held());
    hold_install(2);
    ui_router_goto(SCREEN_OVERVIEW);
    CHECK(!iomcu_screen_held());

    /* Another control's finger is not the hold's. */
    start();
    ui_router_goto(SCREEN_IOMCU);
    iomcu_view_t la;
    memset(&la, 0, sizeof(la));
    la.link_up = true;
    la.carrier = (uint8_t)BOARD_ASK_ROW_NO;
    la.carrier_ready = true;
    iomcu_screen_set_view(&la);
    const gfx_rect_t again = iomcu_screen_part(IOMCU_PART_CARRIER);
    touch(again.x + 10, UI_BAND_H + again.y + 10, TOUCH_EVENT_DOWN, 1);
    g_cuf.active = true;
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);

    /* HOME under a stuck contact: the progress comes over any screen. */
    start();
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    ui_router_goto(SCREEN_MOTOR);
    g_cuf.active = true;
    offer_frame();
    CHECK_EQ(ui_router_current(), SCREEN_COPROC_UPDATE);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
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
    hold_install(1);
    g_cuf.active = true;
    offer_frame();
    g_cuf.active = false;
    offer_frame();
    lift_install(1);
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
    bool reset = false;
    for (int f = 0; f < 150; ++f) {
        if (f == 60) {
            kst_panel_close();          /* half way through the hold */
        }
        ui_router_tick(FRAME_S);
        reset = stop_hold_take_reset() || reset;
        CHECK_EQ(ui_router_current(), f < 60 ? SCREEN_SERVO_KST
                                             : SCREEN_SERVO);
        CHECK(!reset || f >= 119);
    }
    CHECK(reset);                       /* the hold went on over it */
    lift_stop();
}

/* ------------------------------------------ the press on STOP goes on */

/** @brief Frames until @p s seconds have run; whether the reset came. */
static bool frames(float s)
{
    bool reset = false;
    for (int f = 0; f < (int)(s / FRAME_S + 0.5f); ++f) {
        ui_router_tick(FRAME_S);
        reset = stop_hold_take_reset() || reset;
    }
    return reset;
}

TEST_CASE(the_reset_goes_on_between_two_screens_with_the_band)
{
    start();
    ui_router_goto(SCREEN_MOTOR);
    status(true, 0u);
    hold_stop();
    CHECK(!frames(1.0f));
    ui_router_goto(SCREEN_SUPPLY);
    CHECK(!frames(0.9f));
    CHECK(frames(0.3f));                 /* 2s in all, not 2s anew */
    lift_stop();

    /* A lift in between ends it. */
    start();
    status(true, 0u);
    hold_stop();
    CHECK(!frames(1.0f));
    lift_stop();
    ui_router_goto(SCREEN_SUPPLY);
    CHECK(!frames(3.0f));

    /* So does a lift after it: the release is still the band's. */
    hold_stop();
    CHECK(!frames(1.0f));
    ui_router_goto(SCREEN_MOTOR);
    lift_stop();
    CHECK(!frames(3.0f));
    CHECK(ui_router_alert() != NULL);    /* the hint of an early release */
}

TEST_CASE(another_press_of_the_band_does_not_go_on)
{
    start();
    ui_router_goto(SCREEN_MOTOR);
    touch(20, 30, TOUCH_EVENT_DOWN, 1);  /* the home tag */
    ui_router_goto(SCREEN_SUPPLY);
    touch(20, 30, TOUCH_EVENT_UP, 1);
    CHECK_EQ(ui_router_current(), SCREEN_SUPPLY);
}

/* The bus-fault screen has no band: the reset ends, the stop stays latched,
 * and the finger that held STOP answers nothing there. */
TEST_CASE(the_bus_fault_screen_ends_the_reset_and_takes_no_old_finger)
{
    start();
    status(true, 0u);
    hold_stop();
    CHECK(!frames(1.0f));
    busfault_report_t r;
    memset(&r, 0, sizeof(r));
    r.kind = BUSFAULT_LINK_LOST;
    busfault_screen_set(&r);
    ui_router_goto(SCREEN_BUSFAULT);
    CHECK_EQ(ui_router_current(), SCREEN_BUSFAULT);
    CHECK(!frames(3.0f));
    touch(512, 560, TOUCH_EVENT_MOVE, 1);
    CHECK(!frames(3.0f));
    CHECK_EQ(busfault_screen_take_exit(), BUSFAULT_EXIT_NONE);
    ui_router_goto(SCREEN_OVERVIEW);
    CHECK(!frames(3.0f));                /* back: STOP is held anew */
    lift_stop();
    busfault_screen_set(NULL);
}

/* ---------------------------------------------------- the wait's limit */

TEST_CASE(a_contact_older_than_10s_holds_nothing_back)
{
    for (size_t i = 0u; i < OPENERS; ++i) {
        const opener_t *o = &k_openers[i];
        printf("    %s\n", o->name);
        start();
        touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
        ui_router_tick(9.98f);
        o->frame();
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        ui_router_tick(0.03f);
        /* A younger contact beside it does. */
        touch(SPOT_X + 40, SPOT_Y, TOUCH_EVENT_DOWN, 2);
        o->frame();
        CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
        touch(SPOT_X + 40, SPOT_Y, TOUCH_EVENT_UP, 2);
        o->frame();
        CHECK_EQ(ui_router_current(), o->to);
        touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    }
    /* The same id come down anew is young. */
    start();
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    ui_router_tick(11.0f);
    CHECK(shot_hold_glass_free() && !shot_hold_glass_clear());
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    CHECK(!shot_hold_glass_free());
    ui_router_tick(60.0f);
    ui_router_tick(6.0f);                /* past what 16 bits count, ms */
    CHECK(shot_hold_glass_free());
    /* An old one that lifted does not stand for a young one. */
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 2);
    CHECK(!shot_hold_glass_free());
    ui_router_cancel_gestures();
    CHECK(shot_hold_glass_clear() && shot_hold_glass_free());
}

TEST_CASE(a_stop_keeps_the_change_waiting_past_10s)
{
    /* Latched, for both kinds. */
    start();
    status(true, 0u);
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_DOWN, 1);
    ui_router_tick(30.0f);
    CHECK(!ui_router_goto_self(SCREEN_UPDATES, UI_SELF_OFFER));
    CHECK(!ui_router_goto_self(SCREEN_UPDATES, UI_SELF_FOLLOW));
    touch(SPOT_X, SPOT_Y, TOUCH_EVENT_UP, 1);
    /* Pressed, the latch gone already. */
    start();
    hold_stop();
    ui_router_tick(30.0f);
    CHECK(!ui_router_goto_self(SCREEN_UPDATES, UI_SELF_OFFER));
    CHECK(!ui_router_goto_self(SCREEN_UPDATES, UI_SELF_FOLLOW));
    lift_stop();
    CHECK(ui_router_goto_self(SCREEN_UPDATES, UI_SELF_OFFER));
}

TEST_CASE(the_answer_says_whether_the_screen_is_on_top)
{
    start();
    status(false, (uint16_t)LINK_CAP_LA_IMAGE);
    CHECK(!ui_router_goto_self(SCREEN_SUPPLY, UI_SELF_FOLLOW));   /* shut */
    CHECK(!ui_router_goto_self(SCREEN_SUPPLY, UI_SELF_OFFER));
    CHECK(!ui_router_goto_after(SCREEN_SUPPLY, false));
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
    /* A refused offer guards nothing: a tile still opens. */
    tap(150, 150);
    CHECK(ui_router_current() != SCREEN_OVERVIEW
          || ui_router_alert_is_notice());
    CHECK(ui_router_goto_self(SCREEN_IOMCU, UI_SELF_FOLLOW));
}

/* ------------------------------------------------------------ the guard */

TEST_CASE(a_question_takes_no_press_for_its_first_700ms)
{
    /* NEVER REMIND ME, which is stored. */
    start();
    settings_set(SET_UPD_REMIND, 1.0f);
    remind_frame();
    REQUIRE(ui_router_current() == SCREEN_UPD_REMIND);
    ui_router_tick(5.0f);                 /* a frame from before it */
    tap(UP_R_NEVER_X, UI_BAND_H + UP_R_ROW_Y);
    ui_router_tick(0.69f);
    touch(UP_R_NEVER_X, UI_BAND_H + UP_R_ROW_Y, TOUCH_EVENT_DOWN, 1);
    ui_router_tick(0.02f);
    touch(UP_R_NEVER_X, UI_BAND_H + UP_R_ROW_Y, TOUCH_EVENT_UP, 1);
    CHECK(settings_get_bool(SET_UPD_REMIND));
    tap(UP_R_NEVER_X, UI_BAND_H + UP_R_ROW_Y);
    CHECK(!settings_get_bool(SET_UPD_REMIND));
    settings_set(SET_UPD_REMIND, 1.0f);

    /* STOP and the home tag are live from the first frame. */
    start();
    remind_frame();
    REQUIRE(ui_router_current() == SCREEN_UPD_REMIND);
    touch(ui_band_stop_rect().x + 10, 30, TOUCH_EVENT_DOWN, 1);
    CHECK(ui_router_take_stop());
    lift_stop();
    /* The guard is that screen's: the next one takes a press at once. */
    ui_router_goto(SCREEN_OVERVIEW);
    tap(150, 150);
    CHECK(ui_router_current() != SCREEN_OVERVIEW);
}

/** @brief How many pixels of the body differ between @p a and fb. */
static int differ(const gfx_color_t *a)
{
    int n = 0;
    for (int i = UI_BAND_H * W; i < W * H; ++i) {
        n += (a[i] != fb[i]) ? 1 : 0;
    }
    return n;
}

TEST_CASE(the_buttons_of_every_offer_are_grey_meanwhile)
{
    static gfx_color_t grey[W * H];
    static const ui_screen_id_t k_to[] = { SCREEN_UPDATES, SCREEN_UPD_REMIND,
                                           SCREEN_SET_LOAD };
    for (size_t i = 0u; i < sizeof(k_to) / sizeof(k_to[0]); ++i) {
        start();
        REQUIRE(ui_router_goto_self(k_to[i], UI_SELF_OFFER));
        ui_router_tick(FRAME_S);
        ui_router_render(&cv, 0);
        memcpy(grey, fb, (size_t)W * H * sizeof(gfx_color_t));
        ui_router_tick(0.6f);
        ui_router_render(&cv, 0);
        CHECK_EQ(differ(grey), 0);
        /* Only the screen's: a button drawn after it is itself. */
        ui_button(&cv, gfx_rect_make(0, 0, 100, 40), NULL, GFX_WHITE, false,
                  true);
        CHECK(fb[20 * W + 50] == GFX_WHITE);
        ui_router_tick(0.2f);
        ui_router_render(&cv, 0);
        CHECK(differ(grey) > 1000);
        /* Opened by a tap: no guard. */
        start();
        ui_router_goto(k_to[i]);
        ui_router_tick(FRAME_S);
        ui_router_render(&cv, 0);
        CHECK(differ(grey) > 1000);
    }
    /* The footer's OPTIONS, which draws its label itself. */
    fresh();
    ui_footer_settings(&cv, false, false);
    memcpy(grey, fb, (size_t)W * H * sizeof(gfx_color_t));
    ui_buttons_rest(true);
    ui_footer_settings(&cv, false, true);
    ui_buttons_rest(false);
    CHECK_EQ(differ(grey), 0);
    ui_footer_settings(&cv, false, true);
    CHECK(differ(grey) > 100);
}

int main(void)
{
    RUN(a_question_waits_for_the_2s_reset_of_a_stop);
    RUN(a_question_waits_while_a_stop_is_latched);
    RUN(a_question_waits_for_every_contact_and_opens_once);
    RUN(a_tap_under_way_lands_where_it_was_meant);
    RUN(a_reason_that_goes_while_the_question_waits_opens_nothing);
    RUN(the_run_still_holds_the_offer_while_it_waits);
    RUN(the_progress_of_a_switch_waits_for_its_hold_alone);
    RUN(an_update_over_before_the_finger_lifts_shows_no_progress);
    RUN(the_logic_analyser_image_takes_the_screen_once_the_glass_is_clear);
    RUN(the_reminder_gives_way_with_the_finger_and_takes_no_answer_before);
    RUN(a_session_that_ends_goes_to_the_hub_under_a_contact);
    RUN(the_reset_goes_on_between_two_screens_with_the_band);
    RUN(another_press_of_the_band_does_not_go_on);
    RUN(the_bus_fault_screen_ends_the_reset_and_takes_no_old_finger);
    RUN(a_contact_older_than_10s_holds_nothing_back);
    RUN(a_stop_keeps_the_change_waiting_past_10s);
    RUN(the_answer_says_whether_the_screen_is_on_top);
    RUN(a_question_takes_no_press_for_its_first_700ms);
    RUN(the_buttons_of_every_offer_are_grey_meanwhile);
    return test_summary("self_goto");
}
