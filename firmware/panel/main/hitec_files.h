/**
 * @file hitec_files.h
 * @brief hitec_files.c: the Hitec programmer's servo files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>

#include "hitec_card.h"

/**
 * @brief The Hitec programmer's servo file request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_card_sent and s_hitec_card_answered.
 */
extern hitec_card_req_t s_hitec_card_req;

/**
 * @brief The mount the request was taken under (storage_mount_count()): it is
 *        run on that volume or finds no card.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_card_sent and s_hitec_card_answered.
 */
extern unsigned s_hitec_card_mount;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_hitec_card_sent and s_hitec_card_answered.
 */
extern hitec_card_done_t s_hitec_card_done;

/**
 * @brief Requests handed over.
 *
 * Written by the render loop, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_hitec_card_sent;

/**
 * @brief Requests answered.
 *
 * Written by the logger task, read by the render loop and the logger task;
 * atomic.
 */
extern atomic_uint s_hitec_card_answered;

/**
 * @brief Run the request handed over on the logger task.  Nothing when
 *        none waits.
 */
void hitec_card_serve(void);

/** @brief Whether a file request of the Hitec programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool hitec_card_busy(void);
