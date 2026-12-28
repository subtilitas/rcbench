/**
 * @file
 * @brief The test seam of ui_text.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_text.h"

/**
 * @brief Whether @p lang's own table has @p id, rather than falling back.
 *
 * @param lang the language
 * @param id the text
 * @return true when @p lang's own table has @p id, rather than falling back
 */
int ui_text_has(ui_lang_t lang, ui_text_id_t id);

/**
 * @brief The cells @p id may take where it is drawn, from ui_text.def, or 0 when
 * the fit check measures it on a rendered screen instead.
 *
 * @param id the text
 * @return the cells; 0 when the fit check measures it
 */
int ui_text_cells(ui_text_id_t id);

/**
 * @brief The ID's name without the TX_ prefix, for the host's checks; "" on the
 *  panel, which carries no names.
 *
 * @param id the text
 * @return the name
 */
const char *ui_text_name(ui_text_id_t id);

/**
 * @brief Whether @p unit is a unit symbol, written with no space after its
 *        number: one of k_unit_symbols (ui_text.c), which holds the
 *        symbols of tools/check_units.py, alone or followed by a "/" part
 *        ("rpm/V", "%/s").
 * @param unit  the unit, UTF-8 ("mΩ"); NULL or "" is none
 * @return 1 for a symbol ("V", "S", a battery's cell count), 0 for a word
 *         ("GPIO"), none or NULL
 */
int ui_unit_is_symbol(const char *unit);
