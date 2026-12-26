/**
 * @file
 * @brief The output an order was pressed for; see order_target.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "order_target.h"

#include <stddef.h>

order_target_t order_target(uint8_t node, uint8_t port)
{
    const order_target_t t = { .node = node,
                               .port = node != 0u ? (uint8_t)0u : port,
                               .board = 0u,
                               .pin = (uint8_t)ORDER_PIN_UNKNOWN };
    return t;
}

bool order_target_moved(const order_target_t *asked, const order_target_t *now)
{
    if (asked == NULL || now == NULL) {
        return false;
    }
    if (asked->node != now->node || asked->port != now->port) {
        return true;
    }
    if (asked->board != 0u && now->board != 0u && asked->board != now->board) {
        return true;
    }
    return asked->pin != ORDER_PIN_UNKNOWN && now->pin != ORDER_PIN_UNKNOWN
           && asked->pin != now->pin;
}
