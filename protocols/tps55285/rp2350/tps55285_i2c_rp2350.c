/**
 * @file tps55285_i2c_rp2350.c
 * @brief I2C target pin driver of the TPS55285 model on the RP2350's two
 *        I2C blocks (tps55285_i2c_rp2350.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "tps55285_i2c_rp2350.h"

#include <stddef.h>

#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/irq.h"

#include "tps55285_i2c.h"

/** @brief Bus rate the block's spike filter and SDA hold are set for. */
#define BUS_HZ 1000000u

/** @brief Interrupts the driver serves. */
#define IRQ_MASK                                                           \
    (I2C_IC_INTR_MASK_M_RX_FULL_BITS | I2C_IC_INTR_MASK_M_RD_REQ_BITS |    \
     I2C_IC_INTR_MASK_M_RESTART_DET_BITS |                                 \
     I2C_IC_INTR_MASK_M_STOP_DET_BITS | I2C_IC_INTR_MASK_M_TX_ABRT_BITS)

/** @brief The adapters of I2C0 and I2C1, with their models. */
static tps55285_i2c_t s_ad[2];

/** @brief One block's driver state. */
typedef struct {
    uint8_t        sda;  /**< SDA GPIO */
    uint8_t        scl;  /**< SCL GPIO */
    bool           open; /**< the block is ours */
} unit_t;

/** @brief I2C0 and I2C1. */
static unit_t s_unit[2];

/**
 * @brief Feed every byte in block @p block's receive FIFO to its adapter,
 *        with its FIRST_DATA_BYTE flag.  Also the drain hook of
 *        tps55285_i2c_bus_stop(); a closed block holds no byte.
 * @param block 0 or 1
 * @param ctx   unused
 */
static void drain_rx(unsigned block, void *ctx)
{
    (void)ctx;
    if (block > 1u || !s_unit[block].open)
        return;
    i2c_hw_t *hw = i2c_get_hw(i2c_get_instance(block));
    while (hw->rxflr != 0u) {
        const uint32_t d = hw->data_cmd;
        tps55285_i2c_rx(&s_ad[block], (uint8_t)(d & I2C_IC_DATA_CMD_DAT_BITS),
                        (d & I2C_IC_DATA_CMD_FIRST_DATA_BYTE_BITS) != 0u);
    }
}

/**
 * @brief Serve one block's interrupt: received bytes, repeated START,
 *        read request, STOP, in that order.
 * @param block 0 or 1
 */
static void service(unsigned block)
{
    i2c_hw_t *hw = i2c_get_hw(i2c_get_instance(block));
    const uint32_t st = hw->intr_stat;

    if (st & I2C_IC_INTR_STAT_R_TX_ABRT_BITS)
        (void)hw->clr_tx_abrt;
    drain_rx(block, NULL);
    if (st & I2C_IC_INTR_STAT_R_RESTART_DET_BITS) {
        (void)hw->clr_restart_det;
        tps55285_i2c_restart(&s_ad[block]);
    }
    if (st & I2C_IC_INTR_STAT_R_RD_REQ_BITS) {
        (void)hw->clr_rd_req;
        hw->data_cmd = tps55285_i2c_tx(&s_ad[block]);
    }
    if (st & I2C_IC_INTR_STAT_R_STOP_DET_BITS) {
        (void)hw->clr_stop_det;
        /* a STOP ends the transactions of both targets on the bus; the
         * other block's waiting bytes go in first.  Both interrupts run
         * on one core at one priority, so the other block's handler is
         * not halfway through its FIFO here. */
        tps55285_i2c_bus_stop(s_ad, 2u, drain_rx, NULL);
    }
}

/** @brief I2C0's interrupt handler. */
static void irq0(void)
{
    service(0);
}

/** @brief I2C1's interrupt handler. */
static void irq1(void)
{
    service(1);
}

