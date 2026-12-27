/**
 * @file hitec_record.h
 * @brief hitec_record.c: the Hitec programmer's record, HITEC.TXT.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "hitec_card.h"
#include "panel_card_job.h"

/**
 * @brief The hand-over of the record: the text, its length and whether the
 *        card took it.
 *
 * Written by the render loop and the logger task, read by both; its counts
 * are atomics, the rest handed over by them (panel_card_job.h).
 */
extern card_job_t s_hitec_record;

/**
 * @brief The record's text, as hitec_card_text() writes it.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_record.
 */
extern char s_hitec_file[HITEC_CARD_TEXT_MAX];

/**
 * @brief The bytes of s_hitec_file to write.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_record.
 */
extern size_t s_hitec_file_len;

/**
 * @brief Whether the card took the last text whole.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_hitec_record.
 */
extern bool s_hitec_file_ok;

/**
 * @brief Write the text the render loop handed over, on the logger task:
 *        HITEC.NEW, then its name HITEC.TXT.  Nothing when none waits.
 */
void hitec_record_write(void);

/**
 * @brief Read the record from the card into the Hitec programmer, once,
 *        at the start before the tasks run.
 */
void hitec_record_load(void);
