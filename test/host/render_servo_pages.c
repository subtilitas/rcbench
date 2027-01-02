/**
 * @file
 * @brief The views of the beginner's pages on SWEEP, TEST, LIMIT RUN and
 *        RUDDER (render_servo_pages.h).
 *
 * The bench is the rbmod carrier as render_screen.c poses it, with SERVO PWM
 * on J2-1.  The PD mini is set to 5.0V and 2.00A and answers every 100ms,
 * the INA3221 reads the rail of J2-1 and J2-2 in 50ms windows, and the servo
 * is the model of servo_sim.h.  The bench goes ARMED and SAFE as the screen
 * asks, and its clock moves in steps of 20ms.
 *
 *   servo-sweep-first-list-rbmod   SWEEP's OPTIONS for a lifted weight: Range
 *                                  30%, Speed 0.20Hz, not yet saved
 *   servo-test-first-rbmod         TEST before its start, the PD mini off
 *   servo-test-first-run-rbmod     25s into the first step
 *   servo-test-first-pass-rbmod    run out: PASSED
 *   servo-test-first-fail-rbmod    a servo that draws 1.58A while it moves,
 *                                  over Stall threshold: FAILED
 *   servo-limrun-first-rbmod       LIMIT RUN before its start
 *   servo-limrun-first-found-rbmod the ends of a linkage that binds at 1180
 *                                  and 1870us
 *   servo-rudder-first-rbmod       RUDDER on the angle node, LENGTH 50mm, no
 *                                  zero yet, SAFE
 *   servo-rudder-first-armed-rbmod ARMED, ZERO taken, 1000us and 2000us driven, the
 *                                  surface at 2000us
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_servo_pages.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "ang_node.h"
#include "link_pages_sense_map.h"
#include "sense_link.h"
#include "servo_angle.h"
#include "servo_screen.h"
#include "servo_sim.h"
#include "servo_spots.h"
#include "servo_test.h"
#include "settings.h"
#include "settings_sensors.h"
#include "supply.h"
#include "supply_link.h"
#include "supply_screen.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_setlist.h"
#include "wireless_ang.h"

/* Last: its layout macros have short names (W, H, PAD). */
#include "../../shared/ui/servo/servo_screen_test.h"

/** @brief SET V and SET A of the views: 5.0V suits most servos. */
#define SP_SET_V 5.0f
#define SP_SET_A 2.0f           /**< SET A, A. */
/** @brief A frame, ms. */
#define SP_FRAME_MS 20u

/** @brief The bench of these views. */
static struct {
    servo_sim_t sv;     /**< the servo */
    uint32_t now;       /**< its clock, ms */
    uint16_t cmd;       /**< the pulse on J2-1, us */
    uint16_t win_no;    /**< the last window's number */
    uint16_t samples;   /**< the PD mini's answers so far */
    bool out;           /**< the PD mini's output */
    bool node;          /**< the angle node sends angles */
} s_sp;

/** @brief The files of a finished run: TEST's CSV, LIMIT RUN's report. */
enum { SP_FILE_TEST = 12, SP_FILE_LIMIT = 12 };

/**
 * @brief The view's part after the name its function gives it.
 * @param view the view's name
 * @param head the start of its name
 * @return the part after @p head; NULL for another view
 */
static const char *after(const char *view, const char *head)
{
    const size_t n = strlen(head);
    return strncmp(view, head, n) == 0 ? view + n : NULL;
}

bool render_servo_pages_view(const char *view)
{
    return strcmp(view, "servo-sweep-first-list-rbmod") == 0
           || after(view, "servo-test-first-") != NULL
           || after(view, "servo-limrun-first-") != NULL
           || after(view, "servo-rudder-first-") != NULL;
}

bool render_servo_pages_armed(const char *view)
{
    return strcmp(view, "servo-test-first-run-rbmod") == 0
           || strcmp(view, "servo-rudder-first-armed-rbmod") == 0;
}

bool render_servo_pages_moving(const char *view)
{
    return strcmp(view, "servo-test-first-run-rbmod") == 0
           || after(view, "servo-limrun-first-") != NULL;
}

/**
 * @brief A finger on the body at (@p x, @p y), down or up.
 * @param x    the body's x
 * @param y    the body's y
 * @param down it lands; false lifts it
 */
static void finger(int x, int y, bool down)
{
    const touch_event_t e = {
        .type = down ? TOUCH_EVENT_DOWN : TOUCH_EVENT_UP,
        .point = { .id = 1, .x = (int16_t)x, .y = (int16_t)(y + UI_BAND_H),
                   .strength = 40 } };
    ui_router_event(&e);
}

/**
 * @brief A tap on the body at (@p x, @p y).
 * @param x the body's x
 * @param y the body's y
 */
static void tap(int x, int y)
{
    finger(x, y, true);
    finger(x, y, false);
}

/**
 * @brief A tap on row @p i of the open list.
 * @param i    the row
 * @param part its button
 */
