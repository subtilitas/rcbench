/**
 * @file
 * @brief The readings of a bus telemetry sensor: the newest current and
 *        voltage with their ages, and how often a new pair arrives.
 *
 * A reading is a current and a voltage that both came since the reading
 * before it.  The time between readings is kept for the last 5s: the running
 * second and the 4 before it.  A value older than LINK_BT_FRESH_MS is unknown.
 *
 * Pure logic with the clock as an argument; the clock may wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_BUSTEL_READ_H
#define RCBENCH_BUSTEL_READ_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_bustel.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Seconds the intervals are kept for. */
#define BUSTEL_READ_SECONDS 5u

/** @brief The intervals that ended in one second. */
typedef struct {
    uint32_t sum;  /**< ms, all of them added                               */
    uint16_t n;    /**< how many                                            */
    uint16_t min;  /**< the shortest, ms                                    */
    uint16_t max;  /**< the longest, ms                                     */
} bustel_second_t;

/** @brief The readings of one sensor. */
typedef struct {
    bustel_second_t sec[BUSTEL_READ_SECONDS]; /**< a ring of seconds        */
    uint32_t sec_ms;   /**< when the running second began                   */
    uint32_t v_ms;     /**< when the voltage came                           */
    uint32_t a_ms;     /**< when the current came                           */
    uint32_t pair_ms;  /**< when the newest reading came                    */
    uint16_t cv;       /**< the voltage, 10mV                               */
    int16_t  ca;       /**< the current, 10mA                               */
    uint16_t seq;      /**< readings, modulo 65536                          */
    uint8_t  at;       /**< the running second in the ring                  */
    bool     has_v;    /**< a voltage came; it ages out of use              */
    bool     has_a;    /**< a current came                                  */
    bool     has_pair; /**< a reading came                                  */
    bool     new_v;    /**< the voltage is newer than the newest reading    */
    bool     new_a;    /**< the current is                                  */
} bustel_read_t;

/**
 * @brief No value, no interval and a count of 0.
 * @param r      the readings
 * @param now_ms the clock, ms
 */
void bustel_read_init(bustel_read_t *r, uint32_t now_ms);

/**
 * @brief A voltage came.
 * @param r      the readings
 * @param cv     10mV
 * @param now_ms the clock, ms
 */
void bustel_read_volt(bustel_read_t *r, uint16_t cv, uint32_t now_ms);

/**
 * @brief A current came.
 * @param r      the readings
 * @param ca     10mA
 * @param now_ms the clock, ms
 */
void bustel_read_curr(bustel_read_t *r, int16_t ca, uint32_t now_ms);

/**
 * @brief One pass: seconds that are over leave the ring, and a value past
 *        LINK_BT_FRESH_MS is dropped, so its stamp never wraps round to a
 *        young one.
 * @param r      the readings
 * @param now_ms the clock, ms; at least once in 24 days
 */
void bustel_read_step(bustel_read_t *r, uint32_t now_ms);

/**
 * @brief The registers of BUSTEL_DATA, but for the sensor's ID.
 * @param r      the readings
 * @param now_ms the clock, ms
 * @param out    takes LINK_BTD_COUNT registers
 */
void bustel_read_regs(const bustel_read_t *r, uint32_t now_ms,
                      uint16_t out[LINK_BTD_COUNT]);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BUSTEL_READ_H */
