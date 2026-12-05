/**
 * @file
 * @brief TPS55285 target register model: a firmware that answers on I2C
 *        as a TPS55285 feeds it the bus events of its own address and
 *        reads back the register image, the committed reference and a
 *        set of change flags.  No bus code and no pin driver.
 *
 * Bus events come from an I2C target driver after its address match:
 * START or repeated START with the direction bit, each received byte,
 * each byte to send, STOP.  The model follows TI SLVSI72A section 6.5 and
 * section 7:
 * - the first byte after a write START is the register address; each
 *   further byte writes that register and moves the address on by one
 *   (multi-byte write, Figure 6-11); a read returns the register at the
 *   address and moves it on by one (Figure 6-12);
 * - an undefined register address is answered with NACK, and the bytes
 *   up to the next START are ignored (section 6.5.6); a data byte that
 *   the address moves onto an undefined register is dropped, and a read
 *   there returns 00h;
 * - reserved and read-only bits keep their value; STATUS is read only;
 * - reading STATUS clears SCP, OCP, OVP and TSD; a flag whose cause is
 *   still present is set again at once (Table 7-9);
 * - EN low resets every register (section 6.3.6) and takes the target
 *   off the bus until EN is high again.
 * - Each host write that turns MODE.OE from 1 to 0 counts in @c oe_offs,
 *   so a firmware that reads the image later still sees an OE 1, 0, 1
 *   sequence as a stop and a new start.
 *
 * Points SLVSI72A leaves open, and the reading taken here:
 * - VREF takes effect on the write of 01h, or at STOP after a write of
 *   00h without 01h.  The register image shows each byte at once.
 * - The register address wraps from FFh to 00h; a read with no address
 *   written since reset or since EN low starts at 00h.
 * - A model reset that is not a power-on reset leaves OE and FB at 0
 *   whatever the MODE pin strap; an EN cycle afterwards applies the
 *   strap.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef TPS55285_TARGET_H
#define TPS55285_TARGET_H

#include <stdbool.h>
#include <stdint.h>

#include "tps55285.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @name Change flags, collected until tps55285_target_take()
 *  @{ */
#define TPS55285_CHG_VREF        0x0001u /**< the committed VREF changed */
#define TPS55285_CHG_IOUT_LIMIT  0x0004u /**< 02h changed */
#define TPS55285_CHG_VOUT_SR     0x0008u /**< 03h changed */
#define TPS55285_CHG_VOUT_FS     0x0010u /**< 04h changed */
#define TPS55285_CHG_CDC         0x0020u /**< 05h changed */
#define TPS55285_CHG_MODE        0x0040u /**< 06h changed */
#define TPS55285_CHG_STATUS_READ 0x0080u /**< STATUS was read and its flags cleared */
#define TPS55285_CHG_RESET       0x0100u /**< EN low reset every register */
/** @} */

/** @brief Kind of model reset at firmware start. */
typedef enum {
    TPS55285_START_POWER_ON = 0, /**< power-on: the default OE strap applies */
    TPS55285_START_OTHER    = 1, /**< watchdog, brown-out, debugger: OE and FB stay 0 */
} tps55285_start_t;

/** @brief Where the model is inside a transaction. */
typedef enum {
    TPS55285_BUS_IDLE    = 0, /**< no transaction, or after STOP */
    TPS55285_BUS_ADDR    = 1, /**< write START seen, register address next */
    TPS55285_BUS_WRITE   = 2, /**< register address taken, data bytes next */
    TPS55285_BUS_READ    = 3, /**< read START seen */
    TPS55285_BUS_IGNORE  = 4, /**< undefined address NACKed, until the next START */
} tps55285_bus_t;

/** @brief State of one modelled TPS55285. */
typedef struct {
    uint8_t        reg[TPS55285_CFG_REGS]; /**< 00h to 06h as a host reads them */
    uint8_t        latched;   /**< STATUS[7:4] as a host reads them */
    uint8_t        live;      /**< STATUS[7:4] causes present at the moment */
    tps55285_op_t  op;        /**< STATUS[1:0] */
    uint16_t       vref;      /**< the committed VREF, 0 to 2047 */
    uint8_t        ptr;       /**< register address */
    tps55285_bus_t bus;       /**< transaction state */
    bool           lsb_open;  /**< 00h written in this transaction, 01h not */
    bool           en;        /**< EN input high */
    bool           strap_oe;  /**< default OE of the MODE pin strap */
    uint16_t       changed;   /**< TPS55285_CHG_* since the last take */
    uint32_t       oe_offs;   /**< host writes that cleared MODE.OE, since init; wraps */
} tps55285_target_t;

