/**
 * @file
 * @brief The browser simulator's addresses: a stable name for each screen
 *        reached by taps ("servo/live"), for the page's "#".
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How many addresses there are.  @return the count */
int sim_route_count(void);

/**
 * @brief Address @p i's name.
 * @param i from 0
 * @return the name; "" past the last
 */
const char *sim_route_name(int i);

/**
 * @brief Address @p i's screen title in the language showing.
 * @param i from 0
 * @return the title; "" past the last
 */
const char *sim_route_title(int i);

/**
 * @brief Open the screen named @p name.
 * @param name an address
 * @return false for a name the list does not hold
 */
bool sim_route_go(const char *name);

/**
 * @brief The address of the screen on top.
 * @return its name; "" for a screen with none
 */
const char *sim_route_now(void);

#ifdef __cplusplus
}
#endif
