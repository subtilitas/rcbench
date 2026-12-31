/**
 * @file
 * @brief The 4S LiPo watch: the voltage of a pack of 4 cells that feeds the
 *        bench at its USB-C input in place of the 15V charger.
 *
 * SETUP > PANEL > 4S LiPo watch (SET_LIPO_WATCH) switches it on.  A pack and
 * a charger cannot be told apart by their voltage, so the source is the
 * person's word.  The reading is the PD mini's input, which runs from the
 * same net (supply_link_input_live_mv()): one every 500ms, valid for 1500ms.
 *
 * It warns and does nothing else: no output goes off, nothing is refused.
 *
 * | state                 | from                  | taken back           |
 * | --------------------- | --------------------- | -------------------- |
 * | PACK_WATCH_LOW        | 12.0V or less for 3s  | 12.4V or more for 3s |
 * | PACK_WATCH_NOT_4S     | over 17.0V for 3s     | 16.9V or less for 3s |
 * | PACK_WATCH_NO_READING | no reading            | with a reading       |
 *
 * 12.0V is 3.00V a cell.  3s are six readings of the PD mini, so a dip of a
 * servo's start does not warn.  LOW and NOT_4S post an alert, which comes
 * back PACK_WATCH_AGAIN_MS after it left the band, and stand as a red chip
 * on the band (pack_watch_sign()).  A reading that ends keeps the chip: the
 * pack's last word was low.  NO_READING posts one alert after
 * PACK_WATCH_BLIND_MS.
 *
 * Its alerts wait for a free band: they replace no alert, notice or success
 * of another source, nor cover a held alert, and they follow as it leaves.
 * One of the watch's own is replaced by its next.  One that waits is dropped
 * when its cause is over.
 *
 * It reads the pack's sum, not its cells, and cannot disconnect the pack.
 *
 * app_main only, but pack_watch_publish(), the control task's.  Pure C, no ESP-IDF.  Host-tested in test_pack_watch.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PACK_WATCH_H
#define RCBENCH_PACK_WATCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The pack's cells in series. */
#define PACK_WATCH_CELLS    4u
/** @brief The pack is low at this and under it, mV: 3.00V a cell. */
#define PACK_WATCH_LOW_MV   12000u
/** @brief A low pack is no longer low from this on, mV: 3.10V a cell. */
#define PACK_WATCH_BACK_MV  12400u
/** @brief Under this a low input may be no 4S pack at all, mV: 2.50V a
 *         cell.  The alert says so. */
#define PACK_WATCH_DEEP_MV  10000u
/** @brief Over this the input is no 4S LiPo, mV: a full one has 16.8V. */
#define PACK_WATCH_HIGH_MV  17000u
/** @brief At this and under it an input too high is no longer, mV. */
#define PACK_WATCH_HIGH_BACK_MV 16900u
/** @brief How long the voltage stands past a limit before it counts, ms:
 *         six readings of the PD mini. */
#define PACK_WATCH_HOLD_MS  3000u
/** @brief A low pack's alert comes back this long after it left the band,
 *         ms. */
#define PACK_WATCH_AGAIN_MS 30000u
/** @brief Without a reading for this long the alert says so, ms: past the
 *         link's start. */
#define PACK_WATCH_BLIND_MS 10000u

/** @brief What the watch says of the pack. */
typedef enum {
    PACK_WATCH_OFF = 0,     /**< switched off: a 15V charger              */
    PACK_WATCH_NO_READING,  /**< on, and no reading: not watched          */
    PACK_WATCH_READS,       /**< on, with a reading that warns of nothing */
    PACK_WATCH_LOW,         /**< 3.00V a cell or less                     */
    PACK_WATCH_NOT_4S,      /**< too high for a 4S LiPo                   */
} pack_watch_state_t;

/**
 * @brief Publish the bench's input.  Control task.
 * @param vin_mv the input, mV; 0 without a live reading
 */
void pack_watch_publish(uint16_t vin_mv);

/**
 * @brief The input as last published, for pack_watch_tick().
 * @return the input, mV; 0 without a live reading
 */
uint16_t pack_watch_input_mv(void);

/**
 * @brief One frame of the watch: the state, the alert and its return.
 * @param on     SET_LIPO_WATCH
 * @param vin_mv the bench's input, mV; 0 without a reading
 * @param now_ms the time, ms
 */
void pack_watch_tick(bool on, uint16_t vin_mv, uint32_t now_ms);

/**
 * @brief What the watch says now.
 * @return the state
 */
pack_watch_state_t pack_watch_state(void);

/**
 * @brief The permanent sign: the last word on the pack, kept while a
 *        reading is missing.
 * @return PACK_WATCH_LOW, PACK_WATCH_NOT_4S, or PACK_WATCH_OFF for none
 */
pack_watch_state_t pack_watch_sign(void);

/**
 * @brief The line for SUPPLY and the menu's SUPPLY tile: `PACK 15.2V
 *        3.80V/CELL`, or `PACK NOT WATCHED` without a reading.
 * @param buf where it goes
 * @param n   its size
 * @return @p buf; "" while the watch is off; "" for no buffer
 */
const char *pack_watch_line(char *buf, size_t n);

/**
 * @brief The alert's text for the sign that stands, with the volts read
 *        now, in the language showing.
 * @param buf where it goes
 * @param n   its size
 * @return @p buf; "" without a sign or without a reading
 */
const char *pack_watch_why(char *buf, size_t n);

/**
 * @brief Moves with anything pack_watch_line() and its colour show.
 * @return the number
 */
uint32_t pack_watch_rev(void);

/** @brief Back to a start's state: off, nothing posted. */
void pack_watch_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PACK_WATCH_H */
