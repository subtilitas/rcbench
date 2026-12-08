/**
 * @file node_rface.h
 * @brief The round node's faces without hardware: the Waveshare
 *        ESP32-S3-Touch-LCD-1.85's boot face, METER, EXTREMES, the ANGLE
 *        face, its own SETUP, CALIBRATE, the update and the power latch's
 *        messages, as scenes of the round GUI (shared/dial,
 *        dial_scene_t) that dk518_render_scene() draws at 360 x 360.
 *        Pure C, under the host suite (test_node_rface); drawn by
 *        node_rdisp.c and by tools/render_rnode.py.
 *
 * Input is the round GUI's: a tap on the left or right third of the glass
 * is a detent anticlockwise or clockwise (nrf_turn()), a tap in the middle
 * a PRESS (nrf_press()), the middle held 1,000ms a HOLD (nrf_hold())
 * (dial_rtouch.h).
 *
 * The boot face.  After the start the face shows, for NRF_BOOT_MS (10s),
 * the board, the role, the BLE (Bluetooth Low Energy) name, the firmware
 * and "JuWi made", the time left as a ring, and PRESS: SETUP.  A PRESS
 * opens SETUP; the end of the 10s or a link goes to METER in the POWER
 * role and to the ANGLE face in the ANGLE role.  SETUP is offered only
 * while no panel is linked.  In another role the boot face stays.
 *
 * ANGLE (node_aface.h).  The angle, the trailing edge's travel, the
 * hinge's state.  A PRESS opens SETUP while no panel is linked; a HOLD
 * asks for ZERO (NRF_ACT_ZERO), whose answer the caller hands back
 * (nrf_zero_done()) and the face shows for NAF_MSG_MS.
 *
 * METER.  Six cells as the knob's MOTOR & ESC: VOLT, CURR, PWR (the means
 * of the last frame, node_vmodel.h), USED in mAh and ENERGY in Wh (the
 * run's totals, node_graph.h), TEMP (the hottest TMP1075, "--" without
 * one).  Rings: the current against the INA228's full scale in force,
 * anticlockwise for a negative current; the voltage against the first
 * pack reading x 1.25; the power against their product.  A detent goes to
 * EXTREMES.
 *
 * EXTREMES.  Voltage, current and power highest (MAX) and lowest (MIN) as
 * six cells.  A PRESS resets all six and the run's mAh and Wh
 * (NRF_ACT_RESET); a detent goes back to METER.
 *
 * Every face but the update's carries the node's furniture: the title tag
 * (the node's NAME, else the role's word and the last 4 characters of the
 * BLE name, "POWER-3A10"), the pill PANEL while a panel is linked and
 * LOCAL otherwise (DIAL_PILL_WORD), the link bars from the link's RSSI
 * (received signal strength indication), the battery from the cell above
 * 1.00V, else USB.
 *
 * SETUP.  The knob's list: ROLE, NAME, INA228 ADDRESS, SHUNT, INA228
 * RANGE, LIGHT, I2C SCAN, SAVE in the POWER role; ROLE, NAME, NODE AXIS,
 * LENGTH, ARC SCALE, AUTO OFF, DIM AFTER, ORIENTATION (where the screen
 * turns, nrf_turns()), CALIBRATE, SAVE in the ANGLE role; ROLE, NAME, SAVE
 * in another.  The focused row's value stands under the list.  A detent moves
 * the focus, a PRESS opens the row, a HOLD leaves SETUP without saving
 * (NRF_ACT_LEAVE).  ROLE, INA228 ADDRESS (AUTO, 0x40 to 0x4F), INA228
 * RANGE (AUTO, FINE, COARSE) and LIGHT (OFF, POWER, TEMPERATURE) open a
 * choice list: a PRESS takes the focused value, a HOLD keeps the one
 * before.  SHUNT opens the value face, 50 to 10,000µΩ, a detent's step
 * 5µΩ under 200µΩ, 10µΩ under 1,000µΩ, 50µΩ under 5,000µΩ and 100µΩ
 * above.  NAME takes one character at a time: a detent steps through
 * END, A to Z, 0 to 9, "-", "_", "." and SPACE; a PRESS keeps the
 * character and moves on, a PRESS on END ends the name there; 16
 * characters end it too; spaces at either end are dropped.  I2C SCAN
 * runs the scan (NRF_ACT_SCAN) and lists the answering addresses, the
 * board's own parts named from the caller's table (nscan_part_t).  NODE
 * AXIS (X, Y), ARC SCALE (10, 20, 30, 45, 60, 90°), AUTO OFF (OFF, 5, 10,
 * 30min), DIM AFTER (OFF, 10, 30, 60s) and ORIENTATION (PORTRAIT, USB-C
 * LEFT, USB-C RIGHT; nst_vals_t's turn, saved with the node's values)
 * open a choice list.  LENGTH
 * opens the value face, 0 or 10 to 500mm (naf_len_turn()).  CALIBRATE runs
 * the 6 faces (NRF_ACT_CAL for each, nrf_cal_taken() each step, a PRESS on
 * a face taken goes on, NRF_ACT_CAL_SOLVE after the sixth and
 * nrf_cal_done() with the result; a HOLD ends it, NRF_ACT_CAL_END).  SAVE
 * hands the edited values and role to the caller (NRF_ACT_SAVE).
 * NRF_IDLE_MS (60s) without input in SETUP, CALIBRATE aside, or a link,
 * leaves it.  SETUP returns to METER in the POWER role, to the ANGLE face
 * in the ANGLE role and to the boot face in another.
 *
 * A hold's progress: on the ANGLE face and in SETUP the middle held
 * shows a ring that fills over the 1,000ms (naf_hold_ring()).
 *
 * The power latch's messages (nrf_scene_power()) take the screen over
 * every face in either role: the switch-off's warning and choice, BATTERY
 * EMPTY, SWITCHING OFF, ON USB.
 *
 * Texts: English or German (RCNODE_LANG_*); the words the ES3C28P's SETUP
 * shares come from ns_text() (node_setup.h), the knob's hints from
 * dial_text().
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
#include "node_scan.h"
#include "node_store.h"
#include "node_vmodel.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Timing, ms. @{ */
#define NRF_BOOT_MS 10000u  /**< the boot face, then METER */
#define NRF_IDLE_MS 60000u  /**< SETUP without input, then left */
/** @} */

