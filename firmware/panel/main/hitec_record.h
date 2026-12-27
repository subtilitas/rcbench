/**
 * @file hitec_record.h
 * @brief hitec_record.c: the Hitec programmer's record, HITEC.TXT.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stddef.h>

#include "hitec_card.h"

/**
 * @brief The record's text, as hitec_card_text() writes it.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_file_sent and s_hitec_file_done.
 */
extern char s_hitec_file[HITEC_CARD_TEXT_MAX];

/**
 * @brief The bytes of s_hitec_file to write; 0 removes the record.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_file_sent and s_hitec_file_done.
 */
extern size_t s_hitec_file_len;

/**
 * @brief The mount the text is written to (storage_mount_count()).
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_file_sent and s_hitec_file_done.
 */
extern unsigned s_hitec_file_mount;

/**
 * @brief Texts the render loop handed over; one ahead of s_hitec_file_done
 *        while one waits.
 *
 * Written by the render loop, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_hitec_file_sent;

/**
 * @brief Texts the logger has written or given up on.
 *
 * Written by the logger task, read by the render loop and the logger task;
 * atomic.
 */
extern atomic_uint s_hitec_file_done;

/**
 * @brief Whether the card took the last text whole.
 *
 * Written by the logger task, read by the render loop; atomic.
 */
extern atomic_bool s_hitec_file_ok;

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
