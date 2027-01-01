/**
 * @file
 * @brief The browser simulator's render loop: the panel's screens on a
 *        1024 x 600 frame the page draws to a canvas, fed by the page's
 *        pointer events.
 *
 * It stands for the panel's start-up (panel_boot.c) and its render loop
 * (panel_frame.c, panel_render.c) on a panel without an IOmcu: the splash
 * reports what such a panel finds, the menu follows, and the bench runs
 * simulated (sim_bench.c, sim_supply.c).  With the example (sim_example.c)
 * the screens are also shown an IOmcu, its outputs, a servo node and a
 * card.
 *
 * The page calls sim_init() once, then sim_touch() for each pointer event,
 * sim_frame() and sim_paint() once an animation frame; sim_rgba() is the
 * frame as 8-bit RGBA.  Every function the page calls is named in
 * build.sh's EXPORTED_FUNCTIONS.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bench_state.h"
#include "gfx.h"
#include "link_version.h"
#include "motor_screen.h"
#include "outputs.h"
#include "rcbench_version.h"
#include "servo_screen.h"
#include "settings.h"
#include "settings_screen.h"
#include "sim_bench.h"
#include "sim_card.h"
#include "sim_example.h"
#include "sim_main.h"
#include "sim_plane.h"
#include "sim_real.h"
#include "sim_routes.h"
#include "sim_scroll.h"
#include "sim_supply.h"
#include "splash_screen.h"
#include "stop_hold.h"
#include "supply_screen.h"
#include "touch_types.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"

/** @brief Kept by the linker for the page, which calls it by name. */
#define SIM_EXPORT __attribute__((used, visibility("default")))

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
/** @brief A full queue dropped an event since the last frame. */
static bool s_touch_lost;

/** @brief The clock of the last frame and of the last control pass, ms. */
static uint32_t s_frame_ms;
static uint32_t s_pass_ms;          /**< see s_frame_ms */
/** @brief The counts the last frame saw (panel_frame.c's last_*). */
static uint32_t s_last_stops;
static uint32_t s_last_pressed;     /**< see s_last_stops */
static uint32_t s_last_resets;      /**< see s_last_stops */
/** @brief The number of the alert that goes with the STOP; 0 for none. */
static uint32_t s_stop_alert;

/**
 * @brief The page's clock as the panel's: 32 bits that wrap after 49 days.
 * @param now_ms the page's clock, ms
 * @return it modulo 2^32
 */
static uint32_t clock_ms(double now_ms)
{
    return (uint32_t)(uint64_t)(now_ms > 0.0 ? now_ms : 0.0);
}

/** @brief settings_store_t.save: taken, and gone when the page loads
 *         again; the page's text says so. */
static bool store_save(const float *values, int count)
{
    (void)values;
    (void)count;
    return true;
}

/** @brief SETUP's SAVE for the length of the visit; nothing is loaded from
 *         an earlier one. */
static const settings_store_t k_store = { .save = store_save };

/** @brief The settings model's ARMED source, as panel_boot.c sets it. */
static bool router_armed(void)
{
    return ui_router_status()->armed;
}

/**
 * @brief What panel_boot.c reports.  Without the example: a panel whose
 *        CAN (Controller Area Network) link did not open, with no card.
 *        With it: the link and the IOmcu as pose_splash() (render_screen.c)
 *        poses them, and the card.
 * @param example the example is in force
 */
