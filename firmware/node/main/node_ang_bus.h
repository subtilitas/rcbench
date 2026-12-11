/**
 * @file node_ang_bus.h
 * @brief The angle role's accelerometer on its I2C bus (node_ang.c's
 *        half that talks to the part): the QMI8658's soft reset, WHO_AM_I
 *        and set-up, each write read back; the acceleration registers;
 *        the FIFO read with its CTRL9 handshake (node_ang_policy.h's
 *        nang_rd_t picks the command).  Called from the `ang` task only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "node_ang_policy.h"
#include "qmi8658.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The most samples one FIFO read takes: the FIFO's 16. */
#define NAB_FIFO_MAX 16u

/** @brief The frame's read, for `ang raw`. */
typedef struct {
    uint8_t  cnt;     /**< FIFO_SMPL_CNT */
    uint8_t  status;  /**< FIFO_STATUS */
    uint16_t bytes;   /**< bytes read from FIFO_DATA */
    bool     reset;   /**< the count was not whole samples: FIFO reset */
    bool     regs;    /**< the sample came from the registers */
} nab_batch_t;

/**
 * @brief Reset and set up the accelerometer: the bus and the part's
 *        handle once, a soft reset, 20ms, WHO_AM_I, the writes of
 *        qmi8658_setup_acc(), each read back; the FIFO read starts with
 *        CTRL9 05h again.
 * @param cfg the set-up, kept for the FIFO's size
 * @return RCNODE_SENSOR_ONLINE, or why not
 */
uint8_t nab_setup(const qmi8658_acc_cfg_t *cfg);

/**
 * @brief Read registers; a failure counts in nab_errors().
 * @param reg the first
 * @param buf receives them
 * @param n   how many
 * @return true when the part acknowledged
 */
bool nab_rd(uint8_t reg, uint8_t *buf, size_t n);

/**
 * @brief One sample from the acceleration registers.
 * @param s receives it
 * @return 1, or 0 when the read failed
 */
size_t nab_read_regs(qmi8658_raw3_t *s);

/**
 * @brief The FIFO's samples (QMI8658A Rev A Section 8.8).
 * @param s   receives them
 * @param max room in @p s
 * @return the samples; 0 when the FIFO is empty, the count is in doubt,
 *         a read failed or CmdDone did not come
 */
size_t nab_read_fifo(qmi8658_raw3_t *s, size_t max);

/** @brief The FIFO read's way.  @return nang_rd_mode_t */
uint8_t nab_rd_mode(void);

/** @brief The frame's read so far.  @return it; never NULL */
const nab_batch_t *nab_batch(void);

/** @brief A new frame's read: nothing read yet. */
void nab_batch_clear(void);

/** @brief Failed bus transactions, wraps.  @return the count */
uint16_t nab_errors(void);

/** @brief FIFO resets for a count that was not whole samples.
 *  @return the count */
uint32_t nab_fifo_resets(void);

#ifdef __cplusplus
}
#endif
