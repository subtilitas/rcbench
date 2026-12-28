/**
 * @file
 * @brief The signs of a READY card's rows: one table from a row's state to
 *        its sign and its colours, and the one place that draws them.
 *
 * Every card with READY rows shows a row through ready_look(): the cards of
 * SERVO's functions (servo_ready.c) and PLANE's (plane_batch_draw.c).  Each
 * state has a sign of its own shape, so a row reads without its colour:
 *
 * | State | Sign | Colour |
 * | --- | --- | --- |
 * | RDY_OK | check | green |
 * | RDY_LIVE | bolt | red, as the value |
 * | RDY_SEQ | arrow | green |
 * | RDY_BAD | cross on a disc | the ink of a fill on red |
 * | RDY_IDLE, RDY_OPT | dash | grey |
 * | RDY_WARN | triangle with a mark | amber |
 * | RDY_HELD | triangle with a mark | amber, the value plain |
 *
 * START takes a press if and only if no sign on its card is a cross.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A row's state, as its sign and its value's colour show it. */
typedef enum {
    RDY_OK = 0, /**< met                                                  */
    RDY_LIVE,   /**< met, and voltage or pulses are on through it         */
    RDY_SEQ,    /**< the hold does it, or what the hold started does      */
    RDY_BAD,    /**< refuses the hold                                     */
    RDY_IDLE,   /**< means nothing now: it waits on another row           */
    RDY_WARN,   /**< to be looked at, refusing nothing                    */
    RDY_OPT,    /**< a part that is off and that nothing here needs       */
    RDY_HELD,   /**< met: a programmer holds the port, no voltage by it   */
    RDY_STATES, /**< the count                                            */
} rdy_state_t;

/** @brief The signs, by their shape. */
typedef enum {
    READY_SIGN_CHECK = 0, /**< a check mark                    */
    READY_SIGN_CROSS,     /**< a cross on a disc               */
    READY_SIGN_ARROW,     /**< a triangle that points right    */
    READY_SIGN_BOLT,      /**< a lightning bolt                */
    READY_SIGN_DASH,      /**< a short line                    */
    READY_SIGN_LOOK,      /**< a triangle with an exclamation mark cut out */
    READY_SIGNS,          /**< the count                       */
} ready_sign_t;

/** @brief How a row in one state looks. */
typedef struct {
    uint8_t sign;  /**< ready_sign_t                      */
    uint8_t ink;   /**< the sign's colour, ui_color_id_t  */
    uint8_t value; /**< its value's colour, ui_color_id_t */
} ready_look_t;

/** @brief How far a sign reaches from its center, px, on each side. */
#define READY_SIGN_R 8

/**
 * @brief How a row in state @p st looks.
 * @param st an rdy_state_t; one past the last looks like RDY_WARN
 * @return the table's entry
 */
const ready_look_t *ready_look(uint8_t st);

/**
 * @brief State @p st's sign drawn round (@p cx, @p cy), inside READY_SIGN_R.
 * @param c the canvas
 * @param cx its center, px
 * @param cy its center, px
 * @param st an rdy_state_t
 */
void ready_sign_draw(gfx_canvas_t *c, int cx, int cy, uint8_t st);

#ifdef __cplusplus
}
#endif
