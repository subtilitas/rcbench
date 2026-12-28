/**
 * @file
 * @brief The parts of the ES3C28P nodes' screens that every role shares:
 *        the key face, the boot splash and the foot row of
 *        buttons.  Pure C, under the host suite (test_node_setup,
 *        test_nui, tools/render_node.py).  The display node's splash and SETUP
 *        (node_setup_view.h) and the servo node's splash and MENU
 *        (node_srv_view.h) draw with it.
 *
 * The splash fills the 320 x 240 screen for NUI_SPLASH_MS (10s): the
 * product name, the role, the node's own name, the firmware line and the
 * credit, one button of NUI_SPLASH_W x NUI_SPLASH_H (200 x 52px) and a bar
 * along the foot that shortens with the time left.
 *
 * The foot row holds up to 3 buttons, NUI_FOOT_W (96px) wide and
 * NUI_FOOT_H (48px) high, NUI_FOOT_P (104px) apart from x 8, with their
 * bottom edge at y 236: BACK is slot 0 on every screen that has a foot
 * row.  Every control of a node's screen is NUI_MIN_H (48px) high or more.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "nui.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The splash, px and ms. @{ */
#define NUI_SPLASH_MS 10000u  /**< how long it shows */
#define NUI_SPLASH_X     60   /**< its button's left edge */
#define NUI_SPLASH_Y    164   /**< its top */
#define NUI_SPLASH_W    200   /**< its width */
#define NUI_SPLASH_H     52   /**< its height */
#define NUI_BAR_Y       232   /**< the bar's top */
#define NUI_BAR_H         8   /**< its height */
/** @} */

/** @brief The foot row, px. @{ */
#define NUI_FOOT_X        8   /**< slot 0's left edge */
#define NUI_FOOT_W       96   /**< a slot's button's width */
#define NUI_FOOT_P      104   /**< the slots' pitch */
#define NUI_FOOT_BOTTOM 236   /**< the buttons' bottom edge's row + 1 */
#define NUI_FOOT_H       48   /**< the foot buttons' height */
#define NUI_MIN_H        48   /**< the least height of any control */
/** @} */

/** @brief The credit line, the same in every language. */
#define NUI_CREDIT "JuWi made"

/**
 * @brief A foot-row button's box (header-only, so a file that draws nothing
 *        can place a button).
 * @param slot 0 to 2: BACK, the middle, the right.
 * @param h    Its height; the bottom edge stays at NUI_FOOT_BOTTOM.
 * @return The box.
 */
static inline gfx_rect_t nui_foot_rect(int slot, int h)
{
    return gfx_rect_make(NUI_FOOT_X + slot * NUI_FOOT_P, NUI_FOOT_BOTTOM - h, NUI_FOOT_W, h);
}

/**
 * @brief The splash's button's box.
 * @return The box.
 */
static inline gfx_rect_t nui_splash_rect(void)
{
    return gfx_rect_make(NUI_SPLASH_X, NUI_SPLASH_Y, NUI_SPLASH_W, NUI_SPLASH_H);
}

/**
 * @brief A text centered in a box.
 * @param c The canvas.  @param r The box.  @param s The text.
 * @param f The face.  @param col Its colour.
 */
void nui_center(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, gfx_color_t col);

/**
 * @brief The mark `rcbench` in its tag, centered at the top of a 320 x 240
 *        screen.
 * @param c The canvas.
 */
void nui_mark(gfx_canvas_t *c);

/**
 * @brief A title in its tag at the left of a band.
 * @param c The canvas.  @param r The room: the tag takes its height, and of
 *        its width what the title needs.
 * @param s The title.  @param f Its font.
 * @return The tag's right edge, px.
 */
int nui_title(gfx_canvas_t *c, gfx_rect_t r, const char *s,
              const gfx_font_t *f);

/**
 * @brief The font of a key's word: @p f, or the next smaller of 10 x 20,
 *        8 x 16 and 6 x 12 that leaves 6px at both ends.
 * @param s The word.  @param w The key's width, px.  @param f The font.
 * @return The font; the larger fonts come back as they are.
 */
const gfx_font_t *nui_button_face(const char *s, int w, const gfx_font_t *f);

/**
 * @brief A button that is one of a choice: the one in force has its word and
 *        its edge in the accent.
 * @param c The canvas.  @param r The box.  @param s The label.
 * @param f Its font.  @param on It is in force.
 * @param ink The label's colour while it is not.
 */
void nui_choice(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, bool on, gfx_color_t ink);

/**
 * @brief A button or key: a round face and its label in the middle.  It keeps
 *        1px inside its box.
 * @param c The canvas.  @param r The box.  @param s The label.
 * @param f Its font.  @param face The face's colour.  @param ink The label's.
 */
void nui_button(gfx_canvas_t *c, gfx_rect_t r, const char *s,
                const gfx_font_t *f, gfx_color_t face, gfx_color_t ink);

/**
 * @brief The splash, whole: the mark `rcbench`, the role, the node's name,
 *        the firmware line, the credit and the button.
 * @param c      The canvas, 320 x 240.
 * @param role   The role's name.
 * @param name   The node's own name; "" draws none.
 * @param fw     The firmware line.
 * @param credit The credit line.
 * @param button The button's label.
 */
void nui_splash_draw(gfx_canvas_t *c, const char *role, const char *name,
                     const char *fw, const char *credit, const char *button);

/**
 * @brief The splash's bar of the time left.
 * @param c The canvas.  @param w Its width, px; 0 clears it.
 */
void nui_splash_bar(gfx_canvas_t *c, int w);

/**
 * @brief The bar's width for a time left.
 * @param left_ms The time left of NUI_SPLASH_MS.
 * @return 0 to 320.
 */
int nui_splash_bar_w(uint32_t left_ms);

#ifdef __cplusplus
}
#endif
