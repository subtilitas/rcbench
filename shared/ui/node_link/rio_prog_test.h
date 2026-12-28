/**
 * @file
 * @brief The test seam of rio_prog.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "rio_prog.h"

/**
 * @brief Why a session on the target's node port does not start now.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 * @return rio_prog_why_t; RIO_PROG_NO_TARGET for a NULL argument.
 */
uint8_t rio_prog_why(const rio_prog_t *p, const rio_t *r,
                     const rio_prog_in_t *in);

/**
 * @brief Whether the node's HITEC page runs a classic entry: its IOmcu
 *        reported LINK_MINOR_HITEC_ENTRY (4.47) or later on this link, so
 *        the page takes both `+` in one step.  Below it a classic OPEN is
 *        refused (prog_node_classic_why()).
 * @param p The module.  @return true then; false for NULL or a link down.
 */
bool rio_prog_classic_ok(const rio_prog_t *p);

/**
 * @brief The KST model's link fields from a publication: the readout, the
 *        images, the answer and outcome, the target (1 + the node's
 *        programming port on S<k>, 0 without one), the port pins, and
 *        the port's power as fixed_on: the node's rail through the port's
 *        switch, on with no reading of its voltage or current, so the
 *        model cycles the supply for CONNECT and after a write.  The card
 *        and bench fields are the caller's.
 * @param pub The publication.
 * @param f   The feed.
 */
void rio_prog_kst_feed(const rio_prog_pub_t *pub, kst_prog_feed_t *f);
