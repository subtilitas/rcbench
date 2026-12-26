/**
 * @file node_vmodel.h
 * @brief The power node's values without a screen: the 20ms windows made
 *        into each frame's means and each quantity's highest and lowest,
 *        and the value formats.  Pure C, no drawing: the 320 x 240 screen
 *        of the ES3C28P (node_view.h) and the round faces read the same
 *        model.  Under the host suite (test_node_view).
 *
 * Values: every closed 20ms window of the INA228 (rcnode_pwr_win_t) with a
 * sample and a current value counts.  Its power is its mean voltage times
 * its mean current.  A frame's value is the mean of the windows since the
 * frame before; the highest and lowest are those of the single windows
 * since the start or the last reset.  They live in RAM: a restart clears
 * them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The quantities, a row each, top to bottom. */
enum {
    NV_Q_V = 0,  /**< voltage, mV */
    NV_Q_A,      /**< current, mA */
    NV_Q_W,      /**< power, mW */
    NV_Q_N,      /**< the count */
};

/** @brief A quantity's highest and lowest. */
typedef struct {
    bool    have;  /**< a window came since the start or the reset */
    int32_t lo;    /**< the lowest */
    int32_t hi;    /**< the highest */
} nv_ext_t;

/** @brief The values the windows give. */
typedef struct {
    nv_ext_t ext[NV_Q_N];  /**< each quantity's highest and lowest */
    int64_t  sum[NV_Q_N];  /**< the sums since the last frame */
    uint32_t n;            /**< windows in the sums */
} nv_stats_t;

/** @brief One frame's values. */
typedef struct {
    bool     ok;              /**< a window came since the last frame */
    int32_t  val[NV_Q_N];     /**< the means, mV, mA, mW */
    nv_ext_t ext[NV_Q_N];     /**< the highest and lowest */
} nv_frame_t;

/**
 * @brief No values, no highest or lowest.
 * @param s The values; NULL does nothing.
 */
void nv_stats_init(nv_stats_t *s);

/**
 * @brief Take one closed window.  A window without a sample (n 0) or
 *        without a current value (i_max RCNODE_I_NONE) counts for nothing.
 * @param s The values; NULL does nothing.
 * @param w The window; NULL does nothing.
 */
void nv_stats_window(nv_stats_t *s, const rcnode_pwr_win_t *w);

/**
 * @brief Take one window's means.
 * @param s    The values; NULL does nothing.
 * @param v_mv The mean voltage, mV.
 * @param i_ua The mean current, µA.
 */
void nv_stats_add(nv_stats_t *s, int32_t v_mv, int32_t i_ua);

/**
 * @brief Reset a quantity's highest and lowest: the next window sets them.
 * @param s The values; NULL does nothing.
 * @param q NV_Q_*; NV_Q_N resets all three.
 */
void nv_stats_reset(nv_stats_t *s, int q);

/**
 * @brief Close a frame: the means of the windows since the last one, and
 *        the highest and lowest.  The sums restart.
 * @param s   The values; NULL gives a frame without values.
 * @param out Receives the frame; NULL does nothing.
 */
void nv_stats_frame(nv_stats_t *s, nv_frame_t *out);

/**
 * @brief A value as the screens write it, without its unit: voltage
 *        "12.60" (0.00 to 99.99), current "-35.2" (-999.9 to 999.9),
 *        power "12.6" under 100.0 and "443" from 100 (-99999 to 99999),
 *        each rounded half away from zero and clamped to its range.
 * @param q   NV_Q_*.
 * @param v   The value, mV, mA or mW.
 * @param buf Receives the text.
 * @param n   Its size, 8 or more.
 * @return The text's length; 0 for an unknown quantity, a NULL buffer or
 *         one too small.
 */
size_t nv_fmt(int q, int32_t v, char *buf, size_t n);

/**
 * @brief nv_fmt() and the unit, no space: "12.60V", "35.2A", "443W".
 * @param q   NV_Q_*.
 * @param v   The value.
 * @param buf Receives the text.
 * @param n   Its size, 9 or more.
 * @return The text's length; 0 as nv_fmt().
 */
size_t nv_fmt_unit(int q, int32_t v, char *buf, size_t n);

/**
 * @brief A quantity's unit.
 * @param q NV_Q_*.
 * @return "V", "A" or "W"; "" for another value.
 */
const char *nv_unit(int q);

#ifdef __cplusplus
}
#endif
