/**
 * @file
 * @brief SETUP's list rows: a category's settings in schema order and the
 * category's strings after its settings; SD CARD's last three rows are SAVE
 * SETTINGS, LOAD SETTINGS (sbk_screen.h) and FORMAT CARD (fmt_screen.h), PANEL's last ones About rcbench
 * (about_screen.h) and the settings under ADVANCED.
 * SENSORS and WIRELESS list the rows of the left list's selected entry and
 * nothing else (sensors_pane.h, wireless_pane.h); a WIRELESS row may be a
 * custom one.
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_rows_int.h"

#include "about_screen.h"
#include "bus_sensor_pane.h"
#include "fmt_screen.h"
#include "sbk_screen.h"
#include "scanner_pane.h"
#include "sensors_i228.h"
#include "sensors_pane.h"
#include "settings_screen.h"
#include "settings_screen_test.h"
#include "settings_sensors.h"
#include "wireless_pane.h"

/** @brief The settings a category holds, at most: SENSORS' 66, the 40 of
 *         the INA3221 parts and 26 others (test_imu_pane holds it). */
#define MAX_ROWS 66

/** @brief The most rows a list has: its settings, its strings and SD
 *         CARD's rows of the settings backup and the format, SCANNER's or
 *         BUS SENSOR's (the more), and PANEL's About rcbench and heading. */
#define MAX_ENTRIES (MAX_ROWS + SETTING_TEXT_COUNT + SBK_SETUP_ROWS \
                     + 1 + BUS_SENSOR_ROWS_MAX + 2)
_Static_assert(BUS_SENSOR_ROWS_MAX >= SCANNER_ROWS_MAX,
               "the larger of the two entries' rows");

/** @brief PANEL's settings few benches change, under ADVANCED at the end of
 *         its list, in schema order. */
static const setting_id_t k_panel_rare[] = { SET_CONTRAST, SET_PLOT_PAN,
                                             SET_KB_SEE, SET_DEMO_MODE };

const ui_setlist_custom_t settings_head_advanced = {
    .label = TX_SET_HD_ADVANCED, .help = TX_COUNT, .heading = true,
};

/** @brief A list being filled: where the rows go, their room, their count. */
typedef struct {
    settings_row_t *out;   /**< the rows, NULL to count only */
    int             max;   /**< the rows @p out has room for */
    int             n;     /**< the rows so far, past max too */
} rows_t;

/**
 * @brief Append a row.
 * @param l The list.
 * @param r The row.
 */
static void put(rows_t *l, settings_row_t r)
{
    if (l->out != NULL && l->n < l->max) {
        l->out[l->n] = r;
    }
    ++l->n;
}

/**
 * @brief Append a setting's row.
 * @param l  The list.
 * @param id The setting.
 */
static void put_id(rows_t *l, setting_id_t id)
{
    put(l, (settings_row_t){ id, -1, NULL });
}

/**
 * @brief Append a custom row or a heading.
 * @param l The list.
 * @param c The row.
 */
static void put_custom(rows_t *l, const ui_setlist_custom_t *c)
{
    put(l, (settings_row_t){ (setting_id_t)0, -1, c });
}

/**
 * @brief Whether @p id stands under PANEL's ADVANCED.
 * @param id The setting.
 * @return true for one of k_panel_rare.
 */
static bool panel_rare(setting_id_t id)
{
    for (size_t i = 0; i < sizeof(k_panel_rare) / sizeof(k_panel_rare[0]);
         ++i) {
        if (k_panel_rare[i] == id) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The list of @p cat in row order, its strings after its settings.
 * @param cat the category
 * @param out receives the rows; NULL to count only
 * @param max the rows @p out has room for
 * @return the number of rows, counted past @p max
 */
static int entries(setting_cat_t cat, settings_row_t *out, int max)
{
    rows_t l = { out, max, 0 };
    if (cat == SET_CAT_WIRELESS) {
        wl_row_t wl[WL_ENTRY_ROWS_MAX];
        const int n = wireless_pane_rows(wireless_pane_selected(), wl,
                                         WL_ENTRY_ROWS_MAX);
        for (int i = 0; i < n && i < WL_ENTRY_ROWS_MAX; ++i) {
            put(&l, (settings_row_t){ wl[i].id, -1, wl[i].custom });
        }
        return l.n;
    }
    setting_id_t ids[MAX_ROWS];
    const int n = (cat == SET_CAT_SENSORS)
                      ? sensors_pane_rows(sensors_pane_selected(), ids, MAX_ROWS)
                      : settings_in_category(cat, ids, MAX_ROWS);
    for (int i = 0; i < n && i < MAX_ROWS; ++i) {
        if (cat != SET_CAT_APP || !panel_rare(ids[i])) {
            put_id(&l, ids[i]);
        }
        /* SENSORS > INA228: the board under the enable row, while on. */
        if (cat == SET_CAT_SENSORS && ids[i] == SET_INA228_EN && n > 1) {
            put_custom(&l, &sensors_i228_board_row);
        }
    }
    /* SENSORS > SCANNER: its rows after its two settings. */
    if (cat == SET_CAT_SENSORS
        && sensors_pane_selected() == SENS_ENTRY_SCANNER) {
        const ui_setlist_custom_t *sc[SCANNER_ROWS_MAX];
        const int ns = scanner_pane_rows(sc, SCANNER_ROWS_MAX);
        for (int i = 0; i < ns && i < SCANNER_ROWS_MAX; ++i) {
            put_custom(&l, sc[i]);
        }
    }
    /* SENSORS > BUS SENSOR: its rows after its enable row. */
    if (cat == SET_CAT_SENSORS
        && sensors_pane_selected() == SENS_ENTRY_BUSTEL) {
        const ui_setlist_custom_t *bs[BUS_SENSOR_ROWS_MAX];
        const int nb = bus_sensor_pane_rows(bs, BUS_SENSOR_ROWS_MAX);
        for (int i = 0; i < nb && i < BUS_SENSOR_ROWS_MAX; ++i) {
            put_custom(&l, bs[i]);
        }
    }
    setting_text_id_t texts[SETTING_TEXT_COUNT];
    const int nt = settings_texts_in_category(cat, texts, SETTING_TEXT_COUNT);
    for (int i = 0; i < nt && i < SETTING_TEXT_COUNT; ++i) {
        put(&l, (settings_row_t){ (setting_id_t)0, (int8_t)texts[i], NULL });
    }
    /* SD CARD ends on SAVE SETTINGS, LOAD SETTINGS and FORMAT CARD. */
    for (int i = 0; cat == SET_CAT_CARD && i < SBK_SETUP_ROWS; ++i) {
        put_custom(&l, sbk_setup_row(i));
    }
    if (cat == SET_CAT_CARD) {
        put_custom(&l, fmt_setup_row());
    }
    /* PANEL: About rcbench, then ADVANCED and its rows. */
    if (cat == SET_CAT_APP) {
        put_custom(&l, about_setup_row());
        put_custom(&l, &settings_head_advanced);
        for (size_t i = 0;
             i < sizeof(k_panel_rare) / sizeof(k_panel_rare[0]); ++i) {
            put_id(&l, k_panel_rare[i]);
        }
    }
    return l.n;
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

_Static_assert(MAX_ROWS == SET_INA_PARTS + SET_INA_CHANNELS * SET_INA_CH_ROWS + 26,
               "SENSORS' rows fit a list");
