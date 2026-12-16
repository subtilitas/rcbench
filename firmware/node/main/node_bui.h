/**
 * @file node_bui.h
 * @brief The touch node's screens in the bench's menu style, without
 *        hardware: the boot screen, the POWER home and MAX/MIN, the ANGLE
 *        home, the SETUP hub with its lists, popup lists, keypad and
 *        keyboard, I2C SCAN, CALIBRATE's step screens, UNSAVED CHANGES,
 *        and the power and update popups, as pages of the bench's parts
 *        (nui.h) on the board's frame.  Pure C, under the host suite
 *        (test_node_bui, test_node_bui_nav); drawn by node_rdisp.c and by
 *        tools/render_rnode.py.
 *
 * Input is a tap on a target (nb_tap()); the display task finds the target
 * on the page on screen (nui_touch_step()).  No screen takes a drag, a
 * hold or a hidden tap zone: a list longer than its room has a PAGE button
 * for the next rows.
 *
 * Every screen with a way back has BACK as the first button of the strip,
 * the bottom left (96px of the display node's foot row on the C6-1.47's
 * 172px, 78px on the round 1.85), and its words and colours are the display
 * node's: BACK, PAGE n, SAVE, AGAIN, OK; a grey key face, SAVE and OK on
 * the blue of the choice in force, amber for a refusal (nui_color()).
 * Every target is 56px (the round 1.85) or 70px (the C6-1.47) high or
 * more, over the 48px of the display node and the servo node.
 *
 * The boot screen.  After every power-on and restart it shows for
 * NB_BOOT_MS (10s): `rcbench`, the role (`POWER NODE`, `ANGLE NODE`), the
 * node's name, `FIRMWARE <version>`, `JuWi made`, a bar that shortens with
 * the time left and the button SETUP, 240 x 56px on the round 1.85.  SETUP
 * opens from that button alone, whether a panel is linked or not; it is
 * the only way into SETUP.  The end of the 10s goes to the role's home:
 * POWER's reading cards VOLT, CURR and PWR, the run's mAh and Wh and the
 * hottest TMP1075, with MAX/MIN; ANGLE's DEFLECTION and TRAILING EDGE
 * cards, the hinge's state, with ZERO.  A link changes neither the 10s nor
 * the button.  Another role keeps the boot screen and its SETUP.  MAX/MIN
 * shows the highest and lowest voltage, current and power, BACK and RESET
 * (NRF_ACT_RESET).  ZERO asks for the screen's zero (NRF_ACT_ZERO) and is
 * always on the ANGLE home; nb_zero_done() hands its answer back as a
 * notice of NAF_MSG_MS.
 *
 * SETUP.  The hub's tiles: NODE (ROLE, NAME), SENSOR (INA228 ADDRESS,
 * SHUNT, INA228 RANGE), LIGHT and I2C SCAN in the POWER role; NODE, MOUNT
 * (NODE AXIS, LENGTH, ARC SCALE), SCREEN (DIM AFTER, AUTO OFF, and
 * ORIENTATION where the screen turns, nb_turns()) and CALIBRATE in the
 * ANGLE role; NODE in another.  A category's list has a row per setting,
 * the value at the right; a tap opens the row's popup list (ROLE, INA228
 * ADDRESS AUTO or 0x40 to 0x4F, INA228 RANGE, LIGHT, NODE AXIS, ARC SCALE,
 * DIM AFTER, AUTO OFF, ORIENTATION), its keypad (SHUNT 50 to 10,000µΩ,
 * LENGTH 0 or 10 to 500mm; OK refuses a value outside and shows the range
 * in amber) or its keyboard (NAME: A to Z, 0 to 9, "-", "_", "." and
 * SPACE, 16 characters, spaces at either end dropped).  SAVE on the hub and
 * on every list stores what differs (NRF_ACT_SAVE), SAVED when nothing
 * does.  BACK goes back one screen: a popup, a keypad or a keyboard to its
 * list, a list to the hub, I2C SCAN and CALIBRATE to the hub; from the hub
 * with changes UNSAVED CHANGES asks STAY, DISCARD (NRF_ACT_LEAVE) or SAVE,
 * without changes the hub leaves SETUP (NRF_ACT_LEAVE).  NB_IDLE_MS (60s)
 * without a tap, CALIBRATE aside, leaves SETUP without saving
 * (NRF_ACT_LEAVE); a link that comes or goes does not.  I2C SCAN runs the
 * scan (NRF_ACT_SCAN) on opening and on AGAIN.
 *
 * CALIBRATE.  Six step screens: STEP n / 6, the face to put up, a bar of
 * the 2s held still, the spread; a face taken shows its |g| and NEXT
 * lights.  NEXT asks for the next face (NRF_ACT_CAL) and after the sixth
 * the solve (NRF_ACT_CAL_SOLVE); BACK ends CALIBRATE (NRF_ACT_CAL_END) and
 * keeps the calibration before.  The result: |g| of each face, ACCEPTED and
 * SAVED or REFUSED, with DONE (and AGAIN after REFUSED).
 *
 * Texts: English or German (RCNODE_LANG_*), from the table's DIAL_N_*
 * entries (shared/text) and the display node's SETUP words (ns_text()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dial_face.h"
#include "ncore_latch.h"
#include "node_aface.h"
#include "node_rface.h"
#include "node_scan.h"
#include "node_store.h"
#include "nui.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Timing, ms. @{ */
#define NB_BOOT_MS 10000u  /**< the boot screen, then home */
#define NB_IDLE_MS 60000u  /**< SETUP without a tap, then left */
/** @} */

