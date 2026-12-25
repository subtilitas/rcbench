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
 * drag (NSS_EV_DRAG), once, while the finger is down.  Only the ARM card
 * reads it (it closes the card); no screen navigates by a swipe.
 *
 * | Touch | Does |
 * | --- | --- |
 * | the splash: a tap on `MENU` (200 x 52px) | MENU (node_srv_menu.h), with or without a panel linked |
 * | a tap on `BACK`, the foot row's slot 0 (96 x 48px) of every page but the overview | the channel view: the overview; MENU: the overview; BOND, NODE INFO, LANGUAGE, BRIGHTNESS: MENU |
 * | a tap on a tile of the overview (its label ends in `>`) | opens that channel's view |
 * | the press on `RAIL OFF` (RAIL reads 1) | RAIL 0, at once |
 * | a hold of 2s on `HOLD 2s: RAIL ON` | RAIL 1, once |
 * | `RAIL` (the pages wait after an IDENTITY or the IOmcu is lost, RAIL reads 0) | nothing |
 * | the press on `PORT OFF` (the port's PORT_WANT bit set) | that bit cleared, at once |
 * | a hold of 2s on `HOLD 2s: PORT ON` (a port switch fitted) | that bit set, once |
 * | MENU's buttons (node_srv_menu.h) | nsm_act() |
 * | the ARM card: a hold of 2s on `HOLD 2s: ARM` | the card's ARM, once (NSS_ACT_ASK_ARM) |
 * | the ARM card: a press on `HOLD 2s: ARM` that ends before 2s or moves | the card closes (NSS_ACT_ASK_CANCEL) |
 * | the ARM card: the press on RAIL OFF | RAIL 0, at once; the card stays |
 * | the RUN page, while a paired panel's hold runs a port: the press on `STOP` | STOP latched, the rail and every port off, at once (NSS_ACT_STOP); nothing else acts |
 * | the BOND screen: its buttons (node_srv_bscr.h) | nbs_act() |
 * | the BOND screen: the press on `ALL OFF` (the rail or a port on), in every pairing state | the rail and every port off, at once (NSS_ACT_ALL_OFF) |
 *
 * Anywhere else a touch does nothing: no hold outside a button.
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

/** @brief The moved press and the drag down, screen px. @{ */
#define NSS_MOVE_TOL    12  /**< more than this from the start in x or y: a moved press */
#define NSS_DRAG_MIN    40  /**< this far down or more: the drag */
#define NSS_DRAG_DRIFT  40  /**< this far sideways or less */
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
    NSS_ACT_STOP,         /**< the RUN page's STOP, on the press: STOP latched, every output off */
    NSS_ACT_GO,           /**< the page k (nss_page_t) shows: the splash's MENU, BACK, a MENU button */
    NSS_ACT_LANG,         /**< LANGUAGE's choice k (nss_lang_set_t), on the tap */
    NSS_ACT_BRIGHT,       /**< BRIGHTNESS at k percent, on the tap */
    NSS_ACT_RESTART,      /**< RESTART's 2s hold: the node restarts */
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
 * @brief Whether BACK shows and takes a touch at a point: a page other
 *        than the overview and the splash, or the channel view; never under
 *        the ARM card.
 * @param m The model.  @param x Screen px.  @param y Screen px.
 * @return true on BACK's zone (its box and NSS_ZONE_PAD around it).
 */
bool nss_back_hit(const nss_model_t *m, int x, int y);

/**
 * @brief Whether the page shown has a BACK button.
 * @param m The model.
 * @return true on the channel view and on every page of MENU.
 */
bool nss_has_back(const nss_model_t *m);

/**
 * @brief Whether BACK acts: not on BOND while the comparison runs or waits
 *        for the panel.
 * @param m The model.
 * @return true when a tap on BACK goes back.
 */
bool nss_back_ok(const nss_model_t *m);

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
