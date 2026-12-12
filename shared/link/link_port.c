/**
 * @file
 * @brief Acknowledged write and read sequences over a link port; see
 *        link_port.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "link_port.h"

#include <string.h>

#include "link_can.h"

/**
 * @brief Check that a link exchange has everything it needs.
 *
 * @param h The host state.
 * @param port The transport and clock.
 * @param reply Where the answer goes.
 * @return true when h, port, port->exchange, port->now_ms and reply are all
 *       non-NULL.
 */
static bool usable(const link_host_t *h, const link_port_t *port,
                   const link_msg_t *reply)
{
    return h != NULL && port != NULL && port->exchange != NULL
           && port->now_ms != NULL && reply != NULL;
}

/**
 * @brief Whether a port carries a whole request at once (link_batch_port()).
 * @param port The port; NULL is not.
 * @return true for a batch port.
 */
static bool batched(const link_port_t *port)
{
    return port != NULL && port->exchange == link_batch_exchange;
}

bool link_write_acked(link_host_t *h, const link_port_t *port, uint8_t page,
                      uint8_t offset, uint8_t count, const uint16_t *regs,
                      link_msg_t *reply)
{
    if (!usable(h, port, reply) || regs == NULL) {
        return false;
    }
    if (count == 0u || count > LINK_MAX_REGS
        || (uint16_t)offset + (uint16_t)count > LINK_MAX_REGS) {
        return false;
    }

    link_msg_t whole;
    memset(&whole, 0, sizeof(whole));
    whole.op     = LINK_OP_ACK;
    whole.page   = page;
    whole.offset = offset;
    whole.count  = count;

    /* A batch port takes the whole window as one request. */
    const uint8_t per = batched(port) ? (uint8_t)LINK_MAX_REGS
                                      : (uint8_t)LINK_CAN_REGS_PER_FRAME;
    for (uint8_t at = 0; at < count; ) {
        uint8_t n = (uint8_t)(count - at);
        if (n > per) {
            n = per;
        }
        link_msg_t req, part;
        if (!link_host_write(h, page, (uint8_t)(offset + at), n, &regs[at],
                             port->now_ms(port->ctx), &req)) {
            return false;
        }
        if (!port->exchange(port->ctx, h, &req, &part)) {
            return false;
        }
        if (part.op != LINK_OP_ACK) {
            /* A refusal ends the write where it was refused; the frames
             * after it are not sent. */
            *reply = part;
            return true;
        }
        /* An acknowledgement carries what the far end stored. */
        memcpy(&whole.regs[at], part.regs, (size_t)n * sizeof(part.regs[0]));
        at = (uint8_t)(at + n);
        if (at < count && port->between != NULL) {
            port->between(port->ctx);
        }
    }
    *reply = whole;
    return true;
}

bool link_read_window(link_host_t *h, const link_port_t *port, uint8_t page,
                      uint8_t offset, uint8_t count, link_msg_t *reply)
{
    if (!usable(h, port, reply)) {
        return false;
    }
    link_msg_t req;
    if (!link_host_read(h, page, offset, count, port->now_ms(port->ctx),
                        &req)) {
        return false;
    }
    return port->exchange(port->ctx, h, &req, reply);
}