static void tap_row(int i, ui_sl_part_t part)
{
    const gfx_rect_t r = ui_setlist_row_part(servo_screen_list(), i, part);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

/**
 * @brief The INA3221's window of the rail, 50ms long.
 * @param amps the servo's current
 */
static void window(float amps)
{
    const int ma = (int)lroundf(amps * 1000.0f);
    const int mv = s_sp.out
        ? (int)lroundf(supply_screen_set_v() * 1000.0f) - ma / 10 : 0;
    sense_link_win_t w;
    memset(&w, 0, sizeof(w));
    w.number   = ++s_sp.win_no;
    w.current  = true;
    w.voltage  = true;
    w.mean_ma  = (int16_t)ma;
    w.max_ma   = (int16_t)ma;
    w.min_ma   = (int16_t)ma;
    w.mean_mv  = (uint16_t)mv;
    w.min_mv   = (uint16_t)mv;
    w.taken_ms = s_sp.now;
    w.stamped  = true;
    servo_screen_window(&w, SERVO_SOURCE_INA3221, 2u);
}

/**
 * @brief The PD mini's answer, every 100ms.
 * @param amps the servo's current
 */
static void answer(float amps)
{
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online   = true;
    st.ok       = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.output   = s_sp.out;
    st.set_v    = supply_screen_set_v();
    st.set_i    = supply_screen_set_i();
    st.v        = s_sp.out ? st.set_v - amps * 0.05f : 0.0f;
    st.i        = amps;
    st.p        = st.v * st.i;
    st.mode     = s_sp.out ? SUPPLY_MODE_CV : SUPPLY_MODE_OFF;
    st.samples  = ++s_sp.samples;
    st.taken_ms = s_sp.now;
    st.stamped  = true;
    supply_screen_push(&st);
    servo_screen_supply(&st);
}

/** @brief The angle node's reading: a surface whose linkage gives 24.3° up
 *         at 1000us and 21.8° down at 2000us. */
static void angle(void)
{
    const float us = s_sp.sv.position_us - 1500.0f;
    const servo_angle_in_t in = {
        .valid = true, .taken_ms = s_sp.now, .still_ms = 500u,
        .deg = 0.0f - us * (us < 0.0f ? 24.3f : 21.8f) / 500.0f };
    servo_test_enc_t e;
    (void)servo_angle_enc(&in, &e);
    servo_screen_encoder(&e);
}

/**
 * @brief The bench for @p ms: the servo, its supply and its meter, and what
 *        the screen asks of them.
 * @param ms the time, a multiple of SP_FRAME_MS
 */
static void run_ms(uint32_t ms)
{
    for (uint32_t k = 0u; k < ms; k += SP_FRAME_MS) {
        s_sp.now += SP_FRAME_MS;
        servo_screen_clock(s_sp.now);
        supply_cmd_t sc;
        while (supply_screen_poll_cmd(&sc)) {
            s_sp.out = sc.off ? false : (sc.on ? true : s_sp.out);
        }
        supply_screen_set_output(s_sp.out);
        servo_cmd_t c;
        while (servo_screen_take(&c)) {
            if (c.kind == SERVO_CMD_POSITION) {
                s_sp.cmd = c.value_us;
            } else if (c.kind == SERVO_CMD_RELEASE) {
                s_sp.cmd = 1500u;
            } else if (c.kind == SERVO_CMD_ARM) {
                servo_screen_set_armed(true);
            } else if (c.kind == SERVO_CMD_DISARM) {
                servo_screen_set_armed(false);
            }
        }
        const float a = s_sp.out
            ? servo_sim_step(&s_sp.sv, s_sp.cmd, s_sp.now) : 0.0f;
        if (s_sp.now / 50u != (s_sp.now - SP_FRAME_MS) / 50u) {
            window(a);
        }
        if (s_sp.now % 100u == 0u) {
            answer(a);
        }
        if (s_sp.node) {
            angle();
        }
        ui_router_tick((float)SP_FRAME_MS / 1000.0f);
        servo_screen_service();
        const char *text = NULL;
        while (servo_screen_test_peek(&text) != SERVO_TEST_OUT_NONE) {
            servo_screen_test_pop();
        }
    }
}

/** @brief The footer's 2s hold. */
static void hold(void)
{
    finger(SV_HOLD_X, SV_HOLD_Y, true);
    run_ms(2100u);
    finger(SV_HOLD_X, SV_HOLD_Y, false);
}

/**
 * @brief The servo of a view: the model's, with the carrier's supply off and
 *        31s of readings behind it, its plots then empty of older ones.
 * @param cfg the servo
 */
static void begin(const servo_sim_cfg_t *cfg)
{
    memset(&s_sp, 0, sizeof(s_sp));
    servo_sim_init(&s_sp.sv, cfg);
    s_sp.sv.position_us = 1500.0f;
    s_sp.now = 100000u;
    s_sp.cmd = 1500u;
    /* The PD mini's caps behind the USB-C supply's 14.95V. */
    supply_caps_t caps = SUPPLY_CAPS_PDMINI;
    caps.v_max = 14.25f;
    supply_screen_set_caps(&caps);
    supply_screen_put(SP_SET_V, SP_SET_A);
    /* The carrier's INA3221 and its soldered channels. */
    settings_set(SET_INA_FIT(0), 1.0f);
    settings_set(SET_INA_W(0), (float)SENS_W_RAIL_B);
    settings_set(SET_INA_W(1), (float)SENS_W_RAIL_A);
    settings_sensors_set_tester_rail((uint16_t)LINK_SM_WATCH_RAIL_A);
    servo_screen_set_armed(true);
    servo_screen_set_commanded(0.0f);
    servo_screen_set_armed(false);
    servo_screen_feedback(0u, 0.0f, false);
    servo_screen_source(SERVO_SOURCE_INA3221, 2u);
    servo_cmd_t c;
    while (servo_screen_take(&c)) { }
    run_ms(31000u);
}

/** @brief SWEEP's list, Range and Speed turned down for a weight. */
static void sweep_list(void)
{
    ui_router_goto(SCREEN_SERVO_SWEEP);
    run_ms(200u);
    tap(SV_FOOT_SET_X, SV_FOOT_Y);
    for (int i = 0; i < 6; ++i) {
        tap_row(1, UI_SL_PART_MINUS);       /* Speed 0.50 to 0.20Hz */
    }
    for (int i = 0; i < 10; ++i) {
        tap_row(2, UI_SL_PART_MINUS);       /* Range 80 to 30% */
    }
    run_ms(200u);
    settings_cancel_save();                 /* SAVE not yet tapped */
}

/**
 * @brief TEST, before its start, under way or run out.
 * @param v the view's part after servo-test-first-
 */
static void test_view(const char *v)
{
    ui_router_goto(SCREEN_SERVO_TEST);
    run_ms(200u);
    if (strcmp(v, "rbmod") == 0) {
        return;
    }
    hold();
    if (strcmp(v, "run-rbmod") == 0) {
        run_ms(24800u);
        return;
    }
    for (int i = 0; i < 400 && servo_screen_testing(); ++i) {
        run_ms(1000u);
    }
    run_ms(1000u);
    servo_screen_test_files(SP_FILE_TEST, true);
    run_ms(200u);
}

/**
 * @brief LIMIT RUN, before its start or its two ends found.
 * @param v the view's part after servo-limrun-first-
 */
static void limit_view(const char *v)
{
    ui_router_goto(SCREEN_SERVO_LIMRUN);
    run_ms(200u);
    if (strcmp(v, "rbmod") == 0) {
        return;
    }
    hold();
    run_ms(2000u);                          /* the supply on, then ARMED */
    for (int i = 0; i < 200 && servo_screen_limit_running(); ++i) {
        run_ms(500u);
    }
    run_ms(1000u);
    servo_screen_test_files(SP_FILE_LIMIT, true);
    run_ms(200u);
}

/**
 * @brief RUDDER on the angle node, the surface at its center or moved.
 * @param v the view's part after servo-rudder-first-
 */
static void rudder_view(const char *v)
{
    ang_view_t a;
    memset(&a, 0, sizeof(a));
    a.link  = ANG_LINK_UP;
    a.fresh = true;
    a.qx    = 9990u;
    settings_set(SET_ANODE_EN, 1.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    settings_set(SET_RUDDER_LEN_MM, 50.0f);
    wireless_pane_set_ang(&a);
    s_sp.node = true;
    ui_router_goto(SCREEN_SERVO_RUDDER);
    run_ms(200u);
    if (strcmp(v, "rbmod") == 0) {
        return;
    }
    hold();
    run_ms(1500u);
    tap(100, SV_RUD_ZERO_Y);                /* ZERO, the servo centered */
    run_ms(500u);
    tap(98, 204);                           /* 1000us */
    run_ms(3000u);
    tap(438, 204);                          /* 2000us */
    run_ms(4000u);
}

void render_servo_pages_pose(const char *view)
{
    const char *v;
    servo_sim_cfg_t cfg;

    servo_sim_defaults(&cfg);
    cfg.stop_lo_us = 900u;
    cfg.stop_hi_us = 2100u;
    cfg.travel_a   = 0.62f;
    if (strcmp(view, "servo-test-first-fail-rbmod") == 0) {
        cfg.travel_a = 1.58f;
    }
    if (after(view, "servo-limrun-first-") != NULL) {
        cfg.stop_lo_us = 1180u;
        cfg.stop_hi_us = 1870u;
    }
    begin(&cfg);
    if ((v = after(view, "servo-test-first-")) != NULL) {
        test_view(v);
    } else if ((v = after(view, "servo-limrun-first-")) != NULL) {
        limit_view(v);
    } else if ((v = after(view, "servo-rudder-first-")) != NULL) {
        rudder_view(v);
    } else {
        sweep_list();
    }
}
