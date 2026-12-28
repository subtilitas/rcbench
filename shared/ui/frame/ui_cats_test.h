/**
 * @file
 * @brief The test seam of ui_cats.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_cats.h"

/**
 * @brief Seed the built-in xorshift.
 * @param seed the seed; 0 is taken as 1, which xorshift needs nonzero
 */
void ui_cats_seed(uint32_t seed);

/**
 * @brief Put one pose, or none, in place of the random pick.
 * @param pose index into ui_cat_poses[], UI_CAT_RANDOM or UI_CAT_NONE;
 *        anything else is UI_CAT_NONE
 */
void ui_cats_force(int pose);
