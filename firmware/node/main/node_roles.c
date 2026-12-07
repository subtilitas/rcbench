/**
 * @file node_roles.c
 * @brief The node images and their roles (node_roles.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_roles.h"

#include <stddef.h>
#include <string.h>

#include "bleota.h"
#include "rcnode.h"

/** @brief An image and the board it runs on. */
typedef struct {
    uint8_t            board;  /**< RCNODE_BOARD_* */
    ncore_role_image_t img;    /**< kind, default, offered roles */
} image_row_t;

/** @brief The images. */
static const image_row_t k_images[] = {
    { RCNODE_BOARD_C6_ZERO,
      { BLEOTA_KIND_NODE_POWER, RCNODE_ROLE_POWER,
        NCORE_ROLE_BIT(RCNODE_ROLE_POWER) | NCORE_ROLE_BIT(RCNODE_ROLE_BALANCE) } },
    { RCNODE_BOARD_C6_ZERO,
      { BLEOTA_KIND_NODE_BAL, RCNODE_ROLE_BALANCE,
        NCORE_ROLE_BIT(RCNODE_ROLE_POWER) | NCORE_ROLE_BIT(RCNODE_ROLE_BALANCE) } },
    { RCNODE_BOARD_ES3C28P,
      { BLEOTA_KIND_NODE_POWER_S3, RCNODE_ROLE_POWER,
        NCORE_ROLE_BIT(RCNODE_ROLE_POWER) } },
    { RCNODE_BOARD_ES3C28P,
      { 0u, RCNODE_ROLE_SERVO, NCORE_ROLE_BIT(RCNODE_ROLE_SERVO) } },
    { RCNODE_BOARD_WS185,
      { BLEOTA_KIND_NODE_WS185, RCNODE_ROLE_POWER,
        NCORE_ROLE_BIT(RCNODE_ROLE_POWER) | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE) } },
    { RCNODE_BOARD_C6147,
      { BLEOTA_KIND_NODE_C6147, RCNODE_ROLE_ANGLE,
        NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE) | NCORE_ROLE_BIT(RCNODE_ROLE_POWER) } },
};

const ncore_role_image_t *node_image(uint8_t board, uint8_t kind)
{
    for (size_t k = 0u; k < sizeof k_images / sizeof k_images[0]; ++k) {
        if (k_images[k].board == board && k_images[k].img.kind == kind) {
            return &k_images[k].img;
        }
    }
    return NULL;
}

const char *node_role_word(uint8_t role)
{
    switch (role) {
    case RCNODE_ROLE_POWER:   return "pwr";
    case RCNODE_ROLE_BALANCE: return "bal";
    case RCNODE_ROLE_SERVO:   return "srv";
    case RCNODE_ROLE_ANGLE:   return "ang";
    default:                  return "?";
    }
}

uint8_t node_role_by_word(const char *word)
{
    if (word == NULL) {
        return 0u;
    }
    for (uint8_t r = RCNODE_ROLE_POWER; r <= RCNODE_ROLE_ANGLE; ++r) {
        if (strcmp(word, node_role_word(r)) == 0) {
            return r;
        }
    }
    return 0u;
}
