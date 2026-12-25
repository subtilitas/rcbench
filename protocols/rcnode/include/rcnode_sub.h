/**
 * @file
 * @brief The servo node's throttle and page subscriptions:
 *        RCNODE_OP_SRV_THR carries a central's THROTTLE, RCNODE_OP_SRV_SUB
 *        asks the node to read a page of its IOmcu at a period, and
 *        RCNODE_T_SRV_PAGE carries each read back on STREAM.
 *
 * RCNODE_OP_SRV_THR, a CONTROL write of 6 bytes (an rcnode_ctl_t):
 *
 * | Byte | Field |
 * |------|-------|
 * | 0    | op, 0x20 |
 * | 1    | seq: the central's count, wrapping 255 to 0 |
 * | 2-3  | THROTTLE, 0 to RCNODE_THR_MAX (hundredths of a percent) |
 * | 4-5  | mask: bit k, channel k (S<k+1>); within RCNODE_SPT_PORTS, not 0 |
 *
 * mask names the outputs the central means to drive.  The node takes the
 * write only when mask is exactly the set of outputs its IOmcu drives as
 * throttles (a DShot slot, or a PWM slot whose CHAN_CFG ROLE is the
 * throttle): the IOmcu writes one THROTTLE to every one of them.  A seq
 * equal to the last one taken is a repeat and is not taken.  The node
 * writes a THROTTLE younger than RCNODE_THR_AGE_MS (150ms) and writes 0
 * from that age on; the zero is latched (RCNODE_SF_THR_AGED in
 * RCNODE_T_SRV's flags) until a THROTTLE of 0 is taken, the next ARM is
 * taken or the link ends.  The first THROTTLE after an ARM is taken only
 * when it is 0 (RCNODE_SOY_THR_FIRST); 0 is written until then.
 *
 * RCNODE_OP_SRV_SUB, a CONTROL write of 6 bytes (an rcnode_ctl_t):
 *
 * | Byte | Field |
 * |------|-------|
 * | 0    | op, 0x21 |
 * | 1    | slot, 0 to RCNODE_SUB_SLOTS - 1 (3) |
 * | 2    | page |
 * | 3    | offset |
 * | 4    | count, 1 to RCNODE_SUB_COUNT_MAX (32); offset + count 32 at most: an IOmcu page has 32 registers at most (LINK_MAX_REGS) |
 * | 5    | period, steps of RCNODE_SUB_STEP_MS (50ms), 1 to RCNODE_SUB_PERIOD_MAX (20); 0 ends the slot |
 *
 * With period 0, page, offset and count are not read.  A SUB for a slot
 * that runs replaces it.
 *
 * RCNODE_T_SRV_PAGE, 14 + 2n bytes on STREAM, 78 at most (an ATT MTU of
 * 81 or more):
 *
 * | Byte   | Field |
 * |--------|-------|
 * | 0-5    | header |
 * | 6      | slot |
 * | 7      | status: RCNODE_SUB_* |
 * | 8      | page |
 * | 9      | offset |
 * | 10     | n: the registers that follow; 0 unless status is DATA |
 * | 11     | why: RCNODE_SOY_* with REFUSED, the IOmcu's NACK code with NACK, else 0 |
 * | 12-13  | age_ms: from the read's answer to this packet, 65535 at most |
 * | 14-    | n registers, 16 bits each, little-endian |
 *
 * A slot pushes DATA once a period.  A read that is not answered, or gives
 * way to the node's own writes, leaves the last registers standing: the
 * next push repeats them with a larger age_ms.  Before the first answer
 * a slot pushes nothing.
 *
 * RCNODE_OP_SRV_STALL, a CONTROL write of 6 bytes (an rcnode_ctl_t):
 *
 * | Byte | Field |
 * |------|-------|
 * | 0    | op, 0x22 |
 * | 1-2  | mask: bit k, channel k; within RCNODE_SPT_PORTS; 0 ends the rule |
 * | 3-4  | threshold, mA, 1 to RCNODE_STALL_MA_MAX (32767) |
 * | 5    | windows in a row, 1 to RCNODE_STALL_WINS_MAX (20) |
 *
 * With mask 0, the threshold and the windows are not read.  A channel of
 * the mask whose sense window's mean current is at the threshold or above
 * for that many windows in a row is a stall: the node latches STOP, writes
 * every output off and sets RCNODE_SEV_STALL; RCNODE_T_SRV_WIN's op fields
 * read op 0x22, TAKEN, why the channel, 1 (S1) to 9 (S9).
 *
 * This header is pure C and includes rcnode.h only.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief RCNODE_OP_SRV_THR. @{ */
