/**
 * @file
 * @brief What the suites of the PLANE screen share: the router with the screen
 *         on top, a card in memory whose requests run between frames, taps on
 *         the screen's controls by name, and the types with their counts.
 *
 * Used by:
 * - test_plane_screen.c
 * - test_plane_card.c
 * - test_plane_art.c
 * - test_plane_parts.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "plane_card_rig.h"
#include "plane_rig.h"

#include "../../shared/ui/plane/plane_int.h"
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
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-3A10");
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

/* A glider "Discus" on the card and the screen on LIST. */
static inline void with_glider(void)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_GLIDER);
    pcard_plane("Discus", &p);
    on_plane();
}

static inline const plane_pos_t *pos_at(plane_key_t key)
{
    return plane_pos(plane_ctl_plane(), key);
}

/* The card's file of a plane, read whole. */
static inline bool on_card(const char *name, plane_t *out)
{
    static plane_t work;
    char path[PLANE_PATH_SIZE];
    (void)plane_path(path, sizeof(path), name);
    const pcard_file_t *f = pcard_find(path);
    return f != NULL
           && plane_file_parse(f->data, (size_t)f->len, out, &work).err
                  == PLANE_FILE_OK;
}

static inline void type_text(const char *text)
{
    (void)snprintf(pl_v.tk.text, sizeof(pl_v.tk.text), "%s", text);
    pl_v.tk.len = (int)strlen(text);
    pl_v.tk.cur = pl_v.tk.len;
}

static inline void key(int k)
{
    const gfx_rect_t r = ui_textkey_key_rect(&pl_v.tk, k);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(2);
}

static inline void pad(ui_key_t k)
{
    const gfx_rect_t r = ui_keypad_key_rect(&pl_v.kp, k);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(2);
}
