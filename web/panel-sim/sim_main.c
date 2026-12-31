/**
 * @file
 * @brief The browser simulator's render loop: the panel's screens on a
 *        1024 x 600 frame the page draws to a canvas, fed by the page's
 *        pointer events.
 *
 * It stands for the panel's start-up (panel_boot.c) and its render loop
 * (panel_frame.c, panel_render.c) on a panel without an IOmcu and without
 * a card: the splash reports what such a panel finds, the menu follows, and
 * the bench runs simulated (sim_bench.c).  The page calls sim_init() once,
 * then sim_touch() for each pointer event and sim_frame() once an animation
 * frame; sim_rgba() is the frame as 8-bit RGBA.
 *
 * SPDX-License-Identifier: MIT
 */
#include <emscripten/emscripten.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bench_state.h"
#include "gfx.h"
#include "motor_screen.h"
#include "outputs.h"
#include "rcbench_version.h"
#include "servo_screen.h"
#include "settings.h"
#include "settings_screen.h"
#include "sim_bench.h"
#include "splash_screen.h"
#include "stop_hold.h"
#include "touch_types.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"

/** @brief The panel's size, px. */
#define SIM_W 1024
#define SIM_H 600  /**< see SIM_W */

/** @brief The longest stretch of control passes one frame catches up on,
 *         ms: a page in a background tab resumes from where it stood. */
#define SIM_CATCH_UP_MS 250u

/** @brief Touch events a frame takes; the rest wait for the next frame. */
#define SIM_TOUCH_Q 64

/** @brief The frame the screens draw, RGB565. */
static gfx_color_t s_fb[SIM_W * SIM_H];
/** @brief The same frame as 8-bit RGBA, for the canvas. */
static uint8_t s_rgba[SIM_W * SIM_H * 4];
/** @brief The canvas over s_fb. */
static gfx_canvas_t s_canvas;

/** @brief The events since the last frame, as s_touch_q carries them. */
static touch_event_t s_touch[SIM_TOUCH_Q];
static int s_touch_head;   /**< the oldest event in s_touch */
static int s_touch_count;  /**< events in s_touch */

/** @brief The clock of the last frame and of the last control pass, ms. */
static uint32_t s_frame_ms;
static uint32_t s_pass_ms;          /**< see s_frame_ms */
/** @brief The counts the last frame saw (panel_frame.c's last_*). */
static uint32_t s_last_stops;
static uint32_t s_last_pressed;     /**< see s_last_stops */
static uint32_t s_last_resets;      /**< see s_last_stops */
/** @brief The number of the alert that goes with the STOP; 0 for none. */
static uint32_t s_stop_alert;
/** @brief The last frame's paint time, us, for the page's readout. */
static double s_draw_us;

/** @brief The settings model's ARMED source, as panel_boot.c sets it. */
static bool router_armed(void)
{
    return ui_router_status()->armed;
}

/**
 * @brief What panel_boot.c reports on a panel whose CAN (Controller Area
 *        Network) link did not open, with no card and no settings store:
 *        every step but those three as on the panel.
 */
static void boot_splash(void)
{
    char board[SPLASH_DETAIL_MAX];
    snprintf(board, sizeof(board), TR(SPLASH_PANEL_FW), "ESP32-P4 7B",
             RCBENCH_VERSION_STRING);
    splash_screen_set(SPLASH_STEP_BOARD, SPLASH_OK, board);
    splash_screen_set(SPLASH_STEP_DISPLAY, SPLASH_OK, "1024x600 DSI");
    splash_screen_set(SPLASH_STEP_TOUCH, SPLASH_OK, "GT911 5pt");
    splash_screen_set(SPLASH_STEP_STORAGE, SPLASH_WARN, TR(SPLASH_NO_CARD));
    splash_screen_set(SPLASH_STEP_SETTINGS, SPLASH_WARN,
                      TR(SPLASH_NVS_MISSING));
    splash_screen_set(SPLASH_STEP_LINK, SPLASH_WARN, TR(SPLASH_NOT_OPENED));
    splash_screen_set(SPLASH_STEP_IOMCU, SPLASH_WARN, TR(SPLASH_NO_LINK));
}

/**
 * @brief Start the panel at @p now_ms: the settings at their defaults, the
 *        dark theme, the splash.
 * @param now_ms the page's clock, ms
 */
