/**
 * @file
 * @brief The FreeRTOS queue calls node_srv_evq.c makes; test_node_srv_pump.c
 *         defines them.
 *
 * SPDX-License-Identifier: MIT
 *
 */
#pragma once
#include "FreeRTOS.h"
typedef struct node_stub_queue *QueueHandle_t;
QueueHandle_t xQueueCreate(UBaseType_t len, UBaseType_t size);
BaseType_t xQueueSend(QueueHandle_t q, const void *item, TickType_t wait);
BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait);