/** @brief The face shown. */
typedef enum {
    NRF_BOOT = 0,  /**< the boot face */
    NRF_METER,     /**< the six readings */
    NRF_EXTREMES,  /**< the six highest and lowest */
    NRF_ANGLE,     /**< the ANGLE role's face */
    NRF_LIST,      /**< SETUP's list: this and the modes after are SETUP */
    NRF_PICK,      /**< a row's choice list */
    NRF_SHUNT,     /**< SHUNT's value face */
    NRF_NAME,      /**< NAME, one character at a time */
    NRF_SCAN,      /**< I2C SCAN's answers */
    NRF_LEN,       /**< LENGTH's value face */
    NRF_CAL,       /**< CALIBRATE: a face, or the result */
} nrf_mode_t;

/** @brief SETUP's rows in their order; each role has its own of them
 *         (nrf_rows()). */
typedef enum {
    NRF_ROW_ROLE = 0,  /**< ROLE: every role */
    NRF_ROW_NAME,      /**< NAME: every role */
    NRF_ROW_ADDR,      /**< INA228 ADDRESS: POWER */
    NRF_ROW_SHUNT,     /**< SHUNT: POWER */
    NRF_ROW_RANGE,     /**< INA228 RANGE: POWER */
    NRF_ROW_LIGHT,     /**< LIGHT: POWER */
    NRF_ROW_SCAN,      /**< I2C SCAN: POWER */
    NRF_ROW_AXIS,      /**< NODE AXIS: ANGLE */
    NRF_ROW_LEN,       /**< LENGTH: ANGLE */
    NRF_ROW_ARC,       /**< ARC SCALE: ANGLE */
    NRF_ROW_AUTO_OFF,  /**< AUTO OFF: ANGLE */
    NRF_ROW_DIM,       /**< DIM AFTER: ANGLE */
    NRF_ROW_TURN,      /**< ORIENTATION: ANGLE, where the screen turns
                            (nrf_turns()) */
    NRF_ROW_CAL,       /**< CALIBRATE: ANGLE */
    NRF_ROW_SAVE,      /**< SAVE: every role */
    NRF_ROW_N          /**< the count */
} nrf_row_t;