/** @brief The screens. */
typedef enum {
    NB_BOOT = 0, /**< the boot screen */
    NB_HOME,     /**< the role's home */
    NB_PEAKS,    /**< MAX/MIN */
    NB_HUB,      /**< SETUP's hub: this and the screens after are SETUP */
    NB_LIST,     /**< a category's list */
    NB_PICK,     /**< a row's popup list */
    NB_PAD,      /**< a row's keypad */
    NB_KEYS,     /**< NAME's keyboard */
    NB_SCAN,     /**< I2C SCAN */
    NB_CAL,      /**< CALIBRATE */
    NB_LEAVE,    /**< UNSAVED CHANGES */
} nb_screen_t;

/** @brief The hub's tiles. */
typedef enum {
    NB_T_NODE = 0, /**< ROLE, NAME */
    NB_T_SENSOR,   /**< INA228 ADDRESS, SHUNT, INA228 RANGE */
    NB_T_LIGHT,    /**< LIGHT */
    NB_T_SCAN,     /**< I2C SCAN */
    NB_T_MOUNT,    /**< NODE AXIS, LENGTH, ARC SCALE */
    NB_T_SCREEN,   /**< DIM AFTER, AUTO OFF, ORIENTATION */
    NB_T_CAL,      /**< CALIBRATE */
    NB_T_N
} nb_tile_t;

/** @brief The targets' actions.  A tile's is NB_A_TILE + nb_tile_t, a
 *  list's row NB_A_ROW + its index, a popup's choice NB_A_OPT + its
 *  index, a key's NB_A_CHAR + its character. @{ */
