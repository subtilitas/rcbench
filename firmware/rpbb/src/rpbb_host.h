/**
 * @file rpbb_host.h
 * @brief The host bus side of the rpbb firmware: two TPS55285 register
 *        models, converter 1 at 75h on I2C0 and converter 2 at 74h on
 *        I2C1, both blocks on the one host bus (decisions D2 and D3).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_HOST_H
#define RPBB_HOST_H

#include <stdbool.h>
#include <stdint.h>

#include "tps55285_target.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Converters on the host bus. */
#define RPBB_HOST_CONVERTERS 2u

/**
 * @brief Start both models and both I2C blocks.
 *
 * The models start without the default OE strap (the board fits none,
 * so OE starts 0); after a watchdog reset the start is a non-power-on
 * start, which leaves OE and FB 0 whatever the strap (decision D13).
 * EN of both models stays high until the EN inputs are read.
 *
 * @param watchdog_reset true when the last reset came from the watchdog
 * @return true when both blocks answer
 */
bool rpbb_host_start(bool watchdog_reset);

/**
 * @brief The model of converter @p k for reading.
 * @param k 0 for converter 1 (75h), 1 for converter 2 (74h)
 * @return the model; NULL for k above 1
 */
const tps55285_target_t *rpbb_host_model(unsigned k);

/**
 * @brief Bytes the block of converter @p k ACKed that a TPS55285 NACKs.
 * @param k 0 or 1
 * @return the count; 0 for k above 1
 */
uint32_t rpbb_host_acked(unsigned k);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_HOST_H */
