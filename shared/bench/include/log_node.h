/**
 * @file
 * @brief The servo node's columns in a SERVO and a MOTOR file: the node's
 *        sense window number and, for each node port the run drives, the
 *        port's window from the node's channel stream (RCNODE_T_SRV_WIN).
 *
 * A file carries them only when its run has a node target: a SERVO run
 * whose target is `NODE S<k>`, a MOTOR & ESC run whose throttle outputs are
 * on the node.  The columns stand before `source`:
 *
 *     node window;node s<k> current (A);node s<k> max (A);node s<k> voltage (V)
 *
 * one `node window` column, then three columns per port in port order.  A
 * file without a node target has none of them and reads as before.
 *
 * A row carries a node window on the row that first logs it and on no
 * other, as the INA3221's `window` column does: a row without one has all
 * node cells empty.  `node window` is the node IOmcu's sense window number
 * (SENSE_WIN_A WINDOW, one every 50ms, modulo 65536): during a run the
 * stream sends one packet a window, so a step of 2 between two rows that
 * carry one is one packet the radio lost, a step of n is n - 1 lost.  The
 * current cells are empty for a window without current samples, the voltage
 * cell for one without voltage samples.
 *
 * Pure C, no protocol header: shared/ui's srv_win_log.h fills a log_node_t
 * from the stream.  Under the host suite (test_log_node_cols).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The node's ports, S1 to S9: bit k of a port mask is S<k+1>. */
#define LOG_NODE_PORTS 9u
/** @brief The port mask's valid bits. */
#define LOG_NODE_MASK  0x01FFu
/** @brief The first column's name. */
#define LOG_NODE_WINDOW_HEAD "node window"
/** @brief "node s9 voltage (V)" and its terminator, with room. */
#define LOG_NODE_NAME_MAX 24u

/** @brief One node window as a row writes it. */
typedef struct {
    bool     have;                        /**< the row carries a window */
    uint16_t swin;                        /**< its number, SENSE_WIN_A WINDOW */
    uint16_t have_i;                      /**< bit k: port k has current samples */
    uint16_t have_v;                      /**< bit k: port k has voltage samples */
    int16_t  mean_ma[LOG_NODE_PORTS];     /**< the window's mean current, mA */
    int16_t  max_ma[LOG_NODE_PORTS];      /**< its highest current, mA */
    uint16_t mean_mv[LOG_NODE_PORTS];     /**< its mean port voltage, mV */
} log_node_t;

/**
 * @brief The columns @p ports makes.
 * @param ports The run's node ports, bit k for S<k+1>; bits past S9 are
 *              ignored.
 * @return 0 for no port; else 1 plus 3 per port.
 */
unsigned log_node_cols(uint16_t ports);

/**
 * @brief Column @p col's name, unit included, without a separator.
 * @param ports The run's node ports.
 * @param col   0 for `node window`, then 3 per port in port order.
 * @param out   Receives the name; "" when @p col is past the last column.
 * @param cap   Its size, LOG_NODE_NAME_MAX or more.
 * @return true when @p col is a column of @p ports.
 */
bool log_node_head(uint16_t ports, unsigned col, char *out, size_t cap);

/**
 * @brief Append the node cells of one row, each after a separator: the
 *        window number, then per port its current to 0.001A, its highest
 *        current to 0.001A and its voltage to 0.001V; empty without a
 *        window (@p row NULL or row->have false) and for a quantity the
 *        window holds no sample of.  Nothing for @p ports 0.
 * @param line The row text.
 * @param cap  Its size, bytes.
 * @param n    The length of the row so far; updated.
 * @param sep  The separator.
 * @param ports The run's node ports.
 * @param row  The row's window, or NULL.
 * @return true when every cell fits.
 */
bool log_node_cells(char *line, size_t cap, int *n, char sep, uint16_t ports,
                    const log_node_t *row);

#ifdef __cplusplus
}
#endif
