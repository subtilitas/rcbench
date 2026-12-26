/**
 * @file node_temp.h
 * @brief The display node's 8 TMP1075 temperature sensors (rpn): which
 *        address feeds which tile, one read at a time, and when a sensor
 *        counts as lost.  Pure C over shared/sense's bus and the TMP1075
 *        codec (tmp1075.h), under the host suite (test_node_temp).
 *
 * The tiles.  NT_N (8) tiles, left to right on the graph screen
 * (node_gview.h), each fed by one address of 0x48 to 0x4F (A2, A1, A0 on
 * GND or V+, SBOS854F Table 7-2).  nt_addr() holds the order.
 *
 * The reads.  nt_step() reads one sensor a call, the tiles in turn: the
 * `pwr` task calls it every NT_EVERY_TICKS-th tick of 1130µs, 62.15ms, so
 * each sensor is read every 497.2ms.  A sensor not yet known is asked for
 * DIEID first (tmp1075_check()); a part that answers another DIEID, an
 * ADS1115 at 0x48 say, is not read and is asked again at its next turn.
 * A known sensor's read is TEMP (2 bytes, 113µs at 400kHz).  Nothing is
 * written: each part keeps its power-on configuration, continuous
 * conversion every 27.5ms.
 *
 * Lost.  A sensor shows its last reading through NT_LOST_READS - 1 failed
 * reads in a row; the NT_LOST_READS-th (3, 1.5s) marks it lost: its tile
 * shows "--" and its next turn asks DIEID again.  A turn while the bus is
 * stuck sends nothing and counts as a failed read.  The sensors are no
 * safety sensors: a lost one changes nothing but its tile and MAX
 * (sensor-dropout allowance).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "sense_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The tiles and sensors. */
#define NT_N 8
/** @brief `pwr` ticks between two reads: 55 x 1130µs = 62.15ms. */
#define NT_EVERY_TICKS 55u
/** @brief Failed reads in a row that mark a sensor lost. */
#define NT_LOST_READS 3u

/** @brief One sensor. */
typedef struct {
    bool    known;  /**< DIEID named a TMP1075 */
    bool    ok;     /**< a reading holds */
    uint8_t fails;  /**< failed reads in a row */
    int32_t mdeg;   /**< the last reading, m°C */
} nt_sensor_t;

/** @brief The sensors.  Members are private but for the tests. */
typedef struct {
    sense_bus_t *bus;          /**< the bus they share with the INA228 */
    uint8_t      next;         /**< the tile read next */
    nt_sensor_t  s[NT_N];      /**< each tile's sensor */
} nt_t;

/**
 * @brief The address that feeds a tile.
 * @param tile 0 to NT_N - 1, left to right.
 * @return 0x48 to 0x4F; 0 out of range.
 */
uint8_t nt_addr(int tile);

/**
 * @brief The tile's name as the graph screen writes it.
 * @param lang RCNODE_LANG_*; another value is English.
 * @param tile 0 to NT_N - 1.
 * @return "IN+" and the like; "" out of range.
 */
const char *nt_name(uint8_t lang, int tile);

/**
 * @brief No sensor known, none read.
 * @param t The sensors; NULL does nothing.
 * @param bus The bus.
 */
void nt_init(nt_t *t, sense_bus_t *bus);

/**
 * @brief One read: the next tile's DIEID or TEMP.  While the bus is stuck
 *        nothing is sent and the turn counts as a failed read.
 * @param t The sensors.
 * @return The tile whose turn it was, 0 to NT_N - 1; -1 for NULL.
 */
int nt_step(nt_t *t);

/**
 * @brief The hottest reading that holds.
 * @param t The sensors.
 * @param mdeg Receives it, m°C.
 * @return true when a reading holds.
 */
bool nt_max(const nt_t *t, int32_t *mdeg);

#ifdef __cplusplus
}
#endif
