/*
 * What the suites of the PLANE screen share: the router with the screen on
 * top, a card in memory whose requests run between frames, taps on the
 * screen's controls by name, and the types with their counts.
 *
 * Used by:
 * - test_plane_screen.c
 * - test_plane_art.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "plane_card_rig.h"
#include "plane_rig.h"

#include "plane_screen.h"
#include "port_view.h"
#include "settings.h"
#include "touch_types.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"

static gfx_color_t *g_fb __attribute__((unused));
static gfx_canvas_t g_cv __attribute__((unused));

static inline void frames(int n)
{
    for (int i = 0; i < n; ++i) {
        pcard_frame();
        ui_router_tick(0.016f);
    }
}

static inline void draw(void)
{
    ui_router_render(&g_cv, 0);
}

/* The screen on top, LIST read off the card as it stands. */
static inline void on_plane(void)
{
    if (g_fb == NULL) {
        g_fb = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(*g_fb));
        REQUIRE_ALLOC(g_fb);
    }
    gfx_canvas_init(&g_cv, g_fb, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    settings_init();
    settings_set(SET_SCANNER_ENABLE, 1.0f);
    ui_text_set_language(UI_LANG_EN);
    ui_theme_set(UI_THEME_DARK);
    port_view_t none;
    port_view_unknown(&none);
    port_view_set(&none);
    ui_router_init();
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
}

static inline void bind_node(void)
{
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, ADDR);
    settings_set_text(SET_TEXT_SNODE_NAME, "RSN9");
}

static inline void touch_at(int x, int y, touch_event_type_t type)
{
    touch_event_t e = { .type = type,
                        .point = { .id = 1u, .x = (int16_t)x,
                                   .y = (int16_t)(UI_BAND_H + y) } };
    ui_router_event(&e);
}

static inline bool shows(plane_ctl_id_t id, int arg)
{
    return !gfx_rect_empty(plane_screen_part(id, arg));
}

/* A tap on a control that shows. */
static inline void tap(plane_ctl_id_t id, int arg)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(3);
}

/* The band's alert or notice, "" for none; taken off. */
static inline const char *band_text(void)
{
    static char text[UI_ALERT_MAX];
    const char *a = ui_router_alert();
    (void)snprintf(text, sizeof(text), "%s", (a != NULL) ? a : "");
    ui_router_set_alert(NULL);
    return text;
}
