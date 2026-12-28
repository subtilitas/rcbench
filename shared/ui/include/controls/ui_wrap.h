/**
 * @file
 * @brief A line of text broken after a space into centered rows, and a
 *        file's name cut to its row.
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
 *        start.  A row holds one cell at least, so every row of a text
 *        that is not empty ends past its start.
 * @param at    The text from the row's start.
 * @param cells The row's width, in cells; 0 or less counts as 1.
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

/**
 * @brief A file's name cut to @p cells cells so that the files of a series
 *        stay apart; whole where it fits, no character cut.
 *
 * A run's log or report under the logger's prefixes (log_name_number()) keeps
 * its prefix and number, and the end in what is left: `MOTOR042_kv1200.CSV`
 * in 14 cells is `MOTOR042..CSV`.  Any other name keeps its start, 3 cells or
 * more, and its end, half the cells or from its last number on, or up to
 * that number where it stands nearer to the start:
 * `limit run_000.csv` in 12 cells is `lim..000.csv`.
 *
 * @param name  The name.
 * @param cells The cells it may take, 8 or more.
 * @param out   Takes the text.
 * @param n     Bytes at @p out.
 */
void ui_name_cut(const char *name, int cells, char *out, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UI_WRAP_H */