static void boot_splash(bool example)
{
    char board[SPLASH_DETAIL_MAX];
    snprintf(board, sizeof(board), TR(SPLASH_PANEL_FW), "ESP32-P4 7B",
             RCBENCH_VERSION_STRING);
    splash_screen_set(SPLASH_STEP_BOARD, SPLASH_OK, board);
    splash_screen_set(SPLASH_STEP_DISPLAY, SPLASH_OK, "1024x600 DSI");
    splash_screen_set(SPLASH_STEP_TOUCH, SPLASH_OK, "GT911 5pt");
    splash_screen_set(SPLASH_STEP_SETTINGS, SPLASH_OK, "NVS");
    if (!example) {
        splash_screen_set(SPLASH_STEP_STORAGE, SPLASH_WARN,
                          TR(SPLASH_NO_CARD));
        splash_screen_set(SPLASH_STEP_LINK, SPLASH_WARN,
                          TR(SPLASH_NOT_OPENED));
        splash_screen_set(SPLASH_STEP_IOMCU, SPLASH_WARN, TR(SPLASH_NO_LINK));
        return;
    }
    splash_screen_set(SPLASH_STEP_STORAGE, SPLASH_OK, "RCBENCH");
    splash_screen_set(SPLASH_STEP_LINK, SPLASH_OK, "CAN 1Mbit/s");
    char iomcu[SPLASH_DETAIL_MAX];
    snprintf(iomcu, sizeof(iomcu), TR(SPLASH_IOMCU_FW),
             (unsigned)LINK_PROTOCOL_MAJOR, (unsigned)LINK_PROTOCOL_MINOR,
             RCBENCH_VERSION_STRING);
    splash_screen_set(SPLASH_STEP_IOMCU, SPLASH_OK, iomcu);
}

/**
 * @brief The language of the panel: SETUP > PANEL's, as settings_apply_ui()
 *        puts it in force.
 * @param de 1 for German, 0 for English
 */
SIM_EXPORT void sim_set_lang(int de)
{
    settings_set(SET_LANGUAGE, (float)(de != 0 ? UI_LANG_DE : UI_LANG_EN));
    settings_apply_ui();
    if (ui_router_current() == SCREEN_SPLASH) {
        boot_splash(sim_example_on());      /* its lines hold their texts */
    }
}

/**
 * @brief The language in force, which SETUP > PANEL can change too.
 * @return 1 for German, 0 for English
 */
SIM_EXPORT int sim_lang(void)
{
    return ui_text_language() == UI_LANG_DE ? 1 : 0;
}

/**
 * @brief Start the panel at @p now_ms: the settings at their defaults, the
 *        dark theme, the splash.
 * @param now_ms  the page's clock, ms
 * @param de      1 to start in German
 * @param example 1 to show the example bench
 */
SIM_EXPORT void sim_init(double now_ms, int de, int example)
{
    const uint32_t now = clock_ms(now_ms);
    s_frame_ms = now;
    s_pass_ms = now;
    gfx_canvas_init(&s_canvas, s_fb, SIM_W, SIM_H, SIM_W);
    /* app_main's order (main.c), then panel_boot.c's settings: at their
     * defaults on every load. */
    sim_bench_init(now);
    ui_theme_set(UI_THEME_DARK);
    ui_router_init();
    const supply_caps_t caps = SUPPLY_CAPS_PPS_DEFAULT;
    supply_screen_set_caps(&caps);
    supply_screen_set_model(true);
    settings_set_store(&k_store);
    settings_set_armed(router_armed);
    settings_init();
    settings_set(SET_LANGUAGE, (float)(de != 0 ? UI_LANG_DE : UI_LANG_EN));
    /* The page starts with Demo mode on, the firmware with it off: no
     * SIMULATION watermark.  The band says SIM, and the page's text names
     * the values as calculated. */
    settings_set(SET_DEMO_MODE, 1.0f);
    settings_apply_ui();
    sim_card_backup_init(example != 0);
    sim_plane_init(example != 0);
    if (example != 0) {
        sim_example_init();
    }
    /* What the page set up is the start, not an edit to be saved. */
    (void)settings_save();
    boot_splash(example != 0);
}

/**
 * @brief Whether an event is a press on STOP while one is drawn.
 * @param evt the event
 * @return true then
 */
static bool on_stop(const touch_event_t *evt)
{
    return evt->type == TOUCH_EVENT_DOWN && ui_router_stop_live()
           && gfx_rect_contains(ui_band_stop_area(), evt->point.x,
                                evt->point.y);
}

/**
 * @brief The event into the queue; on a full one the oldest goes and the
 *        loss is told to the next frame, as touch_q_put() (panel_control.c).
 * @param evt the event
 */