/** @brief What a step asks of the caller. */
typedef enum {
    NRF_ACT_NONE = 0,  /**< nothing */
    NRF_ACT_SCAN,      /**< run the I2C scan, then nrf_scan_done() */
    NRF_ACT_SAVE,      /**< store edit, take role_edit if it differs */
    NRF_ACT_LEAVE,     /**< SETUP left, nothing stored */
    NRF_ACT_RESET,     /**< reset the highest and lowest and the run */
    NRF_ACT_ZERO,      /**< the ANGLE face's ZERO, then nrf_zero_done() */
    NRF_ACT_CAL,       /**< gather CALIBRATE's face naf_cal_face(cal.step)
                            from now on */
    NRF_ACT_CAL_SOLVE, /**< solve the 6 faces, then nrf_cal_done() */
    NRF_ACT_CAL_END,   /**< CALIBRATE ended: stop gathering */
} nrf_act_t;

/** @brief The most roles ROLE offers. */
#define NRF_ROLES 4

/** @brief The faces' state. */
typedef struct {
    uint8_t    mode;       /**< nrf_mode_t */
    uint8_t    role;       /**< RCNODE_ROLE_* the node runs */
    uint8_t    role_edit;  /**< ROLE's value in SETUP */
    uint8_t    roles[NRF_ROLES]; /**< the roles ROLE offers */
    uint8_t    n_roles;    /**< their count */
    uint32_t   t_start;    /**< the boot face's start, ms */
    uint32_t   t_input;    /**< SETUP's last input, ms */
    nst_vals_t vals;       /**< the values in force */
    nst_vals_t edit;       /**< the values SETUP edits */
    uint8_t    row;        /**< the list's focus, an index into rows */
    uint8_t    pick;       /**< the choice list's focus */
    uint16_t   shunt;      /**< SHUNT's value on its face, µΩ */
    char       name[RCNODE_UNAME_MAX + 1u]; /**< NAME's text */
    uint8_t    cur;        /**< NAME's place, 0 to RCNODE_UNAME_MAX */
    uint8_t    ch;         /**< NAME's character, an index into the set */
    nscan_t    scan;       /**< the last scan */
    uint8_t    scan_row;   /**< I2C SCAN's focus */
    const nscan_part_t *parts; /**< the board's parts, or NULL */
    size_t     n_parts;    /**< their count */
    naf_set_t  aset;       /**< the ANGLE settings in force */
    naf_set_t  aedit;      /**< the ANGLE settings SETUP edits */
    uint16_t   len;        /**< LENGTH on its value face, mm */
    naf_cal_t  cal;        /**< CALIBRATE's progress */
    bool       msg;        /**< a ZERO's answer stands on the ANGLE face */
    uint8_t    zero;       /**< naf_zero_t of that answer */
    uint32_t   msg_ms;     /**< when it came */
    bool       turns;      /**< the board's screen turns: the ANGLE SETUP
                                offers ORIENTATION (nrf_turns()) */
} nrf_t;

/** @brief What the faces show of the node's readings and state. */
typedef struct {
    uint8_t     lang;      /**< RCNODE_LANG_* */
    nv_frame_t  f;         /**< the last frame's means, highest, lowest */
    bool        acc;       /**< the run's totals are known */
    int64_t     q_uc;      /**< the run's charge, µC */
    int64_t     e_mj;      /**< the run's energy, mJ */
    bool        temp_ok;   /**< a TMP1075 reading holds */
    int32_t     temp_mdeg; /**< the hottest, m°C */
    int32_t     fs_ma;     /**< the current's full scale, mA; 0 none */
    int32_t     v_ref_mv;  /**< the first pack reading, mV; 0 none */
    bool        linked;    /**< a panel is linked */
    bool        rssi_ok;   /**< rssi holds */
    int8_t      rssi;      /**< the link's RSSI, dBm */
    uint16_t    batt_mv;   /**< the cell, mV */
    const char *ble_name;  /**< the BLE name, "rcbench-pwr-3A10"; NULL or
                                "" before the BLE host knows it */
    const char *version;   /**< the firmware's version, "0.23.18" */
    const char *board;     /**< the board's line, "WAVESHARE 1.85" */
    naf_live_t  ang;       /**< the ANGLE role's readings */
    uint32_t    hold_ms;   /**< the middle held for a HOLD so far, ms
                                (dial_rtouch_held_ms()); 0 none */
} nrf_live_t;

