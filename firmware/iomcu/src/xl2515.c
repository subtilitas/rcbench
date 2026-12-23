/**
 * @file
 * @brief The XL2515 over SPI: the part of the CAN driver that touches hardware.
 *
 * SPDX-License-Identifier: MIT
 */

#include "xl2515.h"

#include <string.h>

#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#include "can_timing.h"
#include "can_watch.h"
#include "iomcu_pins.h"
#include "mcp2515.h"

/**
 * @brief Drives the chip select low, selecting the part.
 */
static inline void cs_low(void)  { gpio_put(IOMCU_CAN_PIN_CS, 0); }
/**
 * @brief Drives the chip select high, deselecting the part.
 */
static inline void cs_high(void) { gpio_put(IOMCU_CAN_PIN_CS, 1); }

/**
 * @brief Writes @p n registers starting at @p addr, with a WRITE command.
 *
 * @param addr  Address of the first register.
 * @param data  Values to write.
 * @param n  Number of registers to write.
 */
static void write_regs(uint8_t addr, const uint8_t *data, size_t n)
{
    const uint8_t hdr[2] = { MCP2515_CMD_WRITE, addr };
    cs_low();
    spi_write_blocking(IOMCU_CAN_SPI, hdr, 2);
    spi_write_blocking(IOMCU_CAN_SPI, data, n);
    cs_high();
}

/**
 * @brief Writes one register.
 *
 * @param addr  Address of the register.
 * @param value  Value to write.
 */
static void write_reg(uint8_t addr, uint8_t value)
{
    write_regs(addr, &value, 1);
}

/**
 * @brief Reads @p n registers starting at @p addr, with a READ command.
 *
 * @param addr  Address of the first register.
 * @param out  Receives the @p n values.
 * @param n  Number of registers to read.
 */
static void read_regs(uint8_t addr, uint8_t *out, size_t n)
{
    const uint8_t hdr[2] = { MCP2515_CMD_READ, addr };
    cs_low();
    spi_write_blocking(IOMCU_CAN_SPI, hdr, 2);
    spi_read_blocking(IOMCU_CAN_SPI, 0x00, out, n);
    cs_high();
}

/**
 * @brief Reads one register.
 *
 * @param addr  Address of the register.
 * @return The register value.
 */
static uint8_t read_reg(uint8_t addr)
{
    uint8_t v = 0;
    read_regs(addr, &v, 1);
    return v;
}

/**
 * @brief Read-modify-write in the part rather than here: the interrupt flags
 * are set by the controller between a read and a write, and clearing them
 * with a whole-register write would drop whatever arrived in between.
 *
 * @param addr  Address of the register.
 * @param mask  Bits to change.
 * @param value  New value of the bits in @p mask.
 */
static void bit_modify(uint8_t addr, uint8_t mask, uint8_t value)
{
    const uint8_t msg[4] = { MCP2515_CMD_BIT_MODIFY, addr, mask, value };
    cs_low();
    spi_write_blocking(IOMCU_CAN_SPI, msg, 4);
    cs_high();
}

bool xl2515_timing(uint32_t bitrate, uint8_t cnf[3])
{
    can_timing_limits_t lim;
    can_timing_limits_mcp2515(&lim, IOMCU_CAN_CRYSTAL_HZ);
    can_timing_t t;
    /* False: the crystal cannot make this rate; see can_timing. */
    return can_timing_solve(&lim, bitrate, CAN_SAMPLE_POINT_LINK, &t)
           && mcp2515_encode_timing(&t, cnf);
}

void xl2515_look(void *ctx, uint8_t *canstat, uint8_t cnf[3])
{
    (void)ctx;
    *canstat = read_reg(MCP2515_CANSTAT);
    uint8_t up[3];                  /* CNF3, CNF2, CNF1 by address */
    read_regs(MCP2515_CNF3, up, sizeof(up));
    cnf[0] = up[2];
    cnf[1] = up[1];
    cnf[2] = up[0];
}

void xl2515_reset(void *ctx)
{
    (void)ctx;
    const uint8_t reset = MCP2515_CMD_RESET;
    cs_low();
    spi_write_blocking(IOMCU_CAN_SPI, &reset, 1);
    cs_high();
}

void xl2515_configure(void *ctx, const uint8_t cnf[3])
{
    (void)ctx;
    write_reg(MCP2515_CNF1, cnf[0]);
    write_reg(MCP2515_CNF2, cnf[1]);
    write_reg(MCP2515_CNF3, cnf[2]);

    /*
     * Filters off.  There are two nodes on this bus and the panel is the only
     * other one, so filtering in the controller would only hide traffic that
     * the bring-up wants to see.  BUKT lets buffer 0 spill into buffer 1,
     * which is what stops a burst costing a frame.
     */
    write_reg(MCP2515_RXB0CTRL, MCP2515_RXM_ANY | MCP2515_BUKT);
    write_reg(MCP2515_RXB1CTRL, MCP2515_RXM_ANY);
    write_reg(MCP2515_CANINTE, 0);   /* polled, not interrupt-driven */
    write_reg(MCP2515_CANINTF, 0);

    write_reg(MCP2515_CANCTRL, MCP2515_MODE_NORMAL);
}

