/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_node_srv_role needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
typedef struct {
    const char *command;
    const char *help;
    int (*func)(int argc, char **argv);
} esp_console_cmd_t;
int esp_console_cmd_register(const esp_console_cmd_t *cmd);
