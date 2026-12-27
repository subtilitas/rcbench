/**
 * @file
 * @brief The TARGET row: its box, its touch, its look and its text.  See
 *        ui_target_row.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_target_row.h"
#include "ui_widgets.h"

#include <string.h>

#include "port_name.h"
#include "ui_theme.h"

void ui_target_row_init(ui_target_row_t *t, gfx_rect_t row)
{
    if (t == NULL) {
        return;
    }
    memset(t, 0, sizeof(*t));
    t->rect = row;
}

/**
 * @brief Whether the row is tall enough for the 10 x 20 face.
 * @param t The row, not NULL.
 * @return True from UI_TARGET_TALL_H on.
 */
static bool row_tall(const ui_target_row_t *t)
{
    return t->rect.h >= UI_TARGET_TALL_H;
}

gfx_rect_t ui_target_row_value_rect(const ui_target_row_t *t)
{
    const int lw = (t != NULL && row_tall(t)) ? UI_TARGET_LABEL_W_TALL
                                              : UI_TARGET_LABEL_W;
    if (t == NULL || t->rect.w <= lw) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(t->rect.x + lw), t->rect.y,
                         (int16_t)(t->rect.w - lw), t->rect.h };
}

const gfx_font_t *ui_target_row_font(const ui_target_row_t *t)
{
    return (t != NULL && row_tall(t)) ? &gfx_font_10x20 : UI_FONT_LABEL;
}

unsigned ui_target_row_cells(const ui_target_row_t *t)
{
    const gfx_rect_t v = ui_target_row_value_rect(t);
    const int cw = ui_target_row_font(t)->width;
    /* 8px of padding each side, as a value box's text has. */
    return (v.w > 16) ? (unsigned)((v.w - 16) / cw) : 0u;
}

ui_target_ev_t ui_target_row_event(ui_target_row_t *t,
                                   const touch_event_t *evt, bool locked)
{
    if (t == NULL || evt == NULL) {
        return UI_TARGET_NONE;
    }
    const gfx_rect_t v = ui_target_row_value_rect(t);
    const bool on = gfx_rect_contains(v, evt->point.x, evt->point.y);
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!on) {
            return UI_TARGET_NONE;
        }
        if (!locked && !t->down) {
            t->down = true;
            t->id   = evt->point.id;
        }
        return UI_TARGET_TAKEN;
    }
    if (!t->down || evt->point.id != t->id) {
        return UI_TARGET_NONE;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return UI_TARGET_TAKEN;
    }
    t->down = false;
    return (on && !locked && touch_event_is_tap_up(evt)) ? UI_TARGET_TAP
                                                          : UI_TARGET_TAKEN;
}

void ui_target_row_cancel(ui_target_row_t *t)
{
    if (t != NULL) {
        t->down = false;
    }
}

void ui_target_row_render(const ui_target_row_t *t, gfx_canvas_t *c,
                          const char *label, const char *value, bool warn,
                          bool locked)
{
    if (t == NULL || c == NULL) {
        return;
    }
    /* The label keeps its colour: the value says what to look at. */
    const gfx_color_t ink = ui_theme_color(UI_C_TEXT_DIM);
    const gfx_font_t *f = ui_target_row_font(t);
    if (label != NULL) {
        gfx_text(c, t->rect.x,
                 t->rect.y + (t->rect.h - gfx_text_height(f, 1)) / 2, label,
                 f, ink, 1);
    }
    const gfx_rect_t v = ui_target_row_value_rect(t);
    gfx_color_t body = ui_theme_color(UI_C_PANEL_SUNK);
    if (t->down && !locked) {
        body = ui_press_fill(body);
    }
    gfx_fill_round_rect(c, v.x, v.y, v.w, v.h, UI_R_CTL, body);
    if (locked) {
        /* A control that takes no press, as ui_button() draws one. */
        gfx_draw_round_rect(c, v.x, v.y, v.w, v.h, UI_R_CTL, UI_EDGE);
    } else {
        gfx_hline(c, v.x + UI_R_CTL, v.y + 1, v.w - 2 * UI_R_CTL,
                  gfx_lerp(body, GFX_WHITE, 38));
    }
    if (value != NULL) {
        const gfx_color_t txt = warn     ? ui_theme_color(UI_C_WARN)
                                : locked ? ui_theme_color(UI_C_TEXT_DIM)
                                         : ui_fill_ink(body);
        gfx_text_in(c, v, value, f, txt, 1, GFX_ALIGN_CENTER);
    }
}

size_t ui_target_text(char *out, size_t size, const char *protocol,
                      uint64_t pins, unsigned cells)
{
    if (out == NULL || size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (protocol == NULL) {
        protocol = "";
    }
    const size_t limit = (cells < size - 1u) ? cells : size - 1u;
    size_t name = strlen(protocol);
    if (name > limit) {
        name = limit;
    }
    /* The places in what the protocol and its space leave of the cells;
     * with no protocol, the places alone. */
    const size_t tail = (name > 0u) ? name + 1u : 0u;
    size_t n = 0u;
    if (pins != 0u && tail < limit) {
        n = port_name_pins(out, size, pins, (unsigned)(limit - tail));
    }
    if (name == 0u) {
        return n;
    }
    if (n > 0u) {
        out[n++] = ' ';
    }
    memcpy(out + n, protocol, name);
    out[n + name] = '\0';
    return n + name;
}
