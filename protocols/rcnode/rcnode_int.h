/**
 * @file
 * @brief The rcnode module's own functions shared between its C files.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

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
