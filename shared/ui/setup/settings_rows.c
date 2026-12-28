/**
 * @file
 * @brief SETUP's list rows: a category's settings in schema order and the
 * category's strings after its settings; SD CARD's last two rows are SAVE
 * SETTINGS and LOAD SETTINGS (sbk_screen.h), PANEL's last row About rcbench
 * (about_screen.h).
 * SENSORS and WIRELESS list the rows of the left list's selected entry and
 * nothing else (sensors_pane.h, wireless_pane.h); a WIRELESS row may be a
 * custom one.
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_rows_int.h"

#include "about_screen.h"
#include "sbk_screen.h"
#include "scanner_pane.h"
#include "sensors_pane.h"
#include "settings_screen.h"
#include "settings_screen_test.h"
#include "settings_sensors.h"
#include "wireless_pane.h"

/** @brief The settings a category holds, at most: SENSORS' 65, the 40 of
 *         the INA3221 parts and 25 others (test_imu_pane holds it). */
#define MAX_ROWS 65

/** @brief The most rows a list has: its settings, its strings and SD
 *         CARD's rows of the settings backup. */
#define MAX_ENTRIES (MAX_ROWS + SETTING_TEXT_COUNT + SBK_SETUP_ROWS \
                     + SCANNER_ROWS_MAX + 1)

/**
 * @brief The list of @p cat in row order, its strings after its settings.
 * @param cat the category
 * @param out receives the rows; NULL to count only
 * @param max the rows @p out has room for
 * @return the number of rows, counted past @p max
 */
static int entries(setting_cat_t cat, settings_row_t *out, int max)
{
    if (cat == SET_CAT_WIRELESS) {
        wl_row_t wl[WL_ENTRY_ROWS_MAX];
        const int n = wireless_pane_rows(wireless_pane_selected(), wl,
                                         WL_ENTRY_ROWS_MAX);
        int rows = 0;
        for (int i = 0; i < n && i < WL_ENTRY_ROWS_MAX; ++i) {
            if (out != NULL && rows < max) {
                out[rows] = (settings_row_t){ wl[i].id, -1, wl[i].custom };
            }
            ++rows;
        }
        return rows;
    }
    setting_id_t ids[MAX_ROWS];
    const int n = (cat == SET_CAT_SENSORS)
                      ? sensors_pane_rows(sensors_pane_selected(), ids, MAX_ROWS)
                      : settings_in_category(cat, ids, MAX_ROWS);
    int rows = 0;
    for (int i = 0; i < n && i < MAX_ROWS; ++i) {
        if (out != NULL && rows < max) {
            out[rows] = (settings_row_t){ ids[i], -1, NULL };
        }
        ++rows;
    }
    /* SENSORS > SCANNER: its rows after its two settings. */
    if (cat == SET_CAT_SENSORS
        && sensors_pane_selected() == SENS_ENTRY_SCANNER) {
        const ui_setlist_custom_t *sc[SCANNER_ROWS_MAX];
        const int ns = scanner_pane_rows(sc, SCANNER_ROWS_MAX);
        for (int i = 0; i < ns && i < SCANNER_ROWS_MAX; ++i) {
            if (out != NULL && rows < max) {
                out[rows] = (settings_row_t){ (setting_id_t)0, -1, sc[i] };
            }
            ++rows;
        }
    }
    setting_text_id_t texts[SETTING_TEXT_COUNT];
    const int nt = settings_texts_in_category(cat, texts, SETTING_TEXT_COUNT);
    for (int i = 0; i < nt && i < SETTING_TEXT_COUNT; ++i) {
        if (out != NULL && rows < max) {
            out[rows] = (settings_row_t){ (setting_id_t)0, (int8_t)texts[i],
                                          NULL };
        }
        ++rows;
    }
    /* SD CARD ends on SAVE SETTINGS and LOAD SETTINGS. */
    for (int i = 0; cat == SET_CAT_CARD && i < SBK_SETUP_ROWS; ++i) {
        if (out != NULL && rows < max) {
            out[rows] = (settings_row_t){ (setting_id_t)0, -1,
                                          sbk_setup_row(i) };
        }
        ++rows;
    }
    /* PANEL ends on About rcbench. */
    if (cat == SET_CAT_APP) {
        if (out != NULL && rows < max) {
            out[rows] = (settings_row_t){ (setting_id_t)0, -1,
                                          about_setup_row() };
        }
        ++rows;
    }
    return rows;
}

int settings_screen_row_of(setting_cat_t cat, int index)
{
    setting_id_t ids[MAX_ROWS];
    const int ni = settings_in_category(cat, ids, MAX_ROWS);
    if (index < 0 || index >= ni || index >= MAX_ROWS) {
        return -1;
    }
    settings_row_t e[MAX_ENTRIES];
    const int n = entries(cat, e, MAX_ENTRIES);
    for (int r = 0; r < n && r < MAX_ENTRIES; ++r) {
        if (e[r].text < 0 && e[r].custom == NULL && e[r].id == ids[index]) {
            return r;
        }
    }
    return -1;                      /* not listed: not the selected entry */
}

int settings_screen_text_row(setting_cat_t cat, setting_text_id_t id)
{
    settings_row_t e[MAX_ENTRIES];
    const int n = entries(cat, e, MAX_ENTRIES);
    for (int r = 0; r < n && r < MAX_ENTRIES; ++r) {
        if (e[r].text >= 0 && e[r].text == (int8_t)id) {
            return r;
        }
    }
    return -1;
}

int settings_screen_rows(setting_cat_t cat)
{
    return entries(cat, NULL, 0);
}

settings_row_t settings_rows_entry(setting_cat_t cat, int index)
{
    settings_row_t e[MAX_ENTRIES];
    const int n = entries(cat, e, MAX_ENTRIES);
    if (index < 0 || index >= n || index >= MAX_ENTRIES) {
        return (settings_row_t){ (setting_id_t)0, -1, NULL };
    }
    return e[index];
}

_Static_assert(MAX_ROWS == SET_INA_PARTS + SET_INA_CHANNELS * SET_INA_CH_ROWS + 25,
               "SENSORS' rows fit a list");
