/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_node_srv_role needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "freertos/FreeRTOS.h"
typedef struct nc_stub_queue *QueueHandle_t;
QueueHandle_t xQueueCreate(unsigned n, unsigned size);
int xQueueSend(QueueHandle_t q, const void *item, TickType_t wait);
int xQueueReceive(QueueHandle_t q, void *item, TickType_t wait);
