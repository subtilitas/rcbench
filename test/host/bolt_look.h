/**
 * @file
 * @brief The bolt before a word that says an output is on, found on the glass.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/* ui_text.h first: ui_theme.h defines UI_TEXT as a colour. */
#include "ui_text.h"
#include "gfx.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief ui_bolt()'s box, px. @{ */
#define BOLT_LOOK_W 10
#define BOLT_LOOK_H 17
/** @} */

/**
 * @brief How many red bolts stand in a box.
 * @param c The canvas as drawn.
 * @param r The box.
 * @return The places where the pixels of ui_bolt() are UI_DANGER and the ones
 *         round them inside its box are not.
 */
static inline int bolts_in(const gfx_canvas_t *c, gfx_rect_t r)
{
    static gfx_color_t px[BOLT_LOOK_W * BOLT_LOOK_H];
    gfx_canvas_t want;
    gfx_canvas_init(&want, px, BOLT_LOOK_W, BOLT_LOOK_H, BOLT_LOOK_W);
    gfx_clear(&want, UI_BG);
    ui_bolt(&want, 5, 8, UI_DANGER);
    int n = 0;
    for (int y = r.y; y + BOLT_LOOK_H <= r.y + r.h; ++y) {
        for (int x = r.x; x + BOLT_LOOK_W <= r.x + r.w; ++x) {
            bool same = true;
            for (int i = 0; same && i < BOLT_LOOK_W * BOLT_LOOK_H; ++i) {
                same = (px[i] == UI_DANGER)
                       == (gfx_pixel_get(c, x + i % BOLT_LOOK_W,
                                         y + i / BOLT_LOOK_W) == UI_DANGER);
            }
            n += same ? 1 : 0;
        }
    }
    return n;
}
