/**
 * @file panel_kst.h
 * @brief panel_kst.c: the KST programmer in the control task; with its queue
 *        of main.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "kst_link.h"
#include "kst_prog.h"
#include "order_target.h"

/**
 * @brief The KST programmer's commands.
 *
 * Queue, made before the tasks start: the render loop sends, the control task
 * takes.
 */
extern QueueHandle_t s_kst_q;

/** @brief The KST page's module (4.12).  Control task only. */
extern kst_link_t s_kst_link;

/**
 * @brief The gate the servo programmer's commands are claimed at.
 *
 * Claimed by the render loop and the control task; atomic words.
 */
extern kst_prog_gate_t s_kst_gate;

void kst_commands(void);

/** @brief One pass of the KST page's module; control task. */
void kst_link_service(void);

void kst_publish(kst_prog_feed_t *f);

/** @brief Whether the KST page holds a port or an operation of it runs;
 *         control task.
 *  @return true while it does */
bool kst_taken(void);

/** @brief The port the KST page holds, as last read; control task.
 *  @return its number, of use while kst_taken() */
int kst_taken_port(void);

/** @brief The KST programmer's errors, counted since the panel's start.
 *  @return the count, modulo 2^32 */
uint32_t kst_faults(void);

/** @brief KST's place in the control task's passes: nothing.  Its exchange
 *         is one of the polls' (kst_link_service()).
 *  @param link_up whether the IOmcu answers */
void kst_pass(bool link_up);

/**
 * @brief Whether the port a servo programmer's CONNECT was pressed for is no
 *        longer SERVO's target: another port or board, or the bench's port on
 *        another pin (order_target_moved()).  Control task.
 * @param asked The CONNECT's port.
 * @return true then: nothing is sent, the caller answers MOVED.
 */
bool prog_order_moved(const order_target_t *asked);
