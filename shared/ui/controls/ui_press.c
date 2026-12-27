/**
 * @file
 * @brief The press of a screen; see ui_press.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ui_press.h"

#include <stddef.h>

void ui_press_drop(ui_press_t *p)
{
    p->hit = UI_PRESS_NONE;
    p->down = false;
}

bool ui_press_down(ui_press_t *p, const touch_event_t *evt, int hit)
{
    if (p->down) {
        return false;
    }
    p->hit = hit;
    if (hit != UI_PRESS_NONE) {
        p->down = true;
        p->id = evt->point.id;
    }
    return true;
}

bool ui_press_taken(ui_press_t *p, const touch_event_t *evt)
{
    if (ui_press_mine(p, evt)) {
        ui_press_drop(p);
    }
    return p->down;
}

bool ui_press_mine(const ui_press_t *p, const touch_event_t *evt)
{
    return p->down && evt->point.id == p->id;
}

bool ui_press_on(const ui_press_t *p, int hit)
{
    return p->down && p->hit == hit;
}

bool ui_press_slid(ui_press_t *p, ui_hold_t *h, const touch_event_t *evt,
                   gfx_rect_t r)
{
    if (gfx_rect_contains(r, evt->point.x, evt->point.y)
        || !ui_hold_leave(h)) {
        return false;
    }
    ui_press_drop(p);
    return true;
}

int ui_press_up(ui_press_t *p)
{
    const int hit = p->hit;

    ui_press_drop(p);
    return hit;
}

void ui_press_lost(ui_press_t *p, ui_hold_t *h, int hold_hit)
{
    if (h != NULL && p->hit == hold_hit) {
        (void)ui_hold_left(h);
    }
    ui_press_drop(p);
}
