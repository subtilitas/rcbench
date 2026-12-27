/**
 * @file panel_esc_card.h
 * @brief panel_esc_card.c: the card requests of the ESC wire programmer and of
 *        programming for YGE ESCs.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>

#include "esc_card.h"
#include "yge_card.h"

/**
 * @brief The ESC programmer's card request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_esc_card_sent and s_esc_card_answered.
 */
extern esc_card_req_t s_esc_card_req;

/**
 * @brief The mount the request was taken under (storage_mount_count()): it is
 *        run on that volume or finds no card.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_esc_card_sent and s_esc_card_answered.
 */
extern unsigned s_esc_card_mount;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_esc_card_sent and s_esc_card_answered.
 */
extern esc_card_done_t s_esc_card_done;

/**
 * @brief Requests handed over.
 *
 * Written by the render loop, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_esc_card_sent;

/**
 * @brief Requests answered.
 *
 * Written by the logger task, read by the render loop and the logger task;
 * atomic.
 */
extern atomic_uint s_esc_card_answered;

/** @brief Runs the request handed over, on the log task. */
void esc_card_serve(void);

/** @brief Whether a file request of the ESC wire programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool esc_card_busy(void);

/**
 * @brief The card request of programming for YGE ESCs.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_yge_card_sent and s_yge_card_answered.
 */
extern yge_card_req_t s_yge_card_req;

/**
 * @brief The mount the request was taken under (storage_mount_count()): it is
 *        run on that volume or finds no card.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_yge_card_sent and s_yge_card_answered.
 */
extern unsigned s_yge_card_mount;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_yge_card_sent and s_yge_card_answered.
 */
extern yge_card_done_t s_yge_card_done;

/**
 * @brief Requests handed over.
 *
 * Written by the render loop, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_yge_card_sent;

/**
 * @brief Requests answered.
 *
 * Written by the logger task, read by the render loop and the logger task;
 * atomic.
 */
extern atomic_uint s_yge_card_answered;

/** @brief Runs the request handed over, on the log task. */
void yge_card_serve(void);

/** @brief Whether a file request of the YGE programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool yge_card_busy(void);
