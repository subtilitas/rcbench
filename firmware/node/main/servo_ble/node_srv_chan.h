/**
 * @file node_srv_chan.h
 * @brief The `srv` task's side of the central's channel stream and
 *        operations (node_srv_win.h), and what node_srv_link.c lends it.
 *        Internal to the servo role.
 *
 * node_srv_chan.c sends RCNODE_T_SRV_WIN every 50ms or 100ms and
 * RCNODE_T_SRV_PASS every 500ms after RCNODE_OP_SRV_WINREP, from the pump.
 * A SETMV, SOURCE or PEAKS waits in a queue of NSW_FIFO and is judged when
 * the task gives it a turn; after a SOURCE that was not taken whole the
 * next SOURCE waits until PASS was read again (nsw_waits()); a CMD replaces the one before it and goes at
 * most every NODE_SRV_CMD_MIN_MS.  Its writes go through
 * node_srv_link_write() and give way to CONTROL, the screen's OFF and the
 * all-off writes as the poll's reads do.  Every function but
 * node_srv_post_chan() and node_srv_link_take_peaks() runs on `srv`.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "node_srv.h"
#include "node_srv_poll.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The shortest time between two CMD rounds on the UART, ms. */
#define NODE_SRV_CMD_MIN_MS 20u

/* ------------------------------------------------- node_srv_link.c lends */

/**
 * @brief One write to the IOmcu for a channel operation, given way as a
 *        read is.
 * @param page The page.  @param off The first register.
 * @param n The count.  @param regs The values.
 * @param why Receives the NACK's code with RCNODE_SOR_NACK.
 * @return RCNODE_SOR_TAKEN, _NACK or _NO_ANSWER.
 */
uint8_t node_srv_link_write(uint8_t page, uint8_t off, uint8_t n,
                            const uint16_t *regs, uint8_t *why);

/**
 * @brief node_srv_link_write() whose frame is not sent again after
 *        @p until_ms: a CMD's deadline.  An answer to a frame already
 *        sent still counts.
 * @param page The page.  @param off The first register.
 * @param n The count.  @param regs The values.
 * @param why Receives the NACK's code with RCNODE_SOR_NACK.
 * @param until_ms The last ms a retry may go, on the node's clock.
 * @return RCNODE_SOR_TAKEN, _NACK or _NO_ANSWER.
 */
uint8_t node_srv_link_write_until(uint8_t page, uint8_t off, uint8_t n,
                                  const uint16_t *regs, uint8_t *why, uint32_t until_ms);

/**
 * @brief The view as `srv` holds it: read without the lock, `srv` being
 *        its only writer.
 * @return The view.
 */
const node_srv_view_t *node_srv_link_own(void);

/**
 * @brief Registers the IOmcu took into the view, under its lock: POWER,
 *        PASS, CHANNELS or CHANNELS_HI; another page, or registers past
 *        the page, do nothing.
 * @param page The page.  @param off The first register.
 * @param n The count.  @param regs The values.
 */
void node_srv_link_took(uint8_t page, uint8_t off, uint8_t n, const uint16_t *regs);

/**
 * @brief Make a poll row due now.
 * @param row The row.
 */
void node_srv_link_poll_now(node_srv_row_t row);

/**
 * @brief The gate for anything but an OFF: a central's ON rule,
 *        node_srv_pol_power_on() and an ARM held on the card of this BLE
 *        link (node_srv_ble_on_why()).
 * @param now The clock, ms.
 * @return NODE_SRV_PW_OK, or why not.
 */
node_srv_pw_why_t node_srv_link_gate(uint32_t now);

/**
 * @brief Whether an OFF pressed on the node keeps an output off against a
 *        central (nsg_off_keeps()).
 * @param what NODE_SRV_PW_RAIL and port bits.
 * @return true for one of them.
 */
bool node_srv_link_off_keeps(uint16_t what);

/** @brief A tunnel command switches a session's supply on: the RUN page of a
 *         panel's grant comes with it (nsg_began()). */
void node_srv_link_powers(void);

/**
 * @brief Whether a raise to @p mv fits the panel's grant (nsg_mv_ok()).
 * @param mv The set point, mV.
 * @return true when it does, or while none stands.
 */
bool node_srv_link_mv_ok(uint16_t mv);

/* ------------------------------------------------------ node_srv_chan.c */

/** @brief Nothing streams, nothing waits. */
void node_srv_chan_init(void);

/**
 * @brief From the pump: the posts of the GATT callback taken, the stream
 *        and the operations ended with the link, the packets due sent.
 * @param ble_up The link stands.
 * @param stop   A STOP was taken in this pump: the operations and the CMD
 *               waiting are judged as on a stopped link (nsw_stop()).
 * @param now    The clock, ms.
 */
void node_srv_chan_pump(bool ble_up, bool stop, uint32_t now);

/**
 * @brief The task's turn: the oldest SETMV, SOURCE or PEAKS, else a new
 *        CMD when NODE_SRV_CMD_MIN_MS passed since the last.
 * @param now The clock, ms.
 * @return true when it wrote or judged one.
 */
bool node_srv_chan_work(uint32_t now);

#ifdef __cplusplus
}
#endif
