/**
 * @file
 * @brief Settings: a hub of tiles, one per category and one per screen SETUP
 * opens, and a category's entries in a list across the screen.  The rows
 * are rendered from the schema in shared/settings, so adding a setting is a
 * table row and not a screen change; adding a tile is a row of the screen's
 * tile table.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "settings.h"
#include "ui_keypad.h"
#include "ui_screen.h"
#include "ui_focus.h"
#include "ui_textkey.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Push the display-related settings -- language, theme, brightness and
 *        contrast -- into the interface and repaint every screen.  Call at
 *        startup, and whenever an application setting changes.
 */
void settings_apply_ui(void);

/**
 * @brief Every screen's state that follows the settings, after a change no
 *        single screen made (a list's DISCARD or RESET): the display
 *        settings (settings_apply_ui()) and SUPPLY's limits, which the
 *        control task's levels are published from.
 */
void settings_apply_all(void);

/**
 * @brief Gives the screen's table.
 *
 * @return the table
 */
const ui_screen_t *settings_screen(void);
/** @brief Marks the whole screen to be drawn again. */
void settings_screen_invalidate(void);

/**
 * @brief A live row's value may read differently (ui_setlist_custom_t's
 *        live): on the next frame of each framebuffer SETUP repaints the
 *        value box of each live row in view whose text changed, and
 *        nothing else.
 */
void settings_screen_live(void);

/**
 * @brief Sets the SENSORS rows whose value the IOmcu does not hold.
 *
 * Such a row is drawn marked -- its edge and its value in the warning colour,
 * and "Not taken by the IOmcu" in place of its help line -- until a call names
 * it no longer.  Sensor SDA and Sensor SCL are one mark: the pins are one
 * frame.
 *
 * @param sense_rows sense_link_unheld()'s SENSE_LINK_ROW_*.
 * @param tone_rows  tone_link_unheld()'s TONE_LINK_ROWS_*.
 */
void settings_screen_set_unheld(uint16_t sense_rows, uint8_t tone_rows);

/**
 * @brief Sets whether Bluetooth is off for this start because the C6 link
 *        failed at the start before (c6_link_bt_off() on the panel); a
 *        change repaints SETUP.
 * @param off true in the restart that failure owed
 */
void settings_screen_set_bt_off(bool off);

/**
 * @brief The state word of a Bluetooth device row whose radio reads C6
 *        FAILED: BLUETOOTH OFF: C6 FAILED while settings_screen_set_bt_off()
 *        holds, else C6 FAILED: RESTART.
 * @return the text, at most 25 cells
 */
const char *settings_screen_c6_failed(void);

/**
 * @brief Whether the row of @p id is marked by settings_screen_set_unheld().
 * @param id The setting.
 * @return true while it is.
 */
bool settings_screen_unheld(setting_id_t id);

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
 * @brief The open list's pane, in the screen's own coordinates (the body
 *        under the band): the rows show inside it and nowhere else.
 * @return The pane.
 */
gfx_rect_t settings_screen_list_rect(void);

/**
 * @brief Where list row @p row lies at the list's present scroll, in the
 *        screen's own coordinates; partly or wholly outside the pane for a
 *        row scrolled out of it.
 * @param row The row, from 0.
 * @return The row's rectangle.
 */
gfx_rect_t settings_screen_row_rect(int row);

/**
 * @brief Where entry @p entry of SENSORS' left list lies, in the screen's own
 *        coordinates.
 * @param entry The entry, sensors_pane.h's.
 * @return The entry's rectangle.
 */
gfx_rect_t settings_screen_entry_rect(int entry);

/**
 * @brief The parts of list row @p row a tap acts on, in the screen's own
 *        coordinates at the list's present scroll: the "-" key, the value
 *        between the keys and the "+" key, each over the row's height, or
 *        a hold row's button.
 */
typedef enum {
    SETTINGS_ROW_MINUS = 0,   /**< the "-" or "<" key                  */
    SETTINGS_ROW_VALUE,       /**< the value: a tap opens the keypad    */
    SETTINGS_ROW_PLUS,        /**< the "+" or ">" key                  */
    SETTINGS_ROW_HOLD,        /**< a hold row's button                 */
} settings_row_part_t;

/**
 * @brief Where @p part of list row @p row lies; settings_row_part_t says
 *        which part.  Whether the row has keys or a keypad is the row's
 *        own: the rectangle is where they are when it does.
 * @param row  The row, from 0.
 * @param part The part.
 * @return The part's rectangle.
 */
gfx_rect_t settings_screen_row_part(int row, settings_row_part_t part);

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
 * @brief The rows of @p cat's list: its settings, its headings and its
 *  strings.
 *
 * @param cat the category
 * @return the rows
 */
int settings_screen_rows(setting_cat_t cat);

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
 * @brief A node's own name typed over the list (ui_setlist_type_name()):
 *        a row of WIRELESS' node entries opens it; OK hands the name to
 *        @p done.
 * @param title The keyboard's title.
 * @param text  What it starts with.
 * @param done  Takes the name typed; "" clears it.
 */
void settings_screen_type_name(const char *title, const char *text,
                               void (*done)(const char *name));

/**
 * @brief The setting the open keypad types.
 * @return Its setting_id_t, or -1 while the keypad is closed.
 */
int settings_screen_keypad_setting(void);

/**
 * @brief The category whose list is open, or -1 while the hub's tiles show.
 *
 * @return the category
 */
int settings_screen_category(void);

/** @brief The hub's slots: a grid of three by three tiles, one page. */
#define SETTINGS_HUB_SLOTS 9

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
 * @brief The list of @p cat, as a control on another screen opens it: called
 *        after the router's entry, which shows the tiles.  The home tag then
 *        leaves for the opener (ui_router_parent()) through the leave warning,
 *        with no tiles in between.
 * @param cat   The category.
 * @param entry SENSORS' left list's entry to show; ignored for any other
 *              category.
 */
void settings_screen_open_on(setting_cat_t cat, int entry);

/**
 * @brief SETUP's next entry keeps its list as it was left: the category,
 *        the entry and the scroll, with nothing over it.  SEARCH
 *        (wl_search.h) calls it on its way back to SETUP > WIRELESS.
 */
void settings_screen_resume(void);

/**
 * @brief Whether a tile of the hub opens screen @p id.  The home tag of such a
 * screen leads back to SETUP rather than to the menu.
 *
 * @param id the screen
 * @return true when a tile of the hub opens screen @p id
 */
bool settings_screen_opens(ui_screen_id_t id);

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
 * @brief The most lines the warning about unsaved settings lists; with more
 *        changes the last line counts the rest.
 */
#define SETTINGS_WARN_LINES 10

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

/**
 * @brief The Dial's items on SETUP (ui_focus.h): the hub's tiles and SAVE
 *        while it is offered; a split pane's entries, then the list's rows
 *        and strip (ui_focus_add_setlist()), starting on the selected entry.
 * @param out Receives them.
 * @return false while the keyboard is open.
 */
bool settings_screen_focus(ui_focus_list_t *out);

#ifdef __cplusplus
}
#endif