bool xl2515_init(const uint8_t cnf[3])
{
    spi_init(IOMCU_CAN_SPI, IOMCU_CAN_SPI_HZ);
    spi_set_format(IOMCU_CAN_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(IOMCU_CAN_PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(IOMCU_CAN_PIN_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(IOMCU_CAN_PIN_MISO, GPIO_FUNC_SPI);

    gpio_init(IOMCU_CAN_PIN_CS);
    gpio_set_dir(IOMCU_CAN_PIN_CS, GPIO_OUT);
    cs_high();
    gpio_init(IOMCU_CAN_PIN_INT);
    gpio_set_dir(IOMCU_CAN_PIN_INT, GPIO_IN);
    gpio_pull_up(IOMCU_CAN_PIN_INT);

    /* Reset, then let the oscillator settle. */
    xl2515_reset(NULL);
    sleep_ms(CAN_WATCH_RESET_MS);

    /*
     * The datasheet guarantees configuration mode after a reset, so this
     * tests the SPI (Serial Peripheral Interface) wiring: a failure here
     * means nothing is listening on the SPI bus, which is a different fault
     * from a CAN (Controller Area Network) bus fault.
     */
    if ((read_reg(MCP2515_CANSTAT) & MCP2515_MODE_MASK) != MCP2515_MODE_CONFIG) {
        return false;
    }
    xl2515_configure(NULL, cnf);
    sleep_ms(CAN_WATCH_MODE_MS);
    return (read_reg(MCP2515_CANSTAT) & MCP2515_MODE_MASK)
           == MCP2515_MODE_NORMAL;
}

uint8_t xl2515_status(void *ctx)
{
    (void)ctx;
    const uint8_t cmd = MCP2515_CMD_READ_STATUS;
    uint8_t st = 0;
    cs_low();
    spi_write_blocking(IOMCU_CAN_SPI, &cmd, 1);
    spi_read_blocking(IOMCU_CAN_SPI, 0x00, &st, 1);
    cs_high();
    return st;
}

void xl2515_load(void *ctx, uint8_t buf, uint8_t txp,
                 const link_can_frame_t *f)
{
    (void)ctx;
    static const uint8_t ctrl[MCP2515_TX_BUFFERS] = {
        MCP2515_TXB0CTRL, MCP2515_TXB1CTRL, MCP2515_TXB2CTRL,
    };
    uint8_t bytes[MCP2515_TXB_LOAD_BYTES];
    /* can_txq_put() refuses the frames mcp2515_tx_load() refuses, so a
     * queued frame always packs. */
    if (buf >= MCP2515_TX_BUFFERS || !mcp2515_tx_load(f, txp, bytes)) {
        return;
    }
    write_regs(ctrl[buf], bytes, sizeof(bytes));
}

void xl2515_request(void *ctx, uint8_t mask)
{
    (void)ctx;
    const uint8_t rts = (uint8_t)(MCP2515_CMD_RTS | (mask & 0x07u));
    cs_low();
    spi_write_blocking(IOMCU_CAN_SPI, &rts, 1);
    cs_high();
}

void xl2515_abort(void *ctx)
{
    (void)ctx;
    bit_modify(MCP2515_TXB0CTRL, MCP2515_TXB_TXREQ, 0);
    bit_modify(MCP2515_TXB1CTRL, MCP2515_TXB_TXREQ, 0);
    bit_modify(MCP2515_TXB2CTRL, MCP2515_TXB_TXREQ, 0);
}

/**
 * @brief Consume the next full receive buffer, RXB0 before RXB1.
 *
 * @param ctx  Unused.
 * @param buf  Receives the 13 bytes of the buffer.
 * @return True when a buffer was read. False when neither holds a frame.
 */
static bool fetch_rx(void *ctx, uint8_t buf[13])
{
    (void)ctx;
    const uint8_t intf = read_reg(MCP2515_CANINTF);
    uint8_t base, flag;
    if ((intf & MCP2515_INTF_RX0) != 0u) {
        base = MCP2515_RXB0SIDH;
        flag = MCP2515_INTF_RX0;
    } else if ((intf & MCP2515_INTF_RX1) != 0u) {
        base = MCP2515_RXB1SIDH;
        flag = MCP2515_INTF_RX1;
    } else {
        return false;
    }
    read_regs(base, buf, 13);
    bit_modify(MCP2515_CANINTF, flag, 0);
    return true;
}

bool xl2515_recv(link_can_frame_t *f, uint32_t *refused)
{
    return mcp2515_recv_next(fetch_rx, NULL, f, refused);
}

bool xl2515_take_overflow(void)
{
    const uint8_t eflg = read_reg(MCP2515_EFLG);
    if ((eflg & MCP2515_EFLG_OVR) == 0u) {
        return false;
    }
    /* Sticky until cleared, so clear them: the next report should say what
     * happened since this one, not what has ever happened. */
    bit_modify(MCP2515_EFLG, MCP2515_EFLG_OVR, 0);
    return true;
}

void xl2515_errors(uint8_t *tx_errors, uint8_t *rx_errors, uint8_t *flags)
{
    if (tx_errors != NULL) {
        *tx_errors = read_reg(MCP2515_TEC);
    }
    if (rx_errors != NULL) {
        *rx_errors = read_reg(MCP2515_REC);
    }
    if (flags != NULL) {
        *flags = read_reg(MCP2515_EFLG);
    }
}
