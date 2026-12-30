/**
 * @file
 * @brief The rbmod carrier's outputs and programming ports kept in the order
 *        before link protocol 4.48, moved to the order of their connector.
 *
 * From 4.48 PWM0n is J2 position 5 - n (GPIO 5, 4, 2, 1) and PROGP0n is J1
 * position 5 - n (GPIO 0, 13, 14, 15).  Before it the outputs rendered in the
 * order GPIO 2, 4, 5, 1 and the ports were numbered GPIO 13, 14, 15, 0.
 * What was kept by that order moves here, each item to the same GPIO:
 *
 *   - the IOmcu's kept OUTPUTS slots, into cell order, their channels
 *     renumbered from 0 in that order, and CHAN_CFG's channel blocks with
 *     them (rbmod_order_slots());
 *   - the IOmcu's kept SENSE_MAP watches of an output channel, by the same
 *     channel map, and of a programming port, port n to port (n + 1) % 4,
 *     with the ports' kept pulse shapes (rbmod_order_store());
 *   - the panel's SENSORS WATCHES rows at OUT n, from the binding read back
 *     (rbmod_order_channels()).
 *
 * The slots' move is idempotent: a page already in cell order maps every
 * channel to itself.  The ports' move runs once, while the record's order
 * field (out_store_t::order) is 0.
 *
 * A V1 carrier has PROGP01 to PROGP04 on GPIO 15, 0, 13 and 14.  A port number
 * kept under one version names the same GPIO under the other after
 * rbmod_order_port().
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RBMOD_ORDER_H
#define RCBENCH_RBMOD_ORDER_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_outputs.h"
#include "out_bind.h"
#include "out_store_rec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A channel no slot renders, in a channel map. */
#define RBMOD_ORDER_NONE 0xFFu

/**
 * @brief Puts an OUTPUTS page into @p board's cell order: the bound slots
 *        sorted by their pin's cell, their channels renumbered from 0 in
 *        that order, and CHAN_CFG's channel blocks moved with them.
 *
 * Nothing changes, and false comes back, when the page is not one a binding
 * renders: a bound slot after an unbound one, a pin that is no cell, two
 * slots on one cell, or channels that do not run on from 0 slot by slot.
 *
 * @param board the board, as for outbind_board()
 * @param slots the OUTPUTS page, LINK_OS_COUNT registers
 * @param cfg the CHAN_CFG page, LINK_CC_COUNT registers
 * @param map takes, for each old channel, its new one, or
 *            RBMOD_ORDER_NONE; every channel to itself when false comes back
 * @return true when a slot moved
 */
bool rbmod_order_slots(uint16_t board, uint16_t *slots, uint16_t *cfg,
                       uint8_t map[LINK_OUT_CHANNELS]);

/**
 * @brief A SENSE_MAP WATCH value moved: an output channel by @p map, a
 *        programming port n to (n + 1) % 4 when @p ports.
 * @param w the value
 * @param map the channel map of rbmod_order_slots()
 * @param ports the ports' numbers are of the order before 4.48
 * @return the value to keep
 */
uint16_t rbmod_order_watch(uint16_t w, const uint8_t map[LINK_OUT_CHANNELS],
                           bool ports);

/**
 * @brief A kept record of the rbmod carrier's IOmcu in position order:
 *        the slots and channels (rbmod_order_slots()), the watches of an
 *        output channel, and, while out_store_t::order is 0, the watches of
 *        a port and the ports' kept registers and functions; the order
 *        field set.
 * @param s the record
 * @return true when anything moved or the order field was set
 */
bool rbmod_order_store(out_store_t *s);

/**
 * @brief The carrier's version a kept record is of.
 * @param s the record
 * @return OUTBIND_RBMOD_V1 for out_store_t::order OUT_STORE_ORDER_V1, else
 *         OUTBIND_RBMOD_V2, also for NULL
 */
uint8_t rbmod_order_rev(const out_store_t *s);

/**
 * @brief The number a programming port's GPIO has on another version of the
 *        carrier: the port the same wire is on.
 * @param port the port on version @p from, from 0
 * @param from OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2
 * @param to the version whose number is wanted
 * @return the port on version @p to, from 0; @p port when it is none
 */
unsigned rbmod_order_port(unsigned port, uint8_t from, uint8_t to);

/**
 * @brief For a binding of the rbmod carrier as read from an IOmcu of 4.48,
 *        the channel each output had in the order before it.
 * @param b the binding
 * @param map takes, for each channel of the order before 4.48, the channel
 *            in force now, or RBMOD_ORDER_NONE
 * @return false off the carrier
 */
bool rbmod_order_channels(const outbind_t *b, uint8_t map[LINK_OUT_CHANNELS]);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RBMOD_ORDER_H */
