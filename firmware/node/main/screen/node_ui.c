/**
 * @file node_ui.c
 * @brief The ES3C28P nodes' shared screen parts (node_ui.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_ui.h"

/** @brief The splash's lines' tops, px. @{ */
#define SP_MARK_Y   14   /**< rcbench */
#define SP_ROLE_Y   62   /**< the role */
#define SP_NAME_Y   86   /**< the node's own name */
#define SP_FW_Y    110   /**< the firmware */
#define SP_CREDIT_Y 134  /**< the credit line */
#define SCR_W      320   /**< the screen's width */
/** @} */

void nui_center(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, gfx_color_t col)
{
    gfx_text_in(c, r, s, f, col, 1, GFX_ALIGN_CENTER);
}

void nui_button(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, gfx_color_t face, gfx_color_t ink)
{
    gfx_fill_rect(c, r.x + 1, r.y + 1, r.w - 2, r.h - 2, face);
    const int th = f->height;
    nui_center(c, gfx_rect_make(r.x, r.y + (r.h - th) / 2, r.w, th), s, f, ink);
}

void nui_splash_draw(gfx_canvas_t *c, const char *role, const char *name,
                     const char *fw, const char *credit, const char *button)
{
    gfx_fill_rect(c, 0, 0, SCR_W, 240, NUI_C_BG);
    nui_center(c, gfx_rect_make(0, SP_MARK_Y, SCR_W, 36), "rcbench", &gfx_font_20x36,
               NUI_C_ACCENT);
    nui_center(c, gfx_rect_make(0, SP_ROLE_Y, SCR_W, 20), role, &gfx_font_10x20, NUI_C_TEXT);
    if (name[0] != '\0') {
        nui_center(c, gfx_rect_make(0, SP_NAME_Y, SCR_W, 20), name, &gfx_font_10x20,
                   NUI_C_ACCENT);
    }
    nui_center(c, gfx_rect_make(0, SP_FW_Y, SCR_W, 20), fw, &gfx_font_10x20, NUI_C_DIM);
    nui_center(c, gfx_rect_make(0, SP_CREDIT_Y, SCR_W, 20), credit, &gfx_font_10x20, NUI_C_DIM);
    nui_button(c, nui_splash_rect(), button, &gfx_font_20x36, NUI_C_SEL, NUI_C_TEXT);
}

void nui_splash_bar(gfx_canvas_t *c, int w)
{
    gfx_fill_rect(c, 0, NUI_BAR_Y, SCR_W, NUI_BAR_H, NUI_C_BG);
    if (w > 0) {
        gfx_fill_rect(c, 0, NUI_BAR_Y, w, NUI_BAR_H, NUI_C_WARN);
    }
}

int nui_splash_bar_w(uint32_t left_ms)
{
    const uint32_t l = left_ms > NUI_SPLASH_MS ? NUI_SPLASH_MS : left_ms;
    return (int)(l * (uint32_t)SCR_W / NUI_SPLASH_MS);
}
