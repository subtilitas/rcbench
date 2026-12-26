/**
 * @file node_vals.h
 * @brief The values the screens of the power and the angle role show: the
 *        last window with its highest and lowest (node_vmodel.h), the run's
 *        totals and the graph (node_graph.h), the TMP1075s' readings and
 *        the panel's language.  One copy for the ES3C28P (node_disp.c) and
 *        for the Waveshare 1.85 and 1.69 (node_rdisp.c).
 *
 * `pwr` hands every closed window to node_vals_window(), every accumulator
 * packet to node_vals_acc() and every TMP1075 read to node_vals_temp();
 * `disp` takes what it draws; `strip` its inputs (node_vals_light()).  All
 * of it sits behind one spinlock, as `pwr` runs every 1130µs, and each call
 * takes it once.  The language is an atomic: the BLE command's task writes
 * it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ina228.h"
#include "ledstrip.h"
#include "node_graph.h"
#include "node_gview.h"
#include "node_vmodel.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The run's totals and what stands beside them, read at once. */
typedef struct {
    bool         acc;       /**< an accumulator packet came: the next two hold */
    int64_t      q_uc;      /**< the run's charge, µC */
    int64_t      e_mj;      /**< the run's energy, mJ */
    bool         temp_ok;   /**< a TMP1075 answers */
    int32_t      temp_mdeg; /**< the hottest one's reading, m°C */
    bool         have_cal;  /**< `cal` holds */
    ina228_cal_t cal;       /**< the INA228's calibration in force */
} node_vals_totals_t;

/** @brief Clear the statistics and the graph; before `disp` starts.  `pwr`
 *         runs already: the windows it handed over are dropped.  The
 *         temperatures, the calibration and the language stay. */
void node_vals_init(void);

/**
 * @brief Take a closed window; from `pwr`.
 * @param w The window.
 */
void node_vals_window(const rcnode_pwr_win_t *w);

/**
 * @brief Take an accumulator packet for the Wh and Ah; from `pwr`, every
 *        500ms.
 * @param a   The packet.
 * @param cal The INA228's calibration that converts its counts; NULL leaves
 *            the one in force.
 */
void node_vals_acc(const rcnode_pwr_acc_t *a, const ina228_cal_t *cal);

/**
 * @brief Take a tile's temperature; from `pwr`.
 * @param tile 0 to 7 (node_temp.h); another one is dropped.
 * @param ok   A reading holds.
 * @param mdeg The reading, m°C.
 */
void node_vals_temp(int tile, bool ok, int32_t mdeg);

/**
 * @brief LANG from the panel: the screen's language while linked.
 * @param lang RCNODE_LANG_*; another value is English.
 */
void node_vals_set_lang(uint8_t lang);

/**
 * @brief The language of the last LANG.
 * @return RCNODE_LANG_DE or RCNODE_LANG_EN; English before the first one.
 */
uint8_t node_vals_lang(void);

/**
 * @brief The LED strip's inputs from the graph model and the tiles
 *        (nl_input()); from `strip`.
 * @param in Receives them.
 */
void node_vals_light(ls_input_t *in);

/**
 * @brief The next frame's values (nv_stats_frame()).
 * @param f Receives them.
 */
void node_vals_frame(nv_frame_t *f);

/**
 * @brief A tap on RESET: the highest and lowest and the run start again.
 * @param f The frame on screen; its highest and lowest follow.
 */
void node_vals_reset(nv_frame_t *f);

/**
 * @brief SAVE in SETUP, which sets the INA228 up again: the values start as
 *        after power-on, and the run starts again.
 * @param f The frame on screen; zeroed.
 */
void node_vals_restart(nv_frame_t *f);

/**
 * @brief A copy of the graph model and of the tiles' readings.
 * @param g Receives the model, its ring of 3,072 bytes with it.
 * @param t Receives NGV_TILES readings.
 */
void node_vals_graph(ng_t *g, ngv_temp_t *t);

/**
 * @brief The run's totals, the hottest tile and the calibration.
 * @param t Receives them.
 */
void node_vals_totals(node_vals_totals_t *t);

#ifdef __cplusplus
}
#endif
