/**
 * @file tps55285_i2c_rp2350.h
 * @brief I2C (Inter-Integrated Circuit) target pin driver of the TPS55285
 *        model on the RP2350's two I2C blocks: each block answers one
 *        target address on the same bus and feeds one model.
 *
 * Wiring.  I2C0 and I2C1 sit on one bus: the two SDA pins tied together
 * and the two SCL pins tied together, so a host sees two TPS55285, for
 * example at 75h and 74h (TI SLVSI72A Table 6-2).  A block holds one
 * target address in IC_SAR and has no address mask, so two addresses take
 * both blocks.
 *
 * Resources.  tps55285_i2c_rp2350_open() takes the block the pins belong
 * to (I2C0 or I2C1, from (SDA / 2) mod 2), its interrupt (I2C0_IRQ or
 * I2C1_IRQ) through an exclusive handler on the calling core at the
 * lowest priority, and the two pins.  No DMA (direct memory access)
 * channel, no PIO (programmable input/output) state machine.
 *
 * Pins.  SDA and SCL are one block's pair (tps55285_i2c_rp2350_pair()):
 * SDA an even GPIO (general-purpose input/output), SCL an odd one, both
 * of block (n / 2) mod 2 in the RP2350's GPIO function table, both at
 * most GPIO47.  The pads' pull-ups and pull-downs are off: the bus has its own
 * pull-ups.  Close leaves both pads inputs with the pull-down on, as at
 * reset.
 *
 * Block set-up.  Target mode at the given address, general call not
 * ACKed, STOP_DET on every STOP on the bus (IC_CON.STOP_DET_IFADDRESSED
 * clear), SCL held low while the receive FIFO is
 * full (IC_CON.RX_FIFO_FULL_HLD_CTRL), receive threshold 1 byte.  The
 * spike filter and SDA hold time are pico-sdk 2.3.0 i2c_init()'s for
 * 1MHz, the highest rate SLVSI72A gives for the bus.
 *
 * Interrupt.  Per pass: every byte in the receive FIFO to the adapter
 * with its FIRST_DATA_BYTE flag, then RESTART_DET, then RD_REQ (one byte
 * from the model into IC_DATA_CMD; SCL stays low until then), then
 * STOP_DET; TX_ABRT is cleared.  A STOP either block reports first
 * drains both receive FIFOs into their adapters, then ends the open
 * transaction of both (tps55285_i2c_bus_stop()): after a repeated
 * START to the other address a block is no longer addressed, and a VREF
 * low byte written to it still commits at the STOP.  The order holds while the interrupt
 * runs before the host has clocked the address and a byte of the next
 * transaction after a STOP, 18 SCL periods, 18us at 1MHz.  The interrupt
 * latency is not measured.
 *
 * Deviation from a TPS55285.  The block ACKs every byte it receives.  A
 * TPS55285 NACKs an undefined register address (08h to FFh) and every
 * byte after it up to the next START (SLVSI72A section 6.5.6), and NACKs
 * its address while EN is low.  This driver ACKs them; the model drops the
 * bytes and a read there returns 00h.  tps55285_i2c_rp2350_acked() counts
 * them.  tps55285_i2c_rp2350_listen() takes a block off the bus
 * and ends its open transaction (tps55285_i2c_abort()), so a caller that
 * does so while EN is low gets the address NACK of a TPS55285 and a fresh
 * transaction after EN rises.
 *
 * Contexts.  Both blocks are opened on one core; open, close and listen
 * run on that core, which services both interrupts at one priority, so
 * neither interrupt preempts the other.  The model is changed in the interrupt; other code reads it
 * with the interrupt masked or accepts a value from before the last byte.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef TPS55285_I2C_RP2350_H
#define TPS55285_I2C_RP2350_H

#include <stdbool.h>
#include <stdint.h>

#include "tps55285_target.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Result of tps55285_i2c_rp2350_open(). */
typedef enum {
    TPS55285_I2C_OK = 0,      /**< the block answers at the address */
    TPS55285_I2C_E_PINS,      /**< not one block's pair (tps55285_i2c_rp2350_pair()), or above GPIO47 */
    TPS55285_I2C_E_ADDR,      /**< address above 7Fh or reserved (00h to 07h, 78h to 7Fh) */
    TPS55285_I2C_E_BUSY,      /**< the block is already open */
    TPS55285_I2C_E_MODEL,     /**< no model given */
} tps55285_i2c_err_t;

/**
 * @brief The block of SDA @p sda and SCL @p scl: SDA even, SCL odd, both
 *        at most GPIO47 and both of block (n / 2) mod 2.
 * @param sda SDA GPIO
 * @param scl SCL GPIO
 * @return 0 for I2C0, 1 for I2C1, -1 when the two are no pair
 */
static inline int tps55285_i2c_rp2350_pair(unsigned sda, unsigned scl)
{
    if (sda > 47u || scl > 47u || (sda & 1u) != 0u || (scl & 1u) != 1u
        || ((sda >> 1) & 1u) != ((scl >> 1) & 1u))
        return -1;
    return (int)((sda >> 1) & 1u);
}

/**
 * @brief Answer at @p addr on the I2C block of @p sda and @p scl, feeding
 *        @p model.
 * @param sda   SDA GPIO, even
 * @param scl   SCL GPIO, odd, on the block of @p sda
 * @param addr  7-bit target address
 * @param model the model the bus events go to; the caller initialises it
 *              and keeps it for as long as the block is open
 * @return TPS55285_I2C_OK, or why the block was not opened
 */
tps55285_i2c_err_t tps55285_i2c_rp2350_open(unsigned sda, unsigned scl,
                                            uint8_t addr,
                                            tps55285_target_t *model);

/**
 * @brief Stop answering: the interrupt off, the block disabled, both pads
 *        back to reset state.
 * @param block 0 for I2C0, 1 for I2C1; a closed block does nothing
 */
void tps55285_i2c_rp2350_close(unsigned block);

/**
 * @brief Take the block onto the bus or off it.  Off, it ACKs nothing, so
 *        a host reads a NACK on its address, and its open transaction
 *        ends; the next one starts fresh.  An open block starts on.
 * @param block 0 or 1; a closed block does nothing
 * @param on    true to answer
 */
void tps55285_i2c_rp2350_listen(unsigned block, bool on);

/**
 * @brief Bytes the block ACKed that a TPS55285 NACKs (tps55285_i2c.h).
 * @param block 0 or 1
 * @return the count since open; 0 for a closed block
 */
uint32_t tps55285_i2c_rp2350_acked(unsigned block);

#ifdef __cplusplus
}
#endif

#endif /* TPS55285_I2C_RP2350_H */
