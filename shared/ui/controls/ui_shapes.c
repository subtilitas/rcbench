/**
 * @file
 * @brief The cut card and the round key every screen draws with.  See
 *        ui_shapes.h.
 *
 * SPDX-License-Identifier: MIT
 */

/* ui_text.h first: ui_theme.h defines UI_TEXT as a colour, the table's
 * entry macro of the same name. */
#include "ui_text.h"
#include "ui_shapes.h"

#include "ui_layout.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief How far a segment trough reaches past its parts, px. */
#define TROUGH_PAD 3

void ui_card(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill)
{
    const int k = UI_CHAMFER;
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, k, 0, k, 0, fill);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, k, 0, k, 0, UI_EDGE);
    /*
     * One hairline inside the top edge and one along the bottom.  Light comes
     * from above, so the top inside edge catches it and the bottom sits in
     * its own shadow; two lines do what a gradient would, for two rows of
     * pixels instead of the card's whole height.
     */
    gfx_hline(c, r.x + k, r.y + 1, r.w - k - 1, gfx_lerp(fill, GFX_WHITE, 24));
    gfx_hline(c, r.x + 1, r.y + r.h - 2, r.w - k - 1,
              gfx_lerp(fill, GFX_BLACK, 40));
}

void ui_card_clear(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill)
{
    gfx_fill_chamfer_rect_ex(c, r.x + 1, r.y + 1, r.w - 2, r.h - 2,
                             UI_CHAMFER - 1, 0, UI_CHAMFER - 1, 0, fill);
}

void ui_card_frame(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t col, int px)
{
    for (int i = 0; i < px; ++i) {
        /* A pixel less each time closes the cut's lines up. */
        const int k = UI_CHAMFER - i;
        gfx_draw_chamfer_rect_ex(c, r.x + i, r.y + i, r.w - 2 * i, r.h - 2 * i,
                                 k, 0, k, 0, col);
    }
}

void ui_card_corners(gfx_canvas_t *c, gfx_rect_t r)
{
    for (int i = 0; i <= UI_CHAMFER; ++i) {
        const int w = UI_CHAMFER - i;
        const int right = r.x + r.w - 1 - w;
        const int up = r.y + r.h - 1 - i;
        gfx_hline(c, r.x, r.y + i, w, UI_BG);
        gfx_pixel(c, r.x + w, r.y + i, UI_EDGE);
        gfx_hline(c, right + 1, up, w, UI_BG);
        gfx_pixel(c, right, up, UI_EDGE);
    }
}

void ui_page(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t edge, int px)
{
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, UI_PANEL);
    ui_card_corners(c, r);
    ui_card_frame(c, r, edge, px);
}

void ui_well(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill)
{
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM, 0,
                             UI_CHAMFER_SM, 0, fill);
}

void ui_well_edge(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                  gfx_color_t edge)
{
    ui_well(c, r, fill);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM, 0,
                             UI_CHAMFER_SM, 0, edge);
}

void ui_key_face(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                 gfx_color_t edge)
{
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL, fill);
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL, edge);
}

void ui_key_frame(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t col)
{
    /* 2px, so it is seen at arm's length. */
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL, col);
    gfx_draw_round_rect(c, r.x + 1, r.y + 1, r.w - 2, r.h - 2, UI_R_CTL - 1,
                        col);
}

void ui_row_flat(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t ground)
{
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ground);
    gfx_hline(c, r.x, r.y + r.h - 1, r.w, gfx_lerp(ground, UI_EDGE, 130));
}

gfx_rect_t ui_key_mark(gfx_rect_t r)
{
    return gfx_rect_make(r.x + UI_KEY_MARK_X, r.y + UI_R_CTL, UI_KEY_MARK_W,
                         r.h - 2 * UI_R_CTL);
}

void ui_key_shade(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill)
{
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP, fill);
}

void ui_tick_box(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t edge,
                 const gfx_color_t *mark)
{
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP, edge);
    if (mark != NULL) {
        gfx_fill_round_rect(c, r.x + 5, r.y + 5, r.w - 10, r.h - 10, 3, *mark);
    }
}

gfx_rect_t ui_seg_hit(gfx_rect_t r, int gap)
{
    return r.w > 0 ? gfx_rect_make(r.x - gap / 2, r.y - gap / 2, r.w + gap,
                                   r.h + gap)
                   : r;
}

void ui_seg_trough(gfx_canvas_t *c, gfx_rect_t first, gfx_rect_t last,
                   bool enabled)
{
    const int x = first.x - TROUGH_PAD, y = first.y - TROUGH_PAD;
    const int w = last.x + last.w + TROUGH_PAD - x;
    const int h = last.y + last.h + TROUGH_PAD - y;
    gfx_fill_round_rect(c, x, y, w, h, UI_R_CTL + 2, UI_PANEL_SUNK);
    if (!enabled || ui_theme_light()) {
        gfx_draw_round_rect(c, x, y, w, h, UI_R_CTL + 2, UI_EDGE);
    }
}

void ui_seg(gfx_canvas_t *c, gfx_rect_t r, const char *label, bool on,
            gfx_color_t on_ink, bool pressed, bool enabled,
            const gfx_font_t *f)
{
    if (on) {
        gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP, UI_PANEL_HI);
        if (ui_theme_light()) {
            gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP, UI_EDGE);
        }
    } else if (pressed && enabled) {
        gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP, UI_PANEL);
    }
    if (label != NULL) {
        const gfx_color_t ink = !enabled ? (on ? UI_TEXT_DIM : UI_TEXT_OFF)
                                : on     ? on_ink : UI_TEXT_DIM;
        gfx_text_in(c, r, label, f, ink, 1, GFX_ALIGN_CENTER);
    }
}

void ui_scroll_bar(gfx_canvas_t *c, gfx_rect_t track, gfx_rect_t thumb,
                   gfx_color_t col)
{
    const int r = UI_R_CTL;
    gfx_fill_round_rect(c, track.x, track.y, track.w, track.h, r,
                        UI_PANEL_SUNK);
    gfx_fill_round_rect(c, thumb.x, thumb.y, thumb.w, thumb.h, r, col);
}
