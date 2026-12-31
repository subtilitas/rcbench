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
 * @brief The bench's state for the card task, whose writes wait for SAFE.
 * @param armed the bench is ARMED
 */
void sim_card_armed(bool armed);

#ifdef __cplusplus
}
#endif
