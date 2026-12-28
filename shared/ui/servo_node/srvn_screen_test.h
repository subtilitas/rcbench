/**
 * @file
 * @brief The test seam of srvn_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srvn_screen.h"

/**
 * @brief The channel view's channel, 0 to 8; -1 while it is closed.
 * @return 0 to 8, or -1.
 */
int srvn_screen_channel(void);

/**
 * @brief The channel whose source list is open, 0 to 8; -1 while closed.
 * @return 0 to 8, or -1.
 */
int srvn_screen_list(void);

/**
 * @brief The 50ms buckets the channel view's 10s traces hold, 0 to 200
 *        (srvn_graph_count()); 0 again whenever no current window stands
 *        (the link's end, another node, a stalled stream) or the stream's
 *        count falls.  @return 0 to 200 buckets.
 */
int srvn_screen_trace_count(void);

/**
 * @brief The servo node's log (srv_log.h), for the logger's level and the
 *        tests.  @return It; never NULL.
 */
const srv_log_t *srvn_screen_log(void);

/**
 * @brief The traces (srvn_graph.h).  @return They; never NULL.
 */
const srvn_graph_t *srvn_screen_graph(void);

/** @brief GRAPH's span.  @return An srvn_span_t. */
srvn_span_t srvn_screen_span(void);

/** @brief GRAPH's quantity.  @return An srvn_gq_t. */
srvn_gq_t srvn_screen_gq(void);

/** @brief GRAPH's scale is one for all 9.  @return true for SHARED. */
bool srvn_screen_shared(void);

/**
 * @brief The set point the POWER tab's keys hold, mV; 0 before one is
 *        read.  @return mV, or 0.
 */
uint16_t srvn_screen_mv(void);
