/**
 * @file
 * @brief The control task's side of the RECEIVER screen's ask: a chosen bus
 *        is opened as it is, AUTO is the bus search (rxbus_auto.h) running
 *        over the link module.
 *
 * rx_auto_pass() runs every pass of the control task.  It reads what the line
 * reports (rx_link_feed()), steps the search when the screen asks for AUTO,
 * and hands the link module the decoder of the bus to open.  A bus the panel
 * has no decoder for opens S.BUS.  The screen's asks (rx_link_want(): opening
 * the screen with AUTO, a change of port, a bus chosen) give the line a token;
 * the search's own steps (rx_link_step()) give one only while the line runs
 * and is not parked, so the search never opens a parked line.  Leaving AUTO,
 * closing the line and a change of port start the search afresh.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_AUTO_H
#define RCBENCH_RX_AUTO_H

#include <stdbool.h>
#include <stdint.h>

#include "rx_link.h"
#include "rxbus_auto.h"
#include "rxbus_set.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The search and what it was last asked. */
typedef struct {
    rxbus_auto_t m;     /**< the machine                                    */
    bool         on;    /**< the search runs                                */
    uint8_t      port;  /**< the port it runs on                            */
} rx_auto_t;

/**
 * @brief Clears the search.
 * @param a The search.
 */
void rx_auto_init(rx_auto_t *a);

/**
 * @brief One pass: makes the link module's ask match the screen's.
 * @param a      The search.
 * @param l      The link module.
 * @param set    The decoders.
 * @param open   The screen asks for the line.
 * @param port   Its port, 0 to 3.
 * @param bus    An rxbus_id_t, or RXBUS_AUTO_ASK.
 * @param now_ms The time, ms.
 */
void rx_auto_pass(rx_auto_t *a, rx_link_t *l, rxbus_set_t *set, bool open,
                  uint8_t port, uint8_t bus, uint32_t now_ms);

/**
 * @brief One pass while the pass-through holds the line on a bus it names, in
 *        place of rx_auto_pass(): the line stays on that bus.  A search that
 *        found this bus on this port stands still and keeps its find, so the
 *        end of the pass-through changes nothing of the line and a new ON
 *        finds the same bus; any other search ends.
 * @param a    The search.
 * @param l    The link module.
 * @param set  The decoders.
 * @param ask  What the screen asks: an rxbus_id_t, or RXBUS_AUTO_ASK.
 * @param port The pass-through's port, 0 to 3.
 * @param bus  Its bus, an rxbus_id_t.
 */
void rx_auto_pass_on(rx_auto_t *a, rx_link_t *l, rxbus_set_t *set, uint8_t ask,
                     uint8_t port, uint8_t bus);

/**
 * @brief The user chose a bus or a port: a parked line is resumed and the
 *        search begins again at the first bus, even when the choice is the one
 *        in force.
 * @param a The search.
 * @param l The link module.
 */
void rx_auto_choice(rx_auto_t *a, rx_link_t *l);

/**
 * @brief What the search is doing, for the screen.
 * @param a The search.
 * @return An rxbus_auto_state_t; OFF while a bus is chosen.
 */
uint8_t rx_auto_state(const rx_auto_t *a);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_AUTO_H */
