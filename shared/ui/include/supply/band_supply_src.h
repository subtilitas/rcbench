/**
 * @file band_supply_src.h
 * @brief The facts of the band's supply chip (band_supply.h) from the
 *        panel's ends of the IOmcu's pages and from the servo node's frame.
 *
 * Reads the link states and changes none.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "band_supply.h"
#include "prog_supply_link.h"
#include "srv_node.h"
#include "supply_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long the ports' 5V and its state stand after a read that was
 *         not answered, ms: the SUPPLY page's own limit. */
#define BAND_SUPPLY_PROG_GRACE_MS SUPPLY_LINK_STALE_MS

/**
 * @brief The PD mini's output from the SUPPLY page.
 *
 * On while the page reads the module on, or possibly on (LINK_SP_LIVE) with
 * the module answering; not known once the page's read is
 * SUPPLY_LINK_STALE_MS old, or while a module that may be on does not
 * answer.  The voltage is the module's measured output, for as long as its
 * readings move.
 * @param l      the link state
 * @param offs   the panel's OFFs, errors and stops, counted
 * @param now_ms the time, ms
 * @param in     receives the facts; nothing for NULL
 */
void band_supply_from_page(const supply_link_t *l, uint32_t offs,
                           uint32_t now_ms, band_supply_in_t *in);

/**
 * @brief Whether the SUPPLY page tells the output, and not the model: the PD
 *        mini is enabled in SETUP, or its output was on or may be on
 *        (LINK_SP_ON, LINK_SP_LIVE) as last read, or the page still reads a
 *        module wired.
 * @param l       the link state
 * @param enabled the PD mini is the supply (SETUP)
 * @return true for the page
 */
bool band_supply_page_in_use(const supply_link_t *l, bool enabled);

/**
 * @brief The output of SUPPLY's model: one in SIM alone.  With an IOmcu on
 *        the link it is no output of the bench.
 * @param m       the model's state
 * @param link_up the link to the IOmcu is up
 * @param in      receives the facts; nothing for NULL
 */
void band_supply_from_model(const supply_state_t *m, bool link_up,
                            band_supply_in_t *in);

/**
 * @brief SUPPLY's output: the page's or the model's
 *        (band_supply_page_in_use()).
 * @param l       the link state
 * @param enabled the PD mini is the supply (SETUP)
 * @param m       the model's state
 * @param link_up the link to the IOmcu is up
 * @param offs    the panel's OFFs, errors and stops, counted
 * @param now_ms  the time, ms
 * @param in      receives the facts; nothing for NULL
 */
void band_supply_main(const supply_link_t *l, bool enabled,
                      const supply_state_t *m, bool link_up, uint32_t offs,
                      uint32_t now_ms, band_supply_in_t *in);

/**
 * @brief The programming ports' own 5V from the PROG_SUPPLY page.  The board
 *        does not measure it on that page: the voltage is the converter's
 *        nominal 5V.
 * @param l       the link state
 * @param offs    the panel's OFFs, errors and stops, counted
 * @param link_up the link to the IOmcu is up
 * @param in      receives the facts; nothing for NULL
 */
void band_supply_from_prog(const prog_supply_link_t *l, uint32_t offs,
                           bool link_up, band_supply_in_t *in);

/**
 * @brief The servo node's rail from its last frame, its voltage as the
 *        node's IOmcu measures it (rail_mv; none on a board that does not).
 *        Not known while the link of a bound node brings no frame, or its
 *        frames say that it has no IOmcu, if the rail was on before: a node
 *        whose rail never read on stays off (band_supply_in_t.due).
 * @param c      the node's controller
 * @param held   a programmer holds a node port; its power cycle has the rail
 *               off only on a board without port switches (FITTED 0)
 * @param offs   the panel's stops, errors and OFFs of the rail, counted
 * @param now_ms the time, ms
 * @param in     receives the facts; nothing for NULL
 */
void band_supply_from_node(const srv_node_t *c, bool held, uint32_t offs,
                           uint32_t now_ms, band_supply_in_t *in);

#ifdef __cplusplus
}
#endif
