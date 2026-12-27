/**
 * @file
 * @brief The ES3C28P nodes' shared screen parts (node_ui.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_ui.h"

/** @brief The splash's lines' tops and the tags' shapes, px. @{ */
#define SP_MARK_Y   14   /**< rcbench */
#define SP_ROLE_Y   62   /**< the role */
#define SP_NAME_Y   86   /**< the node's own name */
#define SP_FW_Y    110   /**< the firmware */
#define SP_CREDIT_Y 134  /**< the credit line */
#define SCR_W      320   /**< the screen's width */
#define MARK_PAD    16   /**< the mark's word to its tag's ends */
#define MARK_CUT    10   /**< the mark's cut corners */
#define TITLE_PAD    7   /**< a title's word to its tag's ends */
#define TITLE_CUT    6   /**< a title's cut corners */
#define WORD_PAD     6   /**< a key's word to its ends, at least */
#define KEY_R        8   /**< a key's round corners */
/** @} */

void nui_center(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, gfx_color_t col)
{
    gfx_text_in(c, r, s, f, col, 1, GFX_ALIGN_CENTER);
}

void nui_button(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, gfx_color_t face, gfx_color_t ink)
{
    nui_key(c, gfx_rect_make(r.x + 1, r.y + 1, r.w - 2, r.h - 2), face, face);
    f = nui_button_face(s, r.w, f);
    const int th = f->height;
    nui_center(c, gfx_rect_make(r.x, r.y + (r.h - th) / 2, r.w, th), s, f, ink);
}

const gfx_font_t *nui_button_face(const char *s, int w, const gfx_font_t *f)
{
    if (f == &gfx_font_10x20 && gfx_text_width(f, s, 1) + 2 * WORD_PAD > w) {
        f = &gfx_font_8x16;
    }
    if (f == &gfx_font_8x16 && gfx_text_width(f, s, 1) + 2 * WORD_PAD > w) {
        f = &gfx_font_6x12;
    }
    return f;
}

void nui_choice(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, bool on, gfx_color_t ink)
{
    nui_button(c, r, s, f, NUI_C_KEY, on ? NUI_C_ACCENT : ink);
    if (on) {
        gfx_draw_round_rect(c, r.x + 1, r.y + 1, r.w - 2, r.h - 2, KEY_R, NUI_C_ACCENT);
        gfx_draw_round_rect(c, r.x + 2, r.y + 2, r.w - 4, r.h - 4, KEY_R - 1, NUI_C_ACCENT);
    }
}

void nui_mark(gfx_canvas_t *c)
{
    const int w = gfx_text_width(&gfx_font_20x36, "rcbench", 1) + 2 * MARK_PAD;
    nui_tag(c, gfx_rect_make((SCR_W - w) / 2, SP_MARK_Y - 4, w, 44), "rcbench",
            &gfx_font_20x36, MARK_CUT);
}

int nui_title(gfx_canvas_t *c, gfx_rect_t r, const char *s, const gfx_font_t *f)
{
    int w = gfx_text_width(f, s, 1) + 2 * TITLE_PAD;
    w = w > r.w ? r.w : w;
    nui_tag(c, gfx_rect_make(r.x, r.y, w, r.h), s, f, TITLE_CUT);
    return r.x + w;
}

void nui_splash_draw(gfx_canvas_t *c, const char *role, const char *name,
                     const char *fw, const char *credit, const char *button)
{
    gfx_fill_rect(c, 0, 0, SCR_W, 240, NUI_C_BG);
    nui_mark(c);
    nui_center(c, gfx_rect_make(0, SP_ROLE_Y, SCR_W, 20), role, &gfx_font_10x20, NUI_C_TEXT);
    if (name[0] != '\0') {
        nui_center(c, gfx_rect_make(0, SP_NAME_Y, SCR_W, 20), name, &gfx_font_10x20,
                   NUI_C_ACCENT);
    }
    nui_center(c, gfx_rect_make(0, SP_FW_Y, SCR_W, 20), fw, &gfx_font_10x20, NUI_C_DIM);
    nui_center(c, gfx_rect_make(0, SP_CREDIT_Y, SCR_W, 20), credit, &gfx_font_10x20, NUI_C_DIM);
    nui_button(c, nui_splash_rect(), button, &gfx_font_20x36, NUI_C_ACCENT, NUI_C_INK);
}

void nui_splash_bar(gfx_canvas_t *c, int w)
{
    gfx_fill_rect(c, 0, NUI_BAR_Y, SCR_W, NUI_BAR_H, NUI_C_BG);
    if (w > 0) {
        gfx_fill_rect(c, 0, NUI_BAR_Y, w, NUI_BAR_H, NUI_C_ACCENT);
    }
}

int nui_splash_bar_w(uint32_t left_ms)
{
    const uint32_t l = left_ms > NUI_SPLASH_MS ? NUI_SPLASH_MS : left_ms;
    return (int)(l * (uint32_t)SCR_W / NUI_SPLASH_MS);
}