#define NB_A_BACK     1u  /**< BACK, the strip's first button */
#define NB_A_SETUP    2u  /**< the boot screen's SETUP */
#define NB_A_PEAKS    3u  /**< MAX/MIN */
#define NB_A_RESET    4u  /**< RESET PEAKS */
#define NB_A_ZERO     5u  /**< ZERO */
#define NB_A_SAVE     6u  /**< SAVE */
#define NB_A_MORE     7u  /**< PAGE n: a list's next rows */
#define NB_A_OK       8u  /**< OK */
#define NB_A_DEL      9u  /**< DEL */
#define NB_A_CLR      10u /**< CLR */
#define NB_A_PAGE     11u /**< the keyboard's next page */
#define NB_A_NEXT     12u /**< CALIBRATE's NEXT */
#define NB_A_AGAIN    14u /**< AGAIN */
#define NB_A_DONE     15u /**< DONE */
#define NB_A_STAY     16u /**< UNSAVED CHANGES: STAY */
#define NB_A_DISCARD  17u /**< UNSAVED CHANGES: DISCARD */
#define NB_A_OFF      18u /**< the power popup's OFF */
#define NB_A_KEEP     19u /**< the power popup's KEEP ON */
#define NB_A_MINUS    20u /**< the C6-1.47's -: value or character down */
#define NB_A_PLUS     21u /**< the C6-1.47's +: value or character up */
#define NB_A_LEFT     22u /**< the C6-1.47's <: NAME's cursor left */
#define NB_A_RIGHT    23u /**< the C6-1.47's >: NAME's cursor right */
#define NB_A_TILE     0x100u /**< + nb_tile_t */
#define NB_A_ROW      0x200u /**< + the row's index */
#define NB_A_OPT      0x300u /**< + the choice's index */
#define NB_A_CHAR     0x400u /**< + the key's character */
/** @} */

/** @brief The notices a home or a SETUP screen shows for NAF_MSG_MS. */
typedef enum {
    NB_N_NONE = 0,    /**< none */
    NB_N_ZERO_SET,    /**< ZERO SET, THIS SCREEN ONLY, NOT SAVED */
    NB_N_ZERO_PANEL,  /**< ZERO ON THE PANEL */
    NB_N_ZERO_NONE,   /**< ZERO refused: no fresh frame, NO SENSOR */
    NB_N_SAVED,       /**< SAVED */
    NB_N_ZERO_WARM,   /**< ZERO refused: ZERO AFTER WARM-UP */
} nb_note_t;

/** @brief The keyboard's pages: A to N; O to Z, "-" and "_"; 0 to 9, "."
 *         and SPACE. */
#define NB_KPAGES 3u

/** @brief The most rows a category holds. */
#define NB_ROWS 4u

/** @brief The node's readings and state the pages show. */
typedef nrf_live_t nb_live_t;

/** @brief The screens' state. */
typedef struct {
    uint8_t    scr;        /**< nb_screen_t */
    uint8_t    geo;        /**< nui_geo_t of the board's screen */
    uint8_t    role;       /**< RCNODE_ROLE_* the node runs */
    uint8_t    role_edit;  /**< ROLE's value in SETUP */
    uint8_t    roles[NRF_ROLES]; /**< the roles ROLE offers */
    uint8_t    n_roles;    /**< their count */
    bool       turns;      /**< the screen turns: SCREEN has ORIENTATION */
    uint32_t   t_start;    /**< the boot screen's start, ms */
    uint32_t   t_input;    /**< SETUP's last tap, ms */
    nst_vals_t vals;       /**< the values in force */
    nst_vals_t edit;       /**< the values SETUP edits */
    naf_set_t  aset;       /**< the ANGLE settings in force */
    naf_set_t  aedit;      /**< the ANGLE settings SETUP edits */
    uint8_t    tile;       /**< nb_tile_t of the list open */
    uint8_t    row;        /**< nrf_row_t of the popup or keypad open */
    uint8_t    top;        /**< the list's first row shown: a page's start */
    uint8_t    ptop;       /**< the popup's first choice shown: a page's start */
    char       buf[RCNODE_UNAME_MAX + 1u]; /**< keypad's or keyboard's text */
    uint8_t    kpage;      /**< the keyboard's page */
    uint8_t    cur;        /**< the C6-1.47's NAME cursor, 0 to
                                RCNODE_UNAME_MAX - 1 */
    bool       bad;        /**< the keypad's OK was refused */
    nscan_t    scan;       /**< the last scan */
    uint8_t    stop;       /**< I2C SCAN's first row shown: a page's start */
    const nscan_part_t *parts; /**< the board's parts, or NULL */
    size_t     n_parts;    /**< their count */
    naf_cal_t  cal;        /**< CALIBRATE's progress */
    uint8_t    note;       /**< nb_note_t standing */
    uint32_t   note_ms;    /**< when it came; it stands NAF_MSG_MS */
    uint8_t    hinge;      /**< the ANGLE home's hinge band on show,
                                0 OK (nb_hinge()) */
} nb_t;

