/**
 * @file
 * @brief Touch zones as the Dial's encoder and screen button: a round
 *        touch display gives the same detents, PRESS and HOLD as the
 *        M5Stack Dial's ring and button.
 *
 * The display is cut in three by columns, the zone taken where the touch
 * goes down:
 *
 * - left third (x below size / 3, x < 120 at 360px): anticlockwise
 * - right third (x above size - size / 3, x > 240 at 360px): clockwise
 * - the middle: the screen button
 *
 * Times count from the read that sees the touch down to the read in
 * question, the release's included.
 *
 * A side zone: released before DIAL_RT_REPEAT_AFTER_MS, one detent on the
 * release; held DIAL_RT_REPEAT_AFTER_MS, one detent then and one every
 * DIAL_RT_REPEAT_MS while it stays down.  A read that comes late gives the
 * detents due by its time, the release's read as well.  A side touch never
 * gives HOLD.
 *
 * The middle: released before DIAL_RT_HOLD_MS (1,000ms, DK_HOLD_MS),
 * PRESS on the release; held DIAL_RT_HOLD_MS, HOLD once while it stays
 * down, and nothing on the release.  A release read at DIAL_RT_HOLD_MS or
 * later with no HOLD sent yet gives HOLD, never PRESS.
 *
 * A touch that moves more than DIAL_RT_TRAVEL_PX from where it went down
 * is no tap: from then on it gives nothing, no detent, no PRESS, no HOLD
 * and no further repeat, until it is released.  The release is the first
 * read without a touch.
 *
 * Pure C: no clock read, no I/O.  The caller reads the touch controller
 * every 20ms or so, maps its point onto the display's frame and calls
 * dial_rtouch_step().  The host suite runs the same code
 * (test_dial_rtouch).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dialknob.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The middle's hold, ms: the screen button's DK_HOLD_MS. */
#define DIAL_RT_HOLD_MS DK_HOLD_MS
/** @brief A side touch held this long starts repeating, ms. */
#define DIAL_RT_REPEAT_AFTER_MS 500u
/** @brief The repeat's period, ms. */
#define DIAL_RT_REPEAT_MS 150u
/** @brief A touch that moves further than this is no tap, pixels. */
#define DIAL_RT_TRAVEL_PX 30

/** @brief What a step gives besides detents, OR-ed. @{ */
#define DIAL_RT_PRESS 0x01u /**< the middle released before the hold */
#define DIAL_RT_HOLD  0x02u /**< the middle held DIAL_RT_HOLD_MS */
/** @} */

/** @brief Where a touch went down. @{ */
#define DIAL_RT_NONE   0u /**< no touch, or one that moved too far */
#define DIAL_RT_LEFT   1u /**< the left third: anticlockwise */
#define DIAL_RT_MIDDLE 2u /**< the middle: the screen button */
#define DIAL_RT_RIGHT  3u /**< the right third: clockwise */
/** @} */

/** @brief The touch zones' state. */
typedef struct {
    int16_t  size;    /**< the display's width, pixels */
    bool     down;    /**< a touch is down */
    uint8_t  zone;    /**< DIAL_RT_*: where it went down; DIAL_RT_NONE
                           once it moved too far */
    bool     fired;   /**< its HOLD went, or its repeat started */
    int16_t  x0;      /**< where it went down, pixels */
    int16_t  y0;      /**< where it went down, pixels */
    uint32_t down_ms; /**< when it went down */
    uint32_t reps;    /**< repeated detents given for it */
} dial_rtouch_t;

/**
 * @brief Start with no touch down.
 * @param t    the state
 * @param size the display's width in pixels, 3 or more; 360 for the
 *             Guition JC3636K518C and the Waveshare ESP32-S3-Touch-LCD-1.85
 * @return false for a NULL state or a size below 3: the state is not set
 */
bool dial_rtouch_init(dial_rtouch_t *t, int size);

/**
 * @brief The zone a point falls in.
 * @param size the display's width, pixels
 * @param x    the point's column, 0 at the left
 * @return DIAL_RT_LEFT, DIAL_RT_MIDDLE or DIAL_RT_RIGHT
 */
uint8_t dial_rtouch_zone(int size, int x);

/**
 * @brief One read of the touch controller.
 * @param t     the state
 * @param down  a touch is on the display
 * @param x     its column in the display's frame, pixels (read when down)
 * @param y     its row, pixels (read when down)
 * @param now   the time, ms; wraps are handled
 * @param turns receives the detents of this step, clockwise positive; 0
 *              for none; NULL is allowed
 * @return DIAL_RT_PRESS, DIAL_RT_HOLD or 0
 */
unsigned dial_rtouch_step(dial_rtouch_t *t, bool down, int x, int y,
                          uint32_t now, int32_t *turns);

/**
 * @brief How long the middle has been held for the HOLD that has not come
 *        yet: what a hold's progress shows.
 * @param t   the state; NULL gives 0
 * @param now the time, ms
 * @return ms since the middle went down, while it stays down, has not
 *         travelled and its HOLD has not gone; else 0
 */
uint32_t dial_rtouch_held_ms(const dial_rtouch_t *t, uint32_t now);

#ifdef __cplusplus
}
#endif
