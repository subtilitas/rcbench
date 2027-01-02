/**
 * @file
 * @brief panel_rx.c: the receiver pages and the pass-through of a bus
 *        receiver.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_msg.h"
#include "rx_link.h"
#include "rx_pass_link.h"

/**
 * @brief Write CLEAR to the control page, lifting a latched failsafe: the
 *        panel's only writer of it (start_clear_write()), which ends a
 *        pass-through's ask that still waits first.  Control task only.
 * @param reply takes the answer
 * @return true when the IOmcu acknowledged
 */
bool control_clear_failsafe(link_msg_t *reply);

/**
 * @brief One exchange of a page's module, as rx_link_xchg_fn.  Control task.
 * @param ctx  Unused.
 * @param x    The exchange.
 * @param regs Receives a read's registers.
 * @return RX_LINK_ACK, a NACK's reason, or RX_LINK_NO_ANSWER.
 */
int rx_xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs);

/** @brief Starts the receiver module; control task, once. */
void rx_init(void);

/** @brief The first part of the receiver module's pass: the pass-through's
 *         ON and OFF and the stop edge.  An OFF's ENABLE 0 goes out here,
 *         before every other exchange of the pass; control task, every
 *         pass, right after the arming service.
 *  @param link_up whether the IOmcu answers */
void rx_urgent(bool link_up);

/** @brief One pass of the receiver pages' module: the screen's ask, a stop
 *         and the exchanges; control task, every pass.
 *  @param link_up whether the IOmcu answers */
void rx_pass(bool link_up);

/** @brief What the RECEIVER screen is fed; under the snapshot's lock.
 *  @param f receives the feed
 *  @param p receives the pass-through's feed */
void rx_publish(rx_link_feed_t *f, rx_pass_feed_t *p);

/**
 * @brief The outputs' binding changes or was read: the receiver map waits for
 *        the screens to follow it (rx_pass_link_rebound()).  Control task.
 * @return the number the screens confirm (rxp_map_confirm())
 */
uint32_t rx_pass_rebound(void);

/**
 * @brief Whether the receiver pass-through may be armed now
 *        (rx_pass_link_arm_ok()); the control task asks it as it applies the
 *        RECEIVER screen's ARM.
 * @return true when it may.
 */
bool rx_pass_arm_ok(void);

/**
 * @brief Whether SERVO's ARM must be refused: the receiver pass-through feeds
 *        outputs, or the panel does not know it does not
 *        (rx_pass_link_servo_block()).  The control task asks it where the
 *        ARM is applied.
 * @return true to refuse.
 */
bool rx_pass_servo_block(void);

/**
 * @brief Whether the pass-through's state is unconfirmed
 *        (rx_pass_link_unconfirmed()), for the reason an ARM is refused.
 * @return true when the pass-through's state is unconfirmed
 *         (rx_pass_link_unconfirmed()).
 */
bool rx_pass_unconfirmed(void);

/** @brief The IOmcu answered its identity read.
 *  @param minor its protocol minor
 *  @param caps  its capability bitmap */
void rx_came_up(uint16_t minor, uint16_t caps);

/** @brief The snapshot's feed to the RECEIVER screen; render loop. */
void rx_ui_service(void);
