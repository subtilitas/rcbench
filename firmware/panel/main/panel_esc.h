/**
 * @file panel_esc.h
 * @brief panel_esc.c: the ESC wire programmer in the control task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "esc_link.h"
#include "esc_prog.h"
#include "page_req.h"

/** @brief The ESC_WIRE page's module (4.34).  Control task only. */
extern esc_link_t s_esc_link;

/**
 * @brief The gate the ESC programmer's commands are claimed at.
 *
 * Claimed by the render loop and the control task; atomic words.
 */
extern esc_prog_gate_t s_esc_gate;

/**
 * @brief The ESC programmer's commands.
 *
 * Queue, made before the tasks start: the render loop sends, the control task
 * takes.
 */
extern QueueHandle_t s_esc_q;

/** @brief The ESC programmer's commands, and a stop; control task. */
void esc_commands(void);

/** @brief One pass of the ESC_WIRE page's module; control task, every pass.
 *  @param link_up whether the IOmcu answers */
void esc_pass(bool link_up);

/**
 * @brief One exchange with the bench's IOmcu for the modules of the ESC_WIRE
 *        and the YGE_PROG page, as page_req_xchg_fn; control task.
 * @param ctx  Unused.
 * @param x    The exchange.
 * @param regs Receives a read's registers.
 * @return PAGE_REQ_ACK, a NACK's reason, or PAGE_REQ_NO_ANSWER.
 */
int esc_page_xchg(void *ctx, const page_req_xfer_t *x, uint16_t *regs);

/** @brief Whether the ESC_WIRE page holds a pin.
 *  @return true while it does */
bool esc_taken(void);

/** @brief The programming port the ESC_WIRE page holds, as last read.
 *  @return 0 to 3; -1 while it holds none, or an output slot's pin */
int esc_taken_port(void);

/** @brief The ESC wire programmer's errors, counted since the panel's start.
 *  @return the count, modulo 2^32 */
uint32_t esc_faults(void);

/** @brief What the ESC programmer's model is fed; under the snapshot's lock.
 *  @param f receives the feed */
void esc_publish(esc_prog_feed_t *f);
