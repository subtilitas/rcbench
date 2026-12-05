/**
 * @file nc_console.h
 * @brief The node core's USB console: the REPL (read-eval-print loop) on
 *        the board's USB, the `help` command, and the command tables a
 *        node or the Dial adds.  The commands are the caller's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "esp_console.h"

/** @brief Where the REPL reads and writes. */
typedef enum {
    NC_CONSOLE_USB_JTAG = 0,  /**< the chip's USB Serial/JTAG driver */
    NC_CONSOLE_STDIO,         /**< stdin and stdout as the console sets them up */
} nc_console_dev_t;

/**
 * @brief Make the REPL ready.
 * @param prompt the prompt, kept by the caller
 * @param dev    NC_CONSOLE_*
 * @return true when the REPL exists
 */
bool nc_console_begin(const char *prompt, nc_console_dev_t dev);

/**
 * @brief Register commands.
 * @param cmds the commands, kept by the caller
 * @param n    their count
 */
void nc_console_add(const esp_console_cmd_t *cmds, size_t n);

/** @brief Register `help` and start the REPL's task; does nothing when
 *         nc_console_begin() failed. */
void nc_console_run(void);
