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
 * Input is a tap on a target (nb_tap()) and a drag of whole rows on a list
 * (nb_scroll()); the display task finds the target on the page on screen
 * (nui_touch_step()).
 *
 * Home.  The boot screen shows for NB_BOOT_MS (10s) after the start: the
 * wordmark, the board, the role, the BLE (Bluetooth Low Energy) name and
 * the firmware, a bar of the time left, and SETUP while no panel is
 * linked.  Its end or a link goes to the role's home: POWER's reading
 * cards VOLT, CURR and PWR, the run's mAh and Wh and the hottest TMP1075,
 * with MAX/MIN and SETUP; ANGLE's DEFLECTION and TRAILING EDGE cards, the
 * hinge's state, with ZERO and SETUP.  Another role keeps the boot screen.
 * The ANGLE home hides ZERO and SETUP (nb_touch()): on the round 1.85 a
 * tap anywhere shows them, on the C6-1.47 a hold of NB_HOLD_MS (5s) with
 * a bar of its progress; they stand NB_BTN_MS (5s) after the last touch.
 * The touch that shows them presses nothing.
 * MAX/MIN shows the highest and lowest voltage, current and power and
 * RESET PEAKS (NRF_ACT_RESET).  ZERO asks for the screen's zero
 * (NRF_ACT_ZERO); nb_zero_done() hands its answer back as a notice of
 * NAF_MSG_MS.
 *
 * SETUP.  A tap on SETUP opens the hub while no panel is linked; while one
 * is, SETUP is dim and a tap shows SETUP ON THE PANEL.  The hub's tiles:
 * NODE (ROLE, NAME), SENSOR (INA228 ADDRESS, SHUNT, INA228 RANGE), LIGHT
 * and I2C SCAN in the POWER role; NODE, MOUNT (NODE AXIS, LENGTH, ARC
 * SCALE), SCREEN (DIM AFTER, AUTO OFF, and ORIENTATION where the screen
 * turns, nb_turns()) and CALIBRATE in the ANGLE role; NODE in another.  A
 * category's list has a row per setting, the value at the right; a tap
 * opens the row's popup list (ROLE, INA228 ADDRESS AUTO or 0x40 to 0x4F,
 * INA228 RANGE, LIGHT, NODE AXIS, ARC SCALE, DIM AFTER, AUTO OFF,
 * ORIENTATION), its keypad (SHUNT 50 to 10,000µΩ, LENGTH 0 or 10 to 500mm;
 * OK refuses a value outside and shows the range in amber) or its keyboard
 * (NAME: A to Z, 0 to 9, "-", "_", "." and SPACE, 16 characters, spaces at
 * either end dropped).  SAVE on the hub and on every list stores what
 * differs (NRF_ACT_SAVE), SAVED when nothing does.  The tag goes back: a
 * popup or a keypad to its list, a list to the hub, the hub home; from the
 * hub with changes UNSAVED CHANGES asks STAY, DISCARD (NRF_ACT_LEAVE) or
 * SAVE.  NB_IDLE_MS (60s) without a tap, CALIBRATE aside, or a link
 * leaves SETUP without saving (NRF_ACT_LEAVE).  I2C SCAN runs the scan
 * (NRF_ACT_SCAN) on opening and on AGAIN.
 *
 * CALIBRATE.  Six step screens: STEP n / 6, the face to put up, a bar of
 * the 2s held still, the spread; a face taken shows its |g| and NEXT
 * lights.  NEXT asks for the next face (NRF_ACT_CAL) and after the sixth
 * the solve (NRF_ACT_CAL_SOLVE); BACK gathers the face before again
 * (NRF_ACT_CAL); the tag ends CALIBRATE (NRF_ACT_CAL_END) and keeps the
 * calibration before.  The result: |g| of each face, ACCEPTED and SAVED or
 * REFUSED, with DONE (and AGAIN after REFUSED).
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
#define NB_BTN_MS  5000u   /**< the ANGLE home's ZERO and SETUP stand this
                                long after the last touch */