bool link_read_split(link_host_t *h, const link_port_t *port, uint8_t page,
                     uint8_t offset, uint8_t count, link_msg_t *reply)
{
    if (count <= LINK_READ_REGS_MAX || (h != NULL && !h->held_reads)
        || batched(port)) {
        return link_read_window(h, port, page, offset, count, reply);
    }
    if (!usable(h, port, reply) || count > LINK_MAX_REGS) {
        return false;
    }
    if (!link_read_window(h, port, page, offset, (uint8_t)LINK_READ_REGS_MAX,
                          reply)) {
        return false;
    }
    if (reply->op != LINK_OP_DATA || reply->count < LINK_READ_REGS_MAX) {
        /* A refusal of the first part: as it came. */
        return true;
    }
    if (port->between != NULL) {
        port->between(port->ctx);
    }
    /* The second part: the registers the far end kept at the first. */
    const uint8_t rest = (uint8_t)(count - LINK_READ_REGS_MAX);
    link_msg_t req, second;
    if (!link_host_read_held(h, page, (uint8_t)(offset + LINK_READ_REGS_MAX),
                             rest, port->now_ms(port->ctx), &req)
        || !port->exchange(port->ctx, h, &req, &second)) {
        return false;
    }
    if (second.op != LINK_OP_DATA || second.count < rest) {
        /*
         * Nothing kept for this part: another read of LINK_READ_REGS_MAX
         * registers took the far end's copy, or the far end started again.
         * One wide read is one state as well; its reply is the old size.
         */
        if (port->between != NULL) {
            port->between(port->ctx);
        }
        return link_read_window(h, port, page, offset, count, reply);
    }
    reply->count = count;
    memcpy(&reply->regs[LINK_READ_REGS_MAX], second.regs,
           (size_t)rest * sizeof(second.regs[0]));
    return true;
}

// cppcheck-suppress constParameterCallback
uint32_t link_batch_now(void *ctx)
{
    const link_batch_t *b = (const link_batch_t *)ctx;
    return (b != NULL && b->now_ms != NULL) ? b->now_ms(b->ctx) : 0u;
}

void link_batch_port(link_port_t *port, link_batch_t *b)
{
    if (port == NULL) {
        return;
    }
    memset(port, 0, sizeof(*port));
    port->exchange = link_batch_exchange;
    port->now_ms   = link_batch_now;
    port->ctx      = b;
}

bool link_batch_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                         link_msg_t *reply)
{
    const link_batch_t *b = (const link_batch_t *)ctx;
    if (b == NULL || b->carry == NULL || h == NULL || req == NULL
        || reply == NULL || req->count == 0u
        || req->count > LINK_MAX_REGS) {
        link_host_abandon(h);
        return false;
    }
    /* The frames: a write's registers four at a time, a read's window four
     * at a time, each with the request's exchange number. */
    link_can_frame_t frame[LINK_CAN_MAX_FRAMES];
    link_can_frame_t ans[LINK_CAN_MAX_FRAMES];
    uint8_t n = 0u;
    for (uint8_t at = 0u; at < req->count;
         at = (uint8_t)(at + LINK_CAN_REGS_PER_FRAME)) {
        const uint8_t left = (uint8_t)(req->count - at);
        link_msg_t piece;
        memset(&piece, 0, sizeof(piece));
        piece.op     = req->op;
        piece.page   = req->page;
        piece.offset = (uint8_t)(req->offset + at);
        piece.count  = left < LINK_CAN_REGS_PER_FRAME
                           ? left : (uint8_t)LINK_CAN_REGS_PER_FRAME;
        piece.seq    = req->seq;
        if (req->op == LINK_OP_WRITE) {
            memcpy(piece.regs, &req->regs[at],
                   (size_t)piece.count * sizeof(piece.regs[0]));
        }
        if (link_can_encode(&piece, &frame[n], 1u) != 1u) {
            link_host_abandon(h);
            return false;
        }
        ++n;
    }
    uint8_t got = b->carry(b->ctx, frame, n, ans);
    if (got > n) {
        got = n;
    }
    for (uint8_t i = 0u; i < got; ++i) {
        link_msg_t part;
        if (!link_can_decode(&ans[i], &part)) {
            break;
        }
        if (part.op == LINK_OP_NACK && req->op != LINK_OP_WRITE) {
            /* A refusal of any part of a read refuses the read. */
            part.offset = req->offset;
        }
        if (link_host_accept(h, &part, link_batch_now(ctx), reply)) {
            return true;
        }
    }
    link_host_abandon(h);
    return false;
}
