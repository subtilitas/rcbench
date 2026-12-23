/**
 * @file node_roles.h
 * @brief The node images and their roles (pure C, under the host suite,
 *        test_ncore_role): each image's update kind, default role and the
 *        roles it offers, and the roles' console words.
 *
 * | Board         | Kind | Image                | Default  | Offers          |
 * |---------------|------|----------------------|----------|-----------------|
 * | C6-Zero (1)   | 2    | rcbench-node-pwr     | POWER    | POWER, BALANCE  |
 * | C6-Zero (1)   | 3    | rcbench-node-bal     | BALANCE  | POWER, BALANCE  |
 * | ES3C28P (2)   | 4    | rcbench-node-display | POWER    | POWER           |
 * | ES3C28P (2)   | 0    | servo node (USB)     | SERVO    | SERVO           |
 * | WS185 (3)     | 6    | rcbench-node-ws185   | POWER    | POWER, ANGLE    |
 * | WS169 (5)     | 8    | rcbench-node-ws169   | ANGLE    | ANGLE, POWER    |
 *
 * Board 4 (RCNODE_BOARD_C6147) and kind 7 (BLEOTA_KIND_NODE_C6147) stay
 * reserved for nodes on the discontinued Waveshare
 * ESP32-C6-Touch-LCD-1.47; no image is built for them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "ncore_role.h"

/**
 * @brief The image a build is, by its board and update kind.
 * @param board RCNODE_BOARD_*
 * @param kind  the image's update kind, 0 for the servo image
 * @return the image, NULL for a pair no image has
 */
const ncore_role_image_t *node_image(uint8_t board, uint8_t kind);

/**
 * @brief A role's console word.
 * @param role RCNODE_ROLE_*
 * @return "pwr", "bal", "srv" or "ang"; "?" for another
 */
const char *node_role_word(uint8_t role);

/**
 * @brief The role a console word names.
 * @param word "pwr", "bal", "srv" or "ang"; NULL names none
 * @return RCNODE_ROLE_*, 0 for another word
 */
uint8_t node_role_by_word(const char *word);
