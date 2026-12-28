/**
 * @file
 * @brief The test seam of srv_pair.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_pair.h"

/**
 * @brief The band's line for a refused ARM or ACCEPT, or an ended wait.
 * @param why The reason.
 * @return Its text, or TX_COUNT for one that gets no line (PAIR_OK,
 *         PAIR_WAITING, a panel stop or DISARM during the wait).
 */
ui_text_id_t srv_pair_why_text(pair_why_t why);

/**
 * @brief The band's line for an error of the pair.
 * @param err The error.
 * @return Its text; ALERT_SRV_LOST for PAIR_ERR_NONE.
 */
ui_text_id_t srv_pair_err_text(pair_err_t err);
