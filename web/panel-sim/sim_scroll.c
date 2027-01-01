/**
 * @file
 * @brief The browser simulator's wheel (sim_scroll.h): the guide, the
 *        settings lists and ABOUT.  sim_scroll_logs.c and sim_scroll_files.c
 *        hold the two screens with lists of their own.
 *
 * A list is the one a finger scrolls by a drag.  A list that turns by keys
 * alone takes no wheel.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_scroll.h"

#include <stddef.h>
#include <string.h>

#include "../../shared/ui/frame/ui_help_test.h"
#include "../../shared/ui/frame/ui_router_int.h"
#include "../../shared/ui/frame/ui_screen_test.h"
#include "../../shared/ui/motor/motor_screen_test.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/setup/about_screen_test.h"
#include "esc_stick_panel.h"
#include "supply_screen.h"
#include "touch_types.h"
#include "ui_focus.h"
#include "ui_help.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_setlist.h"
#include "ui_shot.h"
#include "upd_screen.h"

/** @brief The longest step one call takes, px. */
#define STEP_MAX_PX 100000.0

/** @brief The guide's step for a page, px: less than a notch of a wheel. */
#define GUIDE_PX 50

/** @brief The guide turns one page in this time, ms: a swipe on a trackpad
 *         sends steps for longer than its fingers move. */
#define GUIDE_MS 300u

/** @brief ABOUT's row pitch, px. */
#define ABOUT_PX 24

/** @brief ABOUT, for sim_scroll_units(): the screen has one list. */
static const char k_about_id = 0;

/** @brief What the last step was on. */
static const void *s_list;
/** @brief What it left over, px. */
static double s_rest;
/** @brief The clock when the guide last turned a page, ms. */
static uint32_t s_page_ms;

int sim_scroll_units(const void *list, double px, int unit)
{
    if (list != s_list || (px < 0.0) != (s_rest < 0.0)) {
        s_list = list;
        s_rest = 0.0;
    }
    s_rest += px;
    const int n = (int)(s_rest / (double)unit);
    s_rest -= (double)n * (double)unit;
    return n;
}

bool sim_scroll_rows(int *first, int total, int shown, double px, int pitch)
{
    const int last = total - shown;
    if (last <= 0) {
        return false;
    }
    const int to = *first + sim_scroll_units(first, px, pitch);
    *first = (to < 0) ? 0 : (to > last) ? last : to;
    return true;
}

/**
 * @brief The open guide a page on or back: a tap on its NEXT or PREV, which
 *        do nothing else.
 * @param px     the step
 * @param now_ms the clock
 * @return true when it has more than one page
 */
static bool turn_guide(double px, uint32_t now_ms)
{
    ui_help_page_t page;
    memset(&page, 0, sizeof(page));
    const int count = ui_help_count(ui_router_screen(ui_router_current()),
                                    ui_router_status()->armed);
    if (count <= 1 || !ui_router_guide_now(&page)) {
        return false;
    }
    if ((uint32_t)(now_ms - s_page_ms) < GUIDE_MS) {
        return true;
    }
    const int n = sim_scroll_units(&s_page_ms, px, GUIDE_PX);
    if (n == 0) {
        return true;
    }
    s_rest = 0.0;
    s_page_ms = now_ms;
    const gfx_rect_t key = ui_help_button_rect(
        page.side, (n > 0) ? UI_HELP_HIT_NEXT : UI_HELP_HIT_PREV);
    touch_event_t evt;
    memset(&evt, 0, sizeof(evt));
    evt.type = TOUCH_EVENT_DOWN;
    evt.point.id = UI_FOCUS_TOUCH_ID;
    evt.point.x = (int16_t)(key.x + key.w / 2);
    evt.point.y = (int16_t)(key.y + key.h / 2);
    ui_router_event(&evt);
    evt.type = TOUCH_EVENT_UP;
    ui_router_event(&evt);
    return true;
}

/**
 * @brief SETUP's list, as the focus layer names it.
 * @return it; NULL on the tiles
 */
static const ui_setlist_t *setup_list(void)
{
    static ui_focus_list_t list;
    memset(&list, 0, sizeof(list));
    return ui_focus_collect(SCREEN_SETUP, &list) ? list.sl : NULL;
}

/**
 * @brief The settings list of the screen on top.
 * @param on the screen
 * @return it, open or not; NULL for a screen without one
 */
static const ui_setlist_t *list_of(ui_screen_id_t on)
{
    switch (on) {
    case SCREEN_SETUP:
        return setup_list();
    case SCREEN_SUPPLY:
        return supply_settings_list();
    case SCREEN_UPDATES:
        return upd_screen_settings_list();
    case SCREEN_MOTOR:
        return esc_stick_settings_shown() ? esc_stick_settings_list()
                                          : motor_settings_list();
    case SCREEN_SERVO:
    case SCREEN_SERVO_LIVE:
    case SCREEN_SERVO_SWEEP:
    case SCREEN_SERVO_TEST:
    case SCREEN_SERVO_LIMRUN:
    case SCREEN_SERVO_RUDDER:
    case SCREEN_SERVO_RAUTO:
    case SCREEN_SERVO_KST:
    case SCREEN_SERVO_HITEC:
        /* A panel of SERVO can stand over its list. */
        return ui_router_screen(on)->covered() ? NULL : servo_screen_list();
    default:
        return NULL;
    }
}

/**
 * @brief A settings list that shows with nothing over it, by @p px.
 * @param shown the list, or NULL
 * @param px    the step
 * @return true when it is longer than its pane
 */
static bool move_list(const ui_setlist_t *shown, double px)
{
    if (shown == NULL || !shown->open || ui_setlist_covered(shown)) {
        return false;
    }
    /* The screens hand their list out to be read; each is a variable. */
    ui_setlist_t *sl = (ui_setlist_t *)(uintptr_t)shown;
    ui_setlist_clamp(sl);
    if (sl->scroll_max <= 0) {
        return false;
    }
    const int was = sl->scroll;
    sl->scroll += sim_scroll_units(sl, px, 1);
    ui_setlist_clamp(sl);
    if (sl->scroll != was && sl->host->invalidate != NULL) {
        sl->host->invalidate();
    }
    return true;
}

/**
 * @brief ABOUT's rows.
 * @param px the step
 * @return true when they are more than the screen shows
 */
static bool move_about(double px)
{
    if (about_screen_top() == 0 && about_screen_at_end()) {
        return false;
    }
    about_screen_scroll(sim_scroll_units(&k_about_id, px, ABOUT_PX));
    return true;
}

bool sim_scroll(int x, int y, double px, uint32_t now_ms)
{
    /* Not a number fails both. */
    if (!(px >= -STEP_MAX_PX)) {
        px = (px < 0.0) ? -STEP_MAX_PX : 0.0;
    } else if (px > STEP_MAX_PX) {
        px = STEP_MAX_PX;
    }
    if (ui_router_guide_open()) {
        return turn_guide(px, now_ms);
    }
    if (y < UI_BAND_H || ui_shot_open()) {
        return false;
    }
    const ui_screen_id_t on = ui_router_current();
    switch (on) {
    case SCREEN_LOGS:
        return sim_scroll_logs(x, y - UI_BAND_H, px);
    case SCREEN_FILES:
        return sim_scroll_files(x, px);
    case SCREEN_ABOUT:
        return move_about(px);
    default:
        return move_list(list_of(on), px);
    }
}
