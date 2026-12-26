/**
 * @file
 * @brief A write of any width, one frame in flight at a time.
 *
 * link_host_write() builds one request, and the CAN (Controller Area
 * Network) mapping renders a request wider than LINK_CAN_REGS_PER_FRAME (4)
 * registers as several frames sent back to back.  The IOmcu's
 * controller buffers 2 received frames and is read from a polled loop, so
 * the 8 frames of a 32-register page arrive faster than a loop that is busy
 * for one pass can take them, and the frame that finds both buffers full is
 * gone.
 *
 * link_write_acked() sends the same registers as one request per frame and
 * waits for each acknowledgement before it builds the next.  At most one
 * request frame is on its way at any time, so a slow pass at the far end
 * delays a frame and cannot lose one to a full buffer.
 *
 * The transport and the clock are the caller's, handed in as a link_port_t,
 * so the sequence runs on the host against a modelled bus.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PORT_H
#define RCBENCH_LINK_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "link_can.h"
#include "link_host.h"
#include "link_msg.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief How a request reaches the far end and its answer comes back.
 *
 * `exchange` carries one request built by link_host_read() or
 * link_host_write() and returns true with the answer in @p reply, a refusal
 * included, or false when it ended unanswered.  It leaves no request
 * outstanding on @p h either way.  `now_ms` is the millisecond clock the
 * requests are stamped with.
 *
 * `between`, when not NULL, is called after each acknowledged frame of a
 * write that has another frame to send.  A write of 32 registers is 8
 * exchanges back to back, and an exchange answered at once returns without
 * the caller's other work having run: the panel runs its safety loop here.
 * It is not called for a write of one frame, after the last frame, or after
 * a refusal.
 */
typedef struct {
    bool     (*exchange)(void *ctx, link_host_t *h, const link_msg_t *req,
                         link_msg_t *reply);  /**< carries one request; true with the answer in reply, false when unanswered */
    uint32_t (*now_ms)(void *ctx);  /**< the millisecond clock */
    void      *ctx;  /**< passed to each function */
    void     (*between)(void *ctx);  /**< called after each acknowledged frame of a write that has another frame */
} link_port_t;

/**
 * @brief Write @p count registers of @p page from @p offset, one frame of up to
 * LINK_CAN_REGS_PER_FRAME registers per exchange, each acknowledged before the
 * next is sent.
 *
 * True when the far end answered every frame sent.  @p reply is then one of
 * two things: an ACK (acknowledge) for the whole window, carrying what the
 * far end stored for each register, or the NACK (negative acknowledge) of
 * the first frame it refused, with that frame's offset.  Nothing is sent
 * after a refusal.
 *
 * False when a frame ended unanswered, when a request is already outstanding
 * on @p h, or when the window does not fit a page; @p reply is then not
 * meaningful.
 *
 * The frames before a refused or unanswered one stay applied at the far end:
 * the transport has no rollback.  A page that must change whole is written
 * through pages that prepare it; see LINK_PAGE_BIND.
 *
 * @param h The host state.
 * @param port The transport and clock.
 * @param page Page number to write.
 * @param offset First register within the page.
 * @param count Number of registers, 1 to LINK_MAX_REGS.
 * @param regs The count values to write.
 * @param reply Receives the ACK or the NACK.
 * @return true when every frame sent was answered, else false.
 */
bool link_write_acked(link_host_t *h, const link_port_t *port, uint8_t page,
                      uint8_t offset, uint8_t count, const uint16_t *regs,
                      link_msg_t *reply);

