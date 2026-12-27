/**
 * @file
 * @brief The ways into SETUP and back: what a screen that opens one of
 *        SETUP's lists, or that a row of one opens, needs of it.  The rest of
 *        SETUP is settings_screen.h.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_SETTINGS_NAV_H
#define RCBENCH_SETTINGS_NAV_H

#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SETTINGS_NAV_H */
