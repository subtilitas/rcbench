/**
 * @file panel_start.h
 * @brief Why the panel started, read from the chip and handed to the alert
 *        band and the fault log (shared/ui/include/frame/start_reason.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

/**
 * @brief Names the reset reason on the console, and in s_boot_alert after a
 *        fault unless the build's trial has its line there.
 *
 * From app_main, once, after bring_up(): the settings hold the language.
 * In the restart for a C6 that failed (c6_link_bt_off()) the reason is that
 * of the start before, unless that one is in the fault log.
 */
void panel_start_report(void);

/**
 * @brief The fault log line this start owes the card.
 *
 * From the logger task only.
 *
 * @param mounted  A card is mounted.
 * @return The line, NULL when none is to be written now.
 */
const char *panel_start_note(bool mounted);

/**
 * @brief The outcome of writing panel_start_note()'s line.
 *
 * @param written  The line is on the card.
 * @param no_card  No card was mounted at the write.
 */
void panel_start_noted(bool written, bool no_card);
