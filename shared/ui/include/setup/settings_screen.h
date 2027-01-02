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
#include "settings_nav.h"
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

struct ui_setlist_custom;

/** @brief The heading ADVANCED (ui_setlist.h): the rows few benches change
 *         stand under it at the end of PANEL's, the IMU's and the angle
 *         node's list. */
extern const struct ui_setlist_custom settings_head_advanced;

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
 * @brief The open list's pane, in the screen's own coordinates (the body
 *        under the band): the rows show inside it and nowhere else.
 * @return The pane.
 */
gfx_rect_t settings_screen_list_rect(void);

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
 * @brief The rows of @p cat's list: its settings, its headings and its
 *  strings.
 *
 * @param cat the category
 * @return the rows
 */
int settings_screen_rows(setting_cat_t cat);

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
 * @brief A number that is no setting typed over the list
 *        (ui_setlist_type_number()): a row of WIRELESS' node entries opens
 *        it; OK hands the value to @p done.
 * @param title    The keypad's title.
 * @param value    The value as it is, shown faint.
 * @param min      The range's lower end.
 * @param max      Its upper end.
 * @param decimals The digits it takes after the point, 0 to 3.
 * @param done     Takes the value typed.
 */
void settings_screen_type_number(const char *title, float value, float min,
                                 float max, int decimals,
                                 void (*done)(float v));

/**
 * @brief The category whose list is open, or -1 while the hub's tiles show.
 *
 * @return the category
 */
int settings_screen_category(void);

/** @brief The hub's slots: a grid of three by three tiles, one page. */
#define SETTINGS_HUB_SLOTS 9

/**
 * @brief The most lines the warning about unsaved settings lists; with more
 *        changes the last line counts the rest.
 */
#define SETTINGS_WARN_LINES 10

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
