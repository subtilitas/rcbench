/**
 * @file
 * @brief The RECEIVER screen's part for the pass-through of the receiver to the
 *        PWM outputs: the master switch in the footer's middle slot, the
 *        state and its reason in the right slot, and the list of the mapped
 *        outputs on RAW DATA.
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
 * @brief The switch's rectangle: the footer's middle slot.
 * @return The rectangle.
 */
gfx_rect_t analyser_pass_switch_rect(void);

/**
 * @brief A touch event for the switch.
 * @param evt  The event.
 * @param port The programming port the RECEIVER screen has chosen, 0 to 3.
 * @param bus  The bus it has chosen, an rxbus_id_t.
 * @return true when the switch took the event, and the screen repaints.
 */
bool analyser_pass_event(const touch_event_t *evt, uint8_t port, uint8_t bus);

/** @brief Drops a press on the switch: touch events were lost. */
void analyser_pass_cancel(void);

/**
 * @brief Tells the panel's link task whether the list of the mapped outputs
 *        is on screen, so it reads the pulses (every 100ms) only then.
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
 * @brief Draws the footer's middle and right slots.
 * @param c The canvas.
 */
void analyser_pass_draw_footer(gfx_canvas_t *c);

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
