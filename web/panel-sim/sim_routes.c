/**
 * @file
 * @brief The browser simulator's addresses: one stable name for each screen
 *        a person reaches by taps, such as "servo/live", for the page's
 *        address after the "#".
 *
 * A name leads to its screen the way the panel's own routes do
 * (ui_router_goto()); a list of SETUP opens with a tap on its tile.  The
 * screens the panel opens only for its own reasons (the bus fault, the
 * updates' progress, the questions at start) have no name.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_routes.h"

#include <string.h>

#include "settings.h"
#include "ui_layout.h"
#include "../../shared/ui/setup/settings_screen_test.h"
#include "settings_screen.h"
#include "ui_text.h"

/** @brief A list of SETUP's hub: none. */
#define NO_CAT (-1)

/** @brief Levels of SETUP over its tiles at most: a list, its keypad or
 *         keyboard, the warning before it is left. */
#define SETUP_LEVELS 3

/** @brief One address. */
typedef struct {
    const char    *name;  /**< after the "#" */
    ui_screen_id_t id;    /**< the screen */
    int            cat;   /**< SETUP's list it opens, or NO_CAT */
} route_t;

/** @brief The addresses, in the menu's order. */
static const route_t k_routes[] = {
    { "menu",              SCREEN_OVERVIEW,     NO_CAT },
    { "motor",             SCREEN_MOTOR,        NO_CAT },
    { "servo",             SCREEN_SERVO,        NO_CAT },
    { "servo/plane",       SCREEN_PLANE,        NO_CAT },
    { "servo/live",        SCREEN_SERVO_LIVE,   NO_CAT },
    { "servo/sweep",       SCREEN_SERVO_SWEEP,  NO_CAT },
    { "servo/test",        SCREEN_SERVO_TEST,   NO_CAT },
    { "servo/limit-run",   SCREEN_SERVO_LIMRUN, NO_CAT },
    { "servo/rudder",      SCREEN_SERVO_RUDDER, NO_CAT },
    { "servo/rudder-auto", SCREEN_SERVO_RAUTO,  NO_CAT },
    { "servo/kst",         SCREEN_SERVO_KST,    NO_CAT },
    { "servo/hitec",       SCREEN_SERVO_HITEC,  NO_CAT },
    { "servo/node",        SCREEN_SERVO_NODE,   NO_CAT },
    { "supply",            SCREEN_SUPPLY,       NO_CAT },
    { "logs",              SCREEN_LOGS,         NO_CAT },
    { "logs/files",        SCREEN_FILES,        NO_CAT },
    { "receiver",          SCREEN_ANALYSER,     NO_CAT },
    { "balance",           SCREEN_BALANCE,      NO_CAT },
    { "setup",             SCREEN_SETUP,        NO_CAT },
    { "setup/panel",       SCREEN_SETUP,        (int)SET_CAT_APP },
    { "setup/sensors",     SCREEN_SETUP,        (int)SET_CAT_SENSORS },
    { "setup/outputs",     SCREEN_OUTPUTS,      NO_CAT },
    { "setup/sd-card",     SCREEN_SETUP,        (int)SET_CAT_CARD },
    { "setup/wifi",        SCREEN_WIFI,         NO_CAT },
    { "setup/wireless",    SCREEN_SETUP,        (int)SET_CAT_WIRELESS },
    { "setup/updates",     SCREEN_UPDATES,      NO_CAT },
    { "setup/iomcu",       SCREEN_IOMCU,        NO_CAT },
    { "setup/layout",      SCREEN_LAYOUT,       NO_CAT },
    { "setup/about",       SCREEN_ABOUT,        NO_CAT },
};

/** @brief How many addresses there are. */
#define ROUTES ((int)(sizeof(k_routes) / sizeof(k_routes[0])))

int sim_route_count(void)
{
    return ROUTES;
}

const char *sim_route_name(int i)
{
    return (i >= 0 && i < ROUTES) ? k_routes[i].name : "";
}

const char *sim_route_title(int i)
{
    if (i < 0 || i >= ROUTES) {
        return "";
    }
    /* A list of SETUP is named as its tile names it. */
    if (k_routes[i].cat != NO_CAT) {
        return ui_setting_category((setting_cat_t)k_routes[i].cat);
    }
    return ui_router_title(k_routes[i].id);
}

/**
 * @brief A tap at the center of SETUP's tile for @p cat, as a finger makes
 *        it (render_screen.c's setup_tile()).
 * @param cat the category
 */
static void tap_cat(int cat)
{
    gfx_rect_t r = gfx_rect_make(0, 0, 0, 0);
    if (!settings_hub_slot(settings_hub_cat_tile((setting_cat_t)cat), &r)) {
        return;
    }
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 4u,
                                   .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y + r.h / 2),
                                   .strength = 40u } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

bool sim_route_go(const char *name)
{
    for (int i = 0; i < ROUTES; ++i) {
        if (strcmp(k_routes[i].name, name) != 0) {
            continue;
        }
        const route_t *r = &k_routes[i];
        if (r->cat == NO_CAT && ui_router_current() == r->id
            && (r->id != SCREEN_SETUP || settings_screen_category() < 0)) {
            return true;
        }
        if (ui_router_current() != r->id) {
            ui_router_goto(r->id);
        }
        /* SETUP can stand on another list: left there, or taken up again
         * by a screen that one of its lists opened.  The home tag climbs
         * one level. */
        for (int up = 0; up < SETUP_LEVELS && r->id == SCREEN_SETUP
                         && ui_router_current() == SCREEN_SETUP
                         && settings_screen_category() >= 0
                         && settings_screen_category() != r->cat; ++up) {
            (void)ui_router_home();
        }
        if (r->cat != NO_CAT && settings_screen_category() != r->cat) {
            tap_cat(r->cat);
        }
        return true;
    }
    return false;
}

const char *sim_route_now(void)
{
    const ui_screen_id_t id = ui_router_current();
    const int cat = (id == SCREEN_SETUP) ? settings_screen_category() : NO_CAT;
    for (int i = 0; i < ROUTES; ++i) {
        if (k_routes[i].id == id && k_routes[i].cat == cat) {
            return k_routes[i].name;
        }
    }
    /* A list of SETUP without a name of its own: SETUP's. */
    return (id == SCREEN_SETUP) ? "setup" : "";
}
