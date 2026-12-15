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
 * (NSS_EV_TAP).  From NSS_HINT_MS the hold's bar fills.  Hold and tap are
 * stationary: a finger that leaves the press's start by more than
 * NSS_MOVE_TOL in x or y makes it a moved press, which never holds and
 * never taps; its release is NSS_EV_SLID.  A moved press NSS_DRAG_MIN or
 * more down from its start, with NSS_DRAG_DRIFT or less sideways, is a
 * drag (NSS_EV_DRAG), once, while the finger is down.
 *
 * | Touch | Does |
 * | --- | --- |
 * | a tap on a tile of the overview | opens that channel's view |
 * | a tap on the channel view's band | back to the overview |
 * | the press on `RAIL OFF` (RAIL reads 1) | RAIL 0, at once |
 * | a hold of 2s on `HOLD 2s: RAIL ON` | RAIL 1, once |
 * | `RAIL` (the pages wait after an IDENTITY or the IOmcu is lost, RAIL reads 0) | nothing |
 * | the press on `PORT OFF` (the port's PORT_WANT bit set) | that bit cleared, at once |
 * | a hold of 2s on `HOLD 2s: PORT ON` (a port switch fitted) | that bit set, once |
 * | a hold of 2s anywhere else | resets every channel's peak, once |
 * | the ARM card: a hold of 2s anywhere on it but RAIL OFF | the card's ARM, once (NSS_ACT_ASK_ARM) |
 * | the ARM card: a press that ends before 2s | the card closes (NSS_ACT_ASK_CANCEL) |
 * | the overview: a tap on the title target (nss_title_hit()) | the BOND screen (NSS_ACT_BOND_OPEN) |
 * | the overview: a drag down from the band (a start above NSS_DRAG_TOP, any x) | the BOND screen (NSS_ACT_BOND_OPEN) |
 * | the ARM card: a moved press or a drag | the card closes (NSS_ACT_ASK_CANCEL) |
 * | the BOND screen: its buttons (node_srv_bscr.h) | nbs_act() |
 * | the BOND screen: the press on `ALL OFF` (the rail or a port on), in every pairing state | the rail and every port off, at once (NSS_ACT_ALL_OFF) |
 * | the ARM card: the press on RAIL OFF | RAIL 0, at once; the card stays |
 *
 * What a hold does is decided where its press started (nss_hold_on()): a
 * press on an OFF button or on `NO PORT SWITCH` holds to nothing.  A
 * button's touch zone is its box and NSS_ZONE_PAD around it.  The OFF acts
 * on the press, never on the release, so a finger that slides off still
 * switches it off.  The node core reads one touch point: a second finger
 * while a press runs is not seen.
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

/** @brief The drag down from the band, screen px. @{ */
#define NSS_MOVE_TOL    12  /**< more than this from the start in x or y: a moved press */
#define NSS_DRAG_MIN    40  /**< this far down or more: the drag */
#define NSS_DRAG_DRIFT  40  /**< this far sideways or less */
#define NSS_DRAG_TOP    (NSS_BAND_H + 2) /**< a drag that opens BOND starts above this
                                              y: the band and 2px under it, above
                                              every button's zone */
/** @} */

/** @brief The touch's memory. */
typedef struct {
    bool     down;    /**< a press runs */
    bool     fired;   /**< its hold or its drag fired */
    bool     moved;   /**< it left its start by more than NSS_MOVE_TOL */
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
    NSS_EV_DRAG,     /**< a drag down: NSS_DRAG_MIN down, NSS_DRAG_DRIFT sideways at most */
    NSS_EV_SLID,     /**< a moved press ended without a drag */
} nss_ev_t;

/** @brief What an event does. */
typedef enum {
    NSS_ACT_NONE = 0,     /**< nothing */
    NSS_ACT_OPEN,         /**< open the channel view of an output */
    NSS_ACT_BACK,         /**< back to the overview */
    NSS_ACT_RESET_PEAKS,  /**< reset every peak */
    NSS_ACT_RAIL_ON,      /**< RAIL 1, after the hold */
    NSS_ACT_RAIL_OFF,     /**< RAIL 0, on the press */
    NSS_ACT_PORT_ON,      /**< the port's PORT_WANT bit set, after the hold */
    NSS_ACT_PORT_OFF,     /**< the port's PORT_WANT bit cleared, on the press */
    NSS_ACT_ASK_ARM,      /**< the ARM card's 2s hold: node_srv_post_ask_hold(hold_seq) */
    NSS_ACT_ASK_CANCEL,   /**< a press on the ARM card that ended before 2s */
    NSS_ACT_BOND_OPEN,    /**< the overview's title tapped: the BOND screen */
    NSS_ACT_BOND_BACK,    /**< the BOND screen's title tapped: the overview */
    NSS_ACT_BOND_PAIR,    /**< PAIR's 2s hold: the pairing window opens */
    NSS_ACT_BOND_FORGET,  /**< FORGET ALL's 2s hold */
    NSS_ACT_BOND_APP,     /**< the APP MODE switch's 2s hold */
    NSS_ACT_BOND_SAME,    /**< SAME NUMBER's 2s hold */
    NSS_ACT_BOND_NO,      /**< NO, on the press */
    NSS_ACT_ALL_OFF,      /**< the BOND screen's ALL OFF, on the press: the rail and every port off */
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
 * @brief End the press running without a hold or a tap: its HOLD never
 *        fires, its release is no tap.  The next finger starts a new press.
 * @param t The touch.
 */
void nss_touch_cancel(nss_touch_t *t);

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
 * @brief The band's tap target on the screen the model shows, UI_TAP_MIN
 *        (NSS_TAP_MIN) tall: on the overview the band left of the link dot
 *        and the graph under it, which a tap turns to the BOND screen; on
 *        the channel view and the BOND screen the whole width, which a tap
 *        turns back to the overview.  A button's zone inside it keeps its
 *        press and its hold (nss_title_hit()).
 * @param m The model as drawn.
 * @return The box; empty while the ARM card shows.
 */
gfx_rect_t nss_title_rect(const nss_model_t *m);

/**
 * @brief Whether a point is on the band's target: inside nss_title_rect()
 *        and outside the RAIL button's zone (the overview) and ALL OFF's
 *        (the BOND screen); never while the BOND screen compares or waits.
 * @param m The model as drawn.
 * @param x Screen px.
 * @param y Screen px.
 * @return true when a tap there opens the BOND screen or goes back.
 */
bool nss_title_hit(const nss_model_t *m, int x, int y);

/**
 * @brief What a hold of a press started at a point would do.
 * @param m The model as drawn.
 * @param x Screen px.
 * @param y Screen px.
 * @return nss_hold_t.
 */
uint8_t nss_hold_on(const nss_model_t *m, int x, int y);

/**
 * @brief Capture at a PRESS what its hold may do: m->hold_on from
 *        nss_hold_on() and, for a PORT hold, the output in m->hold_k.
 * @param m The model as drawn.  @param x The press, screen px.
 * @param y The press, screen px.
 */
void nss_press_capture(nss_model_t *m, int x, int y);

/**
 * @brief What an event does on the screen.  A HOLD does what the press
 *        was captured for (m->hold_on and m->hold_k, set from nss_hold_on()
 *        at the PRESS), never what the model offers when the hold fires:
 *        a press that switched the rail off is no RAIL ON 2s later.
 * @param m  The model as drawn.
 * @param ev The event.
 * @param x  Where the press started, screen px.
 * @param y  Where the press started, screen px.
 * @param k  Receives the output for NSS_ACT_OPEN, NSS_ACT_PORT_ON and
 *           NSS_ACT_PORT_OFF.
 * @return The action.
 */
nss_act_t nss_act(const nss_model_t *m, nss_ev_t ev, int x, int y, int *k);

#ifdef __cplusplus
}
#endif