static void touch_put(const touch_event_t *evt)
{
    if (s_touch_count == SIM_TOUCH_Q) {
        if (on_stop(&s_touch[s_touch_head])) {
            sim_bench_stop_dropped();
        }
        s_touch_head = (s_touch_head + 1) % SIM_TOUCH_Q;
        --s_touch_count;
        s_touch_lost = true;
    }
    s_touch[(s_touch_head + s_touch_count) % SIM_TOUCH_Q] = *evt;
    ++s_touch_count;
}

/**
 * @brief One pointer event, in panel pixels.  A DOWN on STOP is applied
 *        here, at the press, as control_pump() applies it, whatever waits in
 *        the queue; the screens see the event at the next frame.
 * @param type a touch_event_type_t
 * @param id   the contact, 0 to 4
 * @param x    the column
 * @param y    the line
 */
SIM_EXPORT void sim_touch(int type, int id, int x, int y)
{
    if (type < (int)TOUCH_EVENT_DOWN || type > (int)TOUCH_EVENT_UP
        || id < 0 || id >= TOUCH_MAX_POINTS) {
        return;
    }
    touch_event_t evt;
    memset(&evt, 0, sizeof(evt));
    evt.type = (touch_event_type_t)type;
    evt.point.id = (uint8_t)id;
    evt.point.x = (int16_t)(x < 0 ? 0 : (x >= SIM_W ? SIM_W - 1 : x));
    evt.point.y = (int16_t)(y < 0 ? 0 : (y >= SIM_H ? SIM_H - 1 : y));
    evt.point.strength = 40u;
    if (on_stop(&evt) && sim_bench_stop_press()) {
        evt.flags |= (uint8_t)TOUCH_FLAG_STOP_LATCHED;
    }
    touch_put(&evt);
}

/**
 * @brief A turn of the mouse wheel at a point, in panel pixels.  A touch in
 *        the queue was made on the list as it stands: the list holds still
 *        until the screen has it.
 * @param x  the column
 * @param y  the line
 * @param px how far the content moves up; negative down
 * @return 1 when something there scrolls, 0 where nothing does
 */
