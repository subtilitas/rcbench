/**
 * @file
 * @brief The router's own parts in files of their own (ui_router.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "gfx.h"
#include "ui_screen.h"

/**
 * @brief Draw the alert band across the bottom of the panel
 *        (ui_router_alert.c).
 * @param c        The canvas, the panel's.
 * @param text     The alert, on one row centered or on two from the top.
 * @param closable A tap closes it: the "x" at its right end shows.
 */
void ui_router_alert_draw(gfx_canvas_t *c, const char *text, bool closable);

/** @brief What the band's passing text is. */
typedef enum {
    UI_ALERT_FAULT = 0,     /**< an alert, ui_router_set_alert(): red       */
    UI_ALERT_NOTICE,        /**< a notice, ui_router_set_notice(): amber    */
    UI_ALERT_SUCCESS,       /**< a success, ui_router_set_success(): green  */
    UI_ALERT_SUCCESS_LONG   /**< the same for UI_ALERT_SHOW_S,
                                 ui_router_set_success_long()               */
} ui_alert_kind_t;

/**
 * @brief Keep @p text as the one notice or success that waits
 *        (ui_router_alert.c): a later one takes its place and starts its
 *        own UI_NOTICE_WAIT_S.  A success does not take the place of a
 *        notice, nor a short one that of a long one; it is dropped.
 * @param text    The text, not NULL.
 * @param kind    What it is; not UI_ALERT_FAULT.
 * @param shown_s How long it has shown already, s: a long success a notice
 *                covers goes on where it was.
 */
void ui_router_wait_set(const char *text, ui_alert_kind_t kind,
                        float shown_s);

/** @brief Drop what waits: the router starts. */
void ui_router_wait_clear(void);

/** @brief Drop what waits but a long success: a STOP, a switch to SAFE, a
 *         fault bit or a change of screen. */
void ui_router_wait_drop(void);

/**
 * @brief Drop a waiting success: a newer alert or notice was set, and green
 *        after it would read as its answer.
 * @param long_too A long one goes as well: the newer one is an alert.
 */
void ui_router_wait_drop_success(bool long_too);

/**
 * @brief Hand over the waiting text to show it; none waits after.
 * @param kind    Receives what it is; unchanged when none waits.
 * @param shown_s Receives how long it has shown already, s; the same.
 * @return The text, valid until the next ui_router_wait_set(), or NULL
 *         when none waits.
 */
const char *ui_router_wait_take(ui_alert_kind_t *kind, float *shown_s);

/**
 * @brief Run the waiting text's time: after UI_NOTICE_WAIT_S it is
 *        dropped.  The frame it arrives in does not count, as for an
 *        alert, so a text queued in an alert's first frame outlasts
 *        that alert's UI_ALERT_SHOW_S.
 * @param dt_s Seconds since the last tick.
 */
void ui_router_wait_tick(float dt_s);

/** @brief No wait and no guard: the router starts (ui_router_self.c). */
void ui_router_self_reset(void);

/**
 * @brief A frame on (ui_router_self.c): the guard, and the wait of
 *        ui_router_goto_after(), over when no frame asked.
 * @param dt_s Seconds since the last tick.
 */
void ui_router_self_tick(float dt_s);

/** @brief The guard ends: another screen comes on top. */
void ui_router_guard_end(void);

/**
 * @brief Whether the screen on top takes no press yet (ui_router_guard()).
 * @return true meanwhile
 */
bool ui_router_guarded(void);

/**
 * @brief Whether a contact is down on the band's STOP (ui_router.c).
 * @return true from the press to its release
 */
bool ui_router_stop_down(void);

/**
 * @brief Whether @p opener opens screen @p id through one of its controls,
 *        so the home tag of @p id returns to it (ui_router_screens.c).
 * @param opener The screen that may open it.
 * @param id     The screen opened.
 * @return True when a row of the openers names both.
 */
bool ui_router_opens(ui_screen_id_t opener, ui_screen_id_t id);

/**
 * @brief The table of screen @p id (ui_router_screens.c).
 * @param id The screen; one out of range gives the overview's.
 * @return Its table.
 */
const ui_screen_t *ui_router_screen(ui_screen_id_t id);

/** @brief Every screen's cached chrome repainted into every framebuffer
 *         on its next frame (ui_router_screens.c). */
void ui_router_screens_invalidate(void);
