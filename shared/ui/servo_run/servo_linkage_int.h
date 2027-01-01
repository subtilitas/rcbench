/**
 * @file
 * @brief The linkage check on SERVO (servo_linkage_card.c): the card TRAVEL
 *        USED in the place of RUDDER AUTO's READY card after a run, and the
 *        lines it shares with RUDDER (servo_linkage_rudder.c).
 *
 * The card, in the screen's coordinates x 636 to 1016, y 62 to 436:
 *
 *   - the travel used in the 20 x 36 face and what it is, y 96 to 132;
 *   - the two sides, y 140 and 164: the target, the angle at the servo's full
 *     travel, and the share;
 *   - FULL TRAVEL, y 190 to 238: a key with the KST end value, AS READ on a
 *     Hitec servo;
 *   - the levers, y 248 to 316, and what follows a change, y 322;
 *   - READY, y 348 to 396: the READY card again;
 *   - the rail line, as on the READY card.
 *
 * It opens as a run that the SERVO screen started ends with both first
 * measures taken, and goes at READY, at the next hold of ARM + START and
 * while the bench is ARMED: the READY card is the one that shows it.  TRAVEL,
 * a key of RUDDER AUTO's box over GRAPH, opens it again.  It drives nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "servo_linkage.h"
#include "touch_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The lines under the travel used: the two sides, the heading of the
 *         levers, the servo arm, the rudder horn and what follows. */
typedef enum {
    LK_L_LO = 0, /**< the side at 1000us                               */
    LK_L_HI,     /**< the side at 2000us                               */
    LK_L_HEAD,   /**< CHANGE ONE LEVER and THEN; THE LEVERS FIT        */
    LK_L_ARM,    /**< the servo arm; the horn where the arm has none   */
    LK_L_HORN,   /**< the rudder horn                                  */
    LK_LINES     /**< the count                                        */
} lk_line_t;

/** @brief The bytes of a line's text. */
#define LK_TEXT 48u

/* --- servo_linkage_card.c ------------------------------------------------- */

/** @brief No card, no press: the screen's start. */
void lk_reset(void);
/** @brief A run of RUDDER AUTO ended: the card opens where it has figures and
 *         the SERVO screen started the run. */
void lk_run_ended(void);
/** @brief The card goes: READY is in its place again. */
void lk_close(void);
/** @brief The last run's check with FULL TRAVEL as set now.
 *  @param l receives it  @return whether there are figures */
bool lk_now(servo_linkage_t *l);
/** @brief Whether the card stands in READY's place.
 *  @return true while it does */
bool lk_shown(void);
/** @brief TRAVEL's place in RUDDER AUTO's box, over GRAPH.
 *  @return its rectangle; empty while there are no figures or a run or its
 *          start is under way */
gfx_rect_t lk_key_rect(void);
/** @brief A DOWN on TRAVEL; its tap opens the card, or READY again.
 *  @param evt the DOWN  @return whether it took it */
bool lk_key_down(const touch_event_t *evt);
/** @brief TRAVEL drawn, where it has a place.  @param c the canvas */
void lk_key_draw(gfx_canvas_t *c);
/** @brief FULL TRAVEL's key.  @return its rectangle */
gfx_rect_t lk_full_rect(void);
/** @brief READY's key.  @return its rectangle */
gfx_rect_t lk_ready_rect(void);
/** @brief The card drawn in READY's place.  @param c the canvas */
void lk_render(gfx_canvas_t *c);
/** @brief One number for what the card and TRAVEL show.  @return it */
uint32_t lk_sig(void);
/** @brief A DOWN on the card.  @param evt the DOWN
 *  @return whether the card shows and took it */
bool lk_down(const touch_event_t *evt);
/** @brief The rest of a press on the card or on TRAVEL.  @param evt the event
 *  @return whether it was that press's */
bool lk_rest(const touch_event_t *evt);
/** @brief Whether a finger is on a key of the card or on TRAVEL.  @return true then */
bool lk_pressed(void);
/** @brief A press under way dropped. */
void lk_cancel(void);

/**
 * @brief What the travel used is, in a word.
 * @param l   the check
 * @param ink receives its colour's ui_color_id_t; NULL to skip
 * @return the word in the language in force
 */
const char *lk_word(const servo_linkage_t *l, int *ink);
/**
 * @brief A line of the check.
 * @param l     the check
 * @param i     which
 * @param left  receives its text, LK_TEXT bytes; "" for none
 * @param right receives its share, 8 bytes; "" for none
 */
void lk_line(const servo_linkage_t *l, lk_line_t i, char *left, char *right);
/**
 * @brief The travel used and its word drawn.
 * @param c the canvas
 * @param x the left edge, px
 * @param y the top, px; 36px tall
 * @param l the check
 */
void lk_draw_used(gfx_canvas_t *c, int x, int y, const servo_linkage_t *l);
/**
 * @brief A line drawn: its text at the left edge, its share at the right one.
 * @param c the canvas
 * @param r its place, 20px tall
 * @param l the check
 * @param i which
 */
void lk_draw_line(gfx_canvas_t *c, gfx_rect_t r, const servo_linkage_t *l,
                  lk_line_t i);

#ifdef __cplusplus
}
#endif