EMSCRIPTEN_KEEPALIVE void sim_init(double now_ms)
{
    const uint32_t now = (uint32_t)now_ms;
    s_frame_ms = now;
    s_pass_ms = now;
    gfx_canvas_init(&s_canvas, s_fb, SIM_W, SIM_H, SIM_W);
    /* app_main's order (main.c), then panel_boot.c's settings.  No store:
     * the settings start at their defaults on every load, demo mode off
     * among them, so SIMULATION covers the screen. */
    sim_bench_init(now);
    ui_theme_set(UI_THEME_DARK);
    ui_router_init();
    settings_set_store(NULL);
    settings_set_armed(router_armed);
    settings_init();
    settings_apply_ui();
    boot_splash();
}

/**
 * @brief One pointer event, in panel pixels.  A DOWN on STOP is applied
 *        here, at the press, as control_pump() applies it; the screens see
 *        the event at the next frame.
 * @param type a touch_event_type_t
 * @param id   the contact, 0 to 4
 * @param x    the column
 * @param y    the line
 */
EMSCRIPTEN_KEEPALIVE void sim_touch(int type, int id, int x, int y)
{
    if (s_touch_count >= SIM_TOUCH_Q || type < (int)TOUCH_EVENT_DOWN
        || type > (int)TOUCH_EVENT_UP) {
        return;
    }
    touch_event_t evt;
    memset(&evt, 0, sizeof(evt));
    evt.type = (touch_event_type_t)type;
    evt.point.id = (uint8_t)id;
    evt.point.x = (int16_t)(x < 0 ? 0 : (x >= SIM_W ? SIM_W - 1 : x));
    evt.point.y = (int16_t)(y < 0 ? 0 : (y >= SIM_H ? SIM_H - 1 : y));
    evt.point.strength = 40u;
    if (evt.type == TOUCH_EVENT_DOWN && ui_router_stop_live()
        && gfx_rect_contains(ui_band_stop_area(), evt.point.x,
                             evt.point.y)) {
        if (sim_bench_stop_press()) {
            evt.flags |= (uint8_t)TOUCH_FLAG_STOP_LATCHED;
        }
    }
    s_touch[(s_touch_head + s_touch_count) % SIM_TOUCH_Q] = evt;
    ++s_touch_count;
}

/** @brief The control passes due by @p now, one each SIM_CONTROL_PERIOD_MS. */
static void control_catch_up(uint32_t now)
{
    if ((uint32_t)(now - s_pass_ms) > SIM_CATCH_UP_MS) {
        s_pass_ms = now - SIM_CATCH_UP_MS;
    }
    while ((uint32_t)(now - s_pass_ms) >= SIM_CONTROL_PERIOD_MS) {
        s_pass_ms += SIM_CONTROL_PERIOD_MS;
        sim_bench_pass(s_pass_ms);
    }
}

/**
 * @brief The stop and arm counts to the screens, as the top of the panel's
 *        frame hands them over.
 * @param sn the bench as this frame read it
 */
static void follow_bench(const sim_snap_t *sn)
{
    if (sn->stops != s_last_stops || sn->resets != s_last_resets) {
        motor_screen_cancel_arm();
        servo_screen_stop_pressed(sn->stops != s_last_stops
                                  && sn->stops - s_last_stops
                                         == sn->pressed - s_last_pressed);
        servo_screen_cancel_arm();
    }
    s_last_stops = sn->stops;
    s_last_pressed = sn->pressed;
    s_last_resets = sn->resets;
    motor_screen_arm_refused(sn->arm_refused);
    servo_screen_arm_refused(sn->arm_refused);
    const bool motor_armed =
        (sn->armed_roles & OUT_ROLE_BIT(OUT_ROLE_THROTTLE)) != 0u;
    const bool servo_armed =
        (sn->armed_roles & OUT_ROLE_BIT(OUT_ROLE_SURFACE)) != 0u;
    motor_screen_set_armed(motor_armed);
    servo_screen_set_armed(servo_armed);
    servo_screen_set_bench_armed(sn->armed);
}

/** @brief The events since the last frame, to the router in their order. */
static void drain_touch(void)
{
    while (s_touch_count > 0) {
        const touch_event_t evt = s_touch[s_touch_head];
        s_touch_head = (s_touch_head + 1) % SIM_TOUCH_Q;
        --s_touch_count;
        ui_router_event(&evt);
    }
}

