/**
 * @file
 * @brief Whether the output store's flash took what was written, how often a
 *        save is tried, and when it has failed.
 *
 * The flash's program and erase report nothing: they run and return.  The
 * store (firmware/iomcu/src/out_store.c) therefore reads back every sector
 * it erased and every record it programmed, through the uncached window, and
 * asks here what the bytes mean.
 *
 * A save has OUT_STORE_TRIES attempts.  An erase that left a byte other than
 * 0xFF and a record that does not read back as written each use one.  A
 * wrong record is neither erased nor valid, so the next attempt takes
 * another slot (out_store_map.h).  When the last attempt is used the save
 * has failed: it is no longer waited for, the record before it stays the
 * live one in flash, and the configuration in use runs on from RAM.  The
 * failure stands until a later save is good, the configuration in use is the
 * one in flash again, or the IOmcu restarts; STATUS
 * carries it as LINK_FAULT_STORE_OFF.
 *
 * Pure C: no flash API, no address, no clock.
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

/** @brief Attempts one save has, erases and programs together. */
#define OUT_STORE_TRIES 3u

/** @brief What a read-back says. */
typedef enum {
    OUT_STORE_READ_GOOD = 0,   /**< every byte as written                  */
    OUT_STORE_READ_WRONG,      /**< some bytes differ                      */
    OUT_STORE_READ_NOTHING,    /**< every byte 0xFF or every byte 0x00: the
                                    program did not take, or the flash does
                                    not answer                             */
} out_store_read_t;

/** @brief What the store does after an attempt. */
typedef enum {
    OUT_STORE_SAVE_DONE = 0,   /**< the save is in flash                   */
    OUT_STORE_SAVE_AGAIN,      /**< another attempt, on a later pass       */
    OUT_STORE_SAVE_FAILED,     /**< no attempt is left                     */
} out_store_verdict_t;

/** @brief The attempts of the save under way, and the last save's outcome. */
typedef struct {
    uint8_t tries;   /**< attempts of this save that failed                */
    bool    failed;  /**< the last save that ended has failed              */
} out_store_save_t;

/**
 * @brief Compares a record with what the flash holds in its slot.
 *
 * @param want  The bytes programmed.
 * @param got   The bytes read back.
 * @param n     How many; a record is never all 0xFF or all 0x00.
 * @return What the read-back says.
 */
out_store_read_t out_store_verify(const uint8_t *want, const uint8_t *got,
                                  size_t n);

/**
 * @brief Whether a sector reads as erased, every byte 0xFF.
 *
 * @param got  The bytes read back; 32-bit aligned, as a sector is.
 * @param n    How many, a multiple of 4.
 * @return true when nothing but 0xFF was read.
 */
bool out_store_erased(const uint8_t *got, size_t n);

/**
 * @brief A new save was asked for: it starts with every attempt.  An earlier
 *        failure stands until a save is good.
 *
 * @param s  The state.
 */
void out_store_save_asked(out_store_save_t *s);

/**
 * @brief A save was asked for what the live record already holds: nothing is
 *        written, and what an earlier save failed to keep is not in use any
 *        more, so the failure is over.
 *
 * @param s  The state.
 */
void out_store_save_kept(out_store_save_t *s);

/**
 * @brief A record was programmed and read back.
 *
 * @param s     The state.
 * @param read  out_store_verify()'s answer.
 * @return What to do next.
 */
out_store_verdict_t out_store_save_wrote(out_store_save_t *s,
                                         out_store_read_t read);

/**
 * @brief The sector for the save was erased and read back.
 *
 * @param s       The state.
 * @param erased  out_store_erased()'s answer.
 * @return OUT_STORE_SAVE_AGAIN for the pass that programs or erases next,
 *         OUT_STORE_SAVE_FAILED when no attempt is left.
 */
out_store_verdict_t out_store_save_erased(out_store_save_t *s, bool erased);

#ifdef __cplusplus
}
#endif
