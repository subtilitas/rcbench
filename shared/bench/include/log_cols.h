/**
 * @file
 * @brief The bench log's INA3221 columns with SENSE_MAP in force (protocol
 *        4.25): one group of three per channel that watches something, named
 *        after what it watches: FAST's channel first, then the others in
 *        channel order, at most LOG_COLS_GROUPS of them.
 *
 * A MOTOR file's other columns are 17 and a SERVO file's 18, the `event`
 * and `info` columns (log_event.h, log_info.h) among them.  A channel past
 * the third watching one is not logged.
 *
 * A channel takes a group when its part is enabled, its shunt is not 0
 * and its WATCH is not NONE.  The group is "<target> current (A);
 * <target> max (A); <target> voltage (V)": the window's mean and highest
 * current and its lowest bus voltage.  A target is "out N" for output
 * channel N, "port N" for programming port N and "supply" for the supply
 * rail.  Two channels that watch the same target each name their channel
 * after it, "out 3 0x41 ch2", so no two columns share a name.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_sense_map.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The most groups: one per channel of the sensor map. */
#define LOG_COLS_MAX     LINK_SM_CHANNELS
/**
 * @brief The groups a file carries: a MOTOR file's 17 other columns and 3
 *        groups of 3 make 26, and a SERVO file's 18 and 9 make 27.  The
 *        reader takes 64 (LOG_MAX_COLUMNS); firmware 0.24.0 takes 32,
 *        0.23.18 26 and 0.23.17 25.
 */
#define LOG_COLS_GROUPS  3u
/** @brief "supply 0x43 ch3" and its terminator. */
#define LOG_COL_NAME_MAX 20u

/**
 * @brief The log's columns: their number, targets and names.
 */
typedef struct {
    uint8_t n;                               /**< groups                 */
    uint8_t ch[LOG_COLS_MAX];                /**< each group's channel   */
    char    name[LOG_COLS_MAX][LOG_COL_NAME_MAX];  /**< each group's column name */
} log_cols_t;

/**
 * @brief The groups SENSE_MAP registers 0 to 25 @p map make, into @p out; none
 *        for a NULL map.
 *
 * @param map The SENSE_MAP registers 0 to 25, or NULL.
 * @param out Receives the groups.
 */
void log_cols_from_map(const uint16_t *map, log_cols_t *out);

#ifdef __cplusplus
}
#endif
