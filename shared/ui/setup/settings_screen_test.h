/**
 * @file
 * @brief The test seam of settings_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "settings_screen.h"

/**
 * @brief The help line of the row of @p id: PD mini TX and RX on one pin first,
 * then a mark's line, then the setting's help.  Hitec D receive's help
 * follows its value: PULL-UP the setting's, PRECHARGE its own.
 *
 * @param id the setting
 * @return the line
 */
const char *settings_screen_help(setting_id_t id);

/**
 * @brief How far the open category's list is scrolled.
 * @param max Its scroll range into, when not NULL: 0 for a list that fits
 *            its 428px.
 * @return The scroll, in px from the list's top: 0 to the range.
 */
int settings_screen_scroll(int *max);

/**
 * @brief Where list row @p row lies at the list's present scroll, in the
 *        screen's own coordinates; partly or wholly outside the pane for a
 *        row scrolled out of it.
 * @param row The row, from 0.
 * @return The row's rectangle.
 */
gfx_rect_t settings_screen_row_rect(int row);

/**
 * @brief The list row that shows a setting of a category.
 *
 * A category with section headings has a row for each, above its section, so
 * the row is the index plus the headings above it.
 *
 * @param cat   The category.
 * @param index The setting's place, as settings_in_category() orders them.
 * @return The row; -1 past the last and for a setting not listed (on SENSORS,
 *         every row but the selected entry's).
 */
int settings_screen_row_of(setting_cat_t cat, int index);

/**
 * @brief The list row that shows string @p id of @p cat, after its settings
 *  (settings_texts_in_category()), or -1 for a string not in @p cat.
 *
 * @param cat the category
 * @param id the string
 * @return the row
 */
int settings_screen_text_row(setting_cat_t cat, setting_text_id_t id);

/**
 * @brief The keyboard a string's row opens, in folder mode for SD CARD's log
 * folders (ui_textkey.h): open over the list and the strip until OK takes
 * the text, CANCEL or the home tag drops it, or SETUP is left.  OK sets
 * the string as an edit; SAVE keeps it.
 *
 * @return the keyboard
 */
const ui_textkey_t *settings_screen_textkey(void);

/**
 * @brief The keypad a tap on a number's value opens: over the list and the
 *        strip until OK sets the value (settings_set(), as a step does),
 *        CANCEL or the home tag drops it, or SETUP is left.
 * @return The keypad, open or closed.
 */
const ui_keypad_t *settings_screen_keypad(void);

/**
 * @brief The setting the open keypad types.
 * @return Its setting_id_t, or -1 while the keypad is closed.
 */
int settings_screen_keypad_setting(void);

/**
 * @brief Where the hub draws its entry @p index, in the screen's own coordinates
 * (the body under the band), into @p out when it is not NULL.  False for an
 * index outside 0 to SETTINGS_HUB_SLOTS - 1: a tenth entry has no slot on
 * the page.
 *
 * @param index the entry
 * @param out receives the rectangle; may be NULL
 * @return true when the entry has a slot
 */
bool settings_hub_slot(int index, gfx_rect_t *out);

/**
 * @brief The entries of the hub's tile table: its categories and its screens.
 *
 * @return the entries
 */
int settings_hub_tiles(void);

/**
 * @brief The screen hub tile @p i opens: the last opens LAYOUT on a board
 *        whose pins are soldered (ui_board_roles()), which adds that tile.
 * @param i The tile, 0 to settings_hub_tiles() - 1.
 * @return The screen; SCREEN_SETUP for a category's tile, SCREEN_COUNT for
 *         a tile out of range.
 */
ui_screen_id_t settings_hub_tile_screen(int i);

/**
 * @brief The hub tile that opens the list of category @p cat.
 * @param cat The category.
 * @return The tile, 0 to settings_hub_tiles() - 1; -1 for a category with no
 *         tile.
 */
int settings_hub_cat_tile(setting_cat_t cat);

/**
 * @brief Whether the warning shows: the home tag left SETUP with settings unsaved
 * and no save asked (settings_dirty() and not settings_save_asked()), and
 * nothing has answered it yet.  STAY, the home tag again, SAVE, DISCARD and
 * any change of screen close it.
 *
 * @return true while it shows
 */
bool settings_screen_warning(void);

/**
 * @brief Line @p i of the warning's changes into @p line, as drawn: "name: saved
 * -> now", the values as the list shows them, each with its unit; the
 * values in schema order, then the strings.  With more changes than
 * SETTINGS_WARN_LINES, the last line counts the rest.  False past the last
 * line, and while the warning does not show.
 *
 * @param i the line, from 0
 * @param line receives the text
 * @param n its size, bytes
 * @return true when there is such a line
 */
bool settings_screen_warn_line(int i, char *line, size_t n);
