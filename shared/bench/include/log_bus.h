/**
 * @file
 * @brief The telemetry sensor's columns of a bench file: what a model's
 *        current sensor on a programming port says (bustel_link.h), beside
 *        what the bench measures.
 *
 *     bus sensor voltage (V);bus sensor current (A);bus sensor age (ms);bus sensor interval (ms)
 *
 * A file has the four columns when the sensor was on as its run began, and
 * none otherwise.  They go before `source`, after the servo node's
 * (log_node.h).  A cell is empty while its value is unknown: no answer, a
 * value older than 300ms, or a stop.  An empty cell is never a 0.
 *
 * The age is that of the older of the two values.  The interval is the mean
 * time between two readings of the sensor over the last 5s: a sensor slower
 * than the row repeats a reading on the rows between.
 *
 * Pure C.  Under the host suite (test_log_bus).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "bustel_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The columns. */
#define LOG_BUS_COLS 4u
/** @brief A column's longest name and its terminator, with room. */
#define LOG_BUS_NAME_MAX 32u

/** @brief The sensor as a row writes it. */
typedef struct {
    bool          cols;  /**< the run's file has the columns                 */
    bustel_feed_t at;    /**< the sensor at the sample                       */
} log_bus_t;

/**
 * @brief Column @p col's name, unit included, without a separator.
 * @param col 0 to LOG_BUS_COLS - 1.
 * @return The name; "" past the last column.
 */
const char *log_bus_head(unsigned col);

/**
 * @brief Append the four cells, each after a separator.
 * @param line The row text.
 * @param cap  Its size, bytes.
 * @param n    The length of the row so far; updated.
 * @param sep  The separator.
 * @param row  The sensor at the row's sample; NULL leaves the cells empty.
 * @return true when every cell fits.
 */
bool log_bus_cells(char *line, size_t cap, int *n, char sep,
                   const bustel_feed_t *row);

#ifdef __cplusplus
}
#endif
