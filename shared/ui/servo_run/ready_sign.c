/**
 * @file
 * @brief The signs of a READY card's rows: the table and the drawing.  See
 *        ready_sign.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ready_sign.h"

#include "ui_theme.h"
#include "ui_widgets.h"

const ready_look_t *ready_look(uint8_t st)
{
    static const ready_look_t k_look[RDY_STATES] = {
        [RDY_OK]   = { READY_SIGN_CHECK, UI_C_OK, UI_C_TEXT },
        [RDY_LIVE] = { READY_SIGN_BOLT, UI_C_DANGER, UI_C_DANGER },
        [RDY_SEQ]  = { READY_SIGN_ARROW, UI_C_OK, UI_C_OK },
        [RDY_BAD]  = { READY_SIGN_CROSS, UI_C_DANGER, UI_C_DANGER },
        [RDY_IDLE] = { READY_SIGN_DASH, UI_C_TEXT_DIM, UI_C_TEXT_DIM },
        [RDY_WARN] = { READY_SIGN_LOOK, UI_C_WARN, UI_C_WARN },
        [RDY_OPT]  = { READY_SIGN_DASH, UI_C_TEXT_DIM, UI_C_TEXT_DIM },
        [RDY_HELD] = { READY_SIGN_LOOK, UI_C_WARN, UI_C_TEXT },
    };
    return &k_look[st < (uint8_t)RDY_STATES ? st : (uint8_t)RDY_WARN];
}

void ready_sign_draw(gfx_canvas_t *c, int cx, int cy, uint8_t st)
{
    const ready_look_t *l = ready_look(st);
    const gfx_color_t ink = ui_theme_color((ui_color_id_t)l->ink);

    switch ((ready_sign_t)l->sign) {
    case READY_SIGN_CHECK:
        gfx_capsule_aa(c, cx - 5, cy, cx - 2, cy + 4, 3, ink);
        gfx_capsule_aa(c, cx - 2, cy + 4, cx + 5, cy - 4, 3, ink);
        break;
    case READY_SIGN_CROSS:
        gfx_fill_circle_aa(c, cx, cy, READY_SIGN_R, ink);
        gfx_capsule_aa(c, cx - 3, cy - 3, cx + 3, cy + 3, 2,
                       ui_theme_color(UI_C_TEXT_ON_FILL));
        gfx_capsule_aa(c, cx - 3, cy + 3, cx + 3, cy - 3, 2,
                       ui_theme_color(UI_C_TEXT_ON_FILL));
        break;
    case READY_SIGN_ARROW:
        /* 11 rows, 1px longer on each side of the middle one. */
        for (int k = -5; k <= 5; ++k) {
            const int in = (k < 0) ? 5 + k : 5 - k;
            gfx_hline(c, cx - 4, cy + k, 2 * in + 1, ink);
        }
        break;
    case READY_SIGN_BOLT:
        ui_bolt(c, cx, cy, ink);
        break;
    case READY_SIGN_LOOK:
        gfx_fill_trapezoid(c, cy - 7, 14, cx - 1, cx + 1, cx - 8, cx + 8,
                           ink);
        gfx_fill_rect(c, cx - 1, cy - 3, 2, 5, ui_theme_color(UI_C_BG));
        gfx_fill_rect(c, cx - 1, cy + 4, 2, 2, ui_theme_color(UI_C_BG));
        break;
    default:
        gfx_fill_rect(c, cx - 5, cy - 1, 10, 2, ink);
        break;
    }
}
