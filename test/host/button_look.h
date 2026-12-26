/**
 * @file button_look.h
 * @brief A button on the glass held to its label and its colour together: the
 *        same button drawn apart with the ones a case names, pixel for pixel.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/**
 * @brief Whether the button at @p r shows @p label in the fill of @p a, grey
 *        for UI_ACTION_REFUSED, with no press on it.
 * @param fb    The frame as drawn, UI_PANEL_W x UI_PANEL_H.
 * @param r     The button, in the frame.
 * @param label Its label.
 * @param a     Its state.
 * @param f     Its face.
 * @return true when every pixel is the same.
 */
static inline bool button_looks(const gfx_color_t *fb, gfx_rect_t r,
                                const char *label, ui_action_t a,
                                const gfx_font_t *f)
{
    const size_t n = (size_t)UI_PANEL_W * UI_PANEL_H * sizeof(gfx_color_t);
    gfx_color_t *want = malloc(n);
    if (want == NULL) {
        return false;
    }
    memcpy(want, fb, n);
    gfx_canvas_t c;
    gfx_canvas_init(&c, want, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    ui_button_font(&c, r, label, ui_action_fill(a), false,
                   a != UI_ACTION_REFUSED, f);
    const bool same = memcmp(want, fb, n) == 0;
    free(want);
    return same;
}
