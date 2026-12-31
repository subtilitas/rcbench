/**
 * @file
 * @brief The browser simulator's example card, for FILES and LOGS.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Put the card in the slot: its files, FILES' card task and LOGS'
 *         hooks. */
void sim_card_init(void);

/**
 * @brief The settings backup's folder: a card in the slot or none.  After
 *        settings_init(), as panel_boot.c calls sbk_init().
 * @param mounted a card is in the slot
 */
void sim_card_backup_init(bool mounted);

/**
 * @brief Once a frame: the bench's state for the card task, whose writes
 *        wait for SAFE, and the settings backup's request.
 * @param armed the bench is ARMED
 */
void sim_card_frame(bool armed);

#ifdef __cplusplus
}
#endif
