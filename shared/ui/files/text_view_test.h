/**
 * @file
 * @brief The test seam of text_view.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "text_view.h"

/**
 * @brief Where the viewer stands.
 * @return the state
 */
text_view_state_t text_view_state(void);

/**
 * @brief Why the file did not open, TEXT_VIEW_FAILED.
 * @param tb_err  takes the text's refusal, TEXT_BUF_OK for a card's one;
 *                may be NULL
 * @return the card's answer, FM_OK for a refusal of the text
 */
fm_err_t text_view_why(text_buf_err_t *tb_err);

/**
 * @brief Switch the face; the top line stays on top.
 * @param small  true for the 8 x 16 face
 */
void text_view_set_small(bool small);

/**
 * @brief The top row on screen: its line and its row in that line.
 * @param row  takes the row of the wrapped line, from 0; may be NULL
 * @return the line, from 0
 */
size_t text_view_top(size_t *row);

/**
 * @brief Row @p k on screen as it is drawn: its cells' text, a tab as
 *        spaces, a byte no glyph draws as "?".
 * @param k    the row on screen, from 0
 * @param out  takes the row
 * @param n    bytes at @p out
 * @return true when the row holds text of the file
 */
bool text_view_row_text(int k, char *out, size_t n);

/**
 * @brief The class cell @p cell of row @p k on screen is drawn in.
 * @param k     the row on screen, from 0
 * @param cell  the cell, from 0
 * @return a text_hl_class_t; TEXT_HL_TEXT past the row's text
 */
int text_view_cell_class(int k, int cell);

/**
 * @brief Whether the editor is on.
 * @return true while editing
 */
bool text_view_editing(void);

/**
 * @brief Whether the keyboard is open.
 * @return true while it shows
 */
bool text_view_keyboard(void);

/**
 * @brief The bytes the header shows: the file as listed while it is read,
 *        as read once it shows, and as written after each SAVE that wrote
 *        it, its BOM included.
 * @return the bytes
 */
uint64_t text_view_size(void);
