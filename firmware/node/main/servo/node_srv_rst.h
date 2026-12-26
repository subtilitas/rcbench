/**
 * @file node_srv_rst.h
 * @brief The servo node's RESTART in the control task: the request's
 *        judgement on the live state, the gate that refuses every ON, ARM
 *        and RUN once it is taken, and the moment the node restarts.  Pure
 *        C, under the host suite (test_node_srv_menu).
 *
 * The screen's RESTART hold only posts EV_RESTART.  The `srv` task is the
 * only path that switches the rail, a port or the arming, so the judgement
 * and the gate sit in one step of it: nothing moves between them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The restart waits for the OFF's answer: at least, at most, ms. @{ */
#define NSX_MIN_MS 100u
#define NSX_MAX_MS 500u /**< the longest wait */
/** @} */

/** @brief The restart's state. */
typedef struct {
    bool     taken; /**< a RESTART was taken: the gate is shut until the node restarts */
    uint32_t ms;    /**< when */
} nsx_t;

/**
 * @brief Judge a RESTART request and, when it passes, take it.
 * @param x          The state.
 * @param v          The control task's view, synced with its policy, card and switch.
 * @param on_waiting An ON waits to go out or for the PD mini (nsp_busy()).
 * @param now        The clock, ms.
 * @return NSS_RS_OK when taken (the caller owes the rail's and the ports' OFF),
 *         else the reason it was refused; nothing changes then.
 */
nss_rs_t nsx_take(nsx_t *x, const node_srv_view_t *v, bool on_waiting, uint32_t now);

/**
 * @brief Whether an operation is refused: after a RESTART was taken every
 *        ON, ARM, ACCEPT, RUN and card hold is.  KEEPALIVE, SAFE, a card's
 *        release, a run's end and a RESTART again pass.
 * @param x    The state.
 * @param kind The operation, EV_* of node_srv_evq.h.
 * @return true when it is refused.
 */
bool nsx_refuses(const nsx_t *x, uint8_t kind);

/**
 * @brief Whether the node restarts now.
 * @param x          The state.
 * @param now        The clock, ms.
 * @param off_answered The OFF was answered: nothing owed to the IOmcu.
 * @return true after NSX_MIN_MS with the OFF answered, or after NSX_MAX_MS.
 */
bool nsx_due(const nsx_t *x, uint32_t now, bool off_answered);

#ifdef __cplusplus
}
#endif
