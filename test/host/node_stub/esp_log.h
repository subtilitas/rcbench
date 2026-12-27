/**
 * @file
 * @brief ESP-IDF's log for test_node_srv_pump: the arguments are used, nothing
 *         is printed.
 *
 * SPDX-License-Identifier: MIT
 *
 */
#pragma once
#include <stdio.h>
#define ESP_LOGW(tag, ...) ((void)(tag), (void)snprintf(NULL, 0u, __VA_ARGS__))
#define ESP_LOGI(tag, ...) ESP_LOGW(tag, __VA_ARGS__)
#define ESP_LOGE(tag, ...) ESP_LOGW(tag, __VA_ARGS__)
