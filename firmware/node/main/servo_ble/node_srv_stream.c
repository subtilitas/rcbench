/**
 * @file node_srv_stream.c
 * @brief The servo node's frames to the panel: see node_srv_stream.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_stream.h"

#include <string.h>

#include "node.h"
#include "node_srv_bsec.h"
#include "node_srv_evq.h"
#include "node_srv_frame.h"
#include "rcnode.h"

void node_srv_stream_send(const node_srv_view_t *view, uint8_t *events,
                          uint16_t ka_shown)
{
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    f.hdr.seq = node_ble_stream_seq();
    f.hdr.t_node = (uint32_t)node_us();
    node_srv_frame_fill(view, *events, &f);
    bool bonded = false;
    bool app_mode = false;
    node_srv_bsec_flags(&bonded, &app_mode);
    node_srv_frame_bond(&f, bonded, app_mode, view->run_free);
    uint8_t b[RCNODE_SRV_LEN];
    if (rcnode_enc_srv(&f, b, sizeof b) == sizeof b) {
        node_ble_stream(b, sizeof b);
        /* An event dropped with the frame (no subscriber, a full queue)
         * is gone: the panel reads the state, the events only name it. */
        *events = 0u;
    }
    if (!node_srv_evq_pwrep()) {
        return;
    }
    rcnode_srv_pw_t r;
    memset(&r, 0, sizeof r);
    r.hdr.seq = node_ble_stream_seq();
    r.hdr.t_node = (uint32_t)node_us();
    node_srv_frame_fill_pw(view, ka_shown, &r);
    uint8_t rb[RCNODE_SRV_PW_LEN];
    if (rcnode_enc_srv_pw(&r, rb, sizeof rb) == sizeof rb) {
        node_ble_stream(rb, sizeof rb);
    }
}
