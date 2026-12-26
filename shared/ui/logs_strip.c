/**
 * @file
 * @brief The strip of the LOGS tile (logs_strip.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "logs_strip.h"

#include <stddef.h>

#include "ui_layout.h"
#include "ui_tabs.h"

/** @brief The screens in the strip's order, left to right. */
static const ui_screen_id_t k_screens[] = {
    SCREEN_LOGS, SCREEN_FILES,
};

/** @brief How many tabs the strip has. */
#define STRIP_TABS ((int)(sizeof(k_screens) / sizeof(k_screens[0])))

/** @brief The strip's state, one instance per image. */
typedef struct {
    ui_tabs_t tabs; /**< one row, whichever of the two screens draws it */
    bool      made; /**< tabs holds its labels and its rectangles */
} strip_state_t;

/** @brief The strip's one instance. */
static strip_state_t strip;

/**
 * @brief The tabs, laid out on the first call.
 * @return The tabs.
 */
static ui_tabs_t *tabs_made(void)
{
    if (!strip.made) {
        const char *labels[STRIP_TABS];
        for (int i = 0; i < STRIP_TABS; ++i) {
            labels[i] = ui_router_title(k_screens[i]);
        }
        ui_tabs_init(&strip.tabs, labels, STRIP_TABS,
                     gfx_rect_make(LOGS_STRIP_X, LOGS_STRIP_Y, LOGS_STRIP_W,
                                   LOGS_STRIP_H));
        ui_tabs_reach(&strip.tabs, 0, UI_TAP_MIN);
        strip.made = true;
    }
    return &strip.tabs;
}

/**
 * @brief The tabs, with @p here's selected.
 * @param here The screen on top.
 * @return The tabs.
 */
static ui_tabs_t *tabs_for(ui_screen_id_t here)
{
    (void)tabs_made();
    for (int i = 0; i < STRIP_TABS; ++i) {
        if (k_screens[i] == here) {
            strip.tabs.selected = i;
        }
    }
    return &strip.tabs;
}

void logs_strip_render(gfx_canvas_t *c, ui_screen_id_t here)
{
    ui_tabs_render(tabs_for(here), c);
}

gfx_rect_t logs_strip_tab_rect(ui_screen_id_t id)
{
    const ui_tabs_t *t = tabs_made();
    for (int i = 0; i < STRIP_TABS; ++i) {
        if (k_screens[i] == id) {
            return ui_tabs_tap_rect(t, i);
        }
    }
    return gfx_rect_make(0, 0, 0, 0);
}

bool logs_strip_event(const touch_event_t *e, ui_screen_id_t here)
{
    if (e == NULL) {
        return false;
    }
    ui_tabs_t *t = tabs_for(here);
    const bool held = t->pressed >= 0 && e->point.id == t->press_id;
    if (e->type == TOUCH_EVENT_DOWN && t->pressed >= 0 && !held) {
        return true;        /* one contact at a time: the press stays */
    }
    if (e->type == TOUCH_EVENT_DOWN && held) {
        t->pressed = -1;    /* that contact has gone, its release with it */
    }
    if (ui_tabs_event(t, e)) {
        ui_router_goto(k_screens[t->selected]);
        return true;
    }
    return (e->type == TOUCH_EVENT_DOWN)
               ? t->pressed >= 0 && t->press_id == e->point.id
               : held;
}

void logs_strip_cancel(void)
{
    ui_tabs_cancel(&strip.tabs);
}
