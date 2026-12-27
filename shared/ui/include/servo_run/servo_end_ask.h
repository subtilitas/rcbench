/**
 * @file
 * @brief LIMIT RUN's question on an end near the center (servo_limrun.h, "An
 *        end near the center"): the page over a left column, on the LIMIT RUN
 *        screen and in PLANE's batch, with its own touches and holds.
 *
 * Each side that waits has HOLD 2s: WRITE IT and, a tap, DO NOT WRITE.  With
 * every side answered and the last one by the tap, HOLD 2s: GO ON takes
 * their place: the supply is off, and no tap switches it on.  A press belongs
 * to one contact; a finger that leaves the button, a lost touch, a STOP and a
 * screen left end it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"

/** @brief The area the question needs: the narrower and the lower of the two
 *         columns it shows over, px. */
#define EA_W 620
#define EA_H 426 /**< see EA_W */

/** @brief The question's buttons. */
typedef enum {
    EA_WRITE = 0, /**< HOLD 2s: WRITE IT, by side                         */
    EA_LEAVE,     /**< DO NOT WRITE, by side                              */
    EA_GO,        /**< HOLD 2s: GO ON                                     */
} ea_part_t;

/** @brief Whether the question waits.  @return true when the question waits */
bool ea_shown(void);

/** @brief The supply while the question waits: off where the bench switched
 *         it off and reads it so; a servo node's rail stays on.
 *  @return its sentence */
const char *ea_supply_text(void);

/** @brief A button's place.
 *  @param area The column.  @param part Which.
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI; no matter for EA_GO.
 *  @return its rectangle; empty for one not offered now */
gfx_rect_t ea_rect(gfx_rect_t area, ea_part_t part, unsigned side);

/** @brief Draws the question over a column.
 *  @param c The canvas.  @param area The column. */
void ea_render(gfx_canvas_t *c, gfx_rect_t area);

/** @brief A touch in the column.
 *  @param evt The event.  @param area The column.
 *  @return whether it is the question's: one waits, and the contact is on it
 *  or began on one of its buttons */
bool ea_event(const touch_event_t *evt, gfx_rect_t area);

/** @brief A frame: the holds, and their answers.
 *  @param dt_s The frame's time, s. */
void ea_tick(float dt_s);

/** @brief The press goes, nothing answered: a STOP, a lost touch, a screen
 *         left. */
void ea_cancel(void);

/** @brief What the page shows, as one number.
 *  @return the number; a new value means another picture */
uint32_t ea_signature(void);
