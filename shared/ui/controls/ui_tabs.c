/**
 * @file
 * @brief The pane selector: rows of tabs, their touch and their look.  See
 *        ui_tabs.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_tabs.h"

#include <string.h>

#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

void ui_tabs_init(ui_tabs_t *t, const char *const *labels, int count,
                  gfx_rect_t row)
{
    if (t == NULL || labels == NULL) {
        return;
    }
    memset(t, 0, sizeof(*t));
    if (count > UI_TABS_MAX) {
        count = UI_TABS_MAX;
    }
    t->count    = count;
    t->pressed  = -1;
    t->selected = 0;
    if (count <= 0) {
        return;
    }
    const int gap = 4;
    const int w = (row.w - (count - 1) * gap) / count;
    for (int i = 0; i < UI_TABS_MAX; ++i) {
        t->text[i] = -1;
    }
    for (int i = 0; i < count; ++i) {
        t->label[i] = labels[i];
        t->rect[i]  = (gfx_rect_t){ (int16_t)(row.x + i * (w + gap)),
                                    row.y, (int16_t)w, row.h };
    }
}

void ui_tabs_init_text(ui_tabs_t *t, const ui_text_id_t *ids, int count,
                       gfx_rect_t row)
{
    if (t == NULL || ids == NULL) {
        return;
    }
    if (count > UI_TABS_MAX) {
        count = UI_TABS_MAX;
    }
    const char *labels[UI_TABS_MAX] = { 0 };
    for (int i = 0; i < count; ++i) {
        labels[i] = ui_tr_in(UI_LANG_EN, ids[i]);
    }
    ui_tabs_init(t, labels, count, row);
    for (int i = 0; i < count; ++i) {
        t->text[i] = (int16_t)ids[i];
    }
}

void ui_tabs_reach(ui_tabs_t *t, int y, int h)
{
    if (t != NULL) {
        t->tap_y = (int16_t)y;
        t->tap_h = (int16_t)h;
    }
}

gfx_rect_t ui_tabs_tap_rect(const ui_tabs_t *t, int i)
{
    if (t == NULL || i < 0 || i >= t->count) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    gfx_rect_t r = t->rect[i];
    if (t->tap_h > 0) {
        r.y = t->tap_y;
        r.h = t->tap_h;
    }
    return r;
}

/**
 * @brief Tab @p i's label as it is drawn now: its text id's in the language in
 *        force, else the string it was set up with.
 * @param t the tabs; NULL gives ""
 * @param i the tab; one out of range gives ""
 * @return the label
 */
static const char *ui_tabs_label(const ui_tabs_t *t, int i)
{
    if (t == NULL || i < 0 || i >= t->count) {
        return "";
    }
    return (t->text[i] >= 0) ? ui_tr((ui_text_id_t)t->text[i]) : t->label[i];
}

bool ui_tabs_event(ui_tabs_t *t, const touch_event_t *evt)
{
    if (t == NULL || evt == NULL) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_DOWN) {
        for (int i = 0; i < t->count; ++i) {
            if (gfx_rect_contains(ui_tabs_tap_rect(t, i), evt->point.x,
                                  evt->point.y)) {
                t->pressed  = i;
                t->press_id = evt->point.id;
                return false;
            }
        }
        return false;
    }
    if (t->pressed >= 0 && evt->point.id == t->press_id
        && evt->type == TOUCH_EVENT_UP) {
        const int i = t->pressed;
        t->pressed = -1;
        /* A press that slid off its tab is not a tap on that tab, and
         * neither is a release the finger did not make. */
        if (touch_event_is_tap_up(evt)
            && gfx_rect_contains(ui_tabs_tap_rect(t, i), evt->point.x,
                                 evt->point.y)
            && t->selected != i) {
            t->selected = i;
            return true;
        }
    }
    return false;
}

void ui_tabs_cancel(ui_tabs_t *t)
{
    if (t == NULL) {
        return;
    }
    t->pressed = -1;
}

const gfx_font_t *ui_tabs_font(const ui_tabs_t *t)
{
    if (t == NULL || t->count <= 0 || t->rect[0].h < UI_TABS_LABEL_H) {
        return UI_FONT_LABEL;
    }
    for (int i = 0; i < t->count; ++i) {
        if (!ui_text_fits(&gfx_font_10x20, ui_tabs_label(t, i), t->rect[i].w,
                          t->rect[i].h, UI_TABS_PAD)) {
            return UI_FONT_LABEL;
        }
    }
    return &gfx_font_10x20;
}

void ui_tabs_render(const ui_tabs_t *t, gfx_canvas_t *c)
{
    ui_tabs_render_locked(t, c, false);
}

void ui_tabs_render_locked(const ui_tabs_t *t, gfx_canvas_t *c, bool locked)
{
    if (t == NULL || c == NULL || t->count <= 0) {
        return;
    }
    /*
     * A segmented control: one sunken trough for the group, and the selected
     * tab as a raised segment inside it.  The strip stays quieter than the
     * readings the screen exists to show.
     */
    const gfx_rect_t first = t->rect[0];
    const gfx_rect_t last  = t->rect[t->count - 1];
    const int x = first.x - 3;
    const int w = (last.x + last.w + 3) - x;
    gfx_fill_round_rect(c, x, first.y - 3, w, first.h + 6, UI_R_CTL + 2,
                        ui_theme_color(UI_C_PANEL_SUNK));

    if (locked) {
        /* A control that takes no press, as ui_button() draws one: the
         * trough outlined, the selection still legible, no accent. */
        gfx_draw_round_rect(c, x, first.y - 3, w, first.h + 6, UI_R_CTL + 2,
                            UI_EDGE);
    }

    const gfx_font_t *f = ui_tabs_font(t);
    for (int i = 0; i < t->count; ++i) {
        const bool on = (t->selected == i);
        const gfx_rect_t r = t->rect[i];
        if (on) {
            gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP,
                                ui_theme_color(UI_C_PANEL_HI));
        } else if (t->pressed == i && !locked) {
            gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP,
                                ui_theme_color(UI_C_PANEL));
        }
        gfx_color_t ink = on ? ui_theme_color(UI_C_ACCENT)
                             : ui_theme_color(UI_C_TEXT_DIM);
        if (locked) {
            ink = on ? ui_theme_color(UI_C_TEXT_DIM)
                     : ui_theme_color(UI_C_TEXT_FAINT);
        }
        gfx_text_in(c, r, ui_tabs_label(t, i), f, ink, 1, GFX_ALIGN_CENTER);
    }
}
