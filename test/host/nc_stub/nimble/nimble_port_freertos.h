/**
 * @file
 * @brief A stand-in for NimBLE's host task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
void nimble_port_freertos_init(void (*fn)(void *arg));
void nimble_port_freertos_deinit(void);