/**
 * @brief Read @p count registers as one state, in reads of at most
 *        LINK_READ_REGS_MAX registers.
 *
 * Up to LINK_READ_REGS_MAX registers are one exchange, as link_read_window().
 * So is a wider read when `h->held_reads` is false: an IOmcu older than 4.35
 * keeps nothing for a second part.  Otherwise a wider read is two exchanges:
 * the first LINK_READ_REGS_MAX registers, then a LINK_OP_READ_HELD for the
 * rest.  The IOmcu read both parts in one call at the first exchange, so the
 * two are one state of the page whatever changed between the exchanges.  A
 * refusal of the second part (nothing kept for it) falls back to one wide
 * read, which is consistent as well.
 *
 * `between` runs between the two exchanges, as for a write.
 *
 * @param h The host state.
 * @param port The transport and clock.
 * @param page Page number to read.
 * @param offset First register within the page.
 * @param count Number of registers, 1 to LINK_MAX_REGS.
 * @param reply Receives the data or the refusal of the first part.
 * @return true when every exchange was answered, else false.
 */
bool link_read_split(link_host_t *h, const link_port_t *port, uint8_t page,
                     uint8_t offset, uint8_t count, link_msg_t *reply);

/**
 * @brief Read @p count registers of @p page from @p offset in one exchange.
 *
 * True when it was answered; @p reply is the data or the refusal.
 *
 * @param h The host state.
 * @param port The transport and clock.
 * @param page Page number to read.
 * @param offset First register within the page.
 * @param count Number of registers to read.
 * @param reply Receives the data or the refusal.
 * @return true when it was answered, else false.
 */
bool link_read_window(link_host_t *h, const link_port_t *port, uint8_t page,
                      uint8_t offset, uint8_t count, link_msg_t *reply);

/**
 * @brief A transport that carries all frames of one request at once: the
 *        servo node's page tunnel (shared/ui/include/node_link/rio.h), where one exchange
 *        costs 30 to 100ms of radio and the far end runs the frames on its
 *        own link, one after the other.
 *
 * A port set up by link_batch_port() carries every request in one call of
 * `carry`.  link_batch_exchange() cuts the request into frames of at most
 * LINK_CAN_REGS_PER_FRAME (4) registers, a read as well, each with the
 * request's exchange number.  The far end runs them in order and stops at
 * its first refusal, so the answers are a prefix of the frames: `carry`
 * returns how many came, each at its frame's index in its @p reply array.
 * The answers go through link_host_accept() as the frames of a CAN
 * (Controller Area Network) answer do, so a write's result is the whole
 * window's ACK or the NACK of the first frame refused, as
 * link_write_acked() gives one frame at a time.
 *
 * On such a port link_write_acked() sends the whole window as one request
 * and link_read_split() reads it in one: one call of `carry` each.  A read
 * wider than 4 registers is several reads the far end runs back to back,
 * not one state of the page.  `between` is not called.
 */
typedef struct {
    uint8_t  (*carry)(void *ctx, const link_can_frame_t *req, uint8_t n,
                      link_can_frame_t *reply);  /**< carries n frames, 1 to LINK_CAN_MAX_FRAMES; returns the answers, 0 to n */
    uint32_t (*now_ms)(void *ctx);  /**< the millisecond clock */
    void      *ctx;  /**< passed to both */
} link_batch_t;

/**
 * @brief The exchange of a port set up by link_batch_port(): @p req as
 *        frames of at most 4 registers in one call of the transport's
 *        `carry`, the answers through link_host_accept().
 *
 * A refusal of a later frame of a read refuses the read, at the read's
 * offset.
 *
 * @param ctx The link_batch_t.
 * @param h The host state, with @p req outstanding.
 * @param req The request, built by link_host_read() or link_host_write().
 * @param reply Receives the whole answer or the refusal.
 * @return true when answered; false when the answers ran out first, which
 *         abandons the request on @p h.
 */
bool link_batch_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                         link_msg_t *reply);

/**
 * @brief The clock of a port set up by link_batch_port().
 * @param ctx The link_batch_t.
 * @return Its `now_ms`, 0 without one.
 */
uint32_t link_batch_now(void *ctx);

/**
 * @brief Set up @p port to carry each request through @p b.
 * @param port The port; NULL does nothing.
 * @param b The transport, kept by pointer.
 */
void link_batch_port(link_port_t *port, link_batch_t *b);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LINK_PORT_H */