/**
 * @brief The boot face at the start.
 * @param s       the state
 * @param vals    the values in force; SETUP starts its copy from them
 * @param role    RCNODE_ROLE_* the node runs
 * @param offered NCORE_ROLE_BIT() of each role the image offers
 * @param parts   the board's parts on the I2C bus, or NULL
 * @param n_parts their count
 * @param now_ms  the node's ms clock
 */
void nrf_init(nrf_t *s, const nst_vals_t *vals, uint8_t role,
              uint8_t offered, const nscan_part_t *parts, size_t n_parts,
              uint32_t now_ms);

/**
 * @brief Whether the board's screen turns: the ANGLE SETUP offers
 *        ORIENTATION (the Waveshare ESP32-C6-Touch-LCD-1.47).  nrf_init()
 *        clears it.
 * @param s  the state; NULL does nothing
 * @param on the screen turns
 */
void nrf_turns(nrf_t *s, bool on);

/**
 * @brief The values in force as the store holds them now: a NAME, an
 *        address or a shunt the panel or the console wrote reaches the
 *        title and the next SETUP.  While SETUP is open its copy stays.
 * @param s    the state; NULL does nothing
 * @param vals the values; NULL does nothing
 */
void nrf_vals(nrf_t *s, const nst_vals_t *vals);

/**
 * @brief Time passes: the boot face ends at NRF_BOOT_MS or with a link in
 *        the POWER role; SETUP ends after NRF_IDLE_MS without input or
 *        with a link.
 * @param s      the state
 * @param now_ms the clock
 * @param linked a panel is linked
 * @return NRF_ACT_LEAVE when SETUP ended, else NRF_ACT_NONE
 */
nrf_act_t nrf_tick(nrf_t *s, uint32_t now_ms, bool linked);

/**
 * @brief Detents: clockwise above 0.
 * @param s      the state
 * @param n      the detents
 * @param now_ms the clock
 */
void nrf_turn(nrf_t *s, int32_t n, uint32_t now_ms);

/**
 * @brief A PRESS.
 * @param s      the state
 * @param now_ms the clock
 * @param linked a panel is linked: the boot face opens no SETUP
 * @return what the caller does
 */
nrf_act_t nrf_press(nrf_t *s, uint32_t now_ms, bool linked);

/**
 * @brief A HOLD.
 * @param s      the state
 * @param now_ms the clock
 * @return what the caller does
 */
nrf_act_t nrf_hold(nrf_t *s, uint32_t now_ms);

/**
 * @brief The scan the caller ran for NRF_ACT_SCAN.
 * @param s the state
 * @param r its result
 */
void nrf_scan_done(nrf_t *s, const nscan_t *r);

/**
 * @brief Whether SETUP is open: one of its faces shows.
 * @param s the state
 * @return true from the PRESS on the boot face to SAVE or the leave
 */
bool nrf_in_setup(const nrf_t *s);

/**
 * @brief The ANGLE settings in force as the store holds them now; while
 *        SETUP is open its copy stays.
 * @param s   the state; NULL does nothing
 * @param set the settings; NULL does nothing
 */
void nrf_aset(nrf_t *s, const naf_set_t *set);

/**
 * @brief The answer to NRF_ACT_ZERO: the ANGLE face shows it for
 *        NAF_MSG_MS.
 * @param s      the state; NULL does nothing
 * @param res    naf_zero_t
 * @param now_ms the clock
 */
void nrf_zero_done(nrf_t *s, naf_zero_t res, uint32_t now_ms);

/**
 * @brief Whether CALIBRATE's face under way is taken: still for 2s.
 *        Called every step while CALIBRATE shows a face.
 * @param s     the state; outside CALIBRATE nothing happens
 * @param taken the face is taken
 */
