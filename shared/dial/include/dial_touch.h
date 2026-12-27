/**
 * @file
 * @brief What a Dial does at the touch-down of its screen button, the M5Stack
 *        Dial's button or the still touch of the Guition JC3636K518C's
 *        glass, before dial_button.h knows whether it becomes a PRESS or a
 *        HOLD; and the gestures that wait for an EVENT.
 *
 * - The cue: a touch that can still become a PRESS, a HOLD, the update's
 *   answer or the switch-off's choice is felt once, at its first step.  A
 *   touch that counts for nothing gives none.
 * - The stop: on MOTOR & ESC while ARMED a PRESS sets the throttle to 0%.
 *   It goes at the touch-down, so a finger that slides off, or one the
 *   touch controller loses, does not take it back; the lift then sends no
 *   second one.  dial_view() tells from the panel's packets when:
 *   DIAL_VIEW_STOP while the screen or ARMED is not known, too.  With the
 *   link lost the last screen known stands (dial_view_now()).  On MOTOR &
 *   ESC read as SAFE an ARM may be on its way: the PRESS goes at the
 *   touch-down as well, again as soon as ARMED is read under the finger,
 *   and without that also at the lift, unless the panel has left the
 *   screen.  The panel does nothing on a PRESS there while SAFE.
 * - Everywhere else the PRESS waits for the lift: CENTER on SERVO moves the
 *   servo, SELECT opens, and a hold must do neither first.
 *
 * A gesture leaves the queue only once an EVENT took it.  A stop, that is
 * this PRESS or a HOLD, waits through a full radio buffer and a lost link
 * for DK_LOST_MS (1,000ms); by then the panel has had no EVENT for that
 * long, which is LOST: an ARMED bench is SAFE.  The PRESS of a touch-down is
 * a stop and nothing else: once another screen than MOTOR & ESC is known, a
 * waiting one is dropped (dial_queue_view()), so it moves no servo and
 * selects nothing.  Its EVENT carries DK_BTN_SCREEN (dial_queue_buttons()),
 * by which the panel takes it as the 0% on MOTOR & ESC alone, also when it
 * has left that screen and the SCREEN packet is still on its way.  A panel
 * that does not read the bit takes it as a PRESS on its new screen.
 *
 * Pure C: no clock read, no I/O; the host suite runs the same code.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dialknob.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What dial_touch_step() adds to the DIAL_BTN_* bits. @{ */
#define DIAL_BTN_CUE  0x40u /**< a touch that counts came down: feel it */
#define DIAL_BTN_STOP 0x80u /**< send a PRESS now, as a stop */
/** @} */

/** @brief When a PRESS goes, as the panel's packets tell. */
typedef enum {
    DIAL_VIEW_STOP = 0, /**< at the touch-down: MOTOR & ESC ARMED, or the
                             screen or ARMED is not known */
    DIAL_VIEW_MAYBE,    /**< MOTOR & ESC, read as SAFE: at both */
    DIAL_VIEW_LIFT,     /**< another screen: at the lift */
} dial_view_t;

/** @brief One touch, from its first step to its lift. */
typedef struct {
    bool down;    /**< the finger or the button is down */
    bool counted; /**< it counted for something as it came down */
    bool panel;   /**< it was the panel's, not an update's or the choice's */
    bool felt;    /**< its cue went */
    bool sent;    /**< a PRESS went at its touch-down */
    bool stopped; /**< and as a stop: none goes at the lift */
    bool turned;  /**< a detent came after the PRESS */
} dial_touch_t;

/** @brief One step's inputs of dial_touch_step(). */
typedef struct {
    bool     down;   /**< the finger or the button is down, debounced */
    bool     broken; /**< failed reads cancelled the touch in this step, or
                          its finger is read again after them */
    bool     empty;  /**< a read found the glass empty: a finger read
                          after later failures is another touch */
    bool     turned; /**< a detent since the last step */
    bool     counts; /**< it can become a gesture, a key or an answer; read
                          at the touch-down */
    bool     panel;  /**< its gestures go to the panel; read at the
                          touch-down */
    bool     local;  /**< an update, the switch-off's warning or its choice
                          has the button now */
    uint8_t  view;   /**< dial_view_t */
    unsigned act;    /**< this step's DIAL_BTN_* of the button */
} dial_touch_in_t;