/**
 * @brief Start the model: registers at their reset values, EN high, bus
 *        idle, no fault, buck, no change flag.
 * @param t        model; NULL does nothing
 * @param strap_oe the MODE pin strap's default OE bit
 * @param start    power-on applies @p strap_oe; any other start leaves
 *                 OE and FB 0
 */
void tps55285_target_init(tps55285_target_t *t, bool strap_oe,
                          tps55285_start_t start);

/**
 * @brief START or repeated START addressed to this target.
 * @param t    model
 * @param read the direction bit: true for a read
 * @return true to ACK the address; false while EN is low or for NULL
 */
bool tps55285_target_start(tps55285_target_t *t, bool read);

/**
 * @brief A byte the host wrote.
 * @param t    model
 * @param byte the byte
 * @return true when a TPS55285 ACKs it; false for an undefined register
 *         address, for a data byte dropped at an undefined register, for
 *         every byte up to the next START after that, while EN is low,
 *         outside a write, or for NULL.  An I2C block that ACKs every byte
 *         by itself may ignore the result.
 */
bool tps55285_target_write(tps55285_target_t *t, uint8_t byte);

/**
 * @brief The byte to send for the next read clock; moves the address on.
 *        Reading STATUS clears its flags and sets those still present.
 * @param t model
 * @return the register at the address, 00h at an undefined address, FFh
 *         (the released line) while EN is low, outside a read, or for NULL
 */
uint8_t tps55285_target_read(tps55285_target_t *t);

/**
 * @brief STOP: ends the transaction and commits a VREF whose low byte
 *        was written without the high byte.
 * @param t model; NULL does nothing
 */
void tps55285_target_stop(tps55285_target_t *t);

/**
 * @brief The EN input.  A falling EN resets every register, clears the
 *        fault flags, the transaction and the register address (00h), and raises TPS55285_CHG_RESET;
 *        while EN is low the target is off the bus.
 * @param t  model; NULL does nothing
 * @param en EN high
 */
void tps55285_target_set_en(tps55285_target_t *t, bool en);

/**
 * @brief The fault causes present at the moment.  A cause sets its STATUS flag,
 *        which stays set until STATUS is read.
 * @param t      model; NULL does nothing
 * @param causes TPS55285_STATUS_SCP, _OCP, _OVP, _TSD; other bits ignored
 */
void tps55285_target_set_faults(tps55285_target_t *t, uint8_t causes);

/**
 * @brief The operating status STATUS[1:0] reports.
 * @param t  model; NULL does nothing
 * @param op boost, buck or buck-boost; cut to 2 bits
 */
void tps55285_target_set_op(tps55285_target_t *t, tps55285_op_t op);

/**
 * @brief Clear OE as the firmware's own action, for a fault that turns
 *        the output off.  A host sees OE 0 and sets it again by a write.
 *        No change flag is raised.
 * @param t model; NULL does nothing
 */
void tps55285_target_clear_oe(tps55285_target_t *t);

/**
 * @brief A register as a host reads it, without the side effect of a read.
 * @param t    model
 * @param addr register address
 * @return the register; 00h for an undefined address or NULL
 */
uint8_t tps55285_target_reg(const tps55285_target_t *t, uint8_t addr);

/**
 * @brief The configuration in force: the register image with the
 *        committed VREF in place of the two REF bytes.
 * @param t model; NULL leaves @p c untouched
 * @param c out; NULL does nothing
 */
void tps55285_target_cfg(const tps55285_target_t *t, tps55285_cfg_t *c);

/**
 * @brief The FB/INT indication: low (true) while a STATUS flag is set
 *        whose mask bit in CDC enables it, with internal feedback.  With
 *        FB = 1 the pin is the feedback input and indicates nothing.
 * @param t model
 * @return true while the indication is active; false for NULL or EN low
 */
bool tps55285_target_int(const tps55285_target_t *t);

/**
 * @brief The change flags collected since the last call; clears them.
 * @param t model
 * @return TPS55285_CHG_* bits; 0 for NULL
 */
uint16_t tps55285_target_take(tps55285_target_t *t);

#ifdef __cplusplus
}
#endif

#endif /* TPS55285_TARGET_H */
