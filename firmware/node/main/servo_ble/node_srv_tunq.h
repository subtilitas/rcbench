/**
 * @file node_srv_tunq.h
 * @brief The page tunnel's glue on the `srv` task (node_srv_tun.h): the
 *        GATT callback's mailbox of one batch, the drop at a STOP, the
 *        all-off writes or the link's end, one frame a turn, and the
 *        answers on STREAM as RCNODE_T_SRV_TANS.  Internal to the servo
 *        role.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "link_msg.h"
#include "node_srv_tun.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------- node_srv_link.c lends */

/**
 * @brief One tunnelled request as the node's own exchange: a WRITE through
 *        link_write_acked(), a READ through link_read_window(), given way
 *        as a poll read is.
 *        The exchange asks @p live after each pump, before it sends and
 *        while it waits: a batch dropped meanwhile (a STOP, the link's end,
 *        the all-off writes) gives the exchange up, unsent or unrepeated.
 * @param req   The request: one frame's READ or WRITE.
 * @param reply Receives the answer.
 * @param live  Whether the exchange's batch still stands (ntun_live());
 *              NULL always.
 * @return NTUN_X_ANSWERED, NTUN_X_NO_ANSWER, or NTUN_X_GAVE_WAY when the
 *         exchange gave way to CONTROL, the screen's OFF or the all-off
 *         writes, or its batch was dropped.
 */
ntun_x_t node_srv_link_xchg(const link_msg_t *req, link_msg_t *reply,
                            bool (*live)(void));

/* ----------------------------------------------------- node_srv_tunq.c */

/**
 * @brief From the pump: the GATT callback's batch taken, or the batch in
 *        flight and the one waiting dropped.
 * @param ble_up The link stands.
 * @param off    The all-off writes are owed.
 * @param stop   A STOP was taken in this pump (ntun_pump()).
 */
void node_srv_tunq_pump(bool ble_up, bool off, bool stop);

/**
 * @brief The task's turn: the next frame of the batch in flight.
 * @return true when a frame ran or the batch ended.
 */
bool node_srv_tunq_work(void);

#ifdef __cplusplus
}
#endif
