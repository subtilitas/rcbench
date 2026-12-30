/**
 * @file
 * @brief One poll's exchanges on the current monitors' pages.
 *
 * See sense_pass.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sense_pass.h"

#include <stddef.h>

/** @brief The most exchanges a SENSE_MAP pass asks for: the page's read, a
 *         whole map in 9 frames and the status read. */
#define MAP_OPS 11
/** @brief The most exchanges a SENSE pass asks for. */
#define SENSE_OPS 6

_Static_assert(SENSE_MAP_LINK_NO_ANSWER == SENSE_LINK_NO_ANSWER
               && SENSE_MAP_LINK_ACK == SENSE_LINK_ACK,
               "both halves name a result alike");

/**
 * @brief One exchange, and how it went.
 *
 * @param host  The link's host state.
 * @param port  The link's transport and clock.
 * @param page  The page.
 * @param off   The first register.
 * @param n     How many.
 * @param write A write's registers; NULL for a read.
 * @param reply Receives the answer.
 * @return SENSE_LINK_ACK, SENSE_LINK_NO_ANSWER or a refusal's link_nack_t.
 */
static int carry(link_host_t *host, const link_port_t *port, uint8_t page,
                 uint8_t off, uint8_t n, const uint16_t *write,
                 link_msg_t *reply)
{
    const bool answered =
        (write != NULL)
            ? link_write_acked(host, port, page, off, n, write, reply)
            : link_read_split(host, port, page, off, n, reply);
    if (!answered) {
        return SENSE_LINK_NO_ANSWER;
    }
    return (reply->op == LINK_OP_NACK) ? (int)reply->regs[0] : SENSE_LINK_ACK;
}

/**
 * @brief The caller's other work after an exchange, as between two frames of
 *        one long write: the panel's STOP check and heartbeat.
 *
 * The exchange is accounted for and no request stands on the link.
 *
 * @param port The link's transport and clock.
 */
static void breathe(const link_port_t *port)
{
    if (port->between != NULL) {
        port->between(port->ctx);
    }
}

void sense_map_pass(sense_map_link_t *ml, sense_link_t *sl,
                    const sense_map_want_t *want,
                    const sense_setup_t *setup, bool idle,
                    link_host_t *host, const link_port_t *port)
{
    if (ml == NULL || sl == NULL || host == NULL || port == NULL) {
        return;
    }
    if (want != NULL) {
        sense_map_link_want(ml, want, port->now_ms(port->ctx));
    }
    if (setup != NULL) {
        /* What SENSE is to change is asked below. */
        sense_link_want(sl, setup, port->now_ms(port->ctx));
    }
    /* Pins the bus gets back, and an address the INA228 leaves to a part,
     * are SENSE's to write first. */
    sense_map_link_yield(ml, sl);
    for (int k = 0; k < MAP_OPS; ++k) {
        sense_map_link_op_t op;
        if (!sense_map_link_next(ml, port->now_ms(port->ctx),
                                 want != NULL && idle, &op)) {
            break;
        }
        link_msg_t reply = { 0 };
        const int result = carry(host, port, op.page, op.off, op.n,
                                 op.write ? op.regs : NULL, &reply);
        sense_map_link_done(ml, result,
                            (reply.op == LINK_OP_DATA) ? reply.regs : NULL,
                            port->now_ms(port->ctx));
        breathe(port);
        if (result == SENSE_MAP_LINK_NO_ANSWER) {
            break;
        }
    }
    sense_link_set_map(sl, sense_map_link_page(ml));
    sense_link_set_map_held(sl, sense_map_link_held(ml));
    sense_link_set_map_leaves(sl, sense_map_link_leaves(ml));
    if (sense_map_link_take_reread(ml)) {
        sense_link_reread(sl);
    }
}

void sense_link_pass(sense_link_t *sl, const sense_setup_t *want, bool idle,
                     link_host_t *host, const link_port_t *port)
{
    if (sl == NULL || host == NULL || port == NULL) {
        return;
    }
    if (want != NULL) {
        sense_link_want(sl, want, port->now_ms(port->ctx));
    }
    for (int k = 0; k < SENSE_OPS; ++k) {
        sense_link_op_t op;
        if (!sense_link_next(sl, port->now_ms(port->ctx),
                             want != NULL && idle, &op)) {
            break;
        }
        link_msg_t reply = { 0 };
        const int result = carry(host, port, op.page, op.off, op.n,
                                 op.write ? op.regs : NULL, &reply);
        sense_link_done(sl, result,
                        (reply.op == LINK_OP_DATA) ? reply.regs : NULL,
                        port->now_ms(port->ctx));
        breathe(port);
        if (result == SENSE_LINK_NO_ANSWER) {
            break;
        }
    }
}