SIM_EXPORT int sim_wheel(int x, int y, double px)
{
    return sim_scroll(x, y, s_touch_count > 0 ? 0.0 : px, s_frame_ms) ? 1 : 0;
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
        supply_screen_cancel_on();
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

/** @brief The supply's samples to SUPPLY and SERVO, as panel_frame.c hands
 *         them over. */
static void follow_supply(void)
{
    supply_state_t st;
    uint32_t changes = sim_supply_changes();
    servo_screen_source(sim_supply_source(), changes);
    while (sim_supply_take(&st, &changes)) {
        supply_screen_set_output(st.output);
        supply_screen_push(&st);
        servo_screen_supply_at(&st, sim_supply_source(), changes);
    }
}

/** @brief The events since the last frame, to the router in their order; a
 *         loss first drops every gesture (touch_stream_broke()). */
static void drain_touch(void)
{
    if (s_touch_lost) {
        s_touch_lost = false;
        ui_router_cancel_gestures();
        sim_real_touch_lost();
    }
    while (s_touch_count > 0) {
        const touch_event_t evt = s_touch[s_touch_head];
        s_touch_head = (s_touch_head + 1) % SIM_TOUCH_Q;
        --s_touch_count;
        sim_real_touch(&evt, s_frame_ms);
        ui_router_event(&evt);
    }
}

/**
 * @brief flush_screen_commands() (panel_render.c) for SERVO and SUPPLY.
 * @param sn the bench as this frame read it
 */
static void flush_commands(const sim_snap_t *sn)
{
    servo_cmd_t sv;
    if (servo_screen_take(&sv)) {
        sim_bench_servo(&sv, sn);
    }
    sim_supply_levels();
    supply_cmd_t sc;
    if (supply_screen_poll_cmd(&sc)) {
        const cmd_on_counts_t asked = {
            .stops = sn->stops, .resets = sn->resets,
            .pressed = sn->pressed, .offs = sim_supply_offs(),
            .errors = sn->errors,
        };
        sim_supply_cmd(&sc, &asked);
    }
    supply_screen_set_on_coming(sim_supply_live_or_coming());
}

/**
 * @brief The band's status, as panel_frame.c builds it with the link down,
 *        and the example's IOmcu on it.
 * @param sn the bench as this frame read it
 */
static void band_status(const sim_snap_t *sn)
{
    const bool motor_armed =
        (sn->armed_roles & OUT_ROLE_BIT(OUT_ROLE_THROTTLE)) != 0u;
    const bool servo_armed =
        (sn->armed_roles & OUT_ROLE_BIT(OUT_ROLE_SURFACE)) != 0u;
    ui_bench_status_t st = {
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
    sim_example_status(&st);
    ui_router_set_status(&st);
}

/**
 * @brief One frame at @p now_ms: the control passes due, the bench to the
 *        screens, the touch, the commands, the band and a tick.
 *        sim_paint() draws it.
 * @param now_ms the page's clock, ms
 */
SIM_EXPORT void sim_frame(double now_ms)
{
    const uint32_t now = clock_ms(now_ms);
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
    follow_supply();
    sim_example_frame(now, sn.armed);
    sim_card_frame(sn.armed);
    sim_plane_frame();
    /* The horn the example's servo turns, where an armed SERVO drives it. */
    if ((sn.armed_roles & OUT_ROLE_BIT(OUT_ROLE_SURFACE)) != 0u) {
        sim_supply_horn(servo_screen_commanded_deg());
    }
    drain_touch();
    flush_commands(&sn);
    sim_real_frame(now, sim_route_now());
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
    if (!sim_example_on()) {
        servo_screen_set_link(false);
    }
    (void)settings_save_tick(!sn.armed && !sn.arm_wanted
                             && !sim_supply_live_or_coming());
    band_status(&sn);
    if (splash_screen_done() && ui_router_current() == SCREEN_SPLASH) {
        ui_router_goto(SCREEN_OVERVIEW);
    }
    ui_router_tick(dt_s);
}

/** @brief Draw the frame and widen it to s_rgba, 8 bits a channel. */
SIM_EXPORT void sim_paint(void)
{
    ui_router_render(&s_canvas, 0);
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
 * @brief The frame as 8-bit RGBA, SIM_W x SIM_H, row by row.
 * @return its first byte
 */
SIM_EXPORT uint8_t *sim_rgba(void)
{
    return s_rgba;
}

/** @brief The addresses' count, for the page's list.  @return it */
SIM_EXPORT int sim_routes(void)
{
    return sim_route_count();
}

/**
 * @brief Address @p i's name.
 * @param i from 0
 * @return the name
 */
SIM_EXPORT const char *sim_route(int i)
{
    return sim_route_name(i);
}

/**
 * @brief Address @p i's screen title in the language showing.
 * @param i from 0
 * @return the title
 */
SIM_EXPORT const char *sim_route_label(int i)
{
    return sim_route_title(i);
}

/**
 * @brief Open the screen named @p name, once the splash has handed over.
 * @param name an address
 * @return 1 when it is open, 0 while the splash shows or for an unknown
 *         name
 */
SIM_EXPORT int sim_go(const char *name)
{
    if (ui_router_current() == SCREEN_SPLASH) {
        return 0;
    }
    return sim_route_go(name) ? 1 : 0;
}

/**
 * @brief Open the screen named @p name at once, the splash skipped: an
 *        address that names a screen opens on it.  Called once, before the
 *        first frame.
 * @param name an address
 * @return 1 when it is open, 0 for an unknown name
 */
SIM_EXPORT int sim_start(const char *name)
{
    return sim_route_go(name) ? 1 : 0;
}

/**
 * @brief The address of the screen on top.
 * @return the name; "" for a screen with none
 */
SIM_EXPORT const char *sim_where(void)
{
    return sim_route_now();
}

/** @brief The tries of what needs a real RCbench.  @return the count */
SIM_EXPORT uint32_t sim_real(void)
{
    return sim_real_count();
}

/**
 * @brief The bench now, for the page's test.
 * @return SIM_STATE_* bits
 */
SIM_EXPORT uint32_t sim_state(void)
{
    sim_snap_t sn;
    sim_bench_snap(&sn);
    return (sn.armed ? SIM_STATE_ARMED : 0u)
           | (sim_bench_stop_stands() ? SIM_STATE_STOP : 0u)
           | (sim_supply_on() ? SIM_STATE_SUPPLY : 0u);
}
