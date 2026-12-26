/**
 * @file node_graph.h
 * @brief The display node's graph model without hardware: the last 5s of
 *        20ms windows, their columns on the graph, the axes, the PEAK,
 *        the run clock and the run's totals.  Pure C, under the host suite
 *        (test_node_graph); the graph screen (SETUP SCREEN GRAPH) draws it.
 *
 * Windows.  Every closed 20ms window of the INA228 (rcnode_pwr_win_t)
 * goes into a ring of NG_RING entries: mean and highest current in mA,
 * mean bus voltage in 2mV steps, power in W (mean voltage times mean
 * current).  A window without a current value (i_max RCNODE_I_NONE)
 * is a current gap; a window without a sample (n 0) is a gap of both.
 * The graph shows the last NG_SPAN windows, 5.00s.  Windows end on 20ms
 * steps; windows the sampler skipped (a distance of 40ms or more between
 * two) go in as gaps of both.
 *
 * Columns.  ng_columns() lays the NG_SPAN windows onto the graph's
 * columns, the newest on the right: at 186 columns one column covers
 * 1.34 windows.  A column's current is its highest i_mean, so a single
 * 20ms window keeps its height; its voltage is its lowest v_mean, so a
 * sag shows; its power its highest.
 *
 * Run.  A run starts at the NG_RUN_WINS-th window in a row above
 * NG_RUN_MA (5A for 100ms, decision D6).  The run clock counts from the
 * end of the window before the first of those NG_RUN_WINS windows, in
 * 0.1s, from the windows' own times (t_node, µs): each window adds its
 * distance to the one before (the first window NG_WIN_US), so the clock crosses the 2^32µs wrap of
 * t_node (71.6min) unharmed.  It keeps counting until a reset; a later
 * motor run does not restart it.  A skipped window breaks the windows in
 * a row.  The rest voltage is the last window's
 * voltage before the run starts.
 *
 * Axes (decision D2).  Current: the top is the first of 50, 100, 200, 300
 * and 500A at or above the highest i_max since the reset (500A above
 * that), so it never shrinks inside a run; the bottom is -15% of the top.
 * Voltage: the top is the rest voltage rounded up to 1V, the span 20% of
 * the top.  Power: the top is the current top times the voltage top.
 *
 * PEAK (decision D5): the highest i_max of the windows on the graph since
 * the reset, and its column.
 *
 * Totals.  ng_acc() takes the INA228's CHARGE and ENERGY every 500ms with
 * the calibration they were counted under.  From the first of the run's
 * NG_RUN_WINS windows on, each packet adds its difference to the one
 * before (rcnode_charge_delta(), rcnode_energy_delta(): the 40-bit wraps),
 * converted at once to µC and mJ with that calibration; a debounce that
 * breaks drops what it added.  A restart of the accumulators
 * (rcnode_acc_restarted(): a new epoch, or a fall in ENERGY) adds the new
 * count from 0.  A shunt changed in a run sets the part up again, a new
 * epoch: the totals counted before keep their units, the new counts take
 * the new calibration.  Each packet's conversion rounds to 1µC and 1mJ.
 *
 * Reset (the 2s hold, decision D6): the PEAK, the highest i_max, the run,
 * its clock, peak power and totals start again.  The windows on the graph
 * stay.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ina228.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The window ring and the graph's span. @{ */
#define NG_RING      256  /**< windows held, 5.12s at 20ms */
#define NG_SPAN      250  /**< windows on the graph, 5.00s */
#define NG_COLS_MAX  320  /**< the most columns ng_columns() fills */
#define NG_WIN_US  20000u /**< a window's length, µs: the first window's distance */
/** @} */

/** @brief The run's start, decision D6. @{ */
#define NG_RUN_MA    5000   /**< a window's i_mean above this, mA */
#define NG_RUN_WINS     5u  /**< windows in a row, 100ms */
/** @} */

/** @brief No value: a gap in the ring or a column. */
#define NG_NONE INT32_MIN

/** @brief The current axis' ladder, A, decision D2. */
#define NG_LADDER_N 5
/** @brief The current axis' bottom: this many per cent of the top below 0. */
#define NG_BOTTOM_PCT 15
/** @brief The voltage axis' span: this many per cent of the top. */
#define NG_V_SPAN_PCT 20
/** @brief Volts a cell for the pack's cell count, mV (decision D13). */
#define NG_CELL_MV 4200

/** @brief One window as the ring holds it. */
typedef struct {
    int32_t  i_mean;  /**< mA; NG_NONE without a current value */
    int32_t  i_max;   /**< mA; NG_NONE without a current value */
    uint16_t v;       /**< 2mV steps; 0 without a sample */
    int16_t  p;       /**< W, clamped to ±32767; 0 without a value */
} ng_win_t;

/** @brief One column of the graph. */
typedef struct {
    int32_t a;   /**< mA, the highest i_mean; NG_NONE for a gap */
    int32_t v;   /**< mV, the lowest v_mean; NG_NONE for a gap */
    int32_t w;   /**< W, the highest power; NG_NONE for a gap */
} ng_col_t;

/** @brief The axes, decision D2. */
typedef struct {
    int32_t a_top;  /**< mA, a ladder step */
    int32_t a_bot;  /**< mA, -15% of a_top */
    int32_t v_top;  /**< mV, the rest voltage rounded up to 1V; 0 without one */
    int32_t v_bot;  /**< mV, v_top less 20% of it */
    int32_t w_top;  /**< W, a_top times v_top */
} ng_axes_t;