#define NB_HOLD_MS 5000u   /**< the C6-1.47's hold that shows them */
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
#define NB_A_BACK     1u  /**< the tag */
#define NB_A_SETUP    2u  /**< SETUP */
#define NB_A_PEAKS    3u  /**< MAX/MIN */
#define NB_A_RESET    4u  /**< RESET PEAKS */
#define NB_A_ZERO     5u  /**< ZERO */
#define NB_A_SAVE     6u  /**< SAVE */
#define NB_A_CANCEL   7u  /**< CANCEL */
#define NB_A_OK       8u  /**< OK */
#define NB_A_DEL      9u  /**< DEL */
#define NB_A_CLR      10u /**< CLR */
#define NB_A_PAGE     11u /**< the keyboard's next page */
#define NB_A_NEXT     12u /**< CALIBRATE's NEXT */
#define NB_A_PREV     13u /**< CALIBRATE's BACK */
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
    NB_N_SETUP_PANEL, /**< SETUP ON THE PANEL */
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
    uint8_t    top;        /**< the list's first row shown */
    uint8_t    ptop;       /**< the popup's first choice shown */
    char       buf[RCNODE_UNAME_MAX + 1u]; /**< keypad's or keyboard's text */
    uint8_t    kpage;      /**< the keyboard's page */
    uint8_t    cur;        /**< the C6-1.47's NAME cursor, 0 to
                                RCNODE_UNAME_MAX - 1 */
    bool       bad;        /**< the keypad's OK was refused */
    nscan_t    scan;       /**< the last scan */
    uint8_t    stop;       /**< I2C SCAN's first row shown */
    const nscan_part_t *parts; /**< the board's parts, or NULL */
    size_t     n_parts;    /**< their count */
    naf_cal_t  cal;        /**< CALIBRATE's progress */
    uint8_t    note;       /**< nb_note_t standing */
    uint32_t   note_ms;    /**< when it came; it stands NAF_MSG_MS */
    uint8_t    hinge;      /**< the ANGLE home's hinge band on show,
                                0 OK (nb_hinge()) */
    bool       btn_on;     /**< the ANGLE home shows ZERO and SETUP */
    uint32_t   btn_until;  /**< until then, ms: NB_BTN_MS after the last
                                touch */
    bool       t_down;     /**< a finger was on the glass at the last
                                nb_touch() */
    bool       holding;    /**< the C6-1.47's hold that shows them runs */
    uint32_t   hold_t0;    /**< when it began, ms */
    bool       eat;        /**< the gesture under way showed them: its
                                tap goes nowhere */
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
 * @brief Time passes: the boot screen ends; SETUP ends after NB_IDLE_MS
 *        without a tap (CALIBRATE aside) or with a link; a notice ends.
 * @param s      the state
 * @param now_ms the clock
 * @param linked a panel is linked
 * @return NRF_ACT_LEAVE when SETUP ended, NRF_ACT_CAL_END when CALIBRATE
 *         did with it, else NRF_ACT_NONE
 */
nrf_act_t nb_tick(nb_t *s, uint32_t now_ms, bool linked);

/**
 * @brief A tap on a target of the page on screen.
 * @param s      the state
 * @param act    the target's action (NB_A_*)
 * @param off    the target takes no tap: only its notice
 * @param now_ms the clock
 * @param linked a panel is linked
 * @return what the caller does
 */
nrf_act_t nb_tap(nb_t *s, uint16_t act, bool off, uint32_t now_ms,
                 bool linked);

/**
 * @brief One read of the glass, before its tap goes to nb_tap(): the
 *        ANGLE home's ZERO and SETUP.  Hidden, a finger's touch shows them
 *        on the round 1.85 (NUI_GEO_ROUND); on the C6-1.47 (NUI_GEO_PORT,
 *        NUI_GEO_LAND) a hold of NB_HOLD_MS does, a release before it
 *        shows nothing.  Shown, each read with a finger down keeps them
 *        NB_BTN_MS more; with none they hide NB_BTN_MS after the last.  A
 *        touch on another screen counts as a touch: home shows them
 *        NB_BTN_MS after it.  While another page covers the home (a
 *        power popup, the update's screen) a touch is that page's: it
 *        shows nothing, a hold under way ends, and the touch counts as one
 *        on another screen.
 * @param s       the state; NULL gives false
 * @param down    a finger is on the glass
 * @param covered another page is drawn over the home
 * @param now_ms  the clock
 * @return true while the gesture under way is the one that showed them,
 *         or a hold: the caller drops its tap
 */
bool nb_touch(nb_t *s, bool down, bool covered, uint32_t now_ms);

/**
 * @brief Whether the ANGLE home shows ZERO and SETUP.
 * @param s      the state
 * @param now_ms the clock
 * @return true while they stand
 */
bool nb_btns_shown(const nb_t *s, uint32_t now_ms);

/**
 * @brief The C6-1.47's hold that shows them, so far.
 * @param s      the state
 * @param now_ms the clock
 * @return permille of NB_HOLD_MS; 0 without a hold
 */
uint16_t nb_hold_pm(const nb_t *s, uint32_t now_ms);

/**
 * @brief A drag of whole rows on the screen's list.
 * @param s      the state
 * @param rows   above 0 the list moves on
 * @param now_ms the clock
 */
void nb_scroll(nb_t *s, int32_t rows, uint32_t now_ms);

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
