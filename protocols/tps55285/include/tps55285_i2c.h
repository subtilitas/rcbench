/**
 * @file tps55285_i2c.h
 * @brief Event adapter between an I2C target block that ACKs by itself
 *        and the TPS55285 target model (tps55285_target.h).
 *
 * A Synopsys DW_apb_i2c block in target mode, as in the RP2350, does not
 * report a START with its direction bit.  It reports:
 * - each received byte, with a flag on the first byte after the address
 *   phase (IC_DATA_CMD.FIRST_DATA_BYTE);
 * - a read request (RD_REQ) for each byte the host clocks out, with SCL
 *   held low until the byte is written;
 * - a repeated START while the target is addressed (RESTART_DET);
 * - a STOP that ends a transaction the target was addressed in
 *   (STOP_DET with IC_CON.STOP_DET_IFADDRESSED).
 *
 * The adapter turns these into the model's START, byte, read and STOP
 * events:
 * - a received byte opens a write segment (START with direction write)
 *   when it carries the first-byte flag, when no transaction is open, or
 *   after a read segment; then it is written;
 * - a read request opens a read segment (START with direction read) when
 *   no transaction is open, after a write segment, or after a repeated
 *   START; then the model's byte is returned;
 * - a repeated START only marks the segment boundary: the model sees no
 *   STOP there, so a VREF low byte written without its high byte is
 *   committed at the STOP, as on a TPS55285;
 * - a STOP ends an open transaction.  A STOP is a bus condition: it ends
 *   the transactions of every target on the bus
 *   (tps55285_i2c_bus_stop()), also of one that a repeated START to
 *   another address left before the STOP;
 * - taking a target off the bus (EN low) ends its transaction without
 *   a STOP on the bus (tps55285_i2c_abort()).
 *
 * The block ACKs every byte.  A byte the model refuses, which a TPS55285
 * answers with NACK (an undefined register address 08h to FFh, the bytes
 * after it up to the next START, any byte while EN is low), is still
 * ACKed on the bus.  The adapter counts each such written byte, and each
 * read segment whose START the model refuses (EN low), in `acked`.
 *
 * Plain C11, no hardware: the driver in rp2350/ calls it from its
 * interrupt, the host suite calls it directly.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef TPS55285_I2C_H
#define TPS55285_I2C_H

#include <stdbool.h>
#include <stdint.h>

#include "tps55285_target.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief State of one adapter: one target address, one model. */
typedef struct {
    tps55285_target_t *t;         /**< the model it feeds */
    bool               open;      /**< a transaction to this target is open */
    bool               reading;   /**< the open segment is a read */
    bool               restarted; /**< a repeated START since the last segment opened */
    uint32_t           acked;     /**< bytes ACKed that a TPS55285 NACKs; stops at UINT32_MAX */
} tps55285_i2c_t;

/**
 * @brief Start the adapter on a model; no transaction open.
 * @param a adapter; NULL does nothing
 * @param t model the events go to; the caller initialises it
 */
void tps55285_i2c_init(tps55285_i2c_t *a, tps55285_target_t *t);

/**
 * @brief A byte the block received.
 * @param a     adapter; NULL does nothing
 * @param byte  the byte
 * @param first the block's first-byte flag: the byte follows the address
 */
void tps55285_i2c_rx(tps55285_i2c_t *a, uint8_t byte, bool first);

/**
 * @brief A read request: the byte for the block to send next.
 * @param a adapter
 * @return the model's byte; FFh (the released line) for NULL
 */
uint8_t tps55285_i2c_tx(tps55285_i2c_t *a);

/**
 * @brief A repeated START while this target is addressed.
 * @param a adapter; NULL does nothing
 */
void tps55285_i2c_restart(tps55285_i2c_t *a);

/**
 * @brief A STOP that ends a transaction this target was addressed in.
 * @param a adapter; NULL does nothing
 */
void tps55285_i2c_stop(tps55285_i2c_t *a);

/**
 * @brief Hook that feeds the bytes still waiting in unit @p unit's
 *        receive FIFO to its adapter (tps55285_i2c_rx()).
 * @param unit index into the adapters given to tps55285_i2c_bus_stop()
 * @param ctx  the caller's context
 */
typedef void (*tps55285_i2c_drain_fn)(unsigned unit, void *ctx);

/**
 * @brief A STOP on the bus: first every unit's waiting bytes through
 *        @p drain, then the end of the open transaction of each of @p n
 *        adapters.  A host that writes the VREF low byte to one target,
 *        sends a repeated START to another and then STOP commits the low
 *        byte at that STOP; the last byte to the other target, still in
 *        its block's FIFO when this block's STOP is served, lands before
 *        the STOP.
 * @param units adapters of the targets on the bus; NULL does nothing
 * @param n     number of adapters
 * @param drain called once per unit before any STOP; NULL drains nothing
 * @param ctx   passed to @p drain
 */
void tps55285_i2c_bus_stop(tps55285_i2c_t *units, unsigned n,
                           tps55285_i2c_drain_fn drain, void *ctx);

/**
 * @brief End the open transaction without a STOP on the bus, when the
 *        target leaves the bus (EN low).  The model gets the STOP, so its
 *        bus state is idle; the next byte or read request opens a new
 *        segment.  The count of ACKed bytes is kept.
 * @param a adapter; NULL does nothing
 */
void tps55285_i2c_abort(tps55285_i2c_t *a);

#ifdef __cplusplus
}
#endif

#endif /* TPS55285_I2C_H */
