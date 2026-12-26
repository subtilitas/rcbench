/**
 * @file node_srv_spl.h
 * @brief The servo node's boot splash without hardware: its timer, its
 *        end and its drawing.  Pure C, under the host suite
 *        (test_node_srv_view, tools/render_node.py).  The layout, the
 *        colours and the drawing are the display node's (node_ui.h).
 *
 * After every power-on and restart the screen shows the splash for
 * NUI_SPLASH_MS (10s): `rcbench`, the role (`SERVO NODE`), the node's
 * name, `FIRMWARE <version>`, `JuWi made`, a bar along the foot that
 * shortens with the time left, and the button `MENU` of 200 x 52px at x 60,
 * y 164.  A tap on it opens MENU (node_srv_menu.h); it is the only way
 * into MENU.  The splash is a page (NSS_PG_SPLASH) the overview follows:
 *
 * | Event | Result |
 * | --- | --- |
 * | 10s without a tap | the overview |
 * | a tap on `MENU`, with or without a panel linked | MENU; BACK there goes to the overview |
 * | POWER is read and the rail or a port reads on, or a RAIL ON is under way, while other pages are unread | the overview at once, so RAIL OFF is at hand |
 * | the ARM card | covers the splash; it shows again when the card closes, if time is left |
 *
 * A panel linking does not end the splash: BOND needs MENU while a central
 * connects.  MENU stays open while a central connects.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "node_srv_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Show the splash from now on.
 * @param m   The model.
 * @param now The clock, ms.
 */
void nsp_start(nss_model_t *m, uint32_t now);

/**
 * @brief Time passes: the bar shortens; the splash ends at NUI_SPLASH_MS
 *        or when POWER reports the rail or a port on.
 * @param m   The model.
 * @param now The clock, ms; a wrap is handled.
 * @return true when the screen changed: the bar moved or the page changed.
 */
bool nsp_step(nss_model_t *m, uint32_t now);

/**
 * @brief The splash's `MENU` button.
 * @return The box, 200 x 52px.
 */
gfx_rect_t nsp_btn_rect(void);

/**
 * @brief The splash's hash, for a redraw when its text changed.
 * @param m The model.
 * @return The hash.
 */
uint32_t nsp_sum(const nss_model_t *m);

/**
 * @brief Draw the splash whole, bar included.
 * @param c The canvas.  @param m The model.
 */
void nsp_draw(gfx_canvas_t *c, const nss_model_t *m);

/**
 * @brief Draw the screen of an image whose servo role has no write gate
 *        (node_role_start()): the outputs stay off, and the node is flashed
 *        over USB.  It takes no touch and does not end.
 * @param c    The canvas.
 * @param lang RCNODE_LANG_*.
 */
void nsp_draw_refused(gfx_canvas_t *c, uint8_t lang);

/**
 * @brief Draw the bar alone.
 * @param c The canvas.  @param m The model.
 */
void nsp_draw_bar(gfx_canvas_t *c, const nss_model_t *m);

#ifdef __cplusplus
}
#endif