/** @brief The graph's model. */
typedef struct {
    ng_win_t ring[NG_RING];  /**< the windows, ring[head - 1] the newest */
    uint16_t head;           /**< the next entry written */
    uint16_t count;          /**< entries held, up to NG_RING */
    uint16_t since_reset;    /**< windows since the reset, up to NG_RING */
    int32_t  i_hi;           /**< mA, the highest i_max since the reset; NG_NONE without one */
    uint32_t t_last;         /**< the last window's t_node, µs */
    bool     have_t;         /**< t_last holds */
    uint8_t  above;          /**< windows in a row above NG_RUN_MA */
    uint64_t pre_us;         /**< µs counted by the windows in a row above */
    bool     run;            /**< a run started since the reset */
    uint64_t run_us;         /**< the run clock, µs */
    int32_t  rest_mv;        /**< the last voltage outside a run, mV; 0 without one */
    int32_t  run_rest_mv;    /**< the rest voltage at the run's start, mV */
    int32_t  p_peak;         /**< W, the run's highest power */
    rcnode_pwr_acc_t acc;    /**< the last accumulators */
    bool     have_acc;       /**< acc holds */
    int64_t  q_uc;           /**< the run's charge, µC */
    int64_t  e_mj;           /**< the run's energy, mJ */
} ng_t;

/**
 * @brief An empty graph: no window, no run.
 * @param g The model; NULL does nothing.
 */
void ng_init(ng_t *g);

/**
 * @brief Take one closed window.
 * @param g The model; NULL does nothing.
 * @param w The window; NULL does nothing.
 */
void ng_window(ng_t *g, const rcnode_pwr_win_t *w);

/**
 * @brief Take one accumulator packet (every 500ms).  Packets before the run
 *        only set the start; from the run on each adds its difference.
 * @param g   The model; NULL does nothing.
 * @param a   The packet; NULL does nothing.  A packet without both
 *            RCNODE_AF_CHARGE_OK and RCNODE_AF_ENERGY_OK is not taken.
 * @param cal The calibration the packet's counts were made under; NULL
 *            does nothing.
 */
void ng_acc(ng_t *g, const rcnode_pwr_acc_t *a, const ina228_cal_t *cal);

/**
 * @brief Reset: the PEAK, the highest current, the run, its clock, its
 *        peak power and its totals.  The windows on the graph stay.
 * @param g The model; NULL does nothing.
 */
void ng_reset(ng_t *g);

/**
 * @brief The NG_SPAN windows on @p n columns, the oldest on the left.
 *        Column c covers windows c x NG_SPAN / n up to (c + 1) x NG_SPAN / n
 *        (at least one).  Windows the ring does not hold yet are gaps.
 * @param g   The model.
 * @param n   Columns, 1 to NG_COLS_MAX.
 * @param out Receives @p n columns.
 * @return @p n; 0 for a NULL argument or @p n out of range.
 */
int ng_columns(const ng_t *g, int n, ng_col_t *out);

/**
 * @brief The PEAK: the highest i_max of the windows on the graph since the
 *        reset.
 * @param g   The model.
 * @param n   The graph's columns, 1 to NG_COLS_MAX.
 * @param ma  Receives the PEAK, mA.
 * @param col Receives its column, 0 to n - 1; NULL is allowed.
 * @return true with a PEAK; false without a window with a current since
 *         the reset, or for a NULL argument.
 */
bool ng_peak(const ng_t *g, int n, int32_t *ma, int *col);

/**
 * @brief The current axis' top: the first ladder step (50, 100, 200, 300,
 *        500A) at or above @p hi_ma, 500A above that, 50A for no value.
 * @param hi_ma The highest current, mA; NG_NONE or a negative is 50A.
 * @return mA.
 */
int32_t ng_a_top(int32_t hi_ma);

/**
 * @brief The axes from the highest current and the rest voltage.
 * @param g   The model.
 * @param out Receives the axes; NULL does nothing.
 */
void ng_axes(const ng_t *g, ng_axes_t *out);

/**
 * @brief The run clock.
 * @param g The model.
 * @return 0.1s steps since the run's start; 0 without a run or for NULL.
 */
uint32_t ng_clock_ds(const ng_t *g);

/**
 * @brief A clock as the top bar writes it: "mm:ss.s", "01:00.0" at 60.0s,
 *        held at "99:59.9".
 * @param ds  0.1s steps.
 * @param buf Receives the text.
 * @param n   Its size, 8 or more.
 * @return The text's length; 0 for a NULL buffer or one too small.
 */
size_t ng_fmt_clock(uint32_t ds, char *buf, size_t n);

/**
 * @brief The pack's cells from the rest voltage at the run's start, at
 *        NG_CELL_MV a cell rounded up (decision D13).
 * @param g The model.
 * @return Cells, 1 to 99; 0 before the first run or for NULL.
 */
int ng_cells(const ng_t *g);

/**
 * @brief The run's highest power, for the strip's share.
 * @param g The model.
 * @return W; 0 without a run or for NULL.
 */
int32_t ng_peak_w(const ng_t *g);

/**
 * @brief The run's energy and charge since its start.
 * @param g   The model.
 * @param mwh Receives the energy, mWh; NULL is allowed.
 * @param mah Receives the charge, mAh, signed; NULL is allowed.
 * @return true with a run and accumulators since its start.
 */
bool ng_totals(const ng_t *g, int64_t *mwh, int64_t *mah);

#ifdef __cplusplus
}
#endif