tps55285_i2c_err_t tps55285_i2c_rp2350_open(unsigned sda, unsigned scl,
                                            uint8_t addr,
                                            tps55285_target_t *model)
{
    const int pair = tps55285_i2c_rp2350_pair(sda, scl);
    if (pair < 0 || sda >= NUM_BANK0_GPIOS || scl >= NUM_BANK0_GPIOS)
        return TPS55285_I2C_E_PINS;
    if (addr > 0x7Fu || (addr & 0x78u) == 0u || (addr & 0x78u) == 0x78u)
        return TPS55285_I2C_E_ADDR;
    if (model == NULL)
        return TPS55285_I2C_E_MODEL;
    const unsigned block = (unsigned)pair;
    unit_t *u = &s_unit[block];
    if (u->open)
        return TPS55285_I2C_E_BUSY;

    i2c_inst_t *i2c = i2c_get_instance(block);
    i2c_hw_t *hw = i2c_get_hw(i2c);
    tps55285_i2c_init(&s_ad[block], model);
    u->sda = (uint8_t)sda;
    u->scl = (uint8_t)scl;
    u->open = true;

    (void)i2c_init(i2c, BUS_HZ);
    i2c_set_slave_mode(i2c, true, addr);
    hw->enable = 0;
    /* every STOP on the bus, not only in a transaction the block was
     * addressed in: after a repeated START to the other address this
     * block is no longer addressed at the STOP */
    hw_clear_bits(&hw->con, I2C_IC_CON_STOP_DET_IFADDRESSED_BITS);
    hw->ack_general_call = 0;
    hw->rx_tl = 0;
    hw->intr_mask = IRQ_MASK;
    (void)hw->clr_intr;
    hw->enable = 1;

    gpio_disable_pulls(sda);
    gpio_disable_pulls(scl);
    gpio_set_function(sda, GPIO_FUNC_I2C);
    gpio_set_function(scl, GPIO_FUNC_I2C);

    const unsigned num = I2C0_IRQ + block;
    irq_set_exclusive_handler(num, block == 0u ? irq0 : irq1);
    irq_set_priority(num, PICO_LOWEST_IRQ_PRIORITY);
    irq_set_enabled(num, true);
    return TPS55285_I2C_OK;
}

void tps55285_i2c_rp2350_close(unsigned block)
{
    if (block > 1u || !s_unit[block].open)
        return;
    unit_t *u = &s_unit[block];
    const unsigned num = I2C0_IRQ + block;
    irq_set_enabled(num, false);
    irq_remove_handler(num, block == 0u ? irq0 : irq1);
    i2c_deinit(i2c_get_instance(block));
    gpio_set_function(u->sda, GPIO_FUNC_NULL);
    gpio_set_function(u->scl, GPIO_FUNC_NULL);
    gpio_set_pulls(u->sda, false, true);
    gpio_set_pulls(u->scl, false, true);
    tps55285_i2c_init(&s_ad[block], NULL);
    u->open = false;
}

void tps55285_i2c_rp2350_listen(unsigned block, bool on)
{
    if (block > 1u || !s_unit[block].open)
        return;
    i2c_hw_t *hw = i2c_get_hw(i2c_get_instance(block));
    if (on) {
        hw->enable = 1u;
        return;
    }
    /* Off: the interrupt is held off; the bytes already received go to
     * the adapter, then the block leaves the bus (disabling flushes its
     * FIFOs) and the transaction ends.  The other block is not touched:
     * its own events stay its own. */
    const unsigned num = I2C0_IRQ + block;
    irq_set_enabled(num, false);
    drain_rx(block, NULL);
    hw->enable = 0u;
    tps55285_i2c_abort(&s_ad[block]);
    irq_set_enabled(num, true);
}

uint32_t tps55285_i2c_rp2350_acked(unsigned block)
{
    if (block > 1u || !s_unit[block].open)
        return 0u;
    return s_ad[block].acked;
}
