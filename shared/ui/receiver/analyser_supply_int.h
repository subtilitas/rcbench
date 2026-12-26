/**
 * @file
 * @brief The supplies of the RECEIVER screen: the PROG 5V box (prog5v_box.h)
 *        and the servo supply box, the last row of the left card on both
 *        panes.  Private to analyser_screen.c, which routes the touches, and
 *        analyser_supply.c.
 *
 * On the rbmod carrier the row holds two boxes of 356px: left PROG 5V, which
 * feeds the programming ports on J1 and so the receiver, right the servo
 * supply, the PD mini, which feeds the servo outputs on J2.  On a board whose
 * programming ports have no supply of their own the PD mini feeds both, and
 * the row holds the servo supply box alone, 724px wide.
 *
 *   SERVO SUPPLY J2: OFF                 [ 6.00V ON  ]
 *   SET 6.00V  LIMIT 2.00A
 *
 * - The button: a 2s hold (UI_HOLD_S) that asks the PD mini's output on at
 *   SUPPLY's set points, which the box names; while the output is on or an
 *   ON is on its way, OFF, which acts on the press of any contact.
 * - The second line: the set points while it is off, the measured volts,
 *   amps and watts while it is on.
 * - With no PD mini answering there is no button, and the line says why.
 * - The output is the screen's (SUPPLY_BY_RECEIVER): leaving RECEIVER
 *   switches off what RECEIVER switched on (supply_screen_left()).
 * - DISARM pressed on RECEIVER switches both off, whoever switched them on
 *   (analyser_supply_all_off()).
 * - While the pass-through is on with a mapped output and the output is off,
 *   the first line says in amber to switch it on or to use a BEC (battery
 *   eliminator circuit), and with no PD mini that the servos need their own.
 *   Nothing is refused for it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "analyser_raw_int.h"
#include "gfx.h"
#include "touch_types.h"

/** @brief The row's left edge and width, px: 8px inside the left card. */
#define ANS_ROW_X (UI_MARGIN + 8)
#define ANS_ROW_W (ANL_LCARD_W - 16)    /**< The row's width: 724px. */
#define ANS_GAP   12                    /**< Between the two boxes, px. */
/** @brief A box of the two: 356px, the PROG 5V box's least width. */
#define ANS_BOX_W ((ANS_ROW_W - ANS_GAP) / 2)

/** @brief The boxes laid out, nothing pressed. */
void analyser_supply_reset(void);

/** @brief RECEIVER is shown: an OFF owed for leaving it is dropped, and the
 *         row as it is now asks for no repaint. */
void analyser_supply_enter(void);

/**
 * @brief RECEIVER is left: the presses drop, and the PROG 5V and the PD
 *        mini's output go off where this screen switched them on.
 */
void analyser_supply_leave(void);

/** @brief Touch events were lost: the presses drop, and a PROG 5V ON that
 *         nobody has collected is withdrawn, as SUPPLY withdraws the PD
 *         mini's (the router cancels every screen). */
void analyser_supply_cancel(void);

/**
 * @brief Time passed: the two holds, and the readings.
 * @param dt_s   The frame's time, s.
 * @param served false while the IOmcu has no receiver pages: the servo
 *               supply box then shows only with the output on.
 * @return true when the row changed and the screen repaints.
 */
bool analyser_supply_tick(float dt_s, bool served);

/**
 * @brief A press that switches a supply off: on either box's OFF, by any
 *        contact.  A hold on the same box's ON ends with it.
 * @param evt     The event.
 * @param covered A list drawn over PROG 5V, whose part of it takes no press
 *                here, or NULL.  The servo supply's OFF is drawn over it.
 * @return true when the press was an OFF and is spent.
 */
bool analyser_supply_stop_press(const touch_event_t *evt,
                                const gfx_rect_t *covered);

/**
 * @brief DISARM's part of the supplies: PROG 5V and the PD mini's output are
 *        asked off where one is on or its ON is on its way, whichever screen
 *        switched it on, as SERVO's DISARM does (svs_supplies_off()).  A
 *        hold on either ON ends.
 */
void analyser_supply_all_off(void);

/**
 * @brief Whether a press at (@p x, @p y) would be an OFF now (the screen's
 *        safe_at).
 * @param x       The press, px, in the screen's coordinates.
 * @param y       The press, px.
 * @param covered As for analyser_supply_stop_press().
 * @return true when it would.
 */
bool analyser_supply_safe_at(int x, int y, const gfx_rect_t *covered);

/**
 * @brief A press on either box's ON: the hold begins, or the alert band says
 *        why it does not.
 * @param x The press, px.
 * @param y The press, px.
 * @return true when it landed on a button.
 */
bool analyser_supply_press(int x, int y);

/**
 * @brief The moves and the lift of the contact analyser_supply_press() took,
 *        while analyser_supply_held().  Off the button a hold ends.
 * @param evt The event.
 */
void analyser_supply_move(const touch_event_t *evt);

/**
 * @brief Whether a hold on either ON runs.
 * @return true while one does.
 */
bool analyser_supply_held(void);

/** @brief Draws the row.
 *         Without the servo supply's button.
 *  @param c The canvas. */
void analyser_supply_draw(gfx_canvas_t *c);

/**
 * @brief Draws the servo supply's button, after an open list.  OFF stands
 *        whole over the list's empty corner and takes a press there.  ON,
 *        which takes none while a list is open, is not drawn where the list
 *        reaches it, as the lanes under a list are not.
 * @param c       The canvas.
 * @param covered The open list's box, or NULL.
 */
void analyser_supply_draw_button(gfx_canvas_t *c, const gfx_rect_t *covered);

/**
 * @brief The servo supply box: the right half of the row beside PROG 5V, the
 *        whole row on a board without it.
 * @return The box; empty while it does not show: an IOmcu without the
 *         receiver pages, and the output off.
 */
gfx_rect_t analyser_supply_box(void);

/**
 * @brief The servo supply box's button.
 * @return The button; empty while no PD mini answers and the output is off.
 */
gfx_rect_t analyser_supply_button(void);

/**
 * @brief A line of the servo supply box in the language showing.
 * @param line 0 the first, 1 the second, 2 the button's label.
 * @param buf  Takes it.
 * @param n    Its size, bytes.
 * @return @p buf.
 */
const char *analyser_supply_text(int line, char *buf, size_t n);
