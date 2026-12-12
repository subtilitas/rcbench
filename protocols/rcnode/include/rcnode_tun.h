/**
 * @file
 * @brief The servo node's page tunnel: RCNODE_OP_SRV_TUN carries up to 18
 *        link frames from a central to the node's IOmcu, RCNODE_T_SRV_TANS
 *        carries their answers back on STREAM.
 *
 * RCNODE_OP_SRV_TUN, a CONTROL write of 6 + 13n bytes, n 1 to
 * RCNODE_TUN_N_MAX (18), 240 bytes at most:
 *
 * | Byte | Field |
 * |------|-------|
 * | 0    | op, 0x1F |
 * | 1    | ka: RCNODE_KA_* flags, as RCNODE_OP_SRV_KAT's |
 * | 2-3  | ka_ms: the central's ms clock, low 16 bits, as RCNODE_OP_SRV_KAT's |
 * | 4    | tag: 1 to 255, never 0 |
 * | 5    | n: the frames, 1 to 18 |
 * | 6-   | n link frames of RCNODE_TUN_FRAME_LEN (13) bytes |
 *
 * A link frame: the 29-bit identifier in 4 bytes (bits 29 to 31 are 0),
 * the DLC (data length code) 0 to 8 in 1 byte, then 8 data bytes, of which
 * the DLC's count are the frame's (shared/link/include/link_can.h).
 *
 * RCNODE_T_SRV_TANS, 9 + 13n bytes on STREAM, 243 bytes at most, which
 * needs an ATT (attribute protocol) MTU (maximum transmission unit) of 246
 * or more:
 *
 * | Byte | Field |
 * |------|-------|
 * | 0-5  | header |
 * | 6    | tag: the SRV_TUN's |
 * | 7    | n: the frames answered |
 * | 8    | status: RCNODE_TUN_* |
 * | 9-   | n answer frames of 13 bytes, one per frame answered |
 *
 * The node runs the frames in order, one exchange each, and stops at the
 * first NACK (negative acknowledge, the last answer), the first frame it
 * refuses and the first frame unanswered.  With REFUSED or CLOSED the
 * refused frame's index is n.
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

/** @brief Sizes, bytes and frames. @{ */
#define RCNODE_TUN_HDR_LEN    6u   /**< SRV_TUN before its frames */
#define RCNODE_TUN_FRAME_LEN 13u   /**< one link frame: identifier 4, DLC 1, data 8 */
#define RCNODE_TUN_N_MAX     18u   /**< the most frames of one SRV_TUN */
#define RCNODE_TUN_MAX      240u   /**< the longest SRV_TUN: 6 + 13 x 18, one write at an ATT MTU of 243 or more */
#define RCNODE_TANS_HDR_LEN   9u   /**< SRV_TANS before its answers */
#define RCNODE_TANS_MAX     243u   /**< the longest SRV_TANS: 9 + 13 x 18 */
#define RCNODE_TUN_ID_MAX 0x1FFFFFFFu /**< the highest identifier: 29 bits */
/** @} */

/** @brief The longest time from a frame's start to its answer, ms: a later
 *         answer ends the batch as RCNODE_TUN_NO_ANSWER. */
#define RCNODE_TUN_ANSWER_MS 1000u

/** @brief RCNODE_T_SRV_TANS's status. @{ */
#define RCNODE_TUN_DONE      0u  /**< every frame answered, or the last answer is a NACK */
#define RCNODE_TUN_REFUSED   1u  /**< frame n is not on the node's allowed list, or not a one-frame READ or WRITE */
#define RCNODE_TUN_NO_ANSWER 2u  /**< frame n unanswered within RCNODE_TUN_ANSWER_MS */
#define RCNODE_TUN_DROPPED   3u  /**< a STOP, the all-off writes, the screen's OFF, CONTROL owed now or the link's end came first */
#define RCNODE_TUN_BUSY      4u  /**< another batch is in flight: this one did not run, n is 0 */
#define RCNODE_TUN_CLOSED    5u  /**< frame n is a write and the gate is shut, or a read on a link not accepted */
#define RCNODE_TUN_STATUS_MAX 5u /**< the last status */
/** @} */

/** @brief One link frame as the tunnel carries it. */
typedef struct {
    uint32_t id;       /**< the 29-bit identifier */
    uint8_t  dlc;      /**< the data bytes, 0 to 8 */
    uint8_t  data[8];  /**< the data; bytes past dlc are 0 when encoded */
} rcnode_tun_frame_t;