/**
 * @brief The band's status, as panel_frame.c builds it with the link down.
 * @param sn the bench as this frame read it
 */
static void band_status(const sim_snap_t *sn)
{
    const bool motor_armed =
        (sn->armed_roles & OUT_ROLE_BIT(OUT_ROLE_THROTTLE)) != 0u;
    const bool servo_armed =
        (sn->armed_roles & OUT_ROLE_BIT(OUT_ROLE_SURFACE)) != 0u;
    const ui_bench_status_t st = {
        .link_up = false,
        .armed = sn->armed,
        .stop_latched = sn->held,
        .armed_roles = (uint8_t)((motor_armed ? UI_ARMED_MOTOR : 0u)
                                 | (servo_armed ? UI_ARMED_SERVO : 0u)),
        .run_seconds = sn->run_seconds,
        .mode = ui_band_mode(false),
        .simulated = bench_state_simulated(&sn->bench),
        .capabilities = 0u,
        /* No die sensor is read: the strip shows --. */
        .mcu_temp_c = NAN,
    };
    ui_router_set_status(&st);
}

/** @brief s_fb to s_rgba, each RGB565 value widened to 8 bits a channel. */
static void to_rgba(void)
{
    for (int i = 0; i < SIM_W * SIM_H; ++i) {
        const unsigned p = s_fb[i];
        const unsigned r = (p >> 11) & 0x1Fu;
        const unsigned g = (p >> 5) & 0x3Fu;
        const unsigned b = p & 0x1Fu;
        s_rgba[i * 4 + 0] = (uint8_t)((r << 3) | (r >> 2));
        s_rgba[i * 4 + 1] = (uint8_t)((g << 2) | (g >> 4));
        s_rgba[i * 4 + 2] = (uint8_t)((b << 3) | (b >> 2));
        s_rgba[i * 4 + 3] = 255u;
    }
}

/**
 * @brief One frame at @p now_ms: the control passes due, the bench to the
 *        screens, the touch, the commands, the band, a tick and the paint.
 * @param now_ms the page's clock, ms
 */
EMSCRIPTEN_KEEPALIVE void sim_frame(double now_ms)
{
    const uint32_t now = (uint32_t)now_ms;
    control_catch_up(now);
    float dt_s = (float)(uint32_t)(now - s_frame_ms) / 1000.0f;
    if (dt_s > 0.25f) {
        dt_s = 0.25f;
    }
    s_frame_ms = now;

    sim_snap_t sn;
    sim_bench_snap(&sn);
    servo_screen_clock(now);
    follow_bench(&sn);
    drain_touch();
    /* flush_screen_commands(): the SERVO screen's command with the stop
     * count this frame read. */
    servo_cmd_t sv;
    if (servo_screen_take(&sv)) {
        sim_bench_servo(&sv, &sn);
    }
    servo_screen_service();
    if (ui_router_take_stop()) {
        sim_bench_stop_request();
    }
    if (stop_hold_take_reset()) {
        sim_bench_reset_request();
    }
    /* The bench's alert on the band; the STOP's goes once nothing holds
     * the bench (stop_reset_service()). */
    bool stop_kept = false;
    const char *alert = sim_bench_take_alert(&stop_kept);
    if (alert != NULL) {
        ui_router_set_alert(alert);
        s_stop_alert = stop_kept ? ui_router_alert_number() : 0u;
    }
    if (s_stop_alert != 0u && !sim_bench_stop_stands()) {
        (void)ui_router_withdraw_alert(s_stop_alert);
        s_stop_alert = 0u;
    }
    servo_screen_set_link(false);
    band_status(&sn);
    if (splash_screen_done() && ui_router_current() == SCREEN_SPLASH) {
        ui_router_goto(SCREEN_OVERVIEW);
    }
    ui_router_tick(dt_s);
    const double t0 = emscripten_get_now();
    ui_router_render(&s_canvas, 0);
    s_draw_us = (emscripten_get_now() - t0) * 1000.0;
    to_rgba();
}

/**
 * @brief The frame as 8-bit RGBA, SIM_W x SIM_H, row by row.
 * @return its first byte
 */
EMSCRIPTEN_KEEPALIVE uint8_t *sim_rgba(void)
{
    return s_rgba;
}

/**
 * @brief How long the last frame's ui_router_render() took, us.
 * @return the time
 */
EMSCRIPTEN_KEEPALIVE double sim_draw_us(void)
{
    return s_draw_us;
}
