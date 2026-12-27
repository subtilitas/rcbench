/**
 * @file
 * @brief The panel's side of LA_CTL and LA_DATA (since 4.43): the logic
 *        analyser's state read and decoded, a command sent, and a capture
 *        fetched a block at a time.
 *
 * Nothing here talks to the wire.  The transport is passed in: on the panel
 * the link, in the host suite a modelled bus that loses chosen exchanges.
 * Nothing loops without a bound either: a fetch step asks for the number of
 * blocks it is given and returns, because on the panel the caller also
 * beats the safety line.
 *
 * A fetch takes blocks strictly in order.  A transaction that goes
 * unanswered, or a block that arrives with another number, is asked for
 * again, up to LA_FETCH_TRIES times in a row; a fetch that ran out of tries
 * can carry on from the last good block (la_fetch_resume()).  At the end
 * LA_CTL is read again: a capture whose number, length or CRC (cyclic
 * redundancy check) changed is refused.  The whole is checked against the
 * CRC-32 LA_CTL declared; a mismatch fetches it once more from block 0,
 * LA_FETCH_PASSES fetches in all.
 *
 * Pure C, no SDK (software development kit).  Host-tested in test_la_xfer
 * against la_page.c over the link's own code.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_XFER_H
#define RCBENCH_LA_XFER_H

#include <stdbool.h>
#include <stdint.h>

#include "la_cfg.h"
#include "link_pages_la.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Transactions lost in a row on one block before a fetch stops. */
#define LA_FETCH_TRIES 4u
/** @brief Whole fetches before a CRC mismatch fails the fetch. */
#define LA_FETCH_PASSES 2u

/** @brief How one transaction ended. */
typedef enum {
    LA_LINK_OK = 0,  /**< answered and taken                         */
    LA_LINK_LOST,    /**< nothing answered: worth asking again        */
    LA_LINK_REFUSED, /**< refused with a NACK (negative acknowledge)  */
} la_link_t;

/** @brief How the panel's side reaches the IOmcu. */
typedef struct {
    /** @brief Read @p count registers of @p page from @p off into @p regs. */
    la_link_t (*read_page)(void *ctx, uint8_t page, uint8_t off,
                           uint8_t count, uint16_t *regs);
    /** @brief Write @p count registers of @p page from @p off. */
    la_link_t (*write_regs)(void *ctx, uint8_t page, uint8_t off,
                            uint8_t count, const uint16_t *regs);
    void *ctx; /**< handed to every call */
} la_transport_t;

/** @brief LA_CTL, decoded. */
typedef struct {
    link_la_state_t  state;      /**< LINK_LC_STATE                   */
    uint16_t         seq;        /**< LINK_LC_SEQ                     */
    link_la_ref_t    ref;        /**< LINK_LC_REF                     */
    la_err_t         cfg_err;    /**< LINK_LC_CFG, low byte           */
    uint8_t          cfg_gpio;   /**< LINK_LC_CFG, high byte          */
    link_la_end_t    end;        /**< LINK_LC_END                     */
    link_la_format_t format;     /**< LINK_LC_FORMAT                  */
    uint8_t          span_base;  /**< LINK_LC_SPAN, low byte          */
    uint8_t          span_width; /**< LINK_LC_SPAN, high byte         */
    uint32_t         mask;       /**< LINK_LC_MASK_LO/HI              */
    uint32_t         rate_hz;    /**< LINK_LC_RATE_LO/HI              */
    uint32_t         count;      /**< LINK_LC_COUNT_LO/HI             */
    uint32_t         trig;       /**< LINK_LC_TRIG_LO/HI              */
    uint32_t         bytes;      /**< LINK_LC_BYTES_LO/HI             */
    uint32_t         crc;        /**< LINK_LC_CRC_LO/HI               */
    uint16_t         blocks;     /**< LINK_LC_BLOCKS                  */
    uint16_t         gen;        /**< LINK_LC_GEN                     */
    uint16_t         flags;      /**< LINK_LC_FLAGS                   */
} la_ctl_t;

