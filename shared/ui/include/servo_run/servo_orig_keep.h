/**
 * @file servo_orig_keep.h
 * @brief Where the records of servos' original values (servo_orig.h) are
 *        kept: in memory that a restart leaves, and in the panel's flash.
 *
 * A write of the panel's flash stalls both cores, STOP and the supply's
 * trips among them (flash_gate.h), and a run's supply is on from its first
 * read to its end.  So a record goes into the memory that a restart leaves
 * before each write to the servo, and into the flash at the first frame
 * that may write it, after the run.  A panel without power in between
 * loses the record; the backup file on the card is left then, and without a
 * card nothing.
 *
 * It also gives RESTORE of the KST and the HITEC page its list: the records
 * of the servo's model, for a person to pick one.  The panel picks none.
 *
 * All of it runs on the frame task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_orig.h"
#include "sprog.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The copies at the panel's start: the newest that reads is taken.
 * @param mem   The two copies in memory, SERVO_ORIG_BYTES each; NULL for
 *              none.
 * @param flash What the flash holds; NULL for none.
 * @param n     Its bytes.
 */
void servo_orig_keep_start(uint8_t (*mem)[SERVO_ORIG_BYTES],
                           const uint8_t *flash, size_t n);

/**
 * @brief What to do after a copy in memory was written, before the write to
 *        the servo goes out: the panel's reset by the watchdog loses what is
 *        in the cache only.  After servo_orig_keep_start(), which takes none.
 * @param sync Gets the copy and its bytes; NULL for nothing to do.
 */
void servo_orig_keep_sync(void (*sync)(const uint8_t *p, size_t n));

/**
 * @brief Once a frame: the list goes into the flash when its records changed
 *        and the frame may write.  A write that fails is said on the band once and
 *        tried again after SERVO_ORIG_RETRY_MS.
 * @param may    The bench is SAFE and no supply is on or coming
 *               (flash_gate_open()); a run under way holds it back here.
 * @param now_ms The clock, ms.
 * @param store  Writes the bytes; false when the flash did not take them.
 */
void servo_orig_keep_frame(bool may, uint32_t now_ms,
                           bool (*store)(const uint8_t *buf, size_t n));

/** @brief Bytes of a record's name: its file, or its values. */
#define SERVO_ORIG_NAME 28u
/** @brief The list's entry that shows the next records. */
#define SERVO_ORIG_LIST_MORE (-1)

/** @brief The records that RESTORE's list has for the servo read.
 *  @param kst the KST page, else the HITEC one
 *  @return how many; 0 without a servo read */
unsigned servo_orig_keep_count(bool kst);
/** @brief Opens the list: an entry a record, its number the value, and
 *         SERVO_ORIG_LIST_MORE where they are more than fit.
 *  @param f    the page's frame
 *  @param what the page's code of the list
 *  @param kst  the KST page, else the HITEC one
 *  @param more the next ones, else from the first */
void servo_orig_keep_list(sprog_t *f, int16_t what, bool kst, bool more);
/** @brief A person picks a record to write back; it closes once the servo
 *         reads its values.  KST's RESTORE writes it.
 *  @param no its number; 0 for the servo's own
 *  @return false for none */
bool servo_orig_keep_pick(uint32_t no);
/** @brief The write of the record picked has started: the record has what it
 *         sends, in the memory that a restart leaves.  Without one picked,
 *         nothing. */
void servo_orig_keep_restoring(void);
/** @brief The pick is taken back. */
void servo_orig_keep_unpick(void);
/** @brief DISMISS: a record goes, its file stays on the card.
 *  @param no its number */
void servo_orig_keep_drop(uint32_t no);
/** @brief What the page says of the record picked, before the hold: the
 *         record by its name, and where neither number nor label tells it,
 *         that it may be another servo's.
 *  @param line 0 or 1  @param buf receives it  @param n its size
 *  @return false for a line there is not */
bool servo_orig_keep_said(unsigned line, char *buf, size_t n);
/** @brief The two ends of the record picked, as a Hitec servo's registers.
 *  @param reg receives them  @return false for none */
bool servo_orig_keep_ends(uint16_t reg[2]);

/** @brief From a flash write that failed to the next try, ms. */
#define SERVO_ORIG_RETRY_MS 10000u

#ifdef __cplusplus
}
#endif
