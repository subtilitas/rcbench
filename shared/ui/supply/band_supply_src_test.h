/**
 * @file
 * @brief The test seam of band_supply_src.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "band_supply_src.h"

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
 * @brief The output of SUPPLY's model: one in SIM alone.  With an IOmcu on
 *        the link it is no output of the bench.
 * @param m       the model's state
 * @param link_up the link to the IOmcu is up
 * @param in      receives the facts; nothing for NULL
 */
void band_supply_from_model(const supply_state_t *m, bool link_up,
                            band_supply_in_t *in);
