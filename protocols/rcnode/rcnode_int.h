/**
 * @file
 * @brief The rcnode module's own functions shared between its C files.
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

/**
 * @brief The length of a name, read to its NUL and never past @p max
 *        characters.  strnlen() is POSIX (Portable Operating System
 *        Interface), not C11.
 *
 * @param s   The name.
 * @param max The most characters read.
 * @return The characters before the NUL, @p max when there is none.
 */
size_t rcnode_name_len(const char *s, size_t max);

/**
 * @brief Decode the body of an RCNODE_T_ANG whose type and length are
 *        checked.
 *
 * @param b The RCNODE_ANG_LEN bytes.
 * @param a Receives the frame, its header included.
 * @return RCNODE_OK, or RCNODE_ERR_RANGE for an angle or a sample count
 *         out of range.
 */
rcnode_err_t rcnode_ang_body(const uint8_t *b, rcnode_ang_t *a);

/**
 * @brief Decode the body of an RCNODE_T_SRV whose type and length are
 *        checked.
 *
 * @param b The RCNODE_SRV_LEN bytes.
 * @param s Receives the frame, its header included.
 * @return RCNODE_OK, or RCNODE_ERR_RANGE for a panel or arm field past its
 *         last value.
 */
rcnode_err_t rcnode_srv_body(const uint8_t *b, rcnode_srv_t *s);

/**
 * @brief Decode the body of an RCNODE_T_SRV_PW whose type and length are
 *        checked.
 *
 * @param b The RCNODE_SRV_PW_LEN bytes.
 * @param s Receives the packet, its header included.
 * @return RCNODE_OK, or RCNODE_ERR_RANGE for a result, why or state past
 *         its last value.
 */
rcnode_err_t rcnode_srv_pw_body(const uint8_t *b, rcnode_srv_pw_t *s);

/**
 * @brief Decode the body of an RCNODE_T_SRV_WIN whose type and length are
 *        checked.
 *
 * @param b The RCNODE_SRV_WIN_LEN bytes.
 * @param s Receives the packet, its header included.
 * @return RCNODE_OK, or RCNODE_ERR_RANGE for a field the encoder refuses.
 */
rcnode_err_t rcnode_srv_win_body(const uint8_t *b, rcnode_srv_win_t *s);

/**
 * @brief Decode the body of an RCNODE_T_SRV_PASS whose type and length are
 *        checked; every value is taken.
 *
 * @param b The RCNODE_SRV_PASS_LEN bytes.
 * @param s Receives the packet, its header included.
 */
void rcnode_srv_pass_body(const uint8_t *b, rcnode_srv_pass_t *s);
/**
 * @brief RCNODE_T_SRV_LIM's body.
 * @param b The packet, RCNODE_SRV_LIM_LEN bytes.  @param s Receives it.
 * @return RCNODE_OK, or RCNODE_ERR_RANGE (rcnode_enc_srv_lim()).
 */
rcnode_err_t rcnode_srv_lim_body(const uint8_t *b, rcnode_srv_lim_t *s);

/**
 * @brief The length of the servo role's operations from
 *        RCNODE_OP_SRV_WINREP to RCNODE_OP_SRV_CMD.
 *
 * @param op RCNODE_OP_*.
 * @return The bytes, op included; 0 for every other op.
 */
size_t rcnode_srv_ctl_len(uint8_t op);

/**
 * @brief Whether one of those operations is in range.
 *
 * @param c The write.
 * @return true when it is, and for every other op.
 */
bool rcnode_srv_ctl_ok(const rcnode_ctl_t *c);

/**
 * @brief Write one of those operations' bytes after the op byte.
 *
 * @param c   The write; another op writes nothing.
 * @param out The destination, rcnode_srv_ctl_len() bytes.
 */
void rcnode_srv_ctl_put(const rcnode_ctl_t *c, uint8_t *out);

/**
 * @brief Read one of those operations' bytes after the op byte.
 *
 * @param b The rcnode_srv_ctl_len() bytes; another op reads nothing.
 * @param c Receives the fields; c->op is set.
 */
void rcnode_srv_ctl_get(const uint8_t *b, rcnode_ctl_t *c);

/**
 * @brief The length of RCNODE_OP_SRV_THR, RCNODE_OP_SRV_SUB,
 *        RCNODE_OP_SRV_STALL and RCNODE_OP_SRV_RUN (rcnode_sub.c).
 *
 * @param op RCNODE_OP_*.
 * @return 6 for each of the first three, 4 for RCNODE_OP_SRV_RUN; 0 for
 *         every other op.
 */
size_t rcnode_sub_ctl_len(uint8_t op);

/**
 * @brief Whether RCNODE_OP_SRV_THR, _SUB, _STALL or _RUN is in range.
 *
 * @param c The write.
 * @return true when it is, and for every other op.
 */
bool rcnode_sub_ctl_ok(const rcnode_ctl_t *c);

/**
 * @brief Write RCNODE_OP_SRV_THR's, _SUB's, _STALL's or _RUN's bytes after the
 *        op byte.
 *
 * @param c   The write; another op writes nothing.
 * @param out The destination, 6 bytes.
 */
void rcnode_sub_ctl_put(const rcnode_ctl_t *c, uint8_t *out);

/**
 * @brief Read RCNODE_OP_SRV_THR's, _SUB's, _STALL's or _RUN's bytes after the
 *        op byte.
 *
 * @param b The 6 bytes; another op reads nothing.
 * @param c Receives the fields; c->op is set.
 */
void rcnode_sub_ctl_get(const uint8_t *b, rcnode_ctl_t *c);

/**
 * @brief Decode the body of an RCNODE_T_ANG_SET whose type and length are
 *        checked.
 *
 * @param b The RCNODE_ANG_SET_LEN bytes.
 * @param a Receives the packet, its header included.
 * @return RCNODE_OK, or RCNODE_ERR_RANGE for a field the encoder refuses.
 */
rcnode_err_t rcnode_ang_set_body(const uint8_t *b, rcnode_ang_set_t *a);

#ifdef __cplusplus
}
#endif
