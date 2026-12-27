/**
 * @file
 * @brief The press of a screen: one contact on one control, from its DOWN to
 *        its UP, and what a second finger, a slide and a lost event do to it.
 *
 * A screen has one ui_press_t.  Its event() asks which control lies under
 * the point and hands the answer over:
 *
 * @code
 * if (evt->type == TOUCH_EVENT_DOWN) {
 *     if (!ui_press_down(&v.press, evt, hit_at(x, y))) {
 *         return;                      // another finger has the press
 *     }
 *     if (v.press.hit == HIT_HOLD) {
 *         ui_hold_begin(&v.hold, TX_HOLD_HINT_SBK_LOAD);
 *     }
 *     repaint();
 *     return;
 * }
 * if (!ui_press_mine(&v.press, evt)) {
 *     return;
 * }
 * @endcode
 *
 * The screen's leave() drops the press (tools/check_screens.py holds it): a
 * finger held over a change of screen lifts on the next one, and the press
 * would wait for it.
 *
 * The first contact on a control has the press until it lifts: a second one
 * neither takes it over nor ends it.  A control that stops what the bench
 * drives is none of this press: the screen acts on its DOWN before it asks
 * here, whatever else is held.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_UI_PRESS_H
#define RCBENCH_UI_PRESS_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"
#include "ui_text.h"      /* before ui_theme.h: both name UI_TEXT */
#include "ui_widgets.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief No control: a hit test's answer beside every control. */
#define UI_PRESS_NONE (-1)

/** @brief One press.  ui_press_drop() makes the idle one: a screen's reset
 *         calls it after its memset(). */
typedef struct {
    int     hit;   /**< the control pressed, the screen's own number from 0
                        up; UI_PRESS_NONE for none                        */
    uint8_t id;    /**< the contact; the last one's after the press       */
    bool    down;  /**< a contact has the press                           */
} ui_press_t;

/**
 * @brief The press ends without acting, or there is none yet.
 * @param p The press.
 */
void ui_press_drop(ui_press_t *p);

/**
 * @brief A DOWN: a free press takes the contact and the control.
 * @param p   The press.
 * @param evt The DOWN.
 * @param hit The control under it, UI_PRESS_NONE for none: the press stays
 *            free then.
 * @return false while another contact has the press: nothing changed.
 */
bool ui_press_down(ui_press_t *p, const touch_event_t *evt, int hit);

/**
 * @brief Whether another contact has the press, asked at a DOWN of a screen
 *        without a hold on it.  A DOWN of the contact that has it says that
 *        its release was lost: the press is dropped and free.
 * @param p The press.
 * @param evt The DOWN.
 * @return true while another contact has it.
 */
bool ui_press_taken(ui_press_t *p, const touch_event_t *evt);

/**
 * @brief Whether an event is of the contact that has the press.
 * @param p   The press.
 * @param evt The event, a MOVE or an UP.
 * @return false for a second finger's, and with no press.
 */
bool ui_press_mine(const ui_press_t *p, const touch_event_t *evt);

/**
 * @brief Whether a control is pressed, as its button is drawn.
 * @param p   The press.
 * @param hit The control.
 * @return true while a contact has it.
 */
bool ui_press_on(const ui_press_t *p, int hit);

/**
 * @brief A MOVE of a held control's press: sliding off it abandons the hold
 *        and drops the press.  A hold that has completed keeps its press to
 *        the release (ui_hold_leave()).
 * @param p   The press, on the control of @p h.
 * @param h   The hold.
 * @param evt The MOVE.
 * @param r   The control.
 * @return true when it was dropped.
 */
bool ui_press_slid(ui_press_t *p, ui_hold_t *h, const touch_event_t *evt,
                   gfx_rect_t r);

/**
 * @brief The UP: the press ends.  The screen acts on a tap itself: the UP is
 *        one (touch_event_is_tap_up()) and lies on the same control.
 * @param p The press.
 * @return The control it was on.
 */
int ui_press_up(ui_press_t *p);

/**
 * @brief Touch events were lost, or the control went away under the finger:
 *        the press goes, and with it a hold it runs (ui_hold_left()).
 * @param p        The press.
 * @param h        The hold; NULL for a screen without one.
 * @param hold_hit Its control.
 */
void ui_press_lost(ui_press_t *p, ui_hold_t *h, int hold_hit);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UI_PRESS_H */
