/**
 * @file
 * @brief The RECEIVER screen's part for the pass-through of the receiver to the
 *        PWM outputs: the master switch in the footer's right slot, the
 *        state and its reason in the middle slot (under the screen's name
 *        while the pass-through is enabled), ARM and DISARM of the outputs in
 *        the middle slot while it is, and the list of the mapped outputs on
 *        RAW DATA.
 *
 * ARM is the 2s hold of the bench: it arms the surface role through the
 * panel's arming service, so ARMED, the band, STOP and every stop path
 * behave as for any ARM.  DISARM acts on the press and switches
 * both supplies off, as SERVO's does.  The switch and the map
 * stay locked while ARMED; OFF always acts.
 *
 * The switch is a tap.  ON acts on the release of a tap, while the bench is
 * SAFE and the IOmcu serves the page; it enables a mapping and switches no
 * supply or output on, as the segment PORT PWM ON of OUTPUTS.  OFF acts on
 * the press.  A refused ON says why in the alert band
 * (ui_action_refused()).  UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ANALYSER_PASS_H
#define RCBENCH_ANALYSER_PASS_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The switch's rectangle: the footer's right slot.
 * @return The rectangle.
 */
gfx_rect_t analyser_pass_switch_rect(void);

/**
 * @brief Whether an ARM of this screen is on its way: from the press on ARM
 *        until the hold is dropped, the ARM is refused or withdrawn, or the
 *        bench was seen ARMED and then SAFE; 6.5s after the ARM was asked at
 *        most, so an ARM nobody answers ends it.  The receiver map takes no
 *        change meanwhile (rxp_map_locked()).
 * @return true while one is.
 */
bool analyser_pass_arming(void);

/** @brief A list opens over the screen: a press on the switch ends without
 *         an ON, as its lift is the list's. */
void analyser_pass_drop_press(void);

/**
 * @brief A touch event for the switch.
 * @param evt  The event.
 * @param port The programming port the RECEIVER screen has chosen, 0 to 3.
 * @param bus  The bus it has chosen, or AUTO has found, an rxbus_id_t;
 *             RXBUS_AUTO_ASK while AUTO has found none.
 * @return true when the switch took the event, and the screen repaints.
 */
bool analyser_pass_event(const touch_event_t *evt, uint8_t port, uint8_t bus);

/**
 * @brief Whether a press at (@p x, @p y) lands on a control that stops what
 *        the bench drives and acts on the press: OFF while the pass-through
 *        is on, DISARM while the bench is ARMED.  The screen's safe_at, so
 *        the router hands the press through the alert band and the band's
 *        help bubble.  ON and ARM are not.
 * @param x The press, px, in the screen's coordinates.
 * @param y The press, px.
 * @return true when it is OFF or DISARM now.
 */
bool analyser_pass_safe_at(int x, int y);

/**
 * @brief The moves and the release of the contact that holds ARM, for the
 *        screen to ask before every modal guard: a hold is tied to its own
 *        contact, so a second finger on another control cannot keep it
 *        running past its own lift.
 * @param evt The event.
 * @return true when the event was the hold's.
 */
bool analyser_pass_hold_event(const touch_event_t *evt);

/**
 * @brief The presses that stop: OFF on the switch while the pass-through is
 *        on, DISARM while the bench is ARMED.  Both act on the press, so the
 *        screen asks this before every modal guard (an open list, a control
 *        held); ON and ARM do not.
 * @param evt The event.
 * @return true when the press was OFF or DISARM and is spent.
 */
bool analyser_pass_stop_press(const touch_event_t *evt);

/** @brief Drops a press on the switch and on ARM: touch events were lost. */
void analyser_pass_cancel(void);

/**
 * @brief The screen is left: presses dropped, and an ARM this screen gave
 *        is taken back with a DISARM, as SERVO and SERVO NODE do on leaving.
 *        The pass-through stays enabled; nothing pulses unarmed.
 */
void analyser_pass_leave(void);

/** @brief Forgets every press, hold and ownership: the screen's reset. */
void analyser_pass_reset(void);

/**
 * @brief Time passed: ARM's hold fills and, at 2s, asks the ARM of the
 *        surface role through the arming service (servo_screen_rx_post());
 *        its answer is waited for 3s at most.
 * @param dt_s The frame's time, s.
 */
void analyser_pass_tick(float dt_s);

/**
 * @brief The ownership of an ARM, in a frame the RECEIVER screen is not
 *        ticking: the panel calls it every frame with the pass-through's
 *        report.  A frame the screen ticked does nothing here.  An ARM this
 *        screen asked is followed (answer, the 3s wait, the pass-through or
 *        the link gone, an ARM landing late) until the bench is seen SAFE,
 *        whichever screen is shown.
 * @param dt_s The frame's time, s.
 */
void analyser_pass_watch_idle(float dt_s);

/**
 * @brief The bench refused the ARM stamped @p ask (the panel's frame calls
 *        it every frame with the last refusal).  The ARM this screen waits
 *        on under that stamp ends; any other stamp changes nothing.
 * @param ask The stamp.
 */
void analyser_pass_arm_refused(uint32_t ask);

/**
 * @brief Tells the panel's link task whether the list of the mapped outputs
 *        is on screen, so it reads the outputs' pulse endpoints only then.
 * @param shown true while RAW DATA is shown; false when it is not or the
 *              screen goes.
 */
void analyser_pass_pulses(bool shown);

/**
 * @brief Whether what the part draws changed since the last call.
 * @return true after a change of the report, the map or the press.
 */
bool analyser_pass_changed(void);

/**
 * @brief Takes the state as the screen's first look at it: the entry draws
 *        it, so only a change from here asks for a repaint.
 */
void analyser_pass_seed(void);

/**
 * @brief Draws the footer: ARM or DISARM in the middle slot while the
 *        pass-through is enabled, its state there while it is off, and
 *        PASS-THROUGH ON or OFF in the right slot.
 * @param c   The canvas.
 * @param bus The bus an ON would take, as analyser_pass_event(): ON is grey
 *            while its press would be refused.
 */
void analyser_pass_draw_footer(gfx_canvas_t *c, uint8_t bus);

/**
 * @brief The rectangle analyser_pass_draw_list() draws in: its head, and
 *        either the line for no mapped output or @p n rows in one column
 *        or two (8 rows to a column).
 * @param x The list's left edge, px.
 * @param y Its top, px.
 * @param n The mapped outputs, 0 to 16.
 * @return The rectangle; its width follows the language's head text.
 */
gfx_rect_t analyser_pass_list_rect(int x, int y, unsigned n);

/**
 * @brief Draws the list of the mapped outputs right of the raw bytes: two
 *        columns of 8 rows, 24px apart.
 * @param c The canvas.
 * @param x The list's left edge, px.
 * @param y Its top, px.
 */
void analyser_pass_draw_list(gfx_canvas_t *c, int x, int y);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_ANALYSER_PASS_H */
