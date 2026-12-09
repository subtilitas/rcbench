/**
 * @file node_srv_touch.h
 * @brief The servo node's touch without hardware: the press, the tap and
 *        the 2s hold from the FT6336G's reads, and what each does on the
 *        screen of node_srv_view.h.  Pure C, under the host suite
 *        (test_node_srv_touch).
 *
 * Timing as the display node (PLAN 3.5): the touch is read every 20ms; a
 * press starts on the first read that sees a finger (NSS_EV_PRESS) and
 * ends NSS_UP_MS after the last read that saw one.  The hold fires once,
 * on the first read NSS_HOLD_MS or more into the press, while the finger
 * is still down (NSS_EV_HOLD).  A press that ends before it is a tap
 * (NSS_EV_TAP).  From NSS_HINT_MS the hold's bar fills.
 *
 * | Touch | Does |
 * | --- | --- |
 * | a tap on a tile of the overview | opens that channel's view |
 * | a tap on the channel view's band | back to the overview |
 * | a hold of 2s anywhere | resets every channel's peak, once |
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Timing, ms. @{ */
#define NSS_HOLD_MS 2000u  /**< a hold */
#define NSS_HINT_MS  300u  /**< a press this long shows the hold's bar */
#define NSS_UP_MS     60u  /**< no touch this long ends the press */
/** @} */

/** @brief The touch's memory. */
typedef struct {
    bool     down;    /**< a press runs */
    bool     fired;   /**< its hold fired */
    uint32_t t_down;  /**< when it started */
    uint32_t t_seen;  /**< when a finger was last read */
    int16_t  x;       /**< where it started, screen px */
    int16_t  y;       /**< where it started, screen px */
} nss_touch_t;

/** @brief What a step gives. */
typedef enum {
    NSS_EV_NONE = 0, /**< nothing */
    NSS_EV_PRESS,    /**< a press starts at nss_touch_t's x, y */
    NSS_EV_TAP,      /**< a press ended before the hold */
    NSS_EV_HOLD,     /**< the hold */
} nss_ev_t;

/** @brief What an event does. */
typedef enum {
    NSS_ACT_NONE = 0,     /**< nothing */
    NSS_ACT_OPEN,         /**< open the channel view of an output */
    NSS_ACT_BACK,         /**< back to the overview */
    NSS_ACT_RESET_PEAKS,  /**< reset every peak */
} nss_act_t;

/**
 * @brief No press.
 * @param t The touch.
 */
void nss_touch_init(nss_touch_t *t);

/**
 * @brief One read of the controller.
 * @param t      The touch.
 * @param down   A finger is on the glass.
 * @param x      Where, screen px.
 * @param y      Where, screen px.
 * @param now_ms The clock; wraps are handled.
 * @return The event; NSS_EV_NONE most reads.
 */
nss_ev_t nss_touch_step(nss_touch_t *t, bool down, int x, int y,
                        uint32_t now_ms);

/**
 * @brief The hold's progress for its bar.
 * @param t      The touch.
 * @param now_ms The clock.
 * @return 0 without a press, before NSS_HINT_MS and after the hold fired;
 *         else the time held over NSS_HOLD_MS, per mille, up to 1000.
 */
uint16_t nss_touch_progress(const nss_touch_t *t, uint32_t now_ms);

/**
 * @brief The controller's point on the screen: the FT6336G reports the
 *        portrait frame, x 0 to 239 and y 0 to 319; the screen is that
 *        frame turned for landscape, as on the display node
 *        (nv_touch_map()).
 * @param tx The controller's x.
 * @param ty The controller's y.
 * @param sx Receives the screen's x, 0 to NSS_W - 1.
 * @param sy Receives the screen's y, 0 to NSS_H - 1.
 */
void nss_touch_map(int tx, int ty, int *sx, int *sy);

/**
 * @brief What an event does on the screen.
 * @param m  The model as drawn.
 * @param ev The event.
 * @param x  Where the press started, screen px.
 * @param y  Where the press started, screen px.
 * @param k  Receives the output for NSS_ACT_OPEN.
 * @return The action.
 */
nss_act_t nss_act(const nss_model_t *m, nss_ev_t ev, int x, int y, int *k);

#ifdef __cplusplus
}
#endif
