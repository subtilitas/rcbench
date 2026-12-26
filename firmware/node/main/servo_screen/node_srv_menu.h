/**
 * @file node_srv_menu.h
 * @brief The servo node's MENU and its pages NODE INFO, LANGUAGE and
 *        BRIGHTNESS: their buttons, what a touch on each does, and their
 *        drawing under the band.  Pure C, under the host suite
 *        (test_node_srv_menu).
 *
 * The splash's button MENU opens MENU (node_srv_spl.h); nothing else
 * does.  Every page has BACK at the foot's left (96 x 48px, as the display
 * node's SETUP has it): MENU goes back to the overview, BOND, NODE INFO,
 * LANGUAGE and BRIGHTNESS to MENU.  Every action is a button with its word
 * on it, at least NSS_TAP_MIN (48px) tall; the pages sit under the band,
 * which keeps the link and the state pill:
 *
 * | Page | Button | Does |
 * | --- | --- | --- |
 * | MENU | `BOND >` | opens BOND (node_srv_bscr.h), on the tap |
 * | MENU | `NODE INFO >` | opens NODE INFO, on the tap |
 * | MENU | `LANGUAGE >` | opens LANGUAGE, on the tap; the choice under the word |
 * | MENU | `BRIGHTNESS >` | opens BRIGHTNESS, on the tap; the level under the word |
 * | MENU | `RESET PEAKS`, HOLD 2s | every channel's peak reset, once |
 * | MENU | `RESTART`, HOLD 2s | the node restarts; grey, with its reason, unless SAFE with the rail and every port off and the IOmcu read (nsm_restart_ok()) |
 * | LANGUAGE | `FROM THE PANEL`, `ENGLISH`, `DEUTSCH` | that choice, on the tap |
 * | BRIGHTNESS | `-`, `+` | one step of 25%, on the tap; grey at 25% and at 100% |
 *
 * NODE INFO shows, read only: the name, the firmware, the board, the
 * node's address, the IOmcu's protocol, the link, the language and
 * IOMCU HEARTBEAT: SEEN when the IOmcu's STATUS is read and its FAULTS bit 4
 * (LINK_FAULT_HEARTBEAT) is clear, NOT SEEN with the bit set, `---` while
 * STATUS is not read or the IOmcu is lost (node_srv_hb_seen()).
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

/** @brief MENU's buttons, 2 a row, 3 rows. */
typedef enum {
    NSM_B_BOND = 0,  /**< BOND > */
    NSM_B_INFO,      /**< NODE INFO > */
    NSM_B_LANG,      /**< LANGUAGE > */
    NSM_B_BRIGHT,    /**< BRIGHTNESS > */
    NSM_B_PEAKS,     /**< RESET PEAKS, HOLD 2s */
    NSM_B_RESTART,   /**< RESTART, HOLD 2s */
    NSM_B_COUNT,     /**< the count */
} nsm_btn_t;

/** @brief BRIGHTNESS's buttons. */
typedef enum {
    NSM_BR_DOWN = 0, /**< - */
    NSM_BR_UP,       /**< + */
    NSM_BR_COUNT,    /**< the count */
} nsm_bright_btn_t;

/** @brief The layout, screen px. @{ */
#define NSM_COL_W   154  /**< MENU: a button's width */
#define NSM_ROW_H    48  /**< MENU: its height */
#define NSM_ROW_Y0   28  /**< MENU: the first row's top */
#define NSM_PITCH    52  /**< MENU: between rows' tops */
#define NSM_L_H      48  /**< LANGUAGE: a choice's height */
#define NSM_L_PITCH  52  /**< LANGUAGE: between choices' tops */
#define NSM_BR_W     96  /**< BRIGHTNESS: - and +, wide */
#define NSM_BR_H     80  /**< BRIGHTNESS: and tall */
#define NSM_BR_Y     70  /**< BRIGHTNESS: their top */
/** @} */

/**
 * @brief Whether the node may restart: SAFE, the IOmcu read, the rail off
 *        and not asked for, and every port off.
 * @param m The model.
 * @return true when RESTART's hold acts.
 */
bool nsm_restart_ok(const nss_model_t *m);

/**
 * @brief A button's box on a page.
 * @param page nss_page_t: NSS_PG_MENU (nsm_btn_t), NSS_PG_LANG
 *             (nss_lang_set_t) or NSS_PG_BRIGHT (nsm_bright_btn_t).
 * @param b    The button.
 * @return The box; empty for another page or a button out of range.
 */
gfx_rect_t nsm_btn_rect(uint8_t page, int b);

/**
 * @brief What a hold of a press on a page would do.
 * @param m The model.  @param x Screen px.  @param y Screen px.
 * @return nss_hold_t.
 */
uint8_t nsm_hold_on(const nss_model_t *m, int x, int y);

/**
 * @brief An event on MENU, NODE INFO, LANGUAGE or BRIGHTNESS, under the
 *        band.
 * @param m  The model.  @param ev The event.
 * @param x  Where the press started.  @param y Where.
 * @param k  Receives NSS_ACT_GO's page, NSS_ACT_LANG's choice or
 *           NSS_ACT_BRIGHT's new level.
 * @return The action.
 */
nss_act_t nsm_act(const nss_model_t *m, nss_ev_t ev, int x, int y, int *k);

/**
 * @brief The page's hash, for a redraw when what it shows changed.
 * @param m The model.
 * @return The hash.
 */
uint32_t nsm_sum(const nss_model_t *m);

/**
 * @brief Draw MENU, NODE INFO, LANGUAGE or BRIGHTNESS under the band.
 * @param c The canvas.  @param m The model.
 */
void nsm_draw(gfx_canvas_t *c, const nss_model_t *m);

/**
 * @brief Draw BACK at the foot's left: grey face, `BACK` in white; the
 *        face turns blue while it is pressed, the word dim when BACK does
 *        not act (nss_back_ok()).
 * @param c The canvas.  @param m The model.
 */
void nsm_draw_back(gfx_canvas_t *c, const nss_model_t *m);

/**
 * @brief The band's title for the page shown.
 * @param m The model.
 * @return SERVO NODE, SERVO NODE(9x) with board 4, MENU, BOND, NODE INFO, LANGUAGE or BRIGHTNESS.
 */
const char *nsm_title(const nss_model_t *m);

#ifdef __cplusplus
}
#endif