/**
 * @brief The boot screen at the start.
 * @param s       the state
 * @param vals    the values in force
 * @param role    RCNODE_ROLE_* the node runs
 * @param offered NCORE_ROLE_BIT() of each role the image offers
 * @param parts   the board's parts on the I2C bus, or NULL
 * @param n_parts their count
 * @param geo     nui_geo_t of the board's screen
 * @param now_ms  the node's ms clock
 */
void nb_init(nb_t *s, const nst_vals_t *vals, uint8_t role, uint8_t offered,
             const nscan_part_t *parts, size_t n_parts, uint8_t geo,
             uint32_t now_ms);

/**
 * @brief Whether the board's screen turns: SCREEN offers ORIENTATION.
 * @param s  the state; NULL does nothing
 * @param on the screen turns
 */
void nb_turns(nb_t *s, bool on);

/**
 * @brief Keep the hinge's band the ANGLE home shows: a band changes only
 *        when the quality q passes its threshold by NB_HINGE_HYST, so a
 *        q that wanders across 0.87g or 0.50g holds the band.  Call it
 *        after each page built from the same readings (nb_page()).
 * @param s the state; NULL does nothing
 * @param l the readings; no sensor keeps the band
 */
void nb_hinge(nb_t *s, const nb_live_t *l);

/**
 * @brief The frame the screens are built for, where the board's screen
 *        turns (the C6-1.47: NUI_GEO_PORT or NUI_GEO_LAND).
 * @param s   the state; NULL does nothing
 * @param geo nui_geo_t
 */
void nb_frame(nb_t *s, uint8_t geo);

/**
 * @brief Whether the screen on show is drawn turned when ORIENTATION
 *        turns the screen: the boot screen, the home and CALIBRATE.
 *        SETUP's hub, its lists, popups and keys draw unturned.
 * @param s the state
 * @return true when it turns
 */
bool nb_turnable(const nb_t *s);

/**
 * @brief The turn the screen on show draws in: ORIENTATION in force on
 *        the boot screen and the home; on CALIBRATE the turn held at its
 *        start (naf_cal_t's turn), so its steps' names, its frame and its
 *        targets stay for the whole run; NST_TURN_NONE elsewhere and
 *        where the screen does not turn (nb_turns()).
 * @param s the state; NULL reads as NST_TURN_NONE
 * @return NST_TURN_*
 */
uint8_t nb_turn(const nb_t *s);

/**
 * @brief The values in force as the store holds them now; while SETUP is
 *        open its copy stays.
 * @param s    the state; NULL does nothing
 * @param vals the values; NULL does nothing
 */
void nb_vals(nb_t *s, const nst_vals_t *vals);

/**
 * @brief The ANGLE settings in force as the store holds them now; while
 *        SETUP is open its copy stays.
 * @param s   the state; NULL does nothing
 * @param set the settings; NULL does nothing
 */
void nb_aset(nb_t *s, const naf_set_t *set);

/**
 * @brief Time passes: the boot screen ends after NB_BOOT_MS; SETUP ends
 *        after NB_IDLE_MS without a tap (CALIBRATE aside); a notice ends.
 *        A link changes none of these.
 * @param s      the state
 * @param now_ms the clock
 * @return NRF_ACT_LEAVE when SETUP ended, NRF_ACT_CAL_END when CALIBRATE
 *         did with it, else NRF_ACT_NONE
 */
nrf_act_t nb_tick(nb_t *s, uint32_t now_ms);

/**
 * @brief A tap on a target of the page on screen.
 * @param s      the state
 * @param act    the target's action (NB_A_*)
 * @param off    the target takes no tap
 * @param now_ms the clock
 * @return what the caller does
 */
nrf_act_t nb_tap(nb_t *s, uint16_t act, bool off, uint32_t now_ms);

