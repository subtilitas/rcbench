/**
 * @file node_rface.h
 * @brief What the touch-face board's screens (node_bui.h) and its display
 *        task (node_rdisp.c) share: SETUP's rows, the actions a tap asks
 *        of the caller, the readings the screens show, the INA228's full
 *        scale and an I2C SCAN line.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "node_aface.h"
#include "node_scan.h"
#include "node_store.h"
#include "node_vmodel.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief SETUP's rows; each role has its own of them (nb_tile_rows()). */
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
    NRF_ROW_CAL,       /**< CALIBRATE: ANGLE */
    NRF_ROW_SAVE,      /**< SAVE: every role */
    NRF_ROW_N          /**< the count */
} nrf_row_t;

/** @brief What a step asks of the caller. */
typedef enum {
    NRF_ACT_NONE = 0,  /**< nothing */
    NRF_ACT_SCAN,      /**< run the I2C scan, then nb_scan_done() */
    NRF_ACT_SAVE,      /**< store edit, take role_edit if it differs */
    NRF_ACT_LEAVE,     /**< SETUP left, nothing stored */
    NRF_ACT_RESET,     /**< reset the highest and lowest and the run */
    NRF_ACT_ZERO,      /**< the ANGLE face's ZERO, then nb_zero_done() */
    NRF_ACT_CAL,       /**< gather CALIBRATE's face naf_cal_face(cal.step)
                            from now on */
    NRF_ACT_CAL_SOLVE, /**< solve the 6 faces, then nb_cal_done() */
    NRF_ACT_CAL_END,   /**< CALIBRATE ended: stop gathering */
} nrf_act_t;

/** @brief The most roles ROLE offers. */
#define NRF_ROLES 4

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
    uint16_t    cell_mv;   /**< BATTERY's cell: the mean of the last 200ms,
                                mV, NCORE_BAT_ERR without a reading */
    bool        usb_any_cell; /**< the board's charger suits every cell it
                                takes (NC_USB_ANY_CELL): BATTERY EMPTY asks
                                to charge over USB-C; false names the
                                2000mAh limit */
    const char *ble_name;  /**< the BLE name, "rcbench-pwr-3A10"; NULL or
                                "" before the BLE host knows it */
    const char *version;   /**< the firmware's version, "0.23.18" */
    const char *board;     /**< the board's line, "WAVESHARE 1.85" */
    naf_live_t  ang;       /**< the ANGLE role's readings */
} nrf_live_t;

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
 * @param parts   the board's table
 * @param n_parts its count
 * @param r       the scan
 * @param addr    the address
 * @param buf     receives the line
 * @param n       its size, 24 or more
 */
void nrf_scan_line(const nscan_part_t *parts, size_t n_parts,
                   const nscan_t *r, uint8_t addr, char *buf, size_t n);

#ifdef __cplusplus
}
#endif
