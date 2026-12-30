/**
 * @file
 * @brief RECEIVER: why its line does not listen, and what its decoder's last
 *        counter counts, in words.  Private to analyser_screen.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rxbus.h"

/**
 * @brief The state card's line while the line does not listen.
 * @param status  The link's rx_link_status_t.
 * @param refusal The last OPEN's link_rx_ref_t, or RX_LINK_REF_NO_REPLY.
 * @param no_beat The IOmcu gets no heartbeat (supply_refusal_no_beat()): the
 *                way out of an UNSAFE is the wire's, else STOP's reset.
 * @return The text; NULL while the line listens (RX_LINK_S_RUN).
 */
const char *analyser_why_link(uint8_t status, uint8_t refusal, bool no_beat);

/**
 * @brief The label of the decoder's last counter: wrong footers for S.BUS,
 *        wrong CRCs for the buses that carry one, wrong slots for PPM.
 * @param bus The bus on the line.
 * @return The label.
 */
const char *analyser_tail_label(rxbus_id_t bus);