/**
 * @brief The rows a page of the screen's list shows, and the PAGE button's
 *        number.  The category list and the popup list take the strip's
 *        rows above BACK and SAVE when they need a PAGE button.
 * @param s    the state
 * @param n    the list's rows; 0 gives 0
 * @param page receives the number the PAGE button shows (the next page, 1
 *             to the page count); NULL skips it
 * @return the rows a page shows, at least 1; 0 for no list on screen
 */
unsigned nb_page_rows(const nb_t *s, unsigned n, unsigned *page);

/**
 * @brief Whether SETUP is open.
 * @param s the state
 * @return true from the hub to the leave
 */
bool nb_in_setup(const nb_t *s);

/**
 * @brief The scan the caller ran for NRF_ACT_SCAN.
 * @param s the state
 * @param r its result
 */
void nb_scan_done(nb_t *s, const nscan_t *r);

/**
 * @brief The answer to NRF_ACT_ZERO, a notice for NAF_MSG_MS.
 * @param s      the state; NULL does nothing
 * @param res    naf_zero_t
 * @param now_ms the clock
 */
void nb_zero_done(nb_t *s, naf_zero_t res, uint32_t now_ms);

/**
 * @brief Whether CALIBRATE's face under way is taken.
 * @param s     the state; outside CALIBRATE nothing happens
 * @param taken the face is taken
 */
void nb_cal_taken(nb_t *s, bool taken);

/**
 * @brief The answer to NRF_ACT_CAL_SOLVE: the result shows.
 * @param s     the state; outside CALIBRATE nothing happens
 * @param ok    the solve was accepted
 * @param g_mg  each face's calibrated |g| in the steps' order, mg; NULL none
 * @param saved the calibration is kept in NVS
 */
void nb_cal_done(nb_t *s, bool ok, const uint16_t g_mg[NAF_CAL_STEPS],
                 bool saved);

/**
 * @brief CALIBRATE could not start (the console gathers): back to the hub.
 * @param s the state; NULL does nothing
 */
void nb_cal_abort(nb_t *s);

/**
 * @brief Whether the values SETUP edits differ from those in force.
 * @param s the state
 * @return true when SAVE has something to store
 */
bool nb_dirty(const nb_t *s);

/**
 * @brief The node's title: its NAME, else the role's word and the BLE
 *        name's last 4 characters, "ANGLE-3A10".
 * @param s   the state
 * @param l   the readings
 * @param buf receives it
 * @param n   its size
 */
void nb_title(const nb_t *s, const nb_live_t *l, char *buf, size_t n);

/**
 * @brief The page the state shows.
 * @param s      the state
 * @param l      the readings
 * @param now_ms the clock
 * @param p      receives the page
 */
void nb_page(const nb_t *s, const nb_live_t *l, uint32_t now_ms,
             nui_page_t *p);

/**
 * @brief A power message of the latch as a popup over every screen: the
 *        switch-off's warning (blinking), SWITCH OFF? with OFF and KEEP ON
 *        (NB_A_OFF, NB_A_KEEP), BATTERY EMPTY, SWITCHING OFF, ON USB.
 * @param s      the state
 * @param l      the readings
 * @param o      the latch's output; o->msg is not NCORE_LM_NONE
 * @param now_ms the clock: the warning's blink
 * @param p      receives the page
 */
void nb_page_power(const nb_t *s, const nb_live_t *l,
                   const ncore_latch_out_t *o, uint32_t now_ms,
                   nui_page_t *p);

/**
 * @brief The update's popup: from and to, HOLD BOOT TO ACCEPT with the
 *        seconds left, the transfer's share, RESTARTING.
 * @param geo  nui_geo_t
 * @param lang RCNODE_LANG_*
 * @param v    the view; upd is DIAL_UPD_ASK, DIAL_UPD_SEND or DIAL_UPD_DONE
 * @param p    receives the page
 */
void nb_page_update(uint8_t geo, uint8_t lang, const dial_face_view_t *v,
                    nui_page_t *p);

#ifdef __cplusplus
}
#endif
