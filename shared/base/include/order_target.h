/**
 * @file
 * @brief The output an order was pressed for: the bench or a servo node's
 *        port, and whether it is another one now.
 *
 * An order that drives an output or switches one on crosses from the screen
 * to the task that carries it out.  The target can move in between: a
 * settings backup loaded, a port renumbered.  The screen stamps the order
 * with the target it showed at the press; the task that takes it compares
 * the stamp with the target of now and refuses an order whose target moved.
 *
 * A STOP, a DISARM, a RELEASE and every OFF are never compared: they act on
 * what is on.
 *
 * A figure not known on either side says nothing: a servo node whose frame
 * is late gives no board, and no order is refused for that.
 *
 * Pure C.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief order_target_t.pin: no GPIO known. */
#define ORDER_PIN_UNKNOWN 0xFFu

/** @brief One output, as a screen names it. */
typedef struct {
    uint8_t node;  /**< the servo node's port, 1 to 9 for S1 to S9; 0 an
                        output of the bench                               */
    uint8_t port;  /**< of the bench: 0 the standard outputs, 1 to 4
                        programming port n; 0 with a node port            */
    uint8_t board; /**< the board of the IOmcu that drives it; 0 not known */
    uint8_t pin;   /**< its GPIO; ORDER_PIN_UNKNOWN not known             */
} order_target_t;

/**
 * @brief A target without board and pin.
 * @param node The servo node's port, 0 for the bench.
 * @param port The bench's output; counts as 0 with a node port.
 * @return The target.
 */
order_target_t order_target(uint8_t node, uint8_t port);

/**
 * @brief Whether an order's target is another one now.
 * @param asked The target the order was pressed for.
 * @param now   The target now.
 * @return true when node or port differ, or board or pin differ and both
 *         sides know them; false for NULL.
 */
bool order_target_moved(const order_target_t *asked,
                        const order_target_t *now);

#ifdef __cplusplus
}
#endif
