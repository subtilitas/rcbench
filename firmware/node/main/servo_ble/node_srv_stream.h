/**
 * @file node_srv_stream.h
 * @brief The servo node's state to the panel: the RCNODE_T_SRV frame and,
 *        when owed, the RCNODE_T_SRV_PW frame, put on the STREAM
 *        characteristic.
 *
 * The `srv` task times the frames (node_srv_link.c, one every
 * RCNODE_SRV_MS, 100ms); this file builds and sends one.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "node_srv.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Send one RCNODE_T_SRV frame of the view and the events collected
 *        since the last, then one RCNODE_T_SRV_PW frame when the panel's
 *        SRV_PWREP is owed (node_srv_evq_pwrep()).
 *
 * @param view     The view; only the `srv` task writes it, so it is read
 *                 without the lock.
 * @param events   NODE_SRV_EV_* since the last frame; cleared when the
 *                 frame was encoded and sent, kept when it was not.
 * @param ka_shown The KEEPALIVE gap for RCNODE_T_SRV_PW, ms
 *                 (node_srv_ka_gap_t's shown).
 */
void node_srv_stream_send(const node_srv_view_t *view, uint8_t *events,
                          uint16_t ka_shown);

#ifdef __cplusplus
}
#endif
