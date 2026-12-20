/**
 * @file
 * @brief A line of text broken after a space into centered rows.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_UI_WRAP_H
#define RCBENCH_UI_WRAP_H

#include <stddef.h>

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The bytes of the next row of @p at that fit @p cells: up to the last
 *        space in it, or the whole width where no space falls after its
 *        start.
 * @param at    The text from the row's start.
 * @param cells The row's width, in cells.
 * @return The row's length, in bytes.
 */
size_t ui_wrap_len(const char *at, int cells);

/**
 * @brief Breaks @p text after a space into rows as wide as @p width and
 *        draws each centered, one @p pitch under the last.
 * @param c         The canvas, or NULL to count the rows only.
 * @param x         The left edge of the rows, px.
 * @param y         The top of the first row, px.
 * @param width     The rows' width, px.
 * @param pitch     The distance from a row to the next, px.
 * @param max_rows  The most rows drawn; more are counted and not drawn.
 * @param text      The text; NULL has no rows.
 * @param font      The font, one cell wide as the letter M.
 * @param ink       The colour.
 * @return The rows @p text takes, drawn or not.
 */
int ui_wrap_center(gfx_canvas_t *c, int x, int y, int width, int pitch,
                   int max_rows, const char *text, const gfx_font_t *font,
                   gfx_color_t ink);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UI_WRAP_H */
