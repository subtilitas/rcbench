/**
 * @file
 * @brief TPS55285 target register model: bus events in, register image,
 *        committed VREF and change flags out (tps55285_target.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "tps55285_target.h"

#include <stddef.h>
#include <string.h>

_Static_assert(TPS55285_CDC_SC_MASK == TPS55285_STATUS_SCP
                   && TPS55285_CDC_OCP_MASK == TPS55285_STATUS_OCP
                   && TPS55285_CDC_OVP_MASK == TPS55285_STATUS_OVP
                   && TPS55285_CDC_TSD_MASK == TPS55285_STATUS_TSD,
               "CDC[7:4] gate STATUS[7:4] bit for bit");

/**
 * @brief Every register back to its reset value, no STATUS flag, buck,
 *        no transaction, register address 00h.
 * @param t  model
 * @param oe apply a default OE of 1 (OE and FB set)
 */
static void reset_regs(tps55285_target_t *t, bool oe)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, oe);
    tps55285_encode(&c, t->reg);
    t->vref = c.vref;
    t->latched = 0u;
    t->op = TPS55285_OP_BUCK;
    t->ptr = 0u;
    t->bus = TPS55285_BUS_IDLE;
    t->lsb_open = false;
}

/**
 * @brief Take VREF from the two REF bytes of the image.
 * @param t model
 */
static void commit_vref(tps55285_target_t *t)
{
    const uint16_t code = (uint16_t)(t->reg[TPS55285_REG_REF_LSB]
                                     | ((unsigned)(t->reg[TPS55285_REG_REF_MSB]
                                                   & TPS55285_REF_MSB_VREF)
                                        << 8));
    if (code != t->vref) {
        t->vref = code;
        t->changed |= TPS55285_CHG_VREF;
    }
    t->lsb_open = false;
}

/**
 * @brief A data byte for the register at the address; moves the address on.
 * @param t    model
 * @param byte the byte
 * @return false when the address is undefined and the byte is dropped
 */
static bool write_data(tps55285_target_t *t, uint8_t byte)
{
    const uint8_t a = t->ptr++;
    if (!tps55285_reg_defined(a))
        return false;
    if (a == TPS55285_REG_STATUS)
        return true; /* read only: ACKed, no effect */
    const uint8_t v = (uint8_t)(byte & tps55285_write_mask(a));
    const uint8_t old = t->reg[a];
    t->reg[a] = v;
    if (a == TPS55285_REG_MODE && (old & TPS55285_MODE_OE) != 0u &&
        (v & TPS55285_MODE_OE) == 0u)
        ++t->oe_offs;
    if (a == TPS55285_REG_REF_LSB)
        t->lsb_open = true;
    else if (a == TPS55285_REG_REF_MSB)
        commit_vref(t);
    else if (v != old)
        t->changed |= (uint16_t)(1u << a);
    return true;
}

void tps55285_target_init(tps55285_target_t *t, bool strap_oe,
                          tps55285_start_t start)
{
    if (t == NULL)
        return;
    memset(t, 0, sizeof *t);
    t->en = true;
    t->strap_oe = strap_oe;
    reset_regs(t, strap_oe && start == TPS55285_START_POWER_ON);
}

bool tps55285_target_start(tps55285_target_t *t, bool read)
{
    if (t == NULL || !t->en)
        return false;
    t->bus = read ? TPS55285_BUS_READ : TPS55285_BUS_ADDR;
    return true;
}

bool tps55285_target_write(tps55285_target_t *t, uint8_t byte)
{
    if (t == NULL || !t->en)
        return false;
    switch (t->bus) {
    case TPS55285_BUS_ADDR:
        t->ptr = byte;
        if (!tps55285_reg_defined(byte)) {
            t->bus = TPS55285_BUS_IGNORE;
            return false;
        }
        t->bus = TPS55285_BUS_WRITE;
        return true;
    case TPS55285_BUS_WRITE:
        return write_data(t, byte);
    default:
        return false;
    }
}

uint8_t tps55285_target_read(tps55285_target_t *t)
{
    if (t == NULL || !t->en || t->bus != TPS55285_BUS_READ)
        return 0xFFu;
    const uint8_t a = t->ptr++;
    if (a < TPS55285_CFG_REGS)
        return t->reg[a];
    if (a != TPS55285_REG_STATUS)
        return 0x00u;
    const uint8_t v = tps55285_target_reg(t, a);
    t->latched = t->live;
    t->changed |= TPS55285_CHG_STATUS_READ;
    return v;
}

void tps55285_target_stop(tps55285_target_t *t)
{
    if (t == NULL)
        return;
    if (t->lsb_open)
        commit_vref(t);
    t->bus = TPS55285_BUS_IDLE;
}

void tps55285_target_set_en(tps55285_target_t *t, bool en)
{
    if (t == NULL)
        return;
    if (!en && t->en) {
        reset_regs(t, t->strap_oe);
        t->changed |= TPS55285_CHG_RESET;
    }
    t->en = en;
}

void tps55285_target_set_faults(tps55285_target_t *t, uint8_t causes)
{
    if (t == NULL)
        return;
    t->live = (uint8_t)(causes & TPS55285_STATUS_FAULTS);
    t->latched |= t->live;
}

void tps55285_target_set_op(tps55285_target_t *t, tps55285_op_t op)
{
    if (t == NULL)
        return;
    t->op = (tps55285_op_t)((unsigned)op & TPS55285_STATUS_OP);
}

void tps55285_target_clear_oe(tps55285_target_t *t)
{
    if (t == NULL)
        return;
    t->reg[TPS55285_REG_MODE] &= (uint8_t)~TPS55285_MODE_OE;
}

uint8_t tps55285_target_reg(const tps55285_target_t *t, uint8_t addr)
{
    if (t == NULL)
        return 0u;
    if (addr < TPS55285_CFG_REGS)
        return t->reg[addr];
    if (addr == TPS55285_REG_STATUS)
        return (uint8_t)(t->latched | ((unsigned)t->op & TPS55285_STATUS_OP));
    return 0u;
}

void tps55285_target_cfg(const tps55285_target_t *t, tps55285_cfg_t *c)
{
    if (t == NULL || c == NULL)
        return;
    tps55285_decode(t->reg, c);
    c->vref = t->vref;
}

bool tps55285_target_int(const tps55285_target_t *t)
{
    if (t == NULL || !t->en)
        return false;
    if ((t->reg[TPS55285_REG_VOUT_FS] & TPS55285_VOUT_FS_FB) != 0u)
        return false;
    /* CDC[7:4] enable the indications of STATUS[7:4], bit for bit. */
    return (t->latched & t->reg[TPS55285_REG_CDC] & TPS55285_STATUS_FAULTS)
           != 0u;
}

uint16_t tps55285_target_take(tps55285_target_t *t)
{
    if (t == NULL)
        return 0u;
    const uint16_t v = t->changed;
    t->changed = 0u;
    return v;
}