/** @brief RCNODE_OP_SRV_TUN, decoded. */
typedef struct {
    uint8_t            ka;     /**< RCNODE_KA_* */
    uint16_t           ka_ms;  /**< the central's clock, ms, low 16 bits */
    uint8_t            tag;    /**< 1 to 255 */
    uint8_t            n;      /**< 1 to RCNODE_TUN_N_MAX */
    rcnode_tun_frame_t f[RCNODE_TUN_N_MAX]; /**< the frames, n of them */
} rcnode_tun_t;

/** @brief RCNODE_T_SRV_TANS, decoded. */
typedef struct {
    rcnode_hdr_t       hdr;     /**< seq: the STREAM's */
    uint8_t            tag;     /**< the SRV_TUN's tag */
    uint8_t            n;       /**< the frames answered, 0 to RCNODE_TUN_N_MAX */
    uint8_t            status;  /**< RCNODE_TUN_* */
    rcnode_tun_frame_t f[RCNODE_TUN_N_MAX]; /**< the answers, n of them */
} rcnode_tans_t;

/**
 * @brief Encode RCNODE_OP_SRV_TUN.
 *
 * @param t   The write.
 * @param out The destination.
 * @param cap Its size.
 * @return 6 + 13n, or 0 for a NULL argument, a short buffer, n 0 or over
 *         18, tag 0, a flag outside RCNODE_KA_ALL, an identifier over 29
 *         bits or a DLC over 8.
 */
size_t rcnode_enc_tun(const rcnode_tun_t *t, uint8_t *out, size_t cap);

/**
 * @brief Decode RCNODE_OP_SRV_TUN.
 *
 * @param b   The bytes.
 * @param len Their count.
 * @param out Receives the write.
 * @return RCNODE_OK; RCNODE_ERR_ARG for a NULL argument; RCNODE_ERR_TYPE
 *         for another op; RCNODE_ERR_LEN for a length other than 6 + 13n
 *         or under 6; RCNODE_ERR_RANGE for n 0 or over 18, tag 0, a flag
 *         outside RCNODE_KA_ALL, an identifier over 29 bits or a DLC over 8.
 */
rcnode_err_t rcnode_dec_tun(const uint8_t *b, size_t len, rcnode_tun_t *out);

/**
 * @brief Encode RCNODE_T_SRV_TANS.
 *
 * @param a   The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return 9 + 13n, or 0 for a NULL argument, a short buffer, n over 18,
 *         tag 0, a status past RCNODE_TUN_STATUS_MAX, an identifier over
 *         29 bits or a DLC over 8.
 */
size_t rcnode_enc_tans(const rcnode_tans_t *a, uint8_t *out, size_t cap);

/**
 * @brief Decode RCNODE_T_SRV_TANS.
 *
 * @param b   The bytes.
 * @param len Their count.
 * @param out Receives the packet.
 * @return RCNODE_OK; RCNODE_ERR_ARG; RCNODE_ERR_TYPE for another type;
 *         RCNODE_ERR_LEN for a length other than 9 + 13n or under 9;
 *         RCNODE_ERR_RANGE for a field the encoder refuses.
 */
rcnode_err_t rcnode_dec_tans(const uint8_t *b, size_t len, rcnode_tans_t *out);

/**
 * @brief The length of RCNODE_T_SRV_TANS with @p n answers.
 *
 * @param n The answers.
 * @return 9 + 13n; 0 for n over 18.
 */
size_t rcnode_tans_len(uint8_t n);

/**
 * @brief The most frames a central puts into one SRV_TUN at an ATT MTU:
 *        its SRV_TANS has to fit one notification, 9 + 13n <= MTU - 3.
 *
 * @param mtu The link's ATT MTU.
 * @return (mtu - 12) / 13, 18 at most; 0 under an MTU of 25.
 */
uint8_t rcnode_tun_n_for_mtu(uint16_t mtu);

/**
 * @brief The tag after @p tag: 1 to 255, then 1 again; 0 never.
 *
 * @param tag The last tag, 0 before the first.
 * @return The next.
 */
uint8_t rcnode_tun_tag_next(uint8_t tag);

#ifdef __cplusplus
}
#endif
