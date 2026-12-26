/**
 * @file panel_card.h
 * @brief panel_card.c: the log viewer's way to the card, and the KST
 *        programmer's record and servo files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>

#include "kst_prog.h"
#include "log_viewer_screen.h"

/** @brief Read once at start-up, from bring_up(). */
void esc_profiles_load(void);

/** @brief The log viewer's way to the card.  Constant. */
extern const log_viewer_io_t k_card_io;

/**
 * @brief The programmer's record, KST.TXT, as text.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_file_sent and s_kst_file_done.
 */
extern char s_kst_file[KST_PROG_FILE_MAX];

/**
 * @brief Bytes of s_kst_file to write.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_file_sent and s_kst_file_done.
 */
extern size_t s_kst_file_len;

/**
 * @brief The mount whose record the model holds (storage_mount_count()): the
 *        record is written to that volume or not at all.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_file_sent and s_kst_file_done.
 */
extern unsigned s_kst_file_mount;

/**
 * @brief Records handed over.
 *
 * Written by the render loop, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_kst_file_sent;

/**
 * @brief Records the logger has written or given up on.
 *
 * Written by the logger task, read by the render loop and the logger task;
 * atomic.
 */
extern atomic_uint s_kst_file_done;

/**
 * @brief Whether the card took the last record whole.
 *
 * Written by the logger task, read by the render loop; atomic.
 */
extern atomic_bool s_kst_file_ok;

/**
 * @brief Write the record the render loop handed over, on the logger task;
 *        nothing when none waits.
 */
void kst_record_write(void);

/**
 * @brief Read KST.TXT from the card into the servo programmer's model.
 * @param late true for a card mounted after start-up, where a record the
 *        model holds already stands; false at start-up
 */
void kst_record_load(bool late);

/**
 * @brief The KST programmer's servo file request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_card_sent and s_kst_card_answered.
 */
extern kst_prog_card_req_t s_kst_card_req;

/**
 * @brief The mount the request was taken under (storage_mount_count()): it is
 *        run on that volume or finds no card.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_card_sent and s_kst_card_answered.
 */
extern unsigned s_kst_card_mount;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_kst_card_sent and s_kst_card_answered.
 */
extern kst_prog_card_done_t s_kst_card_done;

/**
 * @brief Requests handed over.
 *
 * Written by the render loop, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_kst_card_sent;

/**
 * @brief Requests answered.
 *
 * Written by the logger task, read by the render loop and the logger task;
 * atomic.
 */
extern atomic_uint s_kst_card_answered;

/**
 * @brief Run the servo file request handed over, on the logger task; nothing
 *        when none waits.
 */
void kst_card_serve(void);

/** @brief Whether a file request of the KST programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool kst_card_busy(void);