void nrf_cal_taken(nrf_t *s, bool taken);

/**
 * @brief The answer to NRF_ACT_CAL_SOLVE: the result shows.
 * @param s     the state; outside CALIBRATE nothing happens
 * @param ok    the solve was accepted
 * @param g_mg  each face's calibrated |g| in the steps' order, mg; NULL
 *              shows none
 * @param saved the calibration is kept in NVS
 */
void nrf_cal_done(nrf_t *s, bool ok, const uint16_t g_mg[NAF_CAL_STEPS],
                  bool saved);

/**
 * @brief SETUP's rows in the role the node runs.
 * @param s   the state
 * @param out receives nrf_row_t values, NRF_ROW_N at most
 * @return their count
 */
unsigned nrf_rows(const nrf_t *s, uint8_t *out);

/**
 * @brief The current's full scale of an INA228 calibration: 163.84mV at
 *        ADCRANGE 0, 40.96mV at ADCRANGE 1, over the shunt.
 * @param shunt_uohm the shunt, µΩ; 0 gives 0
 * @param adcrange   0 or 1
 * @return mA
 */
int32_t nrf_fs_ma(uint32_t shunt_uohm, uint8_t adcrange);

/**
 * @brief An address's line on I2C SCAN: "0x20 TCA9554" for a part of the
 *        board's table, "0x40 INA228" and "0x48 TMP1075" from the scan's
 *        checks, else the address alone.
 * @param s    the state: the board's table
 * @param r    the scan
 * @param addr the address
 * @param buf  receives the line
 * @param n    its size, 24 or more
 */
void nrf_scan_line(const nrf_t *s, const nscan_t *r, uint8_t addr, char *buf,
                   size_t n);

/**
 * @brief The face the state shows: the boot face, METER, EXTREMES or a
 *        SETUP face, with the node's furniture.
 * @param s      the state
 * @param l      the readings and the node's state
 * @param now_ms the clock: the boot face's ring and seconds
 * @param out    receives the scene, cleared first
 */
void nrf_scene(const nrf_t *s, const nrf_live_t *l, uint32_t now_ms,
               dial_scene_t *out);

/**
 * @brief The node's title: its NAME, else the role's word and the BLE
 *        name's last 4 characters, "ANGLE-3A10".
 * @param s   the state
 * @param l   the readings
 * @param buf receives it
 * @param n   its size
 */
void nrf_title(const nrf_t *s, const nrf_live_t *l, char *buf, size_t n);

/**
 * @brief METER (node_rmeter.c): voltage, current and power, the run's mAh
 *        and Wh, the hottest TMP1075, and the rings of current, voltage
 *        and power.
 * @param s the scene, cleared by the caller
 * @param l the readings
 */
void nrf_meter(dial_scene_t *s, const nrf_live_t *l);

/**
 * @brief EXTREMES (node_rmeter.c): the highest and lowest voltage, current
 *        and power.
 * @param s the scene, cleared by the caller
 * @param l the readings
 */
void nrf_extremes(dial_scene_t *s, const nrf_live_t *l);

/**
 * @brief A power message of the latch as its face over every other, in
 *        either role (naf_power()), with the node's furniture.
 * @param out    receives the scene, cleared first
 * @param s      the state
 * @param l      the readings
 * @param o      the latch's output; o->msg is not NCORE_LM_NONE
 * @param now_ms the clock
 */
void nrf_scene_power(dial_scene_t *out, const nrf_t *s, const nrf_live_t *l,
                     const ncore_latch_out_t *o, uint32_t now_ms);

/**
 * @brief The update's face from the view's upd_* fields: the knob's face
 *        (dial_scene_update()) with the node's words, the BOOT key held
 *        1s accepts and no hold refuses.
 * @param out  receives the scene, cleared first
 * @param lang RCNODE_LANG_*
 * @param v    the view; upd is DIAL_UPD_ASK, DIAL_UPD_SEND or
 *             DIAL_UPD_DONE
 */
void nrf_scene_update(dial_scene_t *out, uint8_t lang,
                      const dial_face_view_t *v);

#ifdef __cplusplus
}
#endif