/**
 * @brief LINK_LC_COUNT registers of LA_CTL as a la_ctl_t.
 *
 * @param regs  The registers.
 * @param out   Receives the decoded page.
 */
void la_ctl_decode(const uint16_t *regs, la_ctl_t *out);

/**
 * @brief Read LA_CTL.
 *
 * @param t    The transport.
 * @param out  Receives the decoded page when it was answered.
 * @return     How the read ended.
 */
la_link_t la_xfer_status(const la_transport_t *t, la_ctl_t *out);

/**
 * @brief Send a command: for ARM the staged registers first, then the
 *        command frame.
 *
 * @p seq is LINK_LC_SEQ + 1 for a new command, or the SEQ of the last one
 * to repeat it.  LA_LINK_OK says the IOmcu took the frame, not that the
 * command started: LINK_LC_REF says that.
 *
 * @param t    The transport.
 * @param op   The operation.
 * @param seq  The command's SEQ.
 * @param req  ARM: the request; ignored for the others.
 * @return     How the last transaction ended.
 */
la_link_t la_xfer_command(const la_transport_t *t, link_la_op_t op,
                          uint16_t seq, const la_req_t *req);

/** @brief States of a fetch. */
typedef enum {
    LA_FETCH_IDLE = 0, /**< nothing under way                         */
    LA_FETCH_RUNNING,  /**< more to ask for                           */
    LA_FETCH_DONE,     /**< whole, and it matched its CRC             */
    LA_FETCH_FAILED,   /**< la_fetch_why() says what stopped it        */
} la_fetch_state_t;

/** @brief State of one fetch. */
typedef struct {
    la_ctl_t         ctl;       /**< LA_CTL at the start                  */
    uint8_t         *buf;       /**< where the capture lands              */
    uint32_t         cap;       /**< size of buf, bytes                   */
    uint32_t         at;        /**< bytes placed                         */
    uint16_t         next;      /**< the block to ask for                 */
    uint8_t          tries;     /**< transactions lost in a row           */
    uint8_t          passes;    /**< whole fetches that ended in a CRC
                                     mismatch                             */
    uint32_t         lost;      /**< transactions lost in all             */
    uint32_t         blocks_read; /**< blocks placed in all, refetches
                                       included                           */
    bool             resumable; /**< it stopped on a lost link            */
    la_fetch_state_t state;     /**< where the fetch stands               */
    const char      *why;       /**< the reason of a failure              */
} la_fetch_t;

/**
 * @brief Get ready to fetch the capture @p ctl describes into @p buf.
 *
 * Refuses a page that holds no capture (STATE not LINK_LA_DONE), whose
 * BLOCKS is not the one BYTES implies, or whose capture is longer than
 * @p cap.
 *
 * @param f    The fetch.
 * @param ctl  LA_CTL as la_xfer_status() read it.
 * @param buf  Receives the capture.
 * @param cap  Size of @p buf, bytes.
 * @return     true when the fetch may start.
 */
bool la_fetch_begin(la_fetch_t *f, const la_ctl_t *ctl, uint8_t *buf,
                    uint32_t cap);

/**
 * @brief Ask for up to @p blocks blocks; the check at the end counts as one.
 *
 * @param f       The fetch.
 * @param t       The transport.
 * @param blocks  Most blocks in this step.
 * @return        The state after the step.
 */
la_fetch_state_t la_fetch_step(la_fetch_t *f, const la_transport_t *t,
                               unsigned blocks);

/**
 * @brief Carry on after a fetch stopped on a lost link, from the last good
 *        block.
 *
 * @param f  The fetch.
 * @return   true when it runs again; false for any other failure.
 */
bool la_fetch_resume(la_fetch_t *f);

/**
 * @brief Why it stopped, for a log line.  Never NULL.
 *
 * @param f  The fetch.
 * @return   The reason; "" while it runs or after it is done.
 */
const char *la_fetch_why(const la_fetch_t *f);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_XFER_H */