#define RCNODE_THR_MAX    10000u  /**< the highest THROTTLE: LINK_THROTTLE_MAX */
#define RCNODE_THR_AGE_MS   150u  /**< a THROTTLE this old is written as 0, and the zero is latched */
/** @} */

/** @brief RCNODE_OP_SRV_SUB. @{ */
#define RCNODE_SUB_SLOTS        4u  /**< the slots, 0 to 3 */
#define RCNODE_SUB_COUNT_MAX   32u  /**< the most registers of one slot: LINK_MAX_REGS */
#define RCNODE_SUB_PERIOD_MAX  20u  /**< the longest period, steps: 1000ms */
#define RCNODE_SUB_STEP_MS     50u  /**< one step of the period, ms */
/** @} */

/** @brief RCNODE_OP_SRV_STALL. @{ */
#define RCNODE_STALL_MA_MAX   32767u  /**< the highest threshold: a sense window's mean is a signed 16-bit mA */
#define RCNODE_STALL_WINS_MAX    20u  /**< the most windows in a row: 1000ms at 50ms windows */
/** @} */

/** @brief RCNODE_T_SRV_PAGE's lengths, bytes. @{ */
#define RCNODE_PAGE_HDR_LEN 14u  /**< before the registers */
#define RCNODE_PAGE_MAX     78u  /**< 14 + 2 x 32 */
/** @} */

/** @brief RCNODE_T_SRV_PAGE's status. @{ */
#define RCNODE_SUB_DATA    0u  /**< the registers of the slot's last answered read */
#define RCNODE_SUB_ENDED   1u  /**< the slot ended: a SUB of period 0 */
#define RCNODE_SUB_REFUSED 2u  /**< the SUB is not taken: why is RCNODE_SOY_*; the slot does not run */
#define RCNODE_SUB_NACK    3u  /**< the IOmcu refused the read: why is its NACK code; the slot ended */
#define RCNODE_SUB_STATUS_MAX 3u /**< the last status */
/** @} */

/** @brief RCNODE_T_SRV_PAGE, decoded. */
typedef struct {
    rcnode_hdr_t hdr;     /**< seq: the STREAM's */
    uint8_t      slot;    /**< 0 to RCNODE_SUB_SLOTS - 1 */
    uint8_t      status;  /**< RCNODE_SUB_* */
    uint8_t      page;    /**< the page */
    uint8_t      off;     /**< the first register */
    uint8_t      n;       /**< the registers, 0 to RCNODE_SUB_COUNT_MAX; 0 unless DATA */
    uint8_t      why;     /**< RCNODE_SOY_* or the NACK code; 0 with DATA and ENDED */
    uint16_t     age_ms;  /**< ms from the read's answer to the packet */
    uint16_t     regs[RCNODE_SUB_COUNT_MAX]; /**< the registers, n of them */
} rcnode_page_t;

/**
 * @brief The length of RCNODE_T_SRV_PAGE with @p n registers.
 *
 * @param n The registers.
 * @return 14 + 2n; 0 for n over 32.
 */
size_t rcnode_page_len(uint8_t n);

/**
 * @brief Encode RCNODE_T_SRV_PAGE.
 *
 * @param p   The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return 14 + 2n, or 0 for a NULL argument, a short buffer, a slot past
 *         3, a status past RCNODE_SUB_STATUS_MAX, n over 32, n not 0
 *         without DATA, or n 0 with DATA.
 */
size_t rcnode_enc_page(const rcnode_page_t *p, uint8_t *out, size_t cap);

/**
 * @brief Decode RCNODE_T_SRV_PAGE.
 *
 * @param b   The bytes.
 * @param len Their count.
 * @param out Receives the packet.
 * @return RCNODE_OK; RCNODE_ERR_ARG; RCNODE_ERR_TYPE for another type;
 *         RCNODE_ERR_LEN for a length other than 14 + 2n or under 14;
 *         RCNODE_ERR_RANGE for a field the encoder refuses.
 */
rcnode_err_t rcnode_dec_page(const uint8_t *b, size_t len, rcnode_page_t *out);

/**
 * @brief The age at which a subscribed page reads stale on the central:
 *        2 periods plus 100ms.
 *
 * @param period The SUB's period, steps of RCNODE_SUB_STEP_MS, 1 to 20.
 * @return ms; 0 for a period of 0 or over 20.
 */
uint32_t rcnode_page_stale_ms(uint8_t period);

#ifdef __cplusplus
}
#endif
