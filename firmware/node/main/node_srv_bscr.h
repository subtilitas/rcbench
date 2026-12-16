/**
 * @file node_srv_bscr.h
 * @brief The servo node's BOND screen: its layout, its drawing and its
 *        touch.  Pure C, under the host suite (test_node_srv_bscr,
 *        tools/render_node.py).
 *
 * MENU's `BOND >` opens it; BACK at the foot's left (96 x 48px) goes back
 * to MENU, except while a comparison or its answer runs.  The ARM card
 * covers it as it covers the overview.
 *
 * | Part | Box | Content |
 * | --- | --- | --- |
 * | rows | x 10, y 28, 46, 64 | `PANEL BONDS` n of 3, `THIS LINK` BONDED / UNBONDED / NONE, `APP MODE` ON (green) / OFF (amber) and what it lets an app do |
 * | state | y 80 to 130 | the window's text and seconds, the number to compare (20x36 font), the wait, PAIRED, PAIRING FAILED or BONDS FULL |
 * | buttons | y 132, 48 high | PAIR 80 and FORGET ALL 80 wide, `SWITCH APP MODE OFF` / `SWITCH APP MODE ON` 140 wide, 8px apart, each a 2s hold; in the comparison SAME NUMBER (208 wide, 2s hold) and NO (100 wide, on the press) |
 * | foot | y 188, 48 high | BACK at x 8, 96 wide; ALL OFF at x 216, 96 wide, while the rail or a port is on (rail_asked, ports_on), in every pairing state: the press switches the rail and every port off |
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "node_srv_touch.h"
#include "node_srv_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The buttons' row, px. @{ */
#define NBS_BTN_Y 132  /**< their top */
#define NBS_BTN_H  48  /**< their height */
#define NBS_BTN_W 100  /**< the comparison's button width; SAME NUMBER is 2 of them and the gap */
#define NBS_BTN_GAP 8  /**< between buttons */
/** @} */

/** @brief The buttons by place. */
typedef enum {
    NBS_B_PAIR = 0,   /**< PAIR; SAME NUMBER in the comparison */
    NBS_B_FORGET,     /**< FORGET ALL; NO in the comparison */
    NBS_B_APP,        /**< SWITCH APP MODE ON / OFF; none in the comparison */
    NBS_B_COUNT,      /**< the count */
} nbs_btn_t;

/**
 * @brief ALL OFF's box, while the rail or a port is on.
 * @param m The model.
 * @return The box; empty while nothing is on.
 */
gfx_rect_t nbs_off_rect(const nss_model_t *m);

/**
 * @brief Whether the comparison's buttons show: COMPARE.
 * @param m The model.
 * @return true when they do.
 */
bool nbs_comparing(const nss_model_t *m);

/**
 * @brief A button's box.
 * @param m The model (the comparison has two buttons).
 * @param b nbs_btn_t.
 * @return The box; empty for a button the state has none of.
 */
gfx_rect_t nbs_btn_rect(const nss_model_t *m, int b);

/**
 * @brief What a press at @p x, @p y holds to.
 * @param m The model.  @param x Screen px.  @param y Screen px.
 * @return nss_hold_t: NSS_HOLD_B_* on a button, else NSS_HOLD_NONE.
 */
uint8_t nbs_hold_on(const nss_model_t *m, int x, int y);

/**
 * @brief An event on the BOND screen.
 * @param m  The model; hold_on is the press's capture.
 * @param ev The event.
 * @param x  Where the press started.  @param y Where.
 * @return The action.
 */
nss_act_t nbs_act(const nss_model_t *m, nss_ev_t ev, int x, int y);

/**
 * @brief The screen's hash: a change redraws it.
 * @param m The model.
 * @return The hash.
 */
uint32_t nbs_sum(const nss_model_t *m);

/**
 * @brief Draw the screen under the band.
 * @param c The canvas.  @param m The model.
 */
void nbs_draw(gfx_canvas_t *c, const nss_model_t *m);

#ifdef __cplusplus
}
#endif
