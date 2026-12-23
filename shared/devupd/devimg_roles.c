/**
 * @file devimg_roles.c
 * @brief The roles a node image runs (devimg_node_roles() of devimg.h),
 *        apart from the image checks, so SETUP > WIRELESS' NODE ROLE links
 *        no image code.
 *
 * SPDX-License-Identifier: MIT
 */
#include "devimg.h"

#include "bleota.h"
#include "rcnode.h"

uint8_t devimg_node_roles(uint8_t board, uint8_t kind)
{
    const uint8_t pwr = DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER);
    switch (kind) {
    case BLEOTA_KIND_NODE_POWER:
    case BLEOTA_KIND_NODE_BAL:
        return board == RCNODE_BOARD_C6_ZERO
                   ? (uint8_t)(pwr | DEVIMG_ROLE_BIT(RCNODE_ROLE_BALANCE))
                   : 0u;
    case BLEOTA_KIND_NODE_POWER_S3:
        return board == RCNODE_BOARD_ES3C28P ? pwr : 0u;
    case BLEOTA_KIND_NODE_WS185:
        return board == RCNODE_BOARD_WS185
                   ? (uint8_t)(pwr | DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE))
                   : 0u;
    case BLEOTA_KIND_NODE_WS169:
        return board == RCNODE_BOARD_WS169
                   ? (uint8_t)(pwr | DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE))
                   : 0u;
    case BLEOTA_KIND_NODE_C6147:   /* discontinued; nodes in use run it */
        return board == RCNODE_BOARD_C6147
                   ? (uint8_t)(pwr | DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE))
                   : 0u;
    default:
        return 0u;
    }
}