/** @brief Start with no touch.  @param t the touch */
void dial_touch_reset(dial_touch_t *t);

/**
 * @brief One step, after the button's own (dial_button_step(),
 *        dk518_still_step(), dk518_key_step()).
 * @param t  the touch
 * @param in the step
 * @return @p in->act, with DIAL_BTN_CUE and DIAL_BTN_STOP added and the
 *         DIAL_BTN_PRESS of a touch that stopped already taken out
 */
unsigned dial_touch_step(dial_touch_t *t, const dial_touch_in_t *in);

/**
 * @brief When a PRESS goes, from the model the panel's packets built.
 * @param f the model
 * @return the view
 */
dial_view_t dial_view(const dk_face_t *f);

/**
 * @brief The view with the link's state: with no EVENT going, ARMED may
 *        have changed unseen, so DIAL_VIEW_MAYBE is DIAL_VIEW_STOP; another
 *        screen stays DIAL_VIEW_LIFT.
 * @param view the last dial_view()
 * @param open EVENTs go
 * @return the view for dial_touch_step()
 */
dial_view_t dial_view_now(dial_view_t view, bool open);

/** @brief Gestures that can wait for an EVENT. */
#define DIAL_QUEUE_MAX 4u

/** @brief A gesture that waits. */
typedef struct {
    uint8_t  gesture; /**< dk_gesture_t */
    uint8_t  x;       /**< TAP: column */
    uint8_t  y;       /**< TAP: row */
    bool     stop;    /**< a PRESS at the touch-down or a HOLD */
    uint32_t ms;      /**< when it was made */
} dial_gest_t;

/** @brief The gestures that wait, oldest first. */
typedef struct {
    dial_gest_t g[DIAL_QUEUE_MAX]; /**< them */
    unsigned    n;                 /**< how many */
} dial_queue_t;

/**
 * @brief Add a gesture.  A full queue drops it; a stop takes the place of
 *        the newest one that is none.
 * @param q the queue
 * @param g the gesture
 */
void dial_queue_add(dial_queue_t *q, const dial_gest_t *g);

/**
 * @brief The gesture the next EVENT carries; it stays until
 *        dial_queue_sent().
 * @param q the queue
 * @return the oldest, NULL for none
 */
const dial_gest_t *dial_queue_front(const dial_queue_t *q);

/**
 * @brief The buttons of the EVENT that carries @p g.  A PRESS of a
 *        touch-down always has DK_BTN_SCREEN, on the K518 too and when the
 *        button is up by then; a PRESS of a lift never has it, also when the
 *        button is down again.  Any other EVENT tells the button as it is.
 * @param buttons DK_BTN_* as read
 * @param g       the gesture, NULL for none
 * @return DK_BTN_* for the EVENT
 */
uint8_t dial_queue_buttons(uint8_t buttons, const dial_gest_t *g);

/** @brief An EVENT took the oldest gesture.  @param q the queue */
void dial_queue_sent(dial_queue_t *q);

/**
 * @brief Drop each waiting PRESS of a touch-down when the panel shows
 *        another screen than MOTOR & ESC.  Call it before
 *        dial_queue_front().
 * @param q    the queue
 * @param view the view now
 */
void dial_queue_view(dial_queue_t *q, dial_view_t view);

/**
 * @brief Drop what waited too long: a stop after DK_LOST_MS, any other
 *        gesture after DK_STALE_MS, and at once without a link.
 * @param q    the queue
 * @param link EVENTs go
 * @param now  the time, ms
 */
void dial_queue_age(dial_queue_t *q, bool link, uint32_t now);

#ifdef __cplusplus
}
#endif
