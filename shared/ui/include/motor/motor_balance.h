/**
 * @file
 * @brief MOTOR & ESC > BALANCE, the telemetry card's third pane: the step
 *        line that names the next action (mbal_guide.h), the balance
 *        node's live line, a TAKE key per run with its state inside, the
 *        method keys (2 RUNS, 3 RUNS, 4 RUNS), CLEAR, the blade count with
 *        its "-" and "+", and PROPELLER and EDF.  3 RUNS takes a key only
 *        with BLADES at 2.
 *
 * The pane draws in the rectangle under PLOT | TABLE | BALANCE that the
 * table uses, 600 x 150px, on its own revision (node_balance_rev() and its
 * keys').  The keys act on the press; a tap on the blade count opens its
 * keypad over the body while the bench is SAFE.  While no node is on and
 * bound, BALANCE NODE takes the TAKE keys' row and opens WIRELESS's
 * balance node entry on a SAFE bench.  The blade count and the
 * rotor are BALANCE's (balance_screen_set_blades()), one state for both
 * screens.  Nothing on the pane drives an output: the balance node is a
 * measurement.
 *
 * Used by motor_draw.c, motor_events.c and motor_screen.c, and by the host
 * suite's test_motor_balance and test_mbal_guide.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"
#include "ui_keypad.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The pane's keys, for the tests. */
typedef enum {
    MBAL_KEY_TAKE0 = 0, /**< TAKE the baseline */
    MBAL_KEY_TAKE1,     /**< TAKE the trial at 0° */
    MBAL_KEY_TAKE2,     /**< four runs: TAKE the trial at 120° */
    MBAL_KEY_TAKE3,     /**< four runs: TAKE the trial at 240° */
    MBAL_KEY_TWO,       /**< 2 RUNS */
    MBAL_KEY_THREE,     /**< 3 RUNS: two blades, no index */
    MBAL_KEY_FOUR,      /**< 4 RUNS */
    MBAL_KEY_CLEAR,     /**< CLEAR */
    MBAL_KEY_BL_DN,     /**< BLADES "-" */
    MBAL_KEY_BL_VAL,    /**< the blade count: a tap opens its keypad */
    MBAL_KEY_BL_UP,     /**< BLADES "+" */
    MBAL_KEY_PROP,      /**< PROPELLER */
    MBAL_KEY_EDF,       /**< EDF */
    MBAL_KEY_BIND,      /**< BALANCE NODE: opens SETUP > WIRELESS on the
                             balance node, in the TAKE keys' row while no
                             node is on and bound */
    MBAL_KEY_COUNT      /**< the number of keys */
} mbal_key_t;

/** @brief Forget what was drawn: the next render paints the pane whole. */
void mbal_forget(void);

/**
 * @brief Where a key sits in @p area; a TAKE key the method does not use
 *        has width 0, and so do the TAKE keys while BALANCE NODE shows and
 *        BALANCE NODE while they do.
 * @param key  mbal_key_t.
 * @param area The pane.
 * @return The key's rectangle.
 */
gfx_rect_t mbal_key_rect(int key, gfx_rect_t area);

/**
 * @brief Paint the pane into frame buffer @p buf when its revision moved.
 * @param c    The canvas.
 * @param buf  The frame buffer, 0 or 1.
 * @param area The pane.
 * @param fill The card's colour, the pane is cleared to.
 * @param safe The bench is SAFE with ARM not held: BALANCE NODE takes a
 *             press, else it is drawn as one that takes none.
 */
void mbal_render(gfx_canvas_t *c, int buf, gfx_rect_t area, gfx_color_t fill,
                 bool safe);

/**
 * @brief One touch event on the pane: a press on a key acts; a tap on the
 *        blade count opens its keypad while @p safe, else the band says
 *        why.  A change of the blade count or the rotor clears the runs
 *        in node_balance_context(), which says so on the band when any
 *        was taken.
 * @param evt  The event, NULL does nothing.
 * @param area The pane.
 * @param safe The bench is SAFE with ARM not held (mo_endpoints_free()).
 * @return true when a key took it.
 */
bool mbal_event(const touch_event_t *evt, gfx_rect_t area, bool safe);

/**
 * @brief The key the step line names, drawn in the OK colour.
 * @return mbal_key_t, -1 for none.
 */
int mbal_next_key(void);

/** @brief The blade count's keypad is open over the body.
 *  @return True while it is open. */
bool mbal_kp_shown(void);

/**
 * @brief One event while the keypad is open: it takes them all.  OK sets
 *        the count, 2 to 12.
 * @param evt The event, NULL does nothing.
 */
void mbal_kp_event(const touch_event_t *evt);

/** @brief The keypad closes, nothing typed taken. */
void mbal_kp_close(void);

/** @brief A press on the keypad is dropped: the touch stream lost one. */
void mbal_kp_cancel(void);

/** @brief Moves on every change the keypad shows. @return The revision. */
uint32_t mbal_kp_revision(void);

/**
 * @brief Paint the keypad (its area only).
 * @param c The canvas.
 */
void mbal_kp_render(gfx_canvas_t *c);

/** @brief The keypad, for the tests and the renders.
 *  @return The keypad, never NULL. */
const ui_keypad_t *mbal_keypad(void);

#ifdef __cplusplus
}
#endif
