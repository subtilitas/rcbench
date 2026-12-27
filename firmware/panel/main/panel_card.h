/**
 * @file panel_card.h
 * @brief panel_card.c: the log viewer's way to the card, and the KST
 *        programmer's record and servo files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "kst_prog.h"
#include "log_viewer_screen.h"
#include "panel_card_job.h"

/** @brief Read once at start-up, from bring_up(). */
void esc_profiles_load(void);

/** @brief The log viewer's way to the card.  Constant. */
extern const log_viewer_io_t k_card_io;

/**
 * @brief The hand-over of the programmer's record, KST.TXT: the text, its
 *        length and whether the card took it.  Its mount is the one whose
 *        record the model holds: written to that volume or not at all.
 *
 * Written by the render loop and the logger task, read by both; its counts
 * are atomics, the rest handed over by them (panel_card_job.h).
 */
extern card_job_t s_kst_record;

/**
 * @brief The record's text.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_record.
 */
extern char s_kst_file[KST_PROG_FILE_MAX];

/**
 * @brief Bytes of s_kst_file to write.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_record.
 */
extern size_t s_kst_file_len;

/**
 * @brief Whether the card took the last record whole.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_kst_record.
 */
extern bool s_kst_file_ok;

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
 * @brief The hand-over of the KST programmer's servo file request.
 *
 * Written by the render loop and the logger task, read by both; its counts
 * are atomics, the rest handed over by them (panel_card_job.h).
 */
extern card_job_t s_kst_card;

/**
 * @brief The request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_kst_card.
 */
extern kst_prog_card_req_t s_kst_card_req;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_kst_card.
 */
extern kst_prog_card_done_t s_kst_card_done;

/**
 * @brief Run the servo file request handed over, on the logger task; nothing
 *        when none waits.
 */
void kst_card_serve(void);

/** @brief Whether a file request of the KST programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool kst_card_busy(void);
